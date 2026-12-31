#if defined(__linux__)
#include "pipewire.hpp"
#include "forward.hpp"
#include <fancy.hpp>
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <core/global/globals.hpp>
#include <memory>
#include <nlohmann/json.hpp>
#include <optional>
#include <stdexcept>
#include <utility>

namespace Soundux::Objects
{
    void PipeWire::sync()
    {
        if (disconnected)
        {
            return;
        }

        spa_hook coreListener;
        int pending = 0;

        pw_core_events coreEvents = {};
        coreEvents.version = PW_VERSION_CORE_EVENTS;
        coreEvents.done = [](void *data, uint32_t id, int seq) {
            auto *info = reinterpret_cast<std::pair<PipeWire *, int *> *>(data);
            if (info)
            {
                if (id == PW_ID_CORE && seq == *info->second)
                {
                    *info->second = -1;
                    PipeWireApi::main_loop_quit(info->first->loop);
                }
            }
        };
        coreEvents.error = [](void *data, std::uint32_t id, int seq, int res, const char *message) {
            auto *info = reinterpret_cast<std::pair<PipeWire *, int *> *>(data);
            if (info)
            {
                if (id == PW_ID_CORE && res == -EPIPE)
                {
                    //* PipeWire is gone, the answer we wait for will never arrive
                    info->first->disconnected = true;
                    PipeWireApi::main_loop_quit(info->first->loop);
                }
                else if (id == PW_ID_CORE && seq == *info->second)
                {
                    Fancy::fancy.logTime()
                        << "Core Failure - Seq " << seq << " - Res " << res << ": " << message << std::endl;

                    *info->second = -1;
                    PipeWireApi::main_loop_quit(info->first->loop);
                }
            }
        };

        auto data = std::make_pair(this, &pending);
        pw_core_add_listener(core, &coreListener, &coreEvents, &data); // NOLINT

        pending = pw_core_sync(core, PW_ID_CORE, 0); // NOLINT
        while (pending != -1 && !disconnected)
        {
            PipeWireApi::main_loop_run(loop);
        }

        spa_hook_remove(&coreListener);
    }

    void PipeWire::onNodeInfo(const pw_node_info *info)
    {
        if (info && (~nodes).find(info->id) != (~nodes).end())
        {
            auto &self = (~nodes).at(info->id);

            if (const auto *pid = spa_dict_lookup(info->props, "application.process.id"); pid)
            {
                self.pid = std::stol(pid);
            }
            if (const auto *monitor = spa_dict_lookup(info->props, "stream.monitor"); monitor)
            {
                self.isMonitor = true;
            }

            //* Yes this is swapped. (For compatibility reasons)
            if (const auto *appName = spa_dict_lookup(info->props, "application.name"); appName)
            {
                self.name = appName;
            }
            if (const auto *binary = spa_dict_lookup(info->props, "application.process.binary"); binary)
            {
                self.applicationBinary = binary;
            }
            if (self.applicationBinary.empty())
            {
                self.applicationBinary = self.name;
            }
        }
    }

    void PipeWire::onPortInfo(const pw_port_info *info)
    {
        if (info && (~ports).find(info->id) != (~ports).end())
        {
            auto &self = (~ports).at(info->id);
            self.direction = info->direction;

            if (const auto *nodeId = spa_dict_lookup(info->props, "node.id"); nodeId)
            {
                self.parentNode = std::stol(nodeId);
            }
            if (const auto *rawPortName = spa_dict_lookup(info->props, "port.name"); rawPortName)
            {
                auto portName = std::string(rawPortName);

                if (portName.empty())
                {
                    self.side = Side::UNDEFINED;
                }
                else if (portName.back() == '1' || portName.back() == 'L')
                {
                    self.side = Side::LEFT;
                }
                else if (portName.back() == '2' || portName.back() == 'R')
                {
                    self.side = Side::RIGHT;
                }
                else if (portName.find("MONO") != std::string::npos)
                {
                    self.side = Side::MONO;
                }
            }
            if (const auto *portAlias = spa_dict_lookup(info->props, "port.alias"); portAlias)
            {
                self.portAlias = std::string(portAlias);
            }
        }
    }

