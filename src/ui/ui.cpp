#include "ui.hpp"
#if defined(__linux__)
#include <glib.h>
#include <gtk/gtk.h>
#endif
#include <algorithm>
#include <core/global/globals.hpp>
#include <cstdint>
#include <fancy.hpp>
#include <filesystem>
#include <helper/audio/linux/backend.hpp>
#include <helper/audio/linux/pipewire/pipewire.hpp>
#include <helper/audio/linux/pulseaudio/pulseaudio.hpp>
#include <helper/misc/misc.hpp>
#include <map>
#include <nfd.hpp>
#include <optional>
#include <unordered_map>
#include <unordered_set>

namespace Soundux::Objects
{
#if defined(__linux__)
    //* The dialog belongs to our window, so tiling window managers float it above instead of giving it a column
    static std::string pickFolder(const std::string &title, const std::string &start)
    {
        GtkWindow *parent = nullptr;
        auto *windows = gtk_window_list_toplevels();
        for (auto *item = windows; item; item = item->next)
        {
            auto *window = GTK_WINDOW(item->data);
            if (gtk_window_get_window_type(window) == GTK_WINDOW_TOPLEVEL && gtk_widget_get_visible(GTK_WIDGET(window)))
            {
                parent = window;
                break;
            }
        }
        g_list_free(windows);

        auto *dialog = gtk_file_chooser_dialog_new(
            title.c_str(), parent, GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
            g_dgettext("gtk30", "_Cancel"), GTK_RESPONSE_CANCEL, g_dgettext("gtk30", "_Select"), GTK_RESPONSE_ACCEPT,
            nullptr);
        //* Closing the app also closes the dialog, it would keep the app running otherwise
        g_object_ref(dialog);
        gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
        gtk_window_set_destroy_with_parent(GTK_WINDOW(dialog), TRUE);
        //* GTK restores the last size of any file dialog, which can be bigger than the screen
        g_signal_connect_after(dialog, "map", reinterpret_cast<GCallback>(+[](GtkWidget *widget, gpointer) {
                                   GdkRectangle area{0, 0, 1280, 720};
                                   auto *display = gtk_widget_get_display(widget);
                                   if (auto *window = gtk_widget_get_window(widget); window)
                                   {
                                       gdk_monitor_get_workarea(gdk_display_get_monitor_at_window(display, window),
                                                                &area);
                                   }
                                   gtk_window_resize(GTK_WINDOW(widget), std::min(900, area.width * 9 / 10),
                                                     std::min(600, area.height * 8 / 10));
                               }),
                               nullptr);
        gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_ACCEPT);
        gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), start.c_str());

        std::string rtn;
        if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT)
        {
            if (auto *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog)); path)
            {
                rtn = path;
                g_free(path);
            }
        }
        gtk_widget_destroy(dialog);
        g_object_unref(dialog);
        return rtn;
    }
