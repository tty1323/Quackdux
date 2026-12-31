#include "audio.hpp"
#include <core/global/globals.hpp>
#include <fancy.hpp>
#if defined(_WIN32)
#include <helper/misc/misc.hpp>
#endif

#define MINIAUDIO_IMPLEMENTATION
#include <filesystem>
#include <functional>
#include <miniaudio.h>
#include <locale>
#include <mutex>
#include <sstream>
#include <process.hpp>
#include <set>

namespace Soundux::Objects
{
#if defined(_WIN32)
    using Soundux::Helpers::widen;
#endif

    void Audio::setup()
    {
        const auto devices = getAudioDevices();

        //* Also called by the PipeWire thread after a reconnect
        std::lock_guard lock(devicesMutex);
#if defined(__linux__)
        nullSink = std::nullopt;
#endif
        for (const auto &device : devices)
        {
            if (device.isDefault)
            {
                defaultPlayback = device;
            }
#if defined(__linux__)
            if (device.name == "quackdux_sink")
            {
                nullSink = device;
            }
#endif
        }
    }
#if defined(__linux__)
    std::optional<AudioDevice> Audio::getNullSink()
    {
        std::lock_guard lock(devicesMutex);
        return nullSink;
    }
#endif
    bool Audio::isSupported(const std::string &extension)
    {
        static const std::set<std::string> extensions = {".mp3",  ".wav", ".flac", ".ogg", ".oga",  ".opus",
                                                         ".m4a",  ".aac", ".wma",  ".mp4", ".webm", ".mkv"};
        return extensions.count(extension) > 0;
    }
    std::uint64_t Audio::getDuration(const std::string &path)
    {
        ma_decoder decoder;
        if (ma_decoder_init_file(path.c_str(), nullptr, &decoder) == MA_SUCCESS)
        {
            ma_uint64 frames{};
            ma_decoder_get_length_in_pcm_frames(&decoder, &frames);
            const auto rate = decoder.outputSampleRate;
            ma_decoder_uninit(&decoder);
            return rate == 0 ? 0 : frames * 1000 / rate;
        }

        std::string output;
        TinyProcessLib::Process ffprobe(
            std::vector<std::string>{"/usr/bin/env", "ffprobe", "-v", "error", "-show_entries", "format=duration", "-of",
                                     "csv=p=0", path},
            "", [&](const char *data, std::size_t size) { output.append(data, size); },
            [](const char *, std::size_t) {});
        if (ffprobe.get_exit_status() != 0)
        {
            return 0;
        }

        double seconds = 0;
        std::istringstream stream(output);
        stream.imbue(std::locale::classic());
        stream >> seconds;
        return seconds > 0 ? static_cast<std::uint64_t>(seconds * 1000) : 0;
    }
    bool Audio::needsConversion(const std::string &path)
    {
        auto extension = std::filesystem::path(path).extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(), [](char c) { return std::tolower(c); });
        return extension != ".mp3" && extension != ".wav" && extension != ".flac";
    }
    std::filesystem::path Audio::cachePath(const std::string &path)
    {
        namespace fs = std::filesystem;

        std::error_code error;
        const auto modified = fs::last_write_time(path, error).time_since_epoch().count();
        const auto *cacheHome = std::getenv("XDG_CACHE_HOME"); // NOLINT
        const auto *home = std::getenv("HOME");                // NOLINT
        const auto folder =
            (cacheHome ? fs::path(cacheHome) : fs::path(home ? home : "/tmp") / ".cache") / "SounduxNovo";
        return folder / (std::to_string(std::hash<std::string>{}(path + std::to_string(modified))) + ".flac");
    }
    std::vector<std::string> Audio::conversionCommand(const std::string &input, const std::string &output)
    {
        return {"/usr/bin/env", "ffmpeg", "-nostdin", "-v",  "error", "-y", "-i",  input, "-vn",
                "-ac",          "2",      "-sample_fmt", "s16", "-f",    "flac", output};
    }
    std::string Audio::getPlayablePath(const std::string &path)
    {
        //* miniaudio only decodes mp3, wav and flac. Everything else is converted once by ffmpeg and then cached.
        namespace fs = std::filesystem;

        if (!needsConversion(path))
        {
            return path;
        }

        std::error_code error;
        const auto cached = cachePath(path);
        if (fs::exists(cached, error))
        {
            return cached.string();
        }

        //* One lock per file: converting one sound must not hold back the others
        static std::mutex mapMutex;
        static std::map<std::string, std::shared_ptr<std::mutex>> locks;
        std::shared_ptr<std::mutex> fileLock;
        {
            std::lock_guard lock(mapMutex);
            auto &slot = locks[cached.string()];
            if (!slot)
            {
                slot = std::make_shared<std::mutex>();
            }
            fileLock = slot;
        }

        std::lock_guard lock(*fileLock);
        if (fs::exists(cached, error))
        {
            return cached.string();
        }

        fs::create_directories(cached.parent_path(), error);
        const auto temporary = cached.string() + ".part";
        TinyProcessLib::Process ffmpeg(conversionCommand(path, temporary));
        if (ffmpeg.get_exit_status() != 0)
        {
            Fancy::fancy.logTime().failure() << "Failed to convert " << path << std::endl;
            fs::remove(temporary, error);
            return path;
        }

        fs::rename(temporary, cached, error);
        return cached.string();
    }
    void Audio::destroy()
    {
        stopAll();
    }