    void PipeWire::onCoreInfo(const pw_core_info *info)
    {
        if (info && info->name && info->version && !version)
        {
            Fancy::fancy.logTime().message()
                << "Connected to PipeWire (" << info->name << ") on version " << info->version << std::endl;

            //* Comparing the digits glued together would read 1.4.2 as older than 0.3.26
            int major = 0, minor = 0, patch = 0;
            std::sscanf(info->version, "%d.%d.%d", &major, &minor, &patch);
            version = major * 1000000 + minor * 1000 + patch;
            if (version < 3026)
            {
                Fancy::fancy.logTime().warning() << "Your PipeWire version is below the minimum required (0.3.26), "
                                                    "you may experience bugs or crashes"
                                                 << std::endl;
            }
        }
    }

    void PipeWire::onGlobalAdded(void *data, std::uint32_t id, [[maybe_unused]] std::uint32_t perms, const char *type,
                                 [[maybe_unused]] std::uint32_t version, const spa_dict *props)
    {
        auto *thiz = reinterpret_cast<PipeWire *>(data);
        if (thiz && props)
        {
            if (strcmp(type, PW_TYPE_INTERFACE_Core) == 0)
            {
                spa_hook listener;
                pw_core_events events = {};

                events.info = [](void *data, const pw_core_info *info) {
                    auto *thiz = reinterpret_cast<PipeWire *>(data);
                    if (thiz)
                    {
                        thiz->onCoreInfo(info);
                    }
                };
                events.version = PW_VERSION_CORE_EVENTS;
                auto *boundCore = reinterpret_cast<pw_core *>(
                    pw_registry_bind(thiz->registry, id, type, PW_VERSION_CORE, sizeof(PipeWire)));

                if (boundCore)
                {
                    pw_core_add_listener(boundCore, &listener, &events, thiz); // NOLINT
                    thiz->sync();
                    spa_hook_remove(&listener);
                    PipeWireApi::proxy_destroy(reinterpret_cast<pw_proxy *>(boundCore));
                }
            }
            if (strcmp(type, PW_TYPE_INTERFACE_Metadata) == 0)
            {
                const auto *name = spa_dict_lookup(props, "metadata.name");
                if (thiz->metadata || (name && strcmp(name, "default") != 0))
                {
                    return;
                }

                //* Stays bound, the default microphone can change while we're running
                thiz->metadata = reinterpret_cast<pw_metadata *>(
                    pw_registry_bind(thiz->registry, id, type, PW_VERSION_METADATA, 0));

                if (thiz->metadata)
                {
                    thiz->metadataId = id;
                    thiz->metadataListener = {};
                    thiz->metadataEvents = {};
                    thiz->metadataEvents.version = PW_VERSION_METADATA_EVENTS;
                    thiz->metadataEvents.property = [](void *userdata, [[maybe_unused]] std::uint32_t id,
                                                       const char *key, [[maybe_unused]] const char *type,
                                                       const char *value) -> int {
                        auto *thiz = reinterpret_cast<PipeWire *>(userdata);
                        if (thiz && key && value && strcmp(key, "default.audio.source") == 0)
                        {
                            auto parsedValue = nlohmann::json::parse(value, nullptr, false);
                            if (!parsedValue.is_discarded() && parsedValue.count("name"))
                            {
                                thiz->defaultMicrophone = parsedValue["name"].get<std::string>();
                                Fancy::fancy.logTime().message()
                                    << "Found default device: " << thiz->defaultMicrophone << std::endl;
                            }
                        }
                        return 0;
                    };
                    pw_metadata_add_listener(thiz->metadata, &thiz->metadataListener, &thiz->metadataEvents, thiz); // NOLINT
                    thiz->sync();
                }
            }
            if (strcmp(type, PW_TYPE_INTERFACE_Node) == 0)
            {
                const auto *name = spa_dict_lookup(props, PW_KEY_NODE_NAME);
                if (name && strstr(name, "quackdux"))
                {
                    return;
                }

                Node node;
                node.id = id;
                node.rawName = name;

                spa_hook listener;
                pw_node_events events = {};

                events.info = [](void *data, const pw_node_info *info) {
                    auto *thiz = reinterpret_cast<PipeWire *>(data);
                    if (thiz)
                    {
                        thiz->onNodeInfo(info);
                    }
                };
                events.version = PW_VERSION_NODE_EVENTS;
                auto *boundNode = reinterpret_cast<pw_node *>(
                    pw_registry_bind(thiz->registry, id, type, PW_VERSION_NODE, sizeof(PipeWire)));

                if (boundNode)
                {
                    thiz->nodes->emplace(id, node);
                    pw_node_add_listener(boundNode, &listener, &events, thiz); // NOLINT
                    thiz->sync();
                    spa_hook_remove(&listener);
                    PipeWireApi::proxy_destroy(reinterpret_cast<pw_proxy *>(boundNode));
                }
            }
            if (strcmp(type, PW_TYPE_INTERFACE_Port) == 0)
            {
                Port port;
                port.id = id;

                spa_hook listener;
                pw_port_events events = {};

                events.info = [](void *data, const pw_port_info *info) {
                    auto *thiz = reinterpret_cast<PipeWire *>(data);
                    if (thiz)
                    {
                        thiz->onPortInfo(info);
                    }
                };
                events.version = PW_VERSION_PORT_EVENTS;

                auto *boundPort =
                    reinterpret_cast<pw_port *>(pw_registry_bind(thiz->registry, id, type, version, sizeof(PipeWire)));

                if (boundPort)
                {
                    thiz->ports->emplace(id, port);
                    pw_port_add_listener(boundPort, &listener, &events, thiz); // NOLINT
                    thiz->sync();
                    spa_hook_remove(&listener);
                    PipeWireApi::proxy_destroy(reinterpret_cast<pw_proxy *>(boundPort));

                    auto scopedNodes = thiz->nodes.scoped();
                    auto scopedPorts = thiz->ports.scoped();
                    if (scopedPorts->find(id) != scopedPorts->end())
                    {
                        auto &port = scopedPorts->at(id);
                        if (port.parentNode > 0 && scopedNodes->find(port.parentNode) != scopedNodes->end())
                        {
                            auto &node = scopedNodes->at(port.parentNode);
                            node.ports.emplace(id, port);
                            scopedPorts->erase(id);
                        }
                    }
                }
            }
        }
    }

