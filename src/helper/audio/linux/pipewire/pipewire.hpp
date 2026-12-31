#if defined(__linux__)
#include "../backend.hpp"
#include <atomic>
#include <map>
#include <mutex>
#include <optional>
#include <thread>
#include <var_guard.hpp>

#include <pipewire/extensions/metadata.h>
#include <pipewire/global.h>
#include <pipewire/pipewire.h>
#include <spa/param/props.h>
#include <spa/pod/builder.h>

// TODO(pipewire):
//* From the pipewire news of 0.3.26
//*   - The link factory can now also make links between nodes and
//*     ports by name so that it can be used in scripts.
//*
//* Maybe we could try to make use of that, it could reduce loc.

namespace Soundux
{
    namespace Objects
    {
        enum class Side
        {
            UNDEFINED,
            LEFT,
            RIGHT,
            MONO,
        };

        struct Port
        {
            std::uint32_t id = 0;
            std::string portAlias;
            //* Empty until PipeWire describes the port, so it matches neither input nor output before that
            std::optional<spa_direction> direction;
            Side side = Side::UNDEFINED;
            std::uint32_t parentNode = 0;
        };

        struct Node
        {
            std::uint32_t id = 0;
            std::string name;
            std::uint32_t pid = 0;
            std::string rawName;
            bool isMonitor = false;
            std::string applicationBinary;
            std::map<std::uint32_t, Port> ports;
        };

        struct PipeWirePlaybackApp : public PlaybackApp
        {
            std::uint32_t pid;
            std::uint32_t nodeId;
            ~PipeWirePlaybackApp() override = default;
        };
        struct PipeWireRecordingApp : public RecordingApp
        {
            std::uint32_t pid;
            std::uint32_t nodeId;
            ~PipeWireRecordingApp() override = default;
        };

        class PipeWire : public AudioBackend
        {
            friend class AudioBackend;

          private:
            pw_core *core = nullptr;
            pw_main_loop *loop;
            pw_context *context;
            pw_registry *registry = nullptr;
            std::uint32_t version = 0;
            std::string defaultMicrophone;
            std::string mutedMicrophone;
            bool shouldMute = false;
            bool disconnected = false;
            bool audioOutdated = false;

            spa_hook registryListener;
            pw_registry_events registryEvents;

            pw_metadata *metadata = nullptr;
            std::uint32_t metadataId = 0;
            spa_hook metadataListener;
            pw_metadata_events metadataEvents;

          private:
            sxl::var_guard<std::map<std::uint32_t, Node>> nodes;
            sxl::var_guard<std::map<std::uint32_t, Port>> ports;

            void onNodeInfo(const pw_node_info *);
            void onPortInfo(const pw_port_info *);
            void onCoreInfo(const pw_core_info *);

          private:
            struct InputLink
            {
                std::uint32_t id;
                std::uint32_t in;
                std::uint32_t out;
            };

            //* Apps that should currently receive our sounds, whether or not they are recording right now.
            std::map<std::string, std::vector<InputLink>> soundInputLinks;
            std::map<std::string, std::vector<std::uint32_t>> passthroughLinks;

          private:
            //* Guards every use of the PipeWire connection, the UI, hotkeys and the watcher run on different threads.
            std::recursive_mutex mutex;
            std::thread watcher;
            std::atomic<bool> stopWatcher = false;

            void watch();
            bool linkInput(const std::string &app);

            void sync();
            bool connect();
            void disconnect();
            bool setMute(const std::string &microphone, bool state);
            bool createNullSink();
            bool deleteLink(std::uint32_t);
            std::optional<int> linkPorts(std::uint32_t, std::uint32_t);

            static void onGlobalRemoved(void *, std::uint32_t);
            static void onGlobalAdded(void *, std::uint32_t, std::uint32_t, const char *, std::uint32_t,
                                      const spa_dict *);

          protected:
            bool setup() override;

          public:
            PipeWire() = default;
            void destroy() override;

            bool useAsDefault() override;
            bool revertDefault() override;
            bool muteInput(bool state) override;

            std::set<std::string> currentlyInputApps() override;
            std::set<std::string> currentlyPassedThrough() override;

            bool stopAllPassthrough() override;
            bool stopPassthrough(const std::string &app) override;
            bool passthroughFrom(std::shared_ptr<PlaybackApp> app) override;

            bool stopSoundInput() override;
            bool inputSoundTo(std::shared_ptr<RecordingApp> app) override;
            bool waitForApp(const std::string &app) override;

            std::shared_ptr<PlaybackApp> getPlaybackApp(const std::string &app) override;
            std::shared_ptr<RecordingApp> getRecordingApp(const std::string &app) override;

            std::vector<std::shared_ptr<PlaybackApp>> getPlaybackApps() override;
            std::vector<std::shared_ptr<RecordingApp>> getRecordingApps() override;
        };
    } // namespace Objects
} // namespace Soundux
#endif