#if defined(__linux__)
    static bool outputExists(const ma_device_id &id)
    {
        //* Not kept around, it would stay disconnected after a restart of the sound server
        ma_context context;
        if (ma_context_init(nullptr, 0, nullptr, &context) != MA_SUCCESS)
        {
            return false;
        }
        ma_device_info info{};
        const auto result = ma_context_get_device_info(&context, ma_device_type_playback, &id, &info);
        ma_context_uninit(&context);
        return result == MA_SUCCESS;
    }
#endif
    std::optional<PlayingSound> Audio::play(const Objects::Sound &sound,
                                            const std::optional<Objects::AudioDevice> &playbackDevice)
    {
        static std::atomic<std::uint64_t> id = 0;

        const auto path = getPlayablePath(sound.path);
        auto *decoder = new ma_decoder;
        //* Without a seek table, jumping in an mp3 reads it from the start: almost 1 s in a 1 hour file
        auto decoderConfig = ma_decoder_config_init(ma_format_unknown, 0, 0);
        decoderConfig.seekPointCount = 2048;
#if defined(_WIN32)
        auto res = ma_decoder_init_file_w(widen(sound.path).c_str(), &decoderConfig, decoder);
#else
        auto res = ma_decoder_init_file(path.c_str(), &decoderConfig, decoder);
#endif

        if (res != MA_SUCCESS)
        {
            Fancy::fancy.logTime().failure() << "Failed to create decoder from file: " << sound.path << ", error: " >>
                res << std::endl;
            delete decoder;

            return std::nullopt;
        }

        auto *device = new ma_device;
        auto config = ma_device_config_init(ma_device_type_playback);

        ma_uint64 length_in_pcm_frames{};
        ma_decoder_get_length_in_pcm_frames(decoder, &length_in_pcm_frames);

        config.dataCallback = data_callback;
        config.periodSizeInMilliseconds = 50; //* 100 made play, pause and jumps feel late
        config.sampleRate = decoder->outputSampleRate;
        config.playback.format = decoder->outputFormat;
        config.playback.channels = decoder->outputChannels;

        auto pSound = std::make_shared<PlayingSound>();
        config.pUserData = reinterpret_cast<void *>(static_cast<PlayingSound *>(pSound.get()));

        if (playbackDevice)
        {
            config.playback.pDeviceID = &playbackDevice->raw.id;
        }
        //* Without a device id the sound follows the default output, even when it changes later on

        auto result = MA_ERROR;
#if defined(__linux__)
        const auto chosenDevice = Globals::gSettings.playbackDevice;
        ma_device_id chosenId{};
        if (!playbackDevice && !chosenDevice.empty() && chosenDevice.size() < sizeof(chosenId.pulse))
        {
            std::copy(chosenDevice.begin(), chosenDevice.end(), chosenId.pulse);
            config.playback.pDeviceID = &chosenId;
            //* miniaudio opens unknown devices without an error and then stays silent
            if (outputExists(chosenId))
            {
                result = ma_device_init(nullptr, &config, device);
            }
            if (result != MA_SUCCESS)
            {
                Fancy::fancy.logTime().warning()
                    << "Output " << chosenDevice << " is not available, using the default one" << std::endl;
                config.playback.pDeviceID = nullptr;
            }
        }
#endif
        if (result != MA_SUCCESS)
        {
            result = ma_device_init(nullptr, &config, device);
        }
        if (result != MA_SUCCESS)
        {
            Fancy::fancy.logTime().failure() << "Failed to create device" << std::endl;
            ma_decoder_uninit(decoder);
            delete decoder;
            delete device;

            return std::nullopt;
        }

        pSound->id = static_cast<std::uint32_t>(++id);
        pSound->sound = sound;
        pSound->length = length_in_pcm_frames;
        pSound->sampleRate = config.sampleRate;
        {
            std::lock_guard lock(devicesMutex);
            pSound->playbackDevice = playbackDevice ? *playbackDevice : defaultPlayback;
        }
        pSound->playbackDevice.isDefault = !playbackDevice;
        pSound->lengthInMs = static_cast<std::uint64_t>(static_cast<double>(pSound->length) /
                                                        static_cast<double>(config.sampleRate) * 1000);
        pSound->raw.device = device;
        pSound->raw.decoder = decoder;
        applyVolume(*pSound);

        if (ma_device_start(device) != MA_SUCCESS)
        {
            ma_device_uninit(device);
            ma_decoder_uninit(decoder);

            delete device;
            delete decoder;

            Fancy::fancy.logTime().warning() << "Failed to play sound " << sound.path << std::endl;

            return std::nullopt;
        }

        playingSounds->emplace(pSound->id, pSound);
        return *pSound;
    }
    void Audio::release(PlayingSound &sound)
    {
        auto *device = sound.raw.device.exchange(nullptr);
        if (device)
        {
            //* Only stopping wakes the audio thread, without it a dead sound server would block us forever
            ma_device_stop(device);
            ma_device_uninit(device);
            delete device;
        }
        auto *decoder = sound.raw.decoder.exchange(nullptr);
        if (decoder)
        {
            ma_decoder_uninit(decoder);
            delete decoder;
        }
    }
    void Audio::applyVolume(PlayingSound &playing)
    {
        const auto &sound = playing.sound;
        const auto volume = playing.playbackDevice.isDefault ? sound.localVolume.value_or(Globals::gSettings.localVolume)
                                                             : sound.remoteVolume.value_or(Globals::gSettings.remoteVolume);

        if (auto *device = playing.raw.device.load(); device)
        {
            ma_device_set_master_volume(device, static_cast<float>(volume) / 100.f);
        }
    }
    void Audio::updateVolumes(const std::optional<Sound> &changed)
    {
        auto scoped = playingSounds.scoped();
        for (auto &[id, playing] : *scoped)
        {
            if (changed && playing->sound.id == changed->id)
            {
                playing->sound.localVolume = changed->localVolume;
                playing->sound.remoteVolume = changed->remoteVolume;
            }
            applyVolume(*playing);
        }
    }
    void Audio::stopAll()
    {
        auto scoped = playingSounds.scoped();
        while (!scoped->empty())
        {
            auto &sound = scoped->begin()->second;
            release(*sound);

            scoped->erase(sound->id);
        }
    }
    bool Audio::stop(const std::uint32_t &soundId)
    {
        auto scoped = playingSounds.scoped();
        if (scoped->find(soundId) != scoped->end())
        {
            auto &sound = scoped->at(soundId);
            release(*sound);

            scoped->erase(sound->id);
            return true;
        }

        Fancy::fancy.logTime().warning() << "Failed to stop sound with id " << soundId << ", sound does not exist"
                                         << std::endl;
        return false;
    }
    std::optional<PlayingSound> Audio::pause(const std::uint32_t &soundId)
    {
        auto scoped = playingSounds.scoped();
        if (scoped->find(soundId) != scoped->end())
        {
            auto &sound = scoped->at(soundId);

            if (!sound->paused)
            {
                if (ma_device_get_state(sound->raw.device) == ma_device_state_started)
                {
                    ma_device_stop(sound->raw.device);
                }
                sound->paused = true;
            }

            return *sound;
        }

        Fancy::fancy.logTime().warning() << "Failed to pause sound with id " << soundId << ", sound does not exist"
                                         << std::endl;
        return std::nullopt;
    }
    std::optional<PlayingSound> Audio::repeat(const std::uint32_t &soundId, bool shouldRepeat)
    {
        auto scoped = playingSounds.scoped();
        if (scoped->find(soundId) != scoped->end())
        {
            auto &sound = scoped->at(soundId);
            sound->repeat = shouldRepeat;

            return *sound;
        }

        Fancy::fancy.logTime().warning() << "Failed to set repeat for sound with id " << soundId
                                         << ", sound does not exist" << std::endl;
        return std::nullopt;
    }
    std::optional<PlayingSound> Audio::resume(const std::uint32_t &soundId)
    {
        auto scoped = playingSounds.scoped();
        if (scoped->find(soundId) != scoped->end())
        {
            auto &sound = scoped->at(soundId);

            if (sound->paused)
            {
                if (ma_device_get_state(sound->raw.device) == ma_device_state_stopped)
                {
                    ma_device_start(sound->raw.device);
                }
                sound->paused = false;
            }

            return *sound;
        }

        Fancy::fancy.logTime().warning() << "Failed to resume sound with id " << soundId << ", sound does not exist "
                                         << std::endl;
        return std::nullopt;
    }
    void Audio::onFinished(PlayingSound sound)
    {
        auto scoped = playingSounds.scoped();
        if (scoped->find(sound.id) != scoped->end())
        {
            release(*scoped->at(sound.id));
            sound.raw.device = nullptr;
            sound.raw.decoder = nullptr;

            Globals::gGui->onSoundFinished(sound);
            scoped->erase(sound.id);
        }
        else
        {
            Fancy::fancy.logTime().warning() << "Sound finished but is not playing" << std::endl;
        }
    }
    void Audio::onSoundProgressed(PlayingSound *sound, std::uint64_t frames)
    {
        sound->readFrames += frames;
        sound->buffer += frames;

        if (sound->length == 0)
        {
            return;
        }

        if (sound->buffer >= (sound->sampleRate / 5)) //* time and seek bar move 5 times a second
        {
            sound->readInMs = static_cast<std::uint64_t>(
                (static_cast<double>(sound->readFrames) / static_cast<double>(sound->length)) *
                static_cast<double>(sound->lengthInMs));

            Globals::gGui->onSoundProgressed(*sound);

            sound->buffer = 0;
        }
    }
    void Audio::onSoundSeeked(PlayingSound *sound, std::uint64_t frame)
    {
        sound->readFrames = frame;
        sound->readInMs = static_cast<std::uint64_t>((static_cast<double>(frame) / static_cast<double>(sound->length)) *
                                                     static_cast<double>(sound->lengthInMs));
    }
    std::optional<PlayingSound> Audio::seek(const std::uint32_t &soundId, std::uint64_t position)
    {
        auto scoped = playingSounds.scoped();
        if (scoped->find(soundId) != scoped->end())
        {
            auto &sound = scoped->at(soundId);
            sound->seekTo =
                static_cast<std::uint64_t>((static_cast<double>(position) / static_cast<double>(sound->lengthInMs)) *
                                           static_cast<double>(sound->length));
            sound->shouldSeek = true;

            //* Stored on the playing sound too: a paused one would show the old position again when resumed
            sound->readFrames = sound->seekTo.load();
            sound->readInMs = static_cast<std::uint64_t>(
                (static_cast<double>(sound->readFrames) / static_cast<double>(sound->length)) *
                static_cast<double>(sound->lengthInMs));

            return *sound;
        }

        Fancy::fancy.logTime().warning() << "Failed to seek sound with id " << soundId << ", sound does not exist"
                                         << std::endl;
        return std::nullopt;
    }
    void Audio::data_callback(ma_device *device, void *output, [[maybe_unused]] const void *input,
                              std::uint32_t frameCount)
    {
        auto *sound = reinterpret_cast<PlayingSound *>(device->pUserData);
        if (!sound)
        {
            return;
        }

        if (!sound->raw.decoder)
        {
            return;
        }

        //* Jump before reading, so the new position is heard in this buffer and not in the next one
        //* Cleared before reading the target, so a second jump made in the meantime is not lost
        if (sound->shouldSeek.exchange(false))
        {
            const std::uint64_t target = sound->seekTo;
            ma_decoder_seek_to_pcm_frame(sound->raw.decoder, target);
            Globals::gAudio.onSoundSeeked(sound, target);
        }

        ma_uint64 readFrames{};
        ma_decoder_read_pcm_frames(sound->raw.decoder, output, frameCount, &readFrames);
        if (sound->playbackDevice.isDefault && readFrames > 0)
        {
            Globals::gAudio.onSoundProgressed(sound, readFrames);
        }

        if (readFrames <= 0)
        {
            if (sound->repeat)
            {
                ma_decoder_seek_to_pcm_frame(sound->raw.decoder, 0);
                Globals::gAudio.onSoundSeeked(sound, 0);
            }
            else
            {
                Globals::gQueue.push_unique(reinterpret_cast<std::uintptr_t>(device),
                                            [sound = *sound] { Globals::gAudio.onFinished(sound); });
            }
        }
    }
    std::vector<AudioDevice> Audio::getAudioDevices()
    {
        ma_context context;

        if (ma_context_init(nullptr, 0, nullptr, &context) != MA_SUCCESS)
        {
            Fancy::fancy.logTime().failure() << "Failed to initialize context" << std::endl;
            return {};
        }

        ma_device_info *pPlayBackDeviceInfos{};
        ma_uint32 deviceCount{};

        ma_result result = ma_context_get_devices(&context, &pPlayBackDeviceInfos, &deviceCount, nullptr, nullptr);
        if (result != MA_SUCCESS)
        {
            Fancy::fancy.logTime().failure() << "Failed to get playback devices!" << std::endl;
            ma_context_uninit(&context);
            return {};
        }

        std::vector<AudioDevice> playBackDevices;
        for (unsigned int i = 0; deviceCount > i; i++)
        {
            auto &rawDevice = pPlayBackDeviceInfos[i];

            AudioDevice device;
            device.raw = rawDevice;
            device.name = rawDevice.name;
            device.isDefault = rawDevice.isDefault;

            playBackDevices.emplace_back(device);
        }

        ma_context_uninit(&context);

        /* Só abre um dispositivo de verdade (lento) se o sistema de som não disser qual é o padrão */
        if (std::none_of(playBackDevices.begin(), playBackDevices.end(), [](const auto &item) { return item.isDefault; }))
        {
            ma_device device;
            ma_device_config deviceConfig = ma_device_config_init(ma_device_type_playback);
            if (ma_device_init(nullptr, &deviceConfig, &device) == MA_SUCCESS)
            {
                for (auto &item : playBackDevices)
                {
                    item.isDefault = item.name == device.playback.name;
                }
                ma_device_uninit(&device);
            }
        }

        for (auto it = playBackDevices.begin(); it != playBackDevices.end(); it++)
        {
            if (it->name.find("VB-Audio") != std::string::npos)
            {
                if (it != playBackDevices.begin())
                {
                    std::iter_swap(playBackDevices.begin(), it);
                }
            }
        }

        return playBackDevices;
    }