#endif
    //* Ignores case and accents and puts "2" before "10", comparing bytes would leave "Água" after "Zip"
    static std::string nameKey(const std::string &name)
    {
#if defined(__linux__)
        auto *valid = g_utf8_make_valid(name.c_str(), -1);
        auto *folded = g_utf8_casefold(valid, -1);
        auto *split = g_utf8_normalize(folded, -1, G_NORMALIZE_ALL);

        std::string plain;
        for (const auto *c = split; c && *c; c = g_utf8_next_char(c))
        {
            if (!g_unichar_ismark(g_utf8_get_char(c)))
            {
                plain.append(c, g_utf8_next_char(c) - c);
            }
        }

        auto *key = g_utf8_collate_key_for_filename(plain.c_str(), -1);
        std::string rtn = key;

        g_free(key);
        g_free(split);
        g_free(folded);
        g_free(valid);
        return rtn;
#else
        return name;
#endif
    }
    static void sortByName(std::vector<Sound> &sounds)
    {
        std::vector<std::pair<std::pair<std::string, std::string>, Sound>> keyed;
        keyed.reserve(sounds.size());
        for (auto &sound : sounds)
        {
            keyed.emplace_back(std::make_pair(nameKey(sound.name), sound.name), std::move(sound));
        }
        std::sort(keyed.begin(), keyed.end(),
                  [](const auto &first, const auto &second) { return first.first < second.first; });
        for (std::size_t i = 0; i < keyed.size(); i++)
        {
            sounds.at(i) = std::move(keyed.at(i).second);
        }
    }
    void Window::setup()
    {
        NFD::Init();
        Globals::gHotKeys.init();
        for (auto &tab : Globals::gData.getTabs())
        {
            tab.sounds = getTabContent(tab);
            Globals::gData.setTab(tab.id, tab);
        }
    }
    Window::~Window()
    {
        NFD::Quit();
        Globals::gHotKeys.stop();
    }
    std::vector<Sound> Window::getTabContent(const Tab &tab) const
    {
#if defined(_WIN32)
        const auto path = Helpers::widen(tab.path);
#else
        const auto &path = tab.path;
#endif

        std::error_code folderError;
        if (std::filesystem::directory_iterator it(path, folderError), end; !folderError)
        {
            std::vector<Sound> rtn;
            //* Looked up by path: comparing every file with every other one got slow in large tabs
            std::unordered_set<std::string> seen;
            std::unordered_map<std::string, const Sound *> previous;
            for (const auto &sound : tab.sounds)
            {
                previous.emplace(sound.path, &sound);
            }
            for (; !folderError && it != end; it.increment(folderError))
            {
                const auto &entry = *it;
                std::filesystem::path file = entry;
                if (entry.is_symlink())
                {
                    std::error_code error;
                    file = std::filesystem::canonical(entry.path(), error);
                    if (error)
                    {
                        Fancy::fancy.logTime().warning() << "Skipping broken link " << entry.path().string() << std::endl;
                        continue;
                    }
                }

                auto extension = file.extension().u8string();
                std::transform(extension.begin(), extension.end(), extension.begin(),
                               [](unsigned char c) { return std::tolower(c); });
                std::error_code typeError;
                if (!Audio::isSupported(extension) || !std::filesystem::is_regular_file(file, typeError))
                {
                    continue;
                }

                Sound sound;

                std::error_code ec;
                auto writeTime = std::filesystem::last_write_time(file, ec);
                if (!ec)
                {
                    sound.modifiedDate = writeTime.time_since_epoch().count();
                }
                else
                {
                    Fancy::fancy.logTime().warning() << "Failed to read lastWriteTime of " << file.string() << std::endl;
                }

                sound.path = file.u8string();
#if defined(__linux__)
                if (!g_utf8_validate(sound.path.c_str(), -1, nullptr))
                {
                    //* The interface and the config can only store valid text
                    Fancy::fancy.logTime().warning() << "Skipping file with a broken name in " << tab.path << std::endl;
                    continue;
                }
#endif
#if defined(_WIN32)
                std::transform(sound.path.begin(), sound.path.end(), sound.path.begin(),
                               [](char c) { return c == '\\' ? '/' : c; });
#endif
                if (!seen.insert(sound.path).second)
                {
                    //* A link to a file that is already in the list
                    continue;
                }
                sound.name = file.stem().u8string();

                if (const auto found = previous.find(sound.path); found != previous.end())
                {
                    const auto &oldSound = *found->second;
                    sound.id = oldSound.id;
                    sound.hotkeys = oldSound.hotkeys;
                    sound.isFavorite = oldSound.isFavorite;
                    sound.localVolume = oldSound.localVolume;
                    sound.remoteVolume = oldSound.remoteVolume;
                }
                else
                {
                    sound.id = ++Globals::gData.soundIdCounter;
                }

                rtn.emplace_back(sound);
            }
            if (folderError)
            {
                Fancy::fancy.logTime().warning() << "Folder " << tab.path << " can't be read" << std::endl;
                return tab.sounds;
            }

            switch (tab.sortMode)
            {
            case Enums::SortMode::ModifiedDate_Descending:
                std::sort(rtn.begin(), rtn.end(), [](const auto &first, const auto &second) {
                    return first.modifiedDate > second.modifiedDate;
                });
                break;
            case Enums::SortMode::ModifiedDate_Ascending:
                std::sort(rtn.begin(), rtn.end(), [](const auto &first, const auto &second) {
                    return first.modifiedDate < second.modifiedDate;
                });
                break;
            case Enums::SortMode::Alphabetical_Descending:
                sortByName(rtn);
                std::reverse(rtn.begin(), rtn.end());
                break;
            case Enums::SortMode::Alphabetical_Ascending:
                sortByName(rtn);
                break;
            case Enums::SortMode::Manual: {
                //* Keeps the order the user dragged, new files go to the end by name
                std::map<std::string, std::size_t> position;
                for (std::size_t i = 0; i < tab.sounds.size(); i++)
                {
                    position.emplace(tab.sounds.at(i).path, i);
                }
                const auto of = [&](const Sound &sound) {
                    const auto found = position.find(sound.path);
                    return found == position.end() ? tab.sounds.size() : found->second;
                };
                sortByName(rtn);
                std::stable_sort(rtn.begin(), rtn.end(),
                                 [&](const auto &first, const auto &second) { return of(first) < of(second); });
                break;
            }
            }

            return rtn;
        }

        //* The drive may just not be mounted yet, an empty list would delete the hotkeys, volumes and favorites
        Fancy::fancy.logTime().warning() << "Folder " << tab.path << " can't be read" << std::endl;
        return tab.sounds;
    }
    std::vector<Tab> Window::addTab()
    {
#if defined(_WIN32)
        static std::wstring lastPath = Helpers::widen(std::getenv("USERPROFILE")); // NOLINT
#else
        static std::string lastPath = std::getenv("HOME"); // NOLINT
#endif

#if defined(_WIN32)
        nfdnchar_t *outpath = {};
        auto result = NFD::PickFolder(outpath, lastPath.empty() ? nullptr : lastPath.c_str());

        if (result == NFD_OKAY)
        {
            std::wstring path(outpath);
            std::transform(path.begin(), path.end(), path.begin(), [](wchar_t c) { return c == '\\' ? '/' : c; });
            NFD_FreePathN(outpath);
#else
        if (auto path = pickFolder(folderTitle, lastPath); !path.empty())
        {
#endif

            if (std::filesystem::exists(path))
            {
#if defined(_WIN32)
                auto rootPath = Helpers::narrow(path);
#else
                const auto &rootPath = path;
#endif
                lastPath = std::filesystem::path(path).parent_path();
#if defined(_WIN32)
                std::transform(lastPath.begin(), lastPath.end(), lastPath.begin(),
                               [](wchar_t c) { return c == '/' ? '\\' : c; });
#endif
                return addFolder(rootPath);
            }
            Fancy::fancy.logTime().warning() << "Selected Folder does not exist!" << std::endl;
            onError(Enums::ErrorCode::FolderDoesNotExist);
        }

        return {};
    }
    std::vector<Tab> Window::addFolder(const std::filesystem::path &folder)
    {
        std::vector<Tab> tabs;
        const auto add = [&](const std::filesystem::path &path, bool allowEmpty) {
#if defined(__linux__)
            if (!g_utf8_validate(path.c_str(), -1, nullptr))
            {
                return;
            }
#endif
            if (Globals::gData.doesTabExist(path.u8string()))
            {
                return;
            }

            Tab tab;
            tab.path = path.u8string();
            tab.name = path.filename().u8string();
            tab.sounds = getTabContent(tab);
            if (allowEmpty || !tab.sounds.empty())
            {
                tabs.emplace_back(Globals::gData.addTab(std::move(tab)));
            }
        };

        add(folder, true);

        std::error_code error;
        for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error))
        {
            std::error_code typeError;
            if (it->is_directory(typeError))
            {
                add(it->path(), false);
            }
        }

        saveConfig();
        return tabs;
    }
    //* A name that is still free in the folder, so nothing is ever overwritten
    static std::filesystem::path getFreePath(const std::filesystem::path &folder, const std::filesystem::path &file)
    {
        std::error_code error;
        auto rtn = folder / file.filename();
        for (int i = 2; std::filesystem::exists(std::filesystem::symlink_status(rtn, error)); i++)
        {
            rtn = folder / (file.stem().string() + " (" + std::to_string(i) + ")" + file.extension().string());
        }
        return rtn;
    }
    //* The file itself, or the link to it when the file belongs somewhere else
    static std::optional<std::filesystem::path> findInFolder(const std::filesystem::path &folder,
                                                             const std::filesystem::path &file)
    {
        std::error_code error;
        if (std::filesystem::equivalent(file.parent_path(), folder, error))
        {
            return file;
        }
        std::error_code listError;
        for (std::filesystem::directory_iterator it(folder, listError), end; !listError && it != end;
             it.increment(listError))
        {
            std::error_code linkError;
            if (it->is_symlink(linkError) && std::filesystem::equivalent(it->path(), file, linkError))
            {
                return it->path();
            }
        }
        return std::nullopt;
    }
    bool Window::importFiles(const std::uint32_t &tabId, const std::vector<std::string> &files)
    {
        bool success = !files.empty();
        bool copied = false;
        const auto target = Globals::gData.getTab(tabId);

        for (const std::filesystem::path file : files)
        {
            std::error_code error;
            if (std::filesystem::is_directory(file, error))
            {
                addFolder(file);
                continue;
            }

            auto extension = file.extension().u8string();
            std::transform(extension.begin(), extension.end(), extension.begin(),
                           [](unsigned char c) { return std::tolower(c); });
            if (!target || !Audio::isSupported(extension))
            {
                success = false;
                continue;
            }
            if (std::filesystem::equivalent(file.parent_path(), target->path, error))
            {
                continue;
            }

            const auto destination = getFreePath(target->path, file);
            error.clear();
            std::filesystem::copy_file(file, destination, error);
            if (error)
            {
                Fancy::fancy.logTime().failure()
                    << "Failed to copy " << file.string() << " to " << destination.string() << ": " << error.message() << std::endl;
                std::filesystem::remove(destination, error);
                success = false;
                continue;
            }
            copied = true;
        }

        if (copied)
        {
            refreshTab(tabId);
            saveConfig();
        }
        return success;
    }
    bool Window::moveSound(const std::uint32_t &id, const std::uint32_t &tabId)
    {
        auto target = Globals::gData.getTab(tabId);
        const auto tabs = Globals::gData.getTabs();
        const auto hasSound = [&](const Sound &sound) { return sound.id == id; };
        const auto source = std::find_if(tabs.begin(), tabs.end(), [&](const Tab &tab) {
            return std::any_of(tab.sounds.begin(), tab.sounds.end(), hasSound);
        });
        if (!target || source == tabs.end() || source->id == tabId)
        {
            return false;
        }

        auto sound = Globals::gData.copySound(id).value();
        const std::filesystem::path file = sound.path;
        std::error_code error;

        const auto entry = findInFolder(source->path, file);
        if (entry && *entry == file)
        {
            const auto destination = getFreePath(target->path, file);
            std::filesystem::rename(file, destination, error);
            if (error == std::errc::cross_device_link)
            {
                error.clear();
                std::filesystem::copy_file(file, destination, error);
                if (!error)
                {
                    std::filesystem::last_write_time(destination, std::filesystem::last_write_time(file, error), error);
                    std::filesystem::remove(file, error);
                }
                if (error)
                {
                    //* Don't leave a second copy behind when the original can't be moved
                    std::error_code cleanupError;
                    std::filesystem::remove(destination, cleanupError);
                }
            }
            sound.path = destination.u8string();
        }
        else
        {
            //* Only a link to the file is inside of the tab, move the link and leave the file alone
            error = std::make_error_code(std::errc::no_such_file_or_directory);
            if (entry)
            {
                error.clear();
                std::filesystem::create_symlink(file, getFreePath(target->path, *entry), error);
                if (!error)
                {
                    std::filesystem::remove(*entry, error);
                }
            }
        }

        if (error)
        {
            Fancy::fancy.logTime().failure() << "Failed to move " << file.string() << ": " << error.message() << std::endl;
            return false;
        }

        //* getTabContent recognizes sounds by their path, this keeps the hotkey, volume and favorite
        refreshTab(source->id);
        target->sounds.emplace_back(sound);
        target->sounds = getTabContent(*target);
        Globals::gData.setTab(tabId, *target);
        saveConfig();
        return true;
    }
    bool Window::renameSound(const std::uint32_t &id, const std::string &name)
    {
        auto tabs = Globals::gData.getTabs();
        const auto isSound = [&](const Sound &sound) { return sound.id == id; };
        const auto tab = std::find_if(tabs.begin(), tabs.end(), [&](const Tab &item) {
            return std::any_of(item.sounds.begin(), item.sounds.end(), isSound);
        });
        if (tab == tabs.end() || name.empty() || name.front() == '.' || name.find('/') != std::string::npos ||
            name.find('\0') != std::string::npos)
        {
            return false;
        }

        auto sound = std::find_if(tab->sounds.begin(), tab->sounds.end(), isSound);
        const std::filesystem::path file = sound->path;
        const auto destination = file.parent_path() / (name + file.extension().string());
        if (destination == file)
        {
            return true;
        }

        std::error_code error;
        if (!std::filesystem::equivalent(file.parent_path(), tab->path, error) ||
            std::filesystem::exists(std::filesystem::symlink_status(destination, error)))
        {
            //* Links point to files that belong somewhere else, and nothing may be overwritten
            return false;
        }
        std::filesystem::rename(file, destination, error);
        if (error)
        {
            Fancy::fancy.logTime().failure() << "Failed to rename " << file.string() << ": " << error.message() << std::endl;
            return false;
        }

        //* getTabContent recognizes sounds by their path, this keeps the hotkey, volume and favorite
        sound->path = destination.u8string();
        tab->sounds = getTabContent(*tab);
        Globals::gData.setTab(tab->id, *tab);
        saveConfig();
        return true;
    }