    void PipeWire::onGlobalRemoved(void *data, std::uint32_t id)
    {
        auto *thiz = reinterpret_cast<PipeWire *>(data);
        if (thiz)
        {
            auto scopedNodes = thiz->nodes.scoped();
            if (scopedNodes->find(id) != scopedNodes->end())
            {
                scopedNodes->erase(id);
            }

            auto scopedPorts = thiz->ports.scoped();
            if (scopedPorts->find(id) != scopedPorts->end())
            {
                scopedPorts->erase(id);
            }

            for (auto &[nodeId, node] : *scopedNodes)
            {
                node.ports.erase(id);
            }

            if (thiz->metadata && thiz->metadataId == id)
            {
                PipeWireApi::proxy_destroy(reinterpret_cast<pw_proxy *>(thiz->metadata));
                thiz->metadata = nullptr;
            }

            //* PipeWire reuses ids, a stale one could belong to a link of another app
            for (auto it = thiz->passthroughLinks.begin(); it != thiz->passthroughLinks.end();)
            {
                auto &links = it->second;
                links.erase(std::remove(links.begin(), links.end(), id), links.end());
                it = links.empty() ? thiz->passthroughLinks.erase(it) : std::next(it);
            }

            for (auto &[app, links] : thiz->soundInputLinks)
            {
                links.erase(std::remove_if(links.begin(), links.end(),
                                           [id](const auto &link) {
                                               return link.id == id || link.in == id || link.out == id;
                                           }),
                            links.end());
            }
        }
    }