#if defined(_WIN32)
    std::optional<AudioDevice> Audio::getAudioDevice(const std::string &name)
    {
        for (const auto &device : getAudioDevices())
        {
            if (device.name == name)
            {
                return device;
            }
        }
        return std::nullopt;
    }
#endif
    std::vector<PlayingSound> Audio::getPlayingSounds()
    {
        auto scoped = playingSounds.scoped();

        std::vector<PlayingSound> rtn;
        for (const auto &sound : *scoped)
        {
            rtn.emplace_back(*sound.second);
        }

        return rtn;
    }
    PlayingSound::PlayingSound(const PlayingSound &other)
    {
        if (&other == this)
        {
            return;
        }

        length = other.length;
        lengthInMs = other.lengthInMs;
        readFrames = other.readFrames;
        sampleRate = other.sampleRate;

        id = other.id;
        sound = other.sound;
        buffer = other.buffer;

        seekTo.store(other.seekTo);
        paused.store(other.paused);
        repeat.store(other.repeat);
        readInMs.store(other.readInMs);
        shouldSeek.store(other.shouldSeek);

        raw.device.store(other.raw.device);
        raw.decoder.store(other.raw.decoder);
        playbackDevice = other.playbackDevice;
    }
    PlayingSound &PlayingSound::operator=(const PlayingSound &other)
    {
        if (&other == this)
        {
            return *this;
        }

        length = other.length;
        lengthInMs = other.lengthInMs;
        readFrames = other.readFrames;
        sampleRate = other.sampleRate;

        id = other.id;
        sound = other.sound;
        buffer = other.buffer;

        seekTo.store(other.seekTo);
        paused.store(other.paused);
        repeat.store(other.repeat);
        readInMs.store(other.readInMs);
        shouldSeek.store(other.shouldSeek);

        raw.device.store(other.raw.device);
        raw.decoder.store(other.raw.decoder);
        playbackDevice = other.playbackDevice;

        return *this;
    }
} // namespace Soundux::Objects