#if defined(__linux__)
    std::optional<PlayingSound> Window::previewSound(const std::uint32_t &id)
    {
        //* Never reaches our sink, so no app can hear it. The microphone and the push to talk key are left alone
        auto sound = Globals::gData.copySound(id);
        if (!sound)
        {
            onError(Enums::ErrorCode::SoundNotFound);
            return std::nullopt;
        }
        if (!Globals::gSettings.allowOverlapping)
        {
            stopSounds(true);
        }
        auto playingSound = Globals::gAudio.play(*sound);
        if (!playingSound)
        {
            onError(Enums::ErrorCode::FailedToPlay);
            return std::nullopt;
        }
        previews->insert(playingSound->id);
        return *playingSound;
    }
    std::optional<PlayingSound> Window::playSound(const std::uint32_t &id)
    {
        auto sound = Globals::gData.copySound(id);
        if (sound)
        {
            if (!Globals::gSettings.allowOverlapping)
            {
                stopSounds(true);
            }
            //* Only once the sound really plays, converting a video first can take a while
            const auto holdMicrophone = [this] {
                if (Globals::gSettings.muteDuringPlayback && !talkOver && Globals::gAudioBackend &&
                    !Globals::gAudioBackend->muteInput(true))
                {
                    onError(Enums::ErrorCode::FailedToMute);
                }
                if (!Globals::gSettings.pushToTalkKeys.empty())
                {
                    Globals::gHotKeys.pressKeys(Globals::gSettings.pushToTalkKeys);
                }
                if (Globals::gAudio.getPlayingSounds().empty())
                {
                    //* A very short sound can be over already
                    onAllSoundsFinished();
                }
            };

            const auto nullSink = Globals::gAudio.getNullSink();
            auto playingSound = Globals::gAudio.play(*sound);
            if (playingSound && !nullSink)
            {
                holdMicrophone();
                //* Without our sink a second playback would only double the local one
                return *playingSound;
            }
            auto remotePlayingSound =
                playingSound ? Globals::gAudio.play(*sound, nullSink) : std::nullopt;

            if (playingSound && remotePlayingSound)
            {
                groupedSounds->insert({playingSound->id, remotePlayingSound->id});
                holdMicrophone();
                if (Globals::gSettings.outputs.empty() && playingSound)
                {
                    return *playingSound;
                }
                if (!Globals::gSettings.outputs.empty() && Globals::gAudioBackend)
                {
                    bool moveSuccess = false;
                    for (const auto &outputApp : Globals::gSettings.outputs)
                    {
                        if (Globals::gAudioBackend->inputSoundTo(Globals::gAudioBackend->getRecordingApp(outputApp)))
                        {
                            moveSuccess = true;
                        }
                        else if (Globals::gAudioBackend->waitForApp(outputApp))
                        {
                            //* The microphone of the app is closed, we'll connect once it opens
                            moveSuccess = true;
                        }
                    }

                    if (!moveSuccess)
                    {
                        if (playingSound)
                            stopSound(playingSound->id);
                        if (remotePlayingSound)
                            stopSound(remotePlayingSound->id);

                        onError(Enums::ErrorCode::FailedToMoveToSink);
                        return std::nullopt;
                    }

                    return *playingSound;
                }
            }

            //* Don't leave half of the sound playing, other sounds go on with the microphone as it is
            if (playingSound)
                stopSound(playingSound->id);
        }
        else
        {
            Fancy::fancy.logTime().failure() << "Sound " << id << " not found" << std::endl;
            onError(Enums::ErrorCode::SoundNotFound);
            return std::nullopt;
        }

        Fancy::fancy.logTime().failure() << "Failed to play sound " << id << std::endl;
        onError(Enums::ErrorCode::FailedToPlay);
        return std::nullopt;
    }