    bool PipeWire::setup()
    {
        if (!PipeWireApi::setup())
        {
            return false;
        }

        PipeWireApi::init(nullptr, nullptr);
        loop = PipeWireApi::main_loop_new(nullptr);
        if (!loop)
        {
            Fancy::fancy.logTime().failure() << "Failed to create main loop" << std::endl;
            return false;
        }
        context = PipeWireApi::context_new(PipeWireApi::main_loop_get_loop(loop), nullptr, 0);
        if (!context)
        {
            Fancy::fancy.logTime().failure() << "Failed to create context" << std::endl;
            return false;
        }
        if (!connect())
        {
            return false;
        }

        audioOutdated = false; //* Done by the caller
        watcher = std::thread([this] { watch(); });
        return true;
    }

    bool PipeWire::connect()
    {
        auto *newCore = PipeWireApi::context_connect(context, nullptr, 0);
        if (!newCore)
        {
            if (!core)
            {
                Fancy::fancy.logTime().failure() << "Failed to connect context" << std::endl;
            }
            return false;
        }
        disconnect();
        core = newCore;
        disconnected = false;
        audioOutdated = true;

        registry = pw_core_get_registry(core, PW_VERSION_REGISTRY, 0);
        if (!registry)
        {
            Fancy::fancy.logTime().failure() << "Failed to get registry" << std::endl;
            disconnected = true;
            return false;
        }

        registryListener = {};
        registryEvents.global = onGlobalAdded;
        registryEvents.global_remove = onGlobalRemoved;
        registryEvents.version = PW_VERSION_REGISTRY_EVENTS;

        pw_registry_add_listener(registry, &registryListener, &registryEvents, this); // NOLINT

        sync();

        if (defaultMicrophone.empty())
        {
            Fancy::fancy.logTime().warning() << "Failed to retrieve default microphone" << std::endl;
        }

        if (!createNullSink())
        {
            //* Lets `watch` try the whole connection again
            disconnected = true;
            return false;
        }
        return true;
    }

    void PipeWire::disconnect()
    {
        if (metadata)
        {
            PipeWireApi::proxy_destroy(reinterpret_cast<pw_proxy *>(metadata));
            metadata = nullptr;
        }
        if (registry)
        {
            PipeWireApi::proxy_destroy(reinterpret_cast<pw_proxy *>(registry));
            registry = nullptr;
        }
        if (core)
        {
            PipeWireApi::core_disconnect(core);
            core = nullptr;
        }

        //* The ids belong to the old connection. The apps are kept, `watch` connects them again
        nodes->clear();
        ports->clear();
        passthroughLinks.clear();
        for (auto &[app, links] : soundInputLinks)
        {
            links.clear();
        }
    }

    void PipeWire::destroy()
    {
        stopWatcher = true;
        if (watcher.joinable())
        {
            watcher.join();
        }

        std::lock_guard lock(mutex);
        disconnect();
        PipeWireApi::context_destroy(context);
        PipeWireApi::main_loop_destroy(loop);
    }

