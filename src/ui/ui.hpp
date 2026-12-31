#pragma once
#include <filesystem>
#include <core/objects/settings.hpp>
#include <helper/audio/audio.hpp>
#if defined(__linux__)
#include <helper/audio/linux/backend.hpp>
#endif
#include <atomic>
#include <cstdint>
#include <queue>
#include <set>
#include <string>
#include <var_guard.hpp>

namespace Soundux
{
    namespace Objects
    {
#if defined(__linux__)
        struct IconRecordingApp : public RecordingApp
        {
            std::string appIcon;
            bool active = true; //* False when it is only remembered and its microphone is closed
            IconRecordingApp(const RecordingApp &);
            ~IconRecordingApp() override = default;
        };
        struct IconPlaybackApp : public PlaybackApp
        {
            std::string appIcon;
            IconPlaybackApp(const PlaybackApp &);
            ~IconPlaybackApp() override = default;
        };
#endif

        class Window
        {
            friend class Hotkeys;

          protected:
            sxl::var_guard<std::map<std::uint32_t, std::uint32_t>> groupedSounds;
            //* Previews never hold the microphone or the push to talk key
            sxl::var_guard<std::set<std::uint32_t>> previews;
            std::optional<std::uint32_t> getRemoteSound(std::uint32_t id);
            void saveConfig();

            struct
            {
                std::string exit;
                std::string hide;
                std::string show;
                std::string settings;
                std::string tabHotkeys;
                std::string muteDuringPlayback;
            } translations;

          protected:
            virtual void onAllSoundsFinished();
            //* "Talk over": the mic stays open although muting during playback is on
            std::atomic<bool> talkOver = false;
            //* Gives the microphone back while every sound is paused, takes it again when one plays
            void updateMicrophoneHold(std::optional<std::uint32_t> finished = std::nullopt);

          protected:
            virtual std::vector<Sound> getTabContent(const Tab &) const;

#if defined(__linux__)
            virtual std::vector<std::shared_ptr<IconRecordingApp>> getOutputs();
            virtual std::vector<std::shared_ptr<IconPlaybackApp>> getPlayback();
#else
            virtual std::vector<AudioDevice> getOutputs();
#endif

          protected:
            virtual void setIsOnFavorites(bool);
            virtual Settings changeSettings(Settings);
            virtual bool deleteSound(const std::uint32_t &);

#if defined(__linux__)
            void stopPassthrough(const std::string &);
            virtual bool startPassthrough(const std::string &);
#endif

          protected:
            virtual std::vector<Tab> addTab();
            std::vector<Tab> addFolder(const std::filesystem::path &);
            bool importFiles(const std::uint32_t &, const std::vector<std::string> &);
            bool moveSound(const std::uint32_t &, const std::uint32_t &);
            bool renameSound(const std::uint32_t &, const std::string &);
#if defined(__linux__)
            std::optional<PlayingSound> previewSound(const std::uint32_t &);
#endif
            virtual bool renameTab(const std::uint32_t &, const std::string &);
            //* Title of the folder dialog, the page has the translations
            std::string folderTitle = "Quackdux";
            virtual std::vector<Tab> removeTab(const std::uint32_t &);
            virtual std::optional<Tab> refreshTab(const std::uint32_t &);
            virtual std::vector<Tab> changeTabOrder(const std::vector<int> &);
            virtual std::optional<Tab> setSortMode(const std::uint32_t &, Enums::SortMode);
            std::optional<Tab> setSoundOrder(const std::uint32_t &, const std::vector<std::uint32_t> &);

          protected:
            virtual bool toggleSoundPlayback();
            virtual void stopSounds(bool = false);
            virtual bool stopSound(const std::uint32_t &);

          protected:
            virtual std::optional<PlayingSound> playSound(const std::uint32_t &);
            virtual std::optional<PlayingSound> pauseSound(const std::uint32_t &);
            virtual std::optional<PlayingSound> resumeSound(const std::uint32_t &);
            virtual std::optional<PlayingSound> repeatSound(const std::uint32_t &, bool);
            virtual std::optional<PlayingSound> seekSound(const std::uint32_t &, std::uint64_t);

            virtual std::optional<Sound> setHotkey(const std::uint32_t &, const std::vector<int> &);
            virtual std::optional<Sound> setCustomLocalVolume(const std::uint32_t &, const std::optional<int> &);
            virtual std::optional<Sound> setCustomRemoteVolume(const std::uint32_t &, const std::optional<int> &);

          public:
            virtual ~Window();
            virtual void setup();
            virtual void show() = 0;
            virtual void mainLoop() = 0;

            virtual void onAdminRequired() = 0;
            virtual void onSettingsChanged() = 0;
            virtual void onSwitchOnConnectDetected(bool) = 0;
            virtual void onPauseHotkey();
            virtual void onSoundPlayed(const PlayingSound &);
            virtual void onError(const Enums::ErrorCode &) = 0;
            virtual void onSoundFinished(const PlayingSound &);
            virtual void onHotKeyReceived(const std::vector<int> &);
            virtual void onSoundProgressed(const PlayingSound &) = 0;
            virtual void onDownloadProgressed(float, const std::string &) = 0;
        };
    } // namespace Objects
} // namespace Soundux