#else
    std::optional<PlayingSound> Window::playSound(const std::uint32_t &id)
    {
        auto sound = Globals::gData.getSound(id);
        if (sound)
        {
            if (!Globals::gSettings.allowOverlapping)
            {
                stopSounds();
            }
            if (Globals::gSettings.muteDuringPlayback)
            {
                if (Globals::gWinSound && Globals::gWinSound->getMic())
                {
                    if (!Globals::gWinSound->getMic()->mute(true))
                    {
                        onError(Enums::ErrorCode::FailedToMute);
                    }
                }
            }
            if (!Globals::gSettings.pushToTalkKeys.empty())
            {
                Globals::gHotKeys.pressKeys(Globals::gSettings.pushToTalkKeys);
            }

            if (Globals::gSettings.outputs.empty() && !Globals::gSettings.useAsDefaultDevice)
            {
                return Globals::gAudio.play(*sound);
            }

            auto playingSound = Globals::gAudio.play(*sound);
            auto playbackDevice = Globals::gAudio.getAudioDevice(Globals::gSettings.outputs.front());

            if (playbackDevice && !playbackDevice->isDefault)
            {
                auto remotePlayingSound = Globals::gAudio.play(*sound, playbackDevice);
                if (playingSound && remotePlayingSound)
                {
                    groupedSounds->insert({playingSound->id, remotePlayingSound->id});
                    return *playingSound;
                }

                if (playingSound)
                    stopSound(playingSound->id);

                if (remotePlayingSound)
                    stopSound(remotePlayingSound->id);

                Fancy::fancy.logTime().failure() << "Failed to play sound " << id << std::endl;
                onError(Enums::ErrorCode::FailedToPlay);
                return std::nullopt;
            }

            return *playingSound;
        }

        Fancy::fancy.logTime().failure() << "Sound " << id << " not found" << std::endl;
        onError(Enums::ErrorCode::SoundNotFound);
        return std::nullopt;
    }