    bool PipeWire::createNullSink()
    {
        pw_properties *props = PipeWireApi::properties_new(nullptr, nullptr);

        PipeWireApi::properties_set(props, PW_KEY_MEDIA_CLASS, "Audio/Sink");
        PipeWireApi::properties_set(props, PW_KEY_NODE_NAME, "quackdux_sink");
        PipeWireApi::properties_set(props, PW_KEY_FACTORY_NAME, "support.null-audio-sink");

        auto *proxy = reinterpret_cast<pw_proxy *>(
            pw_core_create_object(core, "adapter", PW_TYPE_INTERFACE_Node, PW_VERSION_NODE, &props->dict, 0));

        if (!proxy)
        {
            Fancy::fancy.logTime().failure() << "Failed to create null sink node" << std::endl;
            PipeWireApi::properties_free(props);
            return false;
        }

        spa_hook listener;
        bool success = false;
        pw_proxy_events linkEvent = {};
        linkEvent.version = PW_VERSION_PROXY_EVENTS;
        linkEvent.bound = [](void *data, [[maybe_unused]] std::uint32_t id) { *reinterpret_cast<bool *>(data) = true; };
        linkEvent.error = [](void *data, [[maybe_unused]] int a, [[maybe_unused]] int b, const char *message) {
            Fancy::fancy.logTime().failure() << "Failed to create null sink: " << message << std::endl;
            *reinterpret_cast<bool *>(data) = false;
        };

        PipeWireApi::proxy_add_listener(proxy, &listener, &linkEvent, &success);
        sync();

        spa_hook_remove(&listener);
        PipeWireApi::properties_free(props);

        return success;
    }

    bool PipeWire::deleteLink(std::uint32_t id)
    {
        pw_registry_destroy(registry, id); // NOLINT
        sync();

        return true;
    }

    std::optional<int> PipeWire::linkPorts(std::uint32_t in, std::uint32_t out)
    {
        pw_properties *props = PipeWireApi::properties_new(nullptr, nullptr);

        PipeWireApi::properties_set(props, PW_KEY_APP_NAME, "quackdux");
        PipeWireApi::properties_setf(props, PW_KEY_LINK_INPUT_PORT, "%u", in);
        PipeWireApi::properties_setf(props, PW_KEY_LINK_OUTPUT_PORT, "%u", out);

        auto *proxy = reinterpret_cast<pw_proxy *>(
            pw_core_create_object(core, "link-factory", PW_TYPE_INTERFACE_Link, PW_VERSION_LINK, &props->dict, 0));

        if (!proxy)
        {
            Fancy::fancy.logTime().warning() << "Failed to create link from " << in << " to " << out << std::endl;
            PipeWireApi::properties_free(props);
            return std::nullopt;
        }

        spa_hook listener;
        std::optional<std::uint32_t> result;

        pw_proxy_events linkEvent = {};
        linkEvent.version = PW_VERSION_PROXY_EVENTS;
        linkEvent.bound = [](void *data, std::uint32_t id) {
            *reinterpret_cast<std::optional<std::uint32_t> *>(data) = id;
        };
        linkEvent.error = [](void *data, [[maybe_unused]] int a, [[maybe_unused]] int b, const char *message) {
            Fancy::fancy.logTime().warning() << "Failed to create link: " << message << std::endl;
            *reinterpret_cast<std::optional<std::uint32_t> *>(data) = std::nullopt;
        };

        PipeWireApi::proxy_add_listener(proxy, &listener, &linkEvent, &result);
        sync();

        spa_hook_remove(&listener);
        PipeWireApi::properties_free(props);

        return result;
    }

    std::vector<std::shared_ptr<RecordingApp>> PipeWire::getRecordingApps()
    {
        std::lock_guard lock(mutex);
        sync();
        std::vector<std::shared_ptr<RecordingApp>> rtn;

        auto scopedNodes = nodes.scoped();
        for (const auto &[nodeId, node] : *scopedNodes)
        {
            if (!node.name.empty() && !node.isMonitor)
            {
                bool hasInput = false;
                for (const auto &[portId, port] : node.ports)
                {
                    if (port.direction == SPA_DIRECTION_INPUT)
                    {
                        hasInput = true;
                        break;
                    }
                }

                if (hasInput)
                {
                    PipeWireRecordingApp app;
                    app.pid = node.pid;
                    app.nodeId = nodeId;
                    app.name = node.name;
                    app.application = node.applicationBinary;
                    rtn.emplace_back(std::make_shared<PipeWireRecordingApp>(app));
                }
            }
        }

        return rtn;
    }

