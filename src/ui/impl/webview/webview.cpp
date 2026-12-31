#include <array>
#include "webview.hpp"
#include <process.hpp>
#include <core/global/globals.hpp>
#include <cstdint>
#include <fancy.hpp>
#include <filesystem>
#include <helper/audio/linux/pulseaudio/pulseaudio.hpp>
#include <helper/audio/windows/winsound.hpp>
#include <helper/json/bindings.hpp>
#include <helper/systeminfo/systeminfo.hpp>
#include <helper/trayhost/trayhost.hpp>
#include <helper/version/check.hpp>
#include <helper/ytdl/youtube-dl.hpp>
#if defined(__linux__)
#include <csignal>
#include <gio/gio.h>
#include <glib-unix.h>
#endif

#ifdef _WIN32
#include "../../assets/icon.h"
#include <helper/misc/misc.hpp>
#include <shellapi.h>
#include <windows.h>
#endif

namespace Soundux::Objects
{
    void WebView::setup()
    {
        Window::setup();

        webview =
            std::make_shared<Webview::Window>("Quackdux", Soundux::Globals::gData.width, Soundux::Globals::gData.height);
        webview->setTitle("Quackdux");
        webview->enableDevTools(std::getenv("SOUNDUX_DEBUG") != nullptr);    // NOLINT
        webview->enableContextMenu(std::getenv("SOUNDUX_DEBUG") != nullptr); // NOLINT

#ifdef _WIN32
        char rawPath[MAX_PATH];
        GetModuleFileNameA(nullptr, rawPath, MAX_PATH);

        auto path = std::filesystem::canonical(rawPath).parent_path() / "dist" / "index.html";
        tray = std::make_shared<Tray::Tray>("quackdux-tray", IDI_ICON1);

        webview->disableAcceleratorKeys(true);
#endif
#if defined(__linux__)
        auto path = std::filesystem::canonical("/proc/self/exe").parent_path() / "dist" / "index.html";
        std::filesystem::path iconPath;

        if (auto local = std::filesystem::canonical("/proc/self/exe").parent_path() / "quackdux.png";
                 std::filesystem::exists(local))
        {
            iconPath = local;
        }
        else if (std::filesystem::exists("/usr/share/pixmaps/quackdux.png"))
        {
            iconPath = "/usr/share/pixmaps/quackdux.png";
        }
        else
        {
            Fancy::fancy.logTime().warning() << "Failed to find iconPath for tray icon" << std::endl;
        }

        tray = std::make_shared<Tray::Tray>("quackdux-tray", iconPath.u8string());
#endif

        exposeFunctions();
        fetchTranslations();

        //* The page starts with the chosen theme, language and background instead of switching after loading
        static const std::array<const char *, 11> backgrounds = {"#17191a", "#17191a", "#f7f8f8", "#1d2021",
                                                                 "#fbf1c7", "#1e1e2e", "#eff1f5", "#2e3440",
                                                                 "#282a36", "#1a1b26", "#191724"};
        const auto theme = static_cast<std::size_t>(Globals::gSettings.theme);
        const std::string background = theme < backgrounds.size() ? backgrounds.at(theme) : backgrounds.front();

        webview->setBackground(background);
        webview->injectCode("window.sxBoot=" +
                            nlohmann::json{{"theme", Globals::gSettings.theme},
                                           {"language", Globals::gSettings.language}}
                                .dump(-1, ' ', false, nlohmann::json::error_handler_t::replace) +
                            ";document.documentElement.style.background='" + background + "';");

        webview->setCloseCallback([this]() { return onClose(); });
        webview->setResizeCallback([this](int width, int height) { onResize(width, height); });

#if defined(IS_EMBEDDED)
#if defined(__linux__)
        webview->setUrl("embedded://" + path.string());
#elif defined(_WIN32)
        webview->setUrl("file:///embedded/" + path.string());
#endif
#else
        webview->setUrl("file://" + path.string());
#endif
    }
    void WebView::show()
    {
        webview->show();
        //* Progress isn't sent while the window is hidden, so the bars are brought up to date here
        for (const auto &sound : Globals::gAudio.getPlayingSounds())
        {
            if (sound.playbackDevice.isDefault)
            {
                onSoundProgressed(sound);
            }
        }
    }
#if defined(__linux__)
    static std::string pactl(std::vector<std::string> arguments)
    {
        std::string output;
        arguments.insert(arguments.begin(), {"/usr/bin/env", "pactl"});
        TinyProcessLib::Process process(
            arguments, "", [&](const char *data, std::size_t size) { output.append(data, size); },
            [](const char *, std::size_t) {});
        if (process.get_exit_status() != 0)
        {
            Fancy::fancy.logTime().warning() << "pactl " << arguments.at(2) << " failed" << std::endl;
            return "";
        }
        return output;
    }
    static nlohmann::json getDevices()
    {
        const auto list = [](const std::string &type) {
            auto rtn = nlohmann::json::array();
            const auto devices = nlohmann::json::parse(pactl({"-f", "json", "list", type}), nullptr, false);
            if (!devices.is_array())
            {
                return rtn;
            }
            for (const auto &device : devices)
            {
                const auto text = [&](const char *key, const std::string &fallback) {
                    const auto value = device.find(key);
                    return value != device.end() && value->is_string() ? value->get<std::string>() : fallback;
                };
                const auto id = text("name", "");
                const std::string monitor = ".monitor";
                const bool isMonitor =
                    id.size() > monitor.size() && id.compare(id.size() - monitor.size(), monitor.size(), monitor) == 0;
                if (!id.empty() && !isMonitor && id.find("quackdux_sink") == std::string::npos)
                {
                    rtn.push_back({{"id", id}, {"name", text("description", id)}});
                }
            }
            return rtn;
        };

        auto source = pactl({"get-default-source"});
        source.erase(source.find_last_not_of("\r\n ") + 1);
        return {{"sinks", list("sinks")}, {"sources", list("sources")}, {"source", source}};
    }
    //* No shell involved, so special characters in names are harmless. Runs detached to not freeze the window
    static void openExternally(const std::string &target)
    {
        std::thread([target] {
            TinyProcessLib::Process process(std::vector<std::string>{"/usr/bin/env", "xdg-open", target});
            if (process.get_exit_status() != 0)
            {
                Fancy::fancy.logTime().warning() << "Failed to open " << target << std::endl;
            }
        }).detach();
    }
#endif
    void WebView::exposeFunctions()
    {
        webview->expose(Webview::Function("getSettings", []() { return Globals::gSettings; }));
        webview->expose(Webview::Function("isLinux", []() {
#if defined(__linux__)
            return true;
#else
            return false;
#endif
        }));
        webview->expose(Webview::Function("addTab", [this]() { return (addTab()); }));
        webview->expose(Webview::Function("getTabs", []() { return Globals::gData.getTabs(); }));
        webview->expose(Webview::Function("playSound", [this](std::uint32_t id) { return playSound(id); }));
        webview->expose(Webview::Function("stopSound", [this](std::uint32_t id) { return stopSound(id); }));
        webview->expose(Webview::Function(
            "seekSound", [this](std::uint32_t id, std::uint64_t seekTo) { return seekSound(id, seekTo); }));
        webview->expose(Webview::AsyncFunction("pauseSound", [this](const Webview::Promise &promise, std::uint32_t id) {
            auto sound = pauseSound(id);
            if (sound)
            {
                promise.resolve(*sound);
            }
            else
            {
                promise.discard();
            }
        }));
        webview->expose(
            Webview::AsyncFunction("resumeSound", [this](const Webview::Promise &promise, std::uint32_t id) {
                auto sound = resumeSound(id);
                if (sound)
                {
                    promise.resolve(*sound);
                }
                else
                {
                    promise.discard();
                }
            }));
        webview->expose(Webview::Function("repeatSound",
                                          [this](std::uint32_t id, bool repeat) { return repeatSound(id, repeat); }));
        webview->expose(Webview::Function("stopSounds", [this]() { stopSounds(); }));
        webview->expose(Webview::Function("talkOver", [this](bool state) {
            talkOver = state;
            updateMicrophoneHold();
        }));
        webview->expose(Webview::Function("notify", [](const std::string &title, const std::string &body) {
#if defined(__linux__)
            if (auto *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, nullptr))
            {
                g_dbus_connection_call(bus, "org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                                       "org.freedesktop.Notifications", "Notify",
                                       g_variant_new("(susssasa{sv}i)", "Quackdux", 0U, "microphone-sensitivity-muted",
                                                     title.c_str(), body.c_str(), nullptr, nullptr, -1),
                                       nullptr, G_DBUS_CALL_FLAGS_NONE, -1, nullptr, nullptr, nullptr);
                g_object_unref(bus);
            }
#endif
        }));
        webview->expose(Webview::Function("changeSettings",
                                          [this](const Settings &newSettings) { return changeSettings(newSettings); }));
        webview->expose(Webview::Function("requestHotkey", [](bool state) { Globals::gHotKeys.shouldNotify(state); }));
        webview->expose(Webview::Function(
            "setHotkey", [this](std::uint32_t id, const std::vector<int> &keys) { return setHotkey(id, keys); }));
        webview->expose(Webview::Function("getHotkeySequence", [this](const std::vector<int> &keys) {
            return Globals::gHotKeys.getKeySequence(keys);
        }));
        webview->expose(Webview::Function(
            "renameTab", [this](std::uint32_t id, const std::string &name) { return renameTab(id, name); }));
        webview->expose(Webview::Function("removeTab", [this](std::uint32_t id) { return removeTab(id); }));
        webview->expose(Webview::Function("refreshTab", [this](std::uint32_t id) { return refreshTab(id); }));
        webview->expose(Webview::Function(
            "setSortMode", [this](std::uint32_t id, Enums::SortMode sortMode) { return setSortMode(id, sortMode); }));
        webview->expose(Webview::Function(
            "moveTabs", [this](const std::vector<int> &newOrder) { return changeTabOrder(newOrder); }));
        webview->expose(Webview::Function("markFavorite", [this](const std::uint32_t &id, bool favorite) {
            Globals::gData.markFavorite(id, favorite);
            saveConfig();
            return Globals::gData.getFavoriteIds();
        }));
        webview->expose(Webview::Function("getFavorites", [this] { return Globals::gData.getFavoriteIds(); }));
        webview->expose(Webview::Function(
            "moveSound", [this](std::uint32_t id, std::uint32_t tab) { return moveSound(id, tab); }));
        webview->expose(Webview::Function("setSoundOrder", [this](std::uint32_t id, const std::vector<std::uint32_t> &order) {
            return setSoundOrder(id, order);
        }));
        webview->expose(Webview::Function("renameSound", [this](std::uint32_t id, const std::string &name) {
            return renameSound(id, name);
        }));
#if defined(__linux__)
        webview->expose(Webview::Function("previewSound", [this](std::uint32_t id) { return previewSound(id); }));
#endif
        webview->expose(Webview::Function("importDropped", [this](std::uint32_t tab) {
#if defined(__linux__)
            return importFiles(tab, webview->takeDroppedFiles());
#else
            return false;
#endif
        }));
        webview->expose(Webview::Function("setTyping", [](bool state) { Globals::gHotKeys.setTyping(state); }));
        webview->expose(Webview::AsyncFunction(
            "getDurations", [](const Webview::Promise &promise, const std::vector<std::string> &paths) {
                std::map<std::string, std::uint64_t> durations;
                for (const auto &path : paths)
                {
                    durations.emplace(path, Audio::getDuration(path));
                }
                promise.resolve(durations);
            }));
        webview->expose(Webview::AsyncFunction("isYoutubeDLAvailable", [](Webview::Promise promise) {
            promise.resolve(Globals::gYtdl.available());
        }));
        webview->expose(
            Webview::AsyncFunction("getYoutubeDLInfo", [this](Webview::Promise promise, const std::string &url) {
                promise.resolve(Globals::gYtdl.getInfo(url));
            }));
        webview->expose(
            Webview::AsyncFunction("getWaveform", [](Webview::Promise promise, const std::string &url) {
                promise.resolve(Globals::gYtdl.getWaveform(url));
            }));
        webview->expose(Webview::Function("stopWaveform", []() { Globals::gYtdl.stopWaveform(); }));
        webview->expose(
            Webview::AsyncFunction("startYoutubeDLDownload",
                                   [this](Webview::Promise promise, const std::string &url, const std::string &format,
                                          const std::string &name, const std::string &start, const std::string &end) {
                                       promise.resolve(
                                           Globals::gYtdl.download(url, {format, name, start, end}));
            }));
        webview->expose(Webview::AsyncFunction("stopYoutubeDLDownload", [this](Webview::Promise promise) {
            std::thread killDownload([promise, this] {
                Globals::gYtdl.killDownload();
                promise.discard();
            });
            killDownload.detach();
        }));
        webview->expose(Webview::Function("getSystemInfo", []() -> std::string { return SystemInfo::getSummary(); }));
        webview->expose(Webview::AsyncFunction(
            "updateCheck", [this](Webview::Promise promise) { promise.resolve(VersionCheck::getStatus()); }));
        webview->expose(Webview::Function("isOnFavorites", [this](bool state) { setIsOnFavorites(state); }));
        webview->expose(Webview::Function("deleteSound", [this](std::uint32_t id) { return deleteSound(id); }));
        webview->expose(Webview::Function("setCustomLocalVolume",
                                          [this](const std::uint32_t &id, const std::optional<int> &volume) {
                                              return setCustomLocalVolume(id, volume);
                                          }));
        webview->expose(Webview::Function("setCustomRemoteVolume",
                                          [this](const std::uint32_t &id, const std::optional<int> &volume) {
                                              return setCustomRemoteVolume(id, volume);
                                          }));
        webview->expose(Webview::Function("toggleSoundPlayback", [this]() { return toggleSoundPlayback(); }));

#if !defined(__linux__)
        webview->expose(Webview::Function("getOutputs", [this]() { return getOutputs(); }));
#endif
#if defined(_WIN32)
        webview->expose(Webview::Function("openUrl", [](const std::string &url) {
            ShellExecuteA(nullptr, nullptr, url.c_str(), nullptr, nullptr, SW_SHOW);
        }));
        webview->expose(Webview::Function("openFolder", [](const std::uint32_t &id) {
            auto tab = Globals::gData.getTab(id);
            if (tab)
            {
                ShellExecuteW(nullptr, nullptr, Helpers::widen(tab->path).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
            else
            {
                Fancy::fancy.logTime().warning() << "Failed to find tab with id " << id << std::endl;
            }
        }));
        webview->expose(Webview::Function("restartAsAdmin", [this] {
            Globals::gGuard.reset();
            wchar_t selfPath[MAX_PATH];
            GetModuleFileNameW(nullptr, selfPath, MAX_PATH);
            ShellExecuteW(nullptr, L"runas", selfPath, nullptr, nullptr, SW_SHOWNORMAL);

            webview->exit();
        }));
        webview->expose(Webview::Function("isVBCableProperlySetup", [] {
            if (Globals::gWinSound)
            {
                return Globals::gWinSound->isVBCableProperlySetup();
            }

            Fancy::fancy.logTime().failure() << "Windows Sound Backend not found" << std::endl;
            return false;
        }));
        webview->expose(Webview::Function("setupVBCable", [](const std::string &micOverride) {
            if (Globals::gWinSound)
            {
                return Globals::gWinSound->setupVBCable(Globals::gWinSound->getRecordingDevice(micOverride));
            }

            Fancy::fancy.logTime().failure() << "Windows Sound Backend not found" << std::endl;
            return false;
        }));
        webview->expose(Webview::Function(
            "getRecordingDevices", []() -> std::pair<std::vector<RecordingDevice>, std::optional<RecordingDevice>> {
                if (Globals::gWinSound)
                {
                    auto devices = Globals::gWinSound->getRecordingDevices();
                    for (auto it = devices.begin(); it != devices.end();)
                    {
                        if (it->getName().find("VB-Audio") != std::string::npos)
                        {
                            it = devices.erase(it);
                        }
                        else
                        {
                            ++it;
                        }
                    }

                    return std::make_pair(devices, Globals::gWinSound->getMic());
                }

                Fancy::fancy.logTime().failure() << "Windows Sound Backend not found" << std::endl;
                return {};
            }));
#endif
#if defined(__linux__)
        webview->expose(Webview::Function("openUrl", [](const std::string &url) {
            openExternally(url);
        }));
        webview->expose(Webview::Function("openFolder", [](const std::uint32_t &id) {
            auto tab = Globals::gData.getTab(id);
            if (tab)
            {
                openExternally(tab->path);
            }
            else
            {
                Fancy::fancy.logTime().warning() << "Failed to find tab with id " << id << std::endl;
            }
        }));
        webview->expose(Webview::AsyncFunction(
            "getDevices", [](const Webview::Promise &promise) { promise.resolve(getDevices()); }));
        webview->expose(Webview::Function("setMicrophone", [this](const std::string &name) {
            if (Globals::gSettings.muteDuringPlayback && !Globals::gAudio.getPlayingSounds().empty())
            {
                //* Otherwise the previous microphone would stay muted
                stopSounds(true);
            }
            pactl({"set-default-source", name});
        }));
        webview->expose(Webview::Function("getOutputs", [this]() { return getOutputs(); }));
        webview->expose(Webview::Function("getPlayback", [this]() { return getPlayback(); }));
        webview->expose(
            Webview::Function("startPassthrough", [this](const std::string &app) { return startPassthrough(app); }));
        webview->expose(
            Webview::Function("stopPassthrough", [this](const std::string &name) { stopPassthrough(name); }));
        webview->expose(Webview::Function("unloadSwitchOnConnect", []() {
            auto pulseBackend =
                std::dynamic_pointer_cast<Soundux::Objects::PulseAudio>(Soundux::Globals::gAudioBackend);
            if (pulseBackend)
            {
                pulseBackend->unloadSwitchOnConnect();
                pulseBackend->loadModules();
                Globals::gAudio.setup();
            }
            else
            {
                Fancy::fancy.logTime().failure()
                    << "unloadSwitchOnConnect was called but no pulse backend was detected!" << std::endl;
            }
        }));
#endif
    }
    bool WebView::onClose()
    {
        bool canHide = Globals::gSettings.minimizeToTray;
#if defined(__linux__)
        //* Without a tray to click, a hidden window could not be brought back
        canHide = canHide && hasTrayHost();
#endif
        if (canHide)
        {
            tray->getEntries().at(1)->setText(translations.show);
            webview->hide();
            return true;
        }
        return false;
    }
    void WebView::onResize(int width, int height)
    {
        Globals::gData.width = width;
        Globals::gData.height = height;
    }
    void WebView::fetchTranslations()
    {
        webview->setNavigateCallback([this]([[maybe_unused]] const std::string &url) {
            static bool once = false;
            if (!once)
            {
#if defined(__linux__)
                if (auto pulseBackend = std::dynamic_pointer_cast<PulseAudio>(Globals::gAudioBackend); pulseBackend)
                {
                    //* We have to call this so that we can trigger an event in the frontend that switchOnConnect was
                    //* found becausepreviously the UI was not initialized.
                    pulseBackend->switchOnConnectPresent();
                }
#endif

                auto future = std::make_shared<std::future<void>>();
                *future = std::async(std::launch::async, [future, this] {
                    folderTitle = webview
                                      ->callFunction<std::string>(
                                          Webview::JavaScriptFunction("window.getTranslation", "actions.addTab"))
                                      .get();
                    translations.settings = webview
                                                ->callFunction<std::string>(Webview::JavaScriptFunction(
                                                    "window.getTranslation", "settings.title"))
                                                .get();
                    translations.tabHotkeys = webview
                                                  ->callFunction<std::string>(Webview::JavaScriptFunction(
                                                      "window.getTranslation", "settings.tabHotkeysOnly"))
                                                  .get();
                    translations.muteDuringPlayback = webview
                                                          ->callFunction<std::string>(Webview::JavaScriptFunction(
                                                              "window.getTranslation", "settings.muteDuringPlayback"))
                                                          .get();
                    translations.show = webview
                                            ->callFunction<std::string>(
                                                Webview::JavaScriptFunction("window.getTranslation", "tray.show"))
                                            .get();
                    translations.hide = webview
                                            ->callFunction<std::string>(
                                                Webview::JavaScriptFunction("window.getTranslation", "tray.hide"))
                                            .get();
                    translations.exit = webview
                                            ->callFunction<std::string>(
                                                Webview::JavaScriptFunction("window.getTranslation", "tray.exit"))
                                            .get();

#if defined(__linux__)
                    //* GTK may only be used by the main thread, building the menu here crashed some starts
                    g_idle_add(
                        +[](gpointer self) -> gboolean {
                            reinterpret_cast<WebView *>(self)->setupTray();
                            return FALSE;
                        },
                        this);
#else
                    setupTray();
#endif
                });

                once = true;
            }
        });
    }
    void WebView::setupTray()
    {
        tray->addEntry(Tray::Button(translations.exit, [this]() {
            tray->exit();
            webview->exit();
        }));

        tray->addEntry(Tray::Button(webview->isHidden() ? translations.show : translations.hide, [this]() {
            if (!webview->isHidden())
            {
                webview->hide();
                tray->getEntries().at(1)->setText(translations.show);
            }
            else
            {
                show();
                tray->getEntries().at(1)->setText(translations.hide);
            }
        }));

        auto settings = tray->addEntry(Tray::Submenu(translations.settings));
        settings->addEntries(Tray::SyncedToggle(translations.muteDuringPlayback, Globals::gSettings.muteDuringPlayback,
                                                [this](bool state) {
                                                    //* The toggle already changed the setting, `changeSettings` needs to see
                                                    //* the difference to (un)mute the microphone
                                                    auto settings = Globals::gSettings;
                                                    settings.muteDuringPlayback = state;
                                                    Globals::gSettings.muteDuringPlayback = !state;
                                                    changeSettings(settings);
                                                    onSettingsChanged();
                                                }),
                             Tray::SyncedToggle(translations.tabHotkeys, Globals::gSettings.tabHotkeysOnly,
                                                [this]([[maybe_unused]] bool state) {
                                                    changeSettings(Globals::gSettings);
                                                    onSettingsChanged();
                                                }));
    }
    void WebView::mainLoop()
    {
#if defined(__linux__)
        //* Logging out or "kill" has to leave through here too, or the microphone stays muted
        for (const auto signal : {SIGTERM, SIGINT, SIGHUP})
        {
            g_unix_signal_add(
                signal,
                [](gpointer window) -> gboolean {
                    static_cast<Webview::Window *>(window)->exit();
                    return G_SOURCE_REMOVE;
                },
                webview.get());
        }
#endif
        webview->run();
        if (tray)
        {
            tray->exit();
        }
        //* Gives the microphone and the push to talk key back when a sound is still playing
        stopSounds(true);
        Fancy::fancy.logTime().message() << "UI exited" << std::endl;
    }
    void WebView::onHotKeyReceived(const std::vector<int> &keys)
    {
        std::string hotkeySequence;
        for (const auto &key : keys)
        {
            hotkeySequence += Globals::gHotKeys.getKeyName(key) + " + ";
        }
        webview->callFunction<void>(Webview::JavaScriptFunction(
            "window.hotkeyReceived", hotkeySequence.substr(0, hotkeySequence.length() - 3), keys));
    }
    void WebView::onSoundFinished(const PlayingSound &sound)
    {
        Window::onSoundFinished(sound);
        if (sound.playbackDevice.isDefault)
        {
            webview->callFunction<void>(Webview::JavaScriptFunction("window.finishSound", sound));
        }
    }
    void WebView::onPauseHotkey()
    {
        if (!Globals::gAudio.getPlayingSounds().empty())
        {
            webview->callFunction<void>(Webview::JavaScriptFunction("window.sxPaused", toggleSoundPlayback()));
        }
    }
    void WebView::onSoundPlayed(const PlayingSound &sound)
    {
        webview->callFunction<void>(Webview::JavaScriptFunction("window.onSoundPlayed", sound));
    }
    void WebView::onSoundProgressed(const PlayingSound &sound)
    {
        //* Nobody sees the bar of a hidden window. The page only reads these two values
        if (!webview->isHidden())
        {
            webview->callFunction<void>(Webview::JavaScriptFunction(
                "window.updateSound", nlohmann::json{{"id", sound.id}, {"readInMs", sound.readInMs.load()}}));
        }
    }
    void WebView::onDownloadProgressed(float progress, const std::string &eta)
    {
        webview->callFunction<void>(Webview::JavaScriptFunction("window.downloadProgressed", progress, eta));
    }
    void WebView::onError(const Enums::ErrorCode &error)
    {
        webview->callFunction<void>(Webview::JavaScriptFunction("window.onError", static_cast<std::uint8_t>(error)));
    }
    Settings WebView::changeSettings(Settings newSettings)
    {
        const auto mute = Globals::gSettings.muteDuringPlayback;
        const auto tabHotkeys = Globals::gSettings.tabHotkeysOnly;
        auto rtn = Window::changeSettings(newSettings);
        //* Dragging the volume calls this many times a second, the menu only changes with its two checkboxes
        if (mute != rtn.muteDuringPlayback || tabHotkeys != rtn.tabHotkeysOnly)
        {
            tray->update();
        }

        return rtn;
    }
    void WebView::onSettingsChanged()
    {
        webview->callFunction<void>(
            Webview::JavaScriptFunction("window.getStore().commit", "setSettings", Globals::gSettings));
    }
    void WebView::onAllSoundsFinished()
    {
        Window::onAllSoundsFinished();
        bool keepPassthrough = false;
#if defined(__linux__)
        /* O repasse de um app segue ligado quando os sons acabam, e precisa do botão de parar */
        keepPassthrough = Globals::gAudioBackend && !Globals::gAudioBackend->currentlyPassedThrough().empty();
#endif
        webview->callFunction<void>(
            Webview::JavaScriptFunction("window.getStore().commit", "clearCurrentlyPlaying", keepPassthrough));
    }
    void WebView::onSwitchOnConnectDetected(bool state)
    {
        webview->callFunction<void>(
            Webview::JavaScriptFunction("window.getStore().commit", "setSwitchOnConnectLoaded", state));
    }
    void WebView::onAdminRequired()
    {
        webview->callFunction<void>(
            Webview::JavaScriptFunction("window.getStore().commit", "setAdministrativeModal", true));
    }
} // namespace Soundux::Objects