#endif
    std::optional<std::uint32_t> Window::getRemoteSound(std::uint32_t id)
    {
        auto scoped = groupedSounds.scoped();
        if (auto it = scoped->find(id); it != scoped->end())
        {
            return it->second;
        }
        return std::nullopt;
    }
    std::optional<PlayingSound> Window::pauseSound(const std::uint32_t &id)
    {
        const auto remoteSoundId = getRemoteSound(id);
        auto playingSound = Globals::gAudio.pause(id);
        if (remoteSoundId)
        {
            Globals::gAudio.pause(*remoteSoundId);
        }

        updateMicrophoneHold();

        if (playingSound)
        {
            return *playingSound;
        }

        Fancy::fancy.logTime().warning() << "Failed to pause sound " << id << std::endl;
        onError(Enums::ErrorCode::FailedToPause);
        return std::nullopt;
    }
    std::optional<PlayingSound> Window::resumeSound(const std::uint32_t &id)
    {
        const auto remoteSoundId = getRemoteSound(id);
        auto playingSound = Globals::gAudio.resume(id);
        if (remoteSoundId)
        {
            Globals::gAudio.resume(*remoteSoundId);
        }

        updateMicrophoneHold();

        if (playingSound)
        {
            return *playingSound;
        }

        Fancy::fancy.logTime().warning() << "Failed to resume sound " << id << std::endl;
        onError(Enums::ErrorCode::FailedToResume);
        return std::nullopt;
    }
    std::optional<PlayingSound> Window::seekSound(const std::uint32_t &id, std::uint64_t seekTo)
    {
        const auto remoteSoundId = getRemoteSound(id);
        auto playingSound = Globals::gAudio.seek(id, seekTo);
        if (remoteSoundId)
        {
            Globals::gAudio.seek(*remoteSoundId, seekTo);
        }

        if (playingSound)
        {
            return *playingSound;
        }

        Fancy::fancy.logTime().warning() << "Failed to seek sound " << id << " to " << seekTo << std::endl;
        onError(Enums::ErrorCode::FailedToSeek);
        return std::nullopt;
    }
    std::optional<PlayingSound> Window::repeatSound(const std::uint32_t &id, bool shouldRepeat)
    {
        const auto remoteSoundId = getRemoteSound(id);
        auto playingSound = Globals::gAudio.repeat(id, shouldRepeat);
        if (remoteSoundId)
        {
            Globals::gAudio.repeat(*remoteSoundId, shouldRepeat);
        }

        if (playingSound)
        {
            return *playingSound;
        }

        Fancy::fancy.logTime().failure() << "Failed to set repeat-state of sound " << id << " to " << shouldRepeat
                                         << std::endl;
        onError(Enums::ErrorCode::FailedToRepeat);
        return std::nullopt;
    }
    bool Window::renameTab(const std::uint32_t &id, const std::string &name)
    {
        auto tab = Globals::gData.getTab(id);
        if (!tab || name.empty())
        {
            return false;
        }
        tab->name = name;
        Globals::gData.setTab(id, *tab);
        saveConfig();
        return true;
    }
    std::vector<Tab> Window::removeTab(const std::uint32_t &id)
    {
        Globals::gData.removeTabById(id);
        saveConfig();
        return Globals::gData.getTabs();
    }
    bool Window::stopSound(const std::uint32_t &id)
    {
        const auto remoteSoundId = getRemoteSound(id);
        auto status = Globals::gAudio.stop(id);
        if (remoteSoundId)
        {
            Globals::gAudio.stop(*remoteSoundId);
            groupedSounds->erase(id);
        }

        if (Globals::gAudio.getPlayingSounds().empty())
        {
            onAllSoundsFinished();
        }
        else
        {
            updateMicrophoneHold();
        }

        return status;
    }
    void Window::stopSounds(bool sync)
    {
        if (!sync)
        {
            Globals::gQueue.push_unique(0, []() { Globals::gAudio.stopAll(); });
        }
        else
        {
            Globals::gAudio.stopAll();
        }

        groupedSounds->clear();

#if defined(__linux__)
        if (Globals::gAudioBackend)
        {
            if (!Globals::gAudioBackend->stopSoundInput())
            {
                onError(Enums::ErrorCode::FailedToMoveBack);
            }
            if (!Globals::gAudioBackend->stopAllPassthrough())
            {
                onError(Enums::ErrorCode::FailedToMoveBackPassthrough);
            }
        }
#endif
        /* Depois de desligar o repasse, para a tela limpar tudo */
        onAllSoundsFinished();
    }
    std::optional<Sound> Window::setCustomLocalVolume(const std::uint32_t &id, const std::optional<int> &localVolume)
    {
        auto sound = Globals::gData.getSound(id);
        if (sound)
        {
            sound->get().localVolume = localVolume;
            Globals::gAudio.updateVolumes(sound->get());
            saveConfig();

            return *sound;
        }

        Fancy::fancy.logTime().failure() << "Failed to set custom local volume for sound " << id
                                         << ", sound does not exist" << std::endl;
        onError(Enums::ErrorCode::FailedToSetCustomVolume);
        return std::nullopt;
    }
    std::optional<Sound> Window::setCustomRemoteVolume(const std::uint32_t &id, const std::optional<int> &remoteVolume)
    {
        auto sound = Globals::gData.getSound(id);
        if (sound)
        {
            sound->get().remoteVolume = remoteVolume;
            Globals::gAudio.updateVolumes(sound->get());
            saveConfig();

            return *sound;
        }

        Fancy::fancy.logTime().failure() << "Failed to set custom remote volume for sound " << id
                                         << ", sound does not exist" << std::endl;
        onError(Enums::ErrorCode::FailedToSetCustomVolume);
        return std::nullopt;
    }
    Settings Window::changeSettings(Settings settings)
    {
        auto oldSettings = Globals::gSettings;
        Globals::gSettings = settings;

        if ((settings.localVolume != oldSettings.localVolume || settings.remoteVolume != oldSettings.remoteVolume) &&
            !Globals::gAudio.getPlayingSounds().empty())
        {
            Globals::gAudio.updateVolumes();
        }

#if defined(__linux__)
        if (settings.audioBackend != oldSettings.audioBackend)
        {
            stopSounds(true);

            if (Globals::gAudioBackend)
            {
                Globals::gAudioBackend->destroy();
            }

            Globals::gAudioBackend = AudioBackend::createInstance(settings.audioBackend);
            Globals::gAudio.setup();
        }
        if (Globals::gAudioBackend)
        {
            if (!Globals::gAudio.getPlayingSounds().empty())
            {
                if (settings.muteDuringPlayback && !oldSettings.muteDuringPlayback)
                {
                    //* With everything paused the microphone stays open
                    talkOver = false;
                    updateMicrophoneHold();
                }
                else if (!settings.muteDuringPlayback && oldSettings.muteDuringPlayback)
                {
                    if (!Globals::gAudioBackend->muteInput(false))
                    {
                        onError(Enums::ErrorCode::FailedToMute);
                    }
                }
            }
            if (!settings.useAsDefaultDevice && oldSettings.useAsDefaultDevice)
            {
                if (!Globals::gAudioBackend->revertDefault())
                {
                    onError(Enums::ErrorCode::FailedToRevertDefaultSource);
                }
            }
            else if (settings.useAsDefaultDevice && !oldSettings.useAsDefaultDevice)
            {
                Globals::gSettings.outputs.clear();
                if (!Globals::gAudioBackend->stopSoundInput())
                {
                    onError(Enums::ErrorCode::FailedToMoveBack);
                }
                if (!Globals::gAudioBackend->useAsDefault())
                {
                    onError(Enums::ErrorCode::FailedToSetDefaultSource);
                }
            }
            if (settings.outputs != oldSettings.outputs)
            {
                if (!settings.allowMultipleOutputs && settings.outputs.size() > 1)
                {
                    Fancy::fancy.logTime().warning() << "Allow Multiple Outputs is off but got multiple output apps, "
                                                        "falling back to first output in list"
                                                     << std::endl;

                    settings.outputs = {settings.outputs.front()};
                    Globals::gSettings.outputs = settings.outputs;
                }

                if (!Globals::gAudioBackend->stopSoundInput())
                {
                    onError(Enums::ErrorCode::FailedToMoveBack);
                }

                for (const auto &outputApp : settings.outputs)
                {
                    if (!settings.outputs.empty() && !Globals::gAudio.getPlayingSounds().empty())
                    {
                        if (!Globals::gAudioBackend->inputSoundTo(Globals::gAudioBackend->getRecordingApp(outputApp)) &&
                            !Globals::gAudioBackend->waitForApp(outputApp))
                        {
                            onError(Enums::ErrorCode::FailedToMoveToSink);
                        }
                    }
                }
            }
        }
#elif defined(_WIN32)
        if (Globals::gWinSound)
        {
            if (!Globals::gAudio.getPlayingSounds().empty())
            {
                if (settings.muteDuringPlayback && !oldSettings.muteDuringPlayback)
                {
                    if (Globals::gWinSound->getMic())
                    {
                        if (!Globals::gWinSound->getMic()->mute(true))
                        {
                            onError(Enums::ErrorCode::FailedToMute);
                        }
                    }
                }
                else if (!settings.muteDuringPlayback && oldSettings.muteDuringPlayback)
                {
                    if (Globals::gWinSound->getMic())
                    {
                        if (!Globals::gWinSound->getMic()->mute(false))
                        {
                            onError(Enums::ErrorCode::FailedToMute);
                        }
                    }
                }
            }
        }
#endif
        saveConfig();
        return Globals::gSettings;
    }
    void Window::saveConfig()
    {
        Config::save(Globals::gData, Globals::gSettings);
    }
    void Window::onHotKeyReceived([[maybe_unused]] const std::vector<int> &keys)
    {
        Globals::gHotKeys.shouldNotify(false);
    }
    std::optional<Tab> Window::refreshTab(const std::uint32_t &id)
    {
        auto tab = Globals::gData.getTab(id);
        if (tab)
        {
            tab->sounds = getTabContent(*tab);
            auto newTab = Globals::gData.setTab(id, *tab);
            if (newTab)
            {
                return newTab;
            }
        }
        Fancy::fancy.logTime().failure() << "Failed to refresh tab " << id << " tab does not exist" << std::endl;
        onError(Enums::ErrorCode::TabDoesNotExist);
        return std::nullopt;
    }
    std::optional<Tab> Window::setSortMode(const std::uint32_t &id, Enums::SortMode sortMode)
    {
        auto tab = Globals::gData.getTab(id);
        if (tab)
        {
            tab->sortMode = sortMode;
            tab->sounds = getTabContent(*tab);
            auto newTab = Globals::gData.setTab(id, *tab);
            if (newTab)
            {
                saveConfig();
                return newTab;
            }
        }

        Fancy::fancy.logTime().failure() << "Failed to change sortMode for tab " << id << " tab does not exist"
                                         << std::endl;
        onError(Enums::ErrorCode::TabDoesNotExist);
        return std::nullopt;
    }
    std::optional<Tab> Window::setSoundOrder(const std::uint32_t &id, const std::vector<std::uint32_t> &order)
    {
        auto tab = Globals::gData.getTab(id);
        if (!tab)
        {
            onError(Enums::ErrorCode::TabDoesNotExist);
            return std::nullopt;
        }

        std::map<std::uint32_t, std::size_t> position;
        for (std::size_t i = 0; i < order.size(); i++)
        {
            position.emplace(order.at(i), i);
        }
        const auto of = [&](const Sound &sound) {
            const auto found = position.find(sound.id);
            return found == position.end() ? order.size() : found->second;
        };
        std::stable_sort(tab->sounds.begin(), tab->sounds.end(),
                         [&](const auto &first, const auto &second) { return of(first) < of(second); });
        tab->sortMode = Enums::SortMode::Manual;

        auto newTab = Globals::gData.setTab(id, *tab);
        if (newTab)
        {
            saveConfig();
        }
        return newTab;
    }
    std::optional<Sound> Window::setHotkey(const std::uint32_t &id, const std::vector<int> &hotkeys)
    {
        auto sound = Globals::gData.getSound(id);
        if (sound)
        {
            auto scopedSounds = Globals::gSounds.scoped();
            sound->get().hotkeys = hotkeys;
            auto rtn = sound->get();
            scopedSounds.unlock();

            saveConfig();
            return rtn;
        }
        Fancy::fancy.logTime().failure() << "Failed to set hotkey for sound " << id << ", sound does not exist"
                                         << std::endl;
        onError(Enums::ErrorCode::FailedToSetHotkey);
        return std::nullopt;
    }
    std::vector<Tab> Window::changeTabOrder(const std::vector<int> &newOrder)
    {
        std::vector<Tab> newTabs;
        newTabs.reserve(newOrder.size());

        for (auto tabId : newOrder)
        {
            if (auto tab = Globals::gData.getTab(tabId); tab)
            {
                newTabs.emplace_back(*tab);
            }
        }
        Globals::gData.setTabs(newTabs);
        saveConfig();
        return Globals::gData.getTabs();
    }