    std::vector<std::shared_ptr<PlaybackApp>> PipeWire::getPlaybackApps()
    {
        std::lock_guard lock(mutex);
        sync();
        std::vector<std::shared_ptr<PlaybackApp>> rtn;

        auto scopedNodes = nodes.scoped();
        for (const auto &[nodeId, node] : *scopedNodes)
        {
            if (!node.name.empty() && !node.isMonitor)
            {
                bool hasOutput = false;
                for (const auto &[portId, port] : node.ports)
                {
                    if (port.direction == SPA_DIRECTION_OUTPUT)
                    {
                        hasOutput = true;
                        break;
                    }
                }

                if (hasOutput)
                {
                    PipeWirePlaybackApp app;
                    app.pid = node.pid;
                    app.nodeId = nodeId;
                    app.name = node.name;
                    app.application = node.applicationBinary;
                    rtn.emplace_back(std::make_shared<PipeWirePlaybackApp>(app));
                }
            }
        }

        return rtn;
    }

    std::shared_ptr<PlaybackApp> PipeWire::getPlaybackApp(const std::string &app)
    {
        std::lock_guard lock(mutex);
        auto scopedNodes = nodes.scoped();
        for (const auto &[nodeId, node] : *scopedNodes)
        {
            if (node.applicationBinary == app || node.name == app)
            {
                PipeWirePlaybackApp app;
                app.pid = node.pid;
                app.nodeId = nodeId;
                app.name = node.name;
                app.application = node.applicationBinary;
                return std::make_shared<PipeWirePlaybackApp>(app);
            }
        }

        return nullptr;
    }

    std::shared_ptr<RecordingApp> PipeWire::getRecordingApp(const std::string &app)
    {
        std::lock_guard lock(mutex);
        auto scopedNodes = nodes.scoped();
        for (const auto &[nodeId, node] : *scopedNodes)
        {
            if (node.applicationBinary == app || node.name == app)
            {
                PipeWireRecordingApp app;
                app.pid = node.pid;
                app.nodeId = nodeId;
                app.name = node.name;
                app.application = node.applicationBinary;
                return std::make_shared<PipeWireRecordingApp>(app);
            }
        }

        return nullptr;
    }

    bool PipeWire::useAsDefault()
    {
        // TODO(pipewire): Find a way to connect the output to the microphone
        Fancy::fancy.logTime().warning() << "Fix Me: useAsDefault() is not yet implemented on pipewire" << std::endl;
        return false;
    }

    bool PipeWire::revertDefault()
    {
        // TODO(pipewire): Delete link created by `useAsDefault`
        Fancy::fancy.logTime().warning() << "Fix Me: revertDefault() is not yet implemented on pipewire" << std::endl;
        return true;
    }

    bool PipeWire::muteInput(bool state)
    {
        std::lock_guard lock(mutex);
        sync();
        shouldMute = state;
        if (disconnected)
        {
            //* `watch` catches up once PipeWire is back
            return !state;
        }

        //* Another microphone may be the default by now, give the previous one back
        if (!mutedMicrophone.empty() && (!state || mutedMicrophone != defaultMicrophone))
        {
            setMute(mutedMicrophone, false);
            mutedMicrophone.clear();
        }
        if (state && !setMute(defaultMicrophone, true))
        {
            return false;
        }
        if (state)
        {
            mutedMicrophone = defaultMicrophone;
        }
        return true;
    }