#if defined(__linux__)
    std::vector<std::shared_ptr<IconRecordingApp>> Window::getOutputs()
    {
        //* The frontend only uses the stream name and should only show multiple streams that belong to one application
        //* once. The backend (gPulse.getRecordingStreams()) will work with multiple instances, so we need to filter out
        //* duplicates here.

        std::vector<std::shared_ptr<IconRecordingApp>> uniqueStreams;

        if (Globals::gAudioBackend)
        {
            auto streams = Globals::gAudioBackend->getRecordingApps();
            for (auto &stream : streams)
            {
                if (stream->application.find("quackdux") != std::string::npos)
                {
                    continue;
                }

                auto item = std::find_if(std::begin(uniqueStreams), std::end(uniqueStreams),
                                         [&](const auto &_stream) { return stream->name == _stream->name; });
                if (stream && item == std::end(uniqueStreams))
                {
                    auto iconStream = std::make_shared<IconRecordingApp>(*stream);
                    if (Globals::gIcons)
                    {
                        if (auto pulseApp = std::dynamic_pointer_cast<PulseRecordingApp>(stream); pulseApp)
                        {
                            auto icon = Soundux::Globals::gIcons->getIcon(static_cast<int>(pulseApp->pid));
                            if (icon)
                            {
                                iconStream->appIcon = *icon;
                            }
                        }
                        else if (auto pipeWireApp = std::dynamic_pointer_cast<PipeWireRecordingApp>(stream);
                                 pipeWireApp)
                        {
                            auto icon = Soundux::Globals::gIcons->getIcon(static_cast<int>(pipeWireApp->pid));
                            if (icon)
                            {
                                iconStream->appIcon = *icon;
                            }
                        }
                    }

                    uniqueStreams.emplace_back(iconStream);
                }
            }

            //* Keep offering only the selected apps while their microphone is closed
            for (const auto &name : Globals::gSettings.outputs)
            {
                if (std::none_of(uniqueStreams.begin(), uniqueStreams.end(), [&](const auto &stream) {
                        return stream->name == name || stream->application == name;
                    }))
                {
                    RecordingApp app;
                    app.name = name;
                    app.application = name;
                    auto closed = std::make_shared<IconRecordingApp>(app);
                    closed->active = false;
                    uniqueStreams.emplace_back(closed);
                }
            }
        }

        return uniqueStreams;
    }
    std::vector<std::shared_ptr<IconPlaybackApp>> Window::getPlayback()
    {
        std::vector<std::shared_ptr<IconPlaybackApp>> uniqueStreams;

        if (Globals::gAudioBackend)
        {
            auto streams = Globals::gAudioBackend->getPlaybackApps();

            for (auto &stream : streams)
            {
                if (stream->application.find("quackdux") != std::string::npos)
                {
                    continue;
                }

                auto item = std::find_if(std::begin(uniqueStreams), std::end(uniqueStreams),
                                         [&](const auto &_stream) { return stream->name == _stream->name; });
                if (stream && item == std::end(uniqueStreams))
                {
                    auto iconStream = std::make_shared<IconPlaybackApp>(*stream);

                    if (Globals::gIcons)
                    {
                        if (auto pulseApp = std::dynamic_pointer_cast<PulsePlaybackApp>(stream); pulseApp)
                        {
                            auto icon = Soundux::Globals::gIcons->getIcon(static_cast<int>(pulseApp->pid));
                            if (icon)
                            {
                                iconStream->appIcon = *icon;
                            }
                        }
                        if (auto pipeWireApp = std::dynamic_pointer_cast<PipeWirePlaybackApp>(stream); pipeWireApp)
                        {
                            auto icon = Soundux::Globals::gIcons->getIcon(static_cast<int>(pipeWireApp->pid));
                            if (icon)
                            {
                                iconStream->appIcon = *icon;
                            }
                        }
                    }

                    uniqueStreams.emplace_back(iconStream);
                }
            }
        }

        return uniqueStreams;
    }
    bool Window::startPassthrough(const std::string &name)
    {
        bool success = true;
        if (Globals::gAudioBackend && !Globals::gSettings.outputs.empty())
        {
            for (const auto &outputApp : Globals::gSettings.outputs)
            {
                if (!Globals::gAudioBackend->inputSoundTo(Globals::gAudioBackend->getRecordingApp(outputApp)))
                {
                    onError(Enums::ErrorCode::FailedToMoveToSink);
                    success = false;
                }
            }

            if (success)
            {
                if (!Globals::gAudioBackend->passthroughFrom(Globals::gAudioBackend->getPlaybackApp(name)))
                {
                    success = false;
                }
            }

            if (!success)
            {
                onError(Enums::ErrorCode::FailedToStartPassthrough);
            }
        }
        else
        {
            /* Sem app de saída nada é repassado, então não pode aparecer como ligado */
            onError(Enums::ErrorCode::FailedToStartPassthrough);
            success = false;
        }

        return success;
    }
    void Window::stopPassthrough(const std::string &name)
    {
        if (Globals::gAudioBackend)
        {
            if (Globals::gAudio.getPlayingSounds().empty() &&
                Globals::gAudioBackend->currentlyPassedThrough().size() == 1)
            {
                if (!Globals::gAudioBackend->stopSoundInput())
                {
                    onError(Enums::ErrorCode::FailedToMoveBack);
                }
            }

            if (!Globals::gAudioBackend->stopPassthrough(name))
            {
                onError(Enums::ErrorCode::FailedToMoveBackPassthrough);
            }
        }
    }