    bool PipeWire::setMute(const std::string &microphone, bool state)
    {
        // TODO(pipewire): Research if it's possible to mute the device instead of the node.
        auto copy = nodes.copy();
        for (const auto &node : copy)
        {
            if (node.second.rawName == microphone)
            {
                auto *boundNode = reinterpret_cast<pw_node *>(pw_registry_bind(
                    registry, node.second.id, PW_TYPE_INTERFACE_Node, PW_VERSION_NODE, sizeof(PipeWire)));

                if (boundNode)
                {
                    char buffer[1024];
                    spa_pod_builder b;
                    spa_pod_builder_init(&b, buffer, sizeof(buffer));

                    spa_pod_frame f[1];
                    spa_pod *param{};

                    spa_pod_builder_push_object(&b, &f[0], SPA_TYPE_OBJECT_Props, SPA_PARAM_Props);
                    spa_pod_builder_add(&b, SPA_PROP_mute, SPA_POD_Bool(state), 0);

                    param = static_cast<spa_pod *>(spa_pod_builder_pop(&b, &f[0]));
                    const auto result = pw_node_set_param(boundNode, SPA_PARAM_Props, 0, param); // NOLINT

                    //* The parameter has to arrive before the proxy is destroyed
                    sync();
                    PipeWireApi::proxy_destroy(reinterpret_cast<pw_proxy *>(boundNode));
                    return result >= 0;
                }

                break;
            }
        }

        return false;
    }

    bool PipeWire::linkInput(const std::string &app)
    {
        auto nodes = this->nodes.copy();
        auto ports = this->ports.copy();
        auto &links = soundInputLinks[app];

        for (const auto &[nodeId, node] : nodes)
        {
            if (node.isMonitor || (node.applicationBinary != app && node.name != app))
                continue;

            for (const auto &[portId, port] : ports)
            {
                if (port.direction != SPA_DIRECTION_OUTPUT || port.portAlias.find("quackdux_sink") == std::string::npos)
                    continue;

                for (const auto &[nodePortId, nodePort] : node.ports)
                {
                    if (nodePort.direction != SPA_DIRECTION_INPUT || nodePort.side == Side::UNDEFINED ||
                        port.side == Side::UNDEFINED)
                        continue;

                    if (nodePort.side != port.side && nodePort.side != Side::MONO)
                        continue;

                    const auto in = nodePortId;
                    const auto out = portId;
                    if (std::any_of(links.begin(), links.end(),
                                    [&](const auto &link) { return link.in == in && link.out == out; }))
                        continue;

                    if (auto link = linkPorts(in, out); link)
                    {
                        links.push_back({static_cast<std::uint32_t>(*link), in, out});
                        Fancy::fancy.logTime().message() << "Sending sounds to " << app << std::endl;
                    }
                }
            }
        }

        return !links.empty();
    }

    bool PipeWire::inputSoundTo(std::shared_ptr<RecordingApp> app)
    {
        std::lock_guard lock(mutex);
        if (!app)
        {
            Fancy::fancy.logTime().warning() << "Invalid app" << std::endl;
            return false;
        }

        sync();
        if (!linkInput(app->application))
        {
            Fancy::fancy.logTime().warning() << "Could not find ports for app " << app->application << std::endl;
            soundInputLinks.erase(app->application);
            return false;
        }

        return true;
    }

    bool PipeWire::waitForApp(const std::string &app)
    {
        std::lock_guard lock(mutex);
        soundInputLinks[app];
        return true;
    }

    void PipeWire::watch()
    {
        std::uint32_t rounds = 0;
        while (!stopWatcher)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(300));

            const auto idle = ++rounds % 10 != 0;

            std::unique_lock lock(mutex);
            if (stopWatcher || (idle && (disconnected || soundInputLinks.empty())))
                continue;

            //* Picks up apps that (re)opened their microphone, removed links are dropped in `onGlobalRemoved`
            sync();

            if (disconnected)
            {
                if (idle || !connect())
                    continue;

                Fancy::fancy.logTime().success() << "Connected to PipeWire again" << std::endl;
            }
            if (audioOutdated && !idle)
            {
                lock.unlock();
                Globals::gAudio.setup();
                //* The pulse server comes back a bit later than PipeWire
                const auto ready = Globals::gAudio.getNullSink().has_value();
                lock.lock();
                audioOutdated = !ready;

                //* The session manager remembers that the microphone was muted
                if (!mutedMicrophone.empty() && !shouldMute && setMute(mutedMicrophone, false))
                {
                    mutedMicrophone.clear();
                }
            }

            std::vector<std::string> apps;
            for (const auto &[app, links] : soundInputLinks)
            {
                apps.emplace_back(app);
            }
            for (const auto &app : apps)
            {
                linkInput(app);
            }
        }
    }

    bool PipeWire::stopSoundInput()
    {
        std::lock_guard lock(mutex);
        sync(); //* Forget links that are already gone
        auto inputLinks = std::move(soundInputLinks);
        soundInputLinks.clear();

        for (const auto &[app, links] : inputLinks)
        {
            for (const auto &link : links)
            {
                deleteLink(link.id);
            }
        }

        return true;
    }

    bool PipeWire::passthroughFrom(std::shared_ptr<PlaybackApp> app)
    {
        std::lock_guard lock(mutex);
        if (!app)
        {
            Fancy::fancy.logTime().warning() << "Invalid app" << std::endl;
            return false;
        }

        auto pipeWireApp = std::dynamic_pointer_cast<PipeWirePlaybackApp>(app);
        if (!pipeWireApp)
        {
            Fancy::fancy.logTime().warning() << "Supplied app was not a Playback App" << std::endl;
            return false;
        }

        bool success = false;
        auto nodes = this->nodes.copy();
        auto ports = this->ports.copy();

        for (const auto &[nodeId, node] : nodes)
        {
            if (node.applicationBinary != app->application)
                continue;

            for (const auto &[portId, port] : ports)
            {
                if (port.direction == SPA_DIRECTION_INPUT && port.portAlias.find("quackdux") != std::string::npos)
                {
                    for (const auto &[nodePortId, nodePort] : node.ports)
                    {
                        if (nodePort.side == Side::UNDEFINED || port.side == Side::UNDEFINED)
                            continue;

                        if (nodePort.direction == SPA_DIRECTION_OUTPUT)
                        {
                            if (nodePort.side == port.side || nodePort.side == Side::MONO)
                            {
                                auto link = linkPorts(portId, nodePortId);

                                if (link)
                                {
                                    success = true;
                                    passthroughLinks[app->application].emplace_back(*link);
                                }
                            }
                        }
                    }
                }
            }
        }

        if (!success)
        {
            Fancy::fancy.logTime().warning() << "Could not find ports for app " << app->application << std::endl;
        }

        return success;
    }

    std::set<std::string> PipeWire::currentlyInputApps()
    {
        std::lock_guard lock(mutex);
        std::set<std::string> rtn;
        for (const auto &[app, links] : soundInputLinks)
        {
            rtn.emplace(app);
        }

        return rtn;
    }
    std::set<std::string> PipeWire::currentlyPassedThrough()
    {
        std::lock_guard lock(mutex);
        std::set<std::string> rtn;
        for (const auto &[app, links] : passthroughLinks)
        {
            rtn.emplace(app);
        }

        return rtn;
    }

    bool PipeWire::stopPassthrough(const std::string &app)
    {
        std::lock_guard lock(mutex);
        sync(); //* Forget links that are already gone
        if (auto links = passthroughLinks.extract(app); links)
        {
            for (const auto &id : links.mapped())
            {
                deleteLink(id);
            }
        }
        else
        {
            Fancy::fancy.logTime().warning() << "Could not find links for application " << app << std::endl;
        }

        return true;
    }

    bool PipeWire::stopAllPassthrough()
    {
        std::lock_guard lock(mutex);
        sync(); //* Forget links that are already gone
        const auto allLinks = std::exchange(passthroughLinks, {});
        for (const auto &[appBinary, links] : allLinks)
        {
            for (const auto &id : links)
            {
                deleteLink(id);
            }
        }

        return true;
    }
} // namespace Soundux::Objects
#endif