#else
    std::vector<AudioDevice> Window::getOutputs()
    {
        return Globals::gAudio.getAudioDevices();
    }
#endif
    void Window::onSoundFinished(const PlayingSound &sound)
    {
        auto scoped = groupedSounds.scoped();
        if (scoped->find(sound.id) != scoped->end())
        {
            scoped->erase(sound.id);
        }
        scoped.unlock();

        if (Globals::gAudio.getPlayingSounds().size() == 1)
        {
            onAllSoundsFinished();
        }
        else
        {
            updateMicrophoneHold(sound.id);
        }
    }
    void Window::onAllSoundsFinished()
    {
        if (!Globals::gSettings.pushToTalkKeys.empty())
        {
            Globals::gHotKeys.releaseKeys(Globals::gSettings.pushToTalkKeys);
        }

#if defined(__linux__)
        if (Globals::gAudioBackend)
        {
            if (Globals::gSettings.muteDuringPlayback)
            {
                if (!Globals::gAudioBackend->muteInput(false))
                {
                    onError(Enums::ErrorCode::FailedToMute);
                }
            }
            if (Globals::gAudioBackend->currentlyPassedThrough().empty())
            {
                if (!Globals::gAudioBackend->stopSoundInput())
                {
                    onError(Enums::ErrorCode::FailedToMoveBack);
                }
            }
        }
#elif defined(_WIN32)
        if (Globals::gSettings.muteDuringPlayback)
        {
            if (Globals::gWinSound && Globals::gWinSound->getMic())
            {
                if (!Globals::gWinSound->getMic()->mute(false))
                {
                    onError(Enums::ErrorCode::FailedToMute);
                }
            }
        }
#endif
    }
    void Window::updateMicrophoneHold(std::optional<std::uint32_t> finished)
    {
        bool left = false;
        bool audible = false;
        for (const auto &sound : Globals::gAudio.getPlayingSounds())
        {
            if (!finished || sound.id != *finished)
            {
                left = true;
                audible = audible || (!sound.paused && previews->count(sound.id) == 0);
            }
        }
        //* With nothing left, onAllSoundsFinished takes care of it
        if (!left)
        {
            return;
        }

        if (!Globals::gSettings.pushToTalkKeys.empty())
        {
            if (audible)
            {
                Globals::gHotKeys.pressKeys(Globals::gSettings.pushToTalkKeys);
            }
            else
            {
                Globals::gHotKeys.releaseKeys(Globals::gSettings.pushToTalkKeys);
            }
        }
        if (Globals::gSettings.muteDuringPlayback)
        {
#if defined(__linux__)
            if (Globals::gAudioBackend && !Globals::gAudioBackend->muteInput(audible && !talkOver))
            {
                onError(Enums::ErrorCode::FailedToMute);
            }
#elif defined(_WIN32)
            if (Globals::gWinSound && Globals::gWinSound->getMic() &&
                !Globals::gWinSound->getMic()->mute(audible && !talkOver))
            {
                onError(Enums::ErrorCode::FailedToMute);
            }
#endif
        }
        //* The last sound can end between the look above and here, on another thread. The mic would stay muted and
        //* the push to talk key held, so look again
        if (audible && Globals::gAudio.getPlayingSounds().empty())
        {
            onAllSoundsFinished();
        }
    }
    void Window::onPauseHotkey()
    {
        toggleSoundPlayback();
    }
    void Window::onSoundPlayed([[maybe_unused]] const PlayingSound &sound)
    {
        if (!Globals::gSettings.pushToTalkKeys.empty())
        {
            Globals::gHotKeys.pressKeys(Globals::gSettings.pushToTalkKeys);
        }
    }
    void Window::setIsOnFavorites(bool state)
    {
        Globals::gData.isOnFavorites = state;
    }
    bool Window::deleteSound(const std::uint32_t &id)
    {
        const auto tabs = Globals::gData.getTabs();
        const auto tab = std::find_if(tabs.begin(), tabs.end(), [&](const Tab &item) {
            return std::any_of(item.sounds.begin(), item.sounds.end(), [&](const Sound &sound) { return sound.id == id; });
        });
        const auto sound = Globals::gData.copySound(id);
        if (sound && tab != tabs.end())
        {
            const auto file = findInFolder(tab->path, sound->path);
            if (!file || !Helpers::deleteFile(file->u8string(), Globals::gSettings.deleteToTrash))
            {
                onError(Enums::ErrorCode::FailedToDelete);
                return false;
            }
            refreshTab(tab->id);
            saveConfig();
            return true;
        }

        Fancy::fancy.logTime().failure() << "Sound " << id << " not found" << std::endl;
        onError(Enums::ErrorCode::SoundNotFound);
        return false;
    }
    bool Window::toggleSoundPlayback()
    {
        bool shouldPause = true;
        for (const auto &sound : Globals::gAudio.getPlayingSounds())
        {
            if (sound.paused)
            {
                shouldPause = false;
                break;
            }
        }

        for (const auto &sound : Globals::gAudio.getPlayingSounds())
        {
            if (!sound.playbackDevice.isDefault)
            {
                continue;
            }
            const auto local = sound.id;
            if (shouldPause)
            {
                pauseSound(local);
            }
            else
            {
                resumeSound(local);
            }
        }

        return shouldPause;
    }
#if defined(__linux__)
    IconRecordingApp::IconRecordingApp(const RecordingApp &base)
    {
        name = base.name;
        application = base.application;
    }
    IconPlaybackApp::IconPlaybackApp(const PlaybackApp &base)
    {
        name = base.name;
        application = base.application;
    }
#endif
} // namespace Soundux::Objects