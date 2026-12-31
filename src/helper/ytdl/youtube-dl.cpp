#include "youtube-dl.hpp"
#include <core/global/globals.hpp>
#include <algorithm>
#include <chrono>
#include <functional>
#include <vector>
#include <fancy.hpp>
#include <glib.h>
#include <filesystem>
#include <helper/audio/audio.hpp>
#include <helper/misc/misc.hpp>
#include <optional>
#include <set>
#include <sstream>

namespace Soundux::Objects
{
    const std::regex YoutubeDl::urlRegex(R"(https?://\S+)");

    //* A link copied from a chat often brings a space along
    static std::string trimmed(const std::string &text)
    {
        const auto from = text.find_first_not_of(" \t\r\n");
        return from == std::string::npos ? "" : text.substr(from, text.find_last_not_of(" \t\r\n") - from + 1);
    }
    //* The audio of the link being trimmed is kept here
    static std::filesystem::path trimFolder()
    {
        return Audio::cachePath("").parent_path() / "trim";
    }

    /* Perguntar a versão ao yt-dlp leva uns 250 ms: roda em paralelo à abertura, e quem precisar espera */
    void YoutubeDl::setup()
    {
        std::call_once(checked, [this] { check(); });
    }
    void YoutubeDl::check()
    {
        //* Looked up in PATH only: running "yt-dlp --version" on every start took half a second of CPU
        const auto installed = [](const char *name) {
            auto *path = g_find_program_in_path(name);
            const auto found = path != nullptr;
            g_free(path);
            return found;
        };

        //* Only yt-dlp: the old youtube-dl does not know the options used here
        if (installed("yt-dlp"))
        {
            binary = "yt-dlp";
        }

        isAvailable = !binary.empty() && installed("ffmpeg");
        if (isAvailable)
        {
            Fancy::fancy.logTime().message() << "Downloader: " << binary << std::endl;
        }
        else
        {
            Fancy::fancy.logTime().warning() << "yt-dlp or ffmpeg is not available!" << std::endl;
        }
    }
    std::optional<nlohmann::json> YoutubeDl::getInfo(const std::string &link)
    {
        const auto url = trimmed(link);
        setup();
        if (!isAvailable)
        {
            return std::nullopt;
        }

        if (!std::regex_match(url, urlRegex))
        {
            Fancy::fancy.logTime().warning() << "Bad url " >> url << std::endl;
            return std::nullopt;
        }

        std::string result;
        std::unique_lock lock(downloadMutex);
        if (closing)
        {
            return std::nullopt;
        }
        const auto process = std::make_shared<TinyProcessLib::Process>(
            std::vector<std::string>{"/usr/bin/env", binary, "--no-playlist", "--playlist-items", "1", "--no-warnings",
                                     "-j", "--", url}, "",
            [&](const char *data, std::size_t dataLen) { result.append(data, dataLen); });
        processes.emplace(process);
        lock.unlock();

        const auto success = process->get_exit_status() == 0;

        lock.lock();
        processes.erase(process);
        finished.notify_all();
        if (closing)
        {
            return std::nullopt;
        }
        lock.unlock();
        if (success)
        {
            auto json = nlohmann::json::parse(result, nullptr, false);
            if (json.is_discarded())
            {
                Fancy::fancy.logTime().warning() << "Failed to parse youtube-dl information" << std::endl;
                Globals::gGui->onError(Enums::ErrorCode::YtdlInvalidJson);
                return std::nullopt;
            }

            nlohmann::json j;
            if (json.find("thumbnail") != json.end())
            {
                j["thumbnail"] = json.at("thumbnail");
            }
            if (json.find("thumbnails") != json.end())
            {
                j["thumbnails"] = json.at("thumbnails");
            }
            if (json.find("title") != json.end())
            {
                j["title"] = json.at("title");
            }
            if (json.find("duration") != json.end())
            {
                j["duration"] = json.at("duration");
            }
            if (json.find("uploader") != json.end())
            {
                j["uploader"] = json.at("uploader");
            }

            return j;
        }

        Fancy::fancy.logTime().warning() << "Failed to get info from youtube-dl" << std::endl;
        Globals::gGui->onError(Enums::ErrorCode::YtdlInformationUnknown);
        return std::nullopt;
    }
    /* O nome vira o nome do arquivo: sem barras, sem caracteres de controle e sem ponto na frente */
    static std::string cleanName(const std::string &name)
    {
        std::string clean;
        for (const auto c : name)
        {
            if (static_cast<unsigned char>(c) >= 32 && c != '/' && c != '\\')
            {
                clean += c;
            }
        }
        clean.erase(0, clean.find_first_not_of(" ."));
        if (clean.size() > 150)
        {
            std::size_t cut = 150;
            while (cut > 0 && (static_cast<unsigned char>(clean[cut]) & 0xC0) == 0x80)
            {
                cut--;
            }
            clean.resize(cut);
        }
        clean.erase(clean.find_last_not_of(' ') + 1);
        return clean;
    }
    /* "1:30" vira 90. O ffmpeg recusa "90:00" e "1:75", que a tela aceita, então o trecho vai para ele em segundos */
    static double toSeconds(const std::string &time)
    {
        double total = 0;
        std::istringstream parts(time);
        for (std::string part; std::getline(parts, part, ':');)
        {
            double value = 0;
            std::istringstream number(part);
            number.imbue(std::locale::classic());
            number >> value;
            total = total * 60 + value;
        }
        return total;
    }
    /* Um nome escolhido que já existe ganha um número, para não pular o download nem apagar o som antigo */
    static std::string freeName(const std::string &folder, const std::string &name)
    {
        const auto taken = [&](const std::string &candidate) {
            for (const auto *extension :
                 {".mp3", ".opus", ".m4a", ".ogg", ".oga", ".wav", ".flac", ".aac", ".wma", ".mp4", ".webm", ".mkv"})
            {
                std::error_code error;
                //* symlink_status also sees a link whose target is on a drive that isn't mounted
                const auto path = std::filesystem::u8path(folder) / std::filesystem::u8path(candidate + extension);
                if (std::filesystem::exists(std::filesystem::symlink_status(path, error)))
                {
                    return true;
                }
            }
            return false;
        };
        auto candidate = name;
        for (int i = 2; taken(candidate); i++)
        {
            candidate = name + " (" + std::to_string(i) + ")";
        }
        return candidate;
    }
    bool YoutubeDl::run(const std::vector<std::string> &command, std::uint64_t ticket)
    {
        std::unique_lock lock(downloadMutex);
        //* Cancelled between the download and the editing step: nothing else may start
        if (closing || ticket != cancelled)
        {
            return false;
        }
        const auto process = std::make_shared<TinyProcessLib::Process>(
            command, "", [](const char *rawData, std::size_t dataLen) {
                std::string data(rawData, dataLen);
                static const std::regex progressRegex(R"(\[download\]\s+(\d+(?:\.\d+)?)%.*(ETA (.+)))");

                std::smatch match;
                //* yt-dlp is done downloading and is converting: the UI says so at 100%
                if (data.find("[ExtractAudio]") != std::string::npos || data.find("[Merger]") != std::string::npos)
                {
                    Globals::gGui->onDownloadProgressed(100, "");
                    return;
                }
                if (std::regex_search(data, match, progressRegex))
                {
                    if (match[1].matched && match[3].matched)
                    {
                        Globals::gGui->onDownloadProgressed(static_cast<float>(toSeconds(match[1])), match[3]);
                    }
                }
            });
        currentDownload = process;
        processes.emplace(process);
        lock.unlock();

        //* Only this thread waits for the process, `killDownload` just asks it to stop
        const auto success = process->get_exit_status() == 0;

        lock.lock();
        if (currentDownload == process)
        {
            currentDownload.reset();
        }
        processes.erase(process);
        finished.notify_all();
        return success;
    }
    bool YoutubeDl::download(const std::string &link, const DownloadOptions &options)
    {
        const auto url = trimmed(link);
        setup();
        if (!isAvailable)
        {
            Globals::gGui->onError(Enums::ErrorCode::YtdlNotFound);
            return false;
        }

        killDownload();
        std::uint64_t ticket = 0;
        {
            std::lock_guard lock(downloadMutex);
            ticket = cancelled;
        }

        if (!std::regex_match(url, urlRegex))
        {
            Fancy::fancy.logTime().warning() << "Bad url " >> url << std::endl;
            Globals::gGui->onError(Enums::ErrorCode::YtdlInvalidUrl);
            return false;
        }

        auto currentTab = Globals::gData.getTab(Globals::gSettings.selectedTab);
        if (!currentTab)
        {
            Globals::gGui->onError(Enums::ErrorCode::TabDoesNotExist);
            return false;
        }

        static const std::regex timeRegex(R"((\d{1,4}:){0,2}\d{1,5}(\.\d+)?)");
        const auto start = std::regex_match(options.start, timeRegex) ? options.start : "";
        const auto end = std::regex_match(options.end, timeRegex) ? options.end : "";
        //* "original" keeps what the site sends, "video" keeps the picture, the others are audio formats
        static const std::set<std::string> formats = {"original", "opus", "m4a", "flac", "mp3", "video"};
        const auto format = formats.count(options.format) ? options.format : "original";
        const auto video = format == "video";
        const auto target = video || format == "original" ? "" : "." + format;
        //* With a cut, ffmpeg encodes once from the source instead of converting twice
        const auto edit = !start.empty() || !end.empty();

        //* A chosen name is only applied at the end: in yt-dlp's -o, "$HOME", "~" and "%" would be expanded
        const auto chosen = cleanName(options.name);
        const auto *name = chosen.empty() ? "%(title).140B" : "audio";

        /* Baixa numa pasta escondida e só o arquivo pronto vai para a aba: nada é sobrescrito. O corte é feito
           depois, no computador, porque o YouTube derruba o ffmpeg quando ele pede só um pedaço */
        const auto folder = std::filesystem::u8path(currentTab->path);
        const auto work =
            folder / (".quackdux-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        std::error_code error;
        //* Left behind if the app was closed in the middle of a download
        for (std::filesystem::directory_iterator it(folder, error), last; !error && it != last; it.increment(error))
        {
            const auto leftover = it->path().filename().u8string();
            std::error_code ignored;
            if (leftover.rfind(".quackdux-", 0) == 0 && leftover.find_first_not_of("0123456789", 10) == std::string::npos &&
                it->is_directory(ignored))
            {
                std::filesystem::remove_all(it->path(), ignored);
            }
        }
        std::filesystem::create_directory(work, error);

        std::vector<std::string> command{"/usr/bin/env", binary,     "--no-playlist",          "--playlist-items",       "1",
                                         "--newline",
                                         "--no-mtime",   "--concurrent-fragments", "4"};
        if (video)
        {
            //* Up to 1080p, preferring what goes into an mp4 without converting
            command.insert(command.end(), {"-S", "res:1080,ext:mp4:m4a", "--merge-output-format", "mp4",
                                           "--remux-video", "mov>mp4/m4v>mp4/flv>mp4/avi>mp4/ts>mp4/3gp>mp4"});
        }
        else
        {
            command.insert(command.end(),
                           {"--extract-audio", "--audio-format", edit || target.empty() ? "best" : format,
                            "--audio-quality", "0"});
            if (format == "m4a" || format == "opus")
            {
                //* A source already in this format is copied as it is
                command.insert(command.end(), {"-f", format == "m4a" ? "ba[ext=m4a]/ba/b" : "ba[acodec=opus]/ba/b"});
            }
        }
        command.insert(command.end(), {"-P", work.u8string(), "-o", std::string(name) + ".%(ext)s", "--", url});

        Fancy::fancy.logTime().success() << "Started download of " >> url << std::endl;
        auto success = !error && run(command, ticket);

        std::filesystem::path file;
        if (success)
        {
            std::uintmax_t biggest = 0;
            for (std::filesystem::directory_iterator it(work, error), last; !error && it != last; it.increment(error))
            {
                auto extension = it->path().extension().u8string();
                std::transform(extension.begin(), extension.end(), extension.begin(),
                               [](unsigned char c) { return std::tolower(c); });
                std::error_code ignored;
                const auto size = it->file_size(ignored);
                if (!ignored && Audio::isSupported(extension) && size >= biggest)
                {
                    biggest = size;
                    file = it->path();
                }
            }
            success = !file.empty();
        }

        if (success && !start.empty())
        {
            //* ffmpeg "succeeds" with an empty file when the cut starts after the end
            const auto length = Audio::getDuration(file.u8string());
            success = length == 0 || toSeconds(start) * 1000 < static_cast<double>(length);
        }

        if (success && edit)
        {
            const std::string extension = video ? ".mp4" : target.empty() ? file.extension().u8string() : target;
            const auto result = work / (".pronto" + extension);
            std::vector<std::string> command{"/usr/bin/env", "ffmpeg", "-y", "-loglevel", "error"};
            //* The decimal point must not follow the system locale
            const auto seconds = [](const std::string &time) {
                std::ostringstream text;
                text.imbue(std::locale::classic());
                text << std::fixed << toSeconds(time);
                return text.str();
            };
            if (!start.empty())
            {
                command.insert(command.end(), {"-ss", seconds(start)});
            }
            if (!end.empty())
            {
                command.insert(command.end(), {"-to", seconds(end)});
            }
            command.insert(command.end(), {"-i", file.u8string()});
            if (!video)
            {
                command.emplace_back("-vn");
                //* A copied FLAC keeps the old length in its header, encoding it again loses nothing
                if (extension == file.extension().u8string() && extension != ".flac")
                {
                    command.insert(command.end(), {"-c", "copy"});
                }
                else if (extension == ".mp3")
                {
                    command.insert(command.end(), {"-q:a", "0"});
                }
                else if (extension != ".flac")
                {
                    command.insert(command.end(), {"-b:a", extension == ".opus" ? "160k" : "192k"});
                }
            }
            Globals::gGui->onDownloadProgressed(100, "");
            if (video)
            {
                //* Copying would cut only at keyframes. Fedora's ffmpeg has no libx264, so there are two spares
                const std::vector<std::vector<std::string>> encoders = {
                    {"libx264", "-preset", "veryfast", "-crf", "20"}, {"libopenh264", "-b:v", "5M"}, {"mpeg4", "-q:v", "3"}};
                success = false;
                for (auto encoder = encoders.begin(); !success && encoder != encoders.end(); ++encoder)
                {
                    auto attempt = command;
                    attempt.emplace_back("-c:v");
                    attempt.insert(attempt.end(), encoder->begin(), encoder->end());
                    attempt.insert(attempt.end(), {"-c:a", "aac", result.u8string()});
                    success = run(attempt, ticket);
                }
            }
            else
            {
                command.emplace_back(result.u8string());
                success = run(command, ticket);
            }
            if (success)
            {
                const auto edited = work / std::filesystem::u8path(file.stem().u8string() + extension);
                std::filesystem::remove(file, error);
                std::filesystem::rename(result, edited, error);
                file = edited;
                success = !error;
            }
        }

        if (success)
        {
            const auto title = freeName(currentTab->path, chosen.empty() ? file.stem().u8string() : chosen);
            const auto added = folder / std::filesystem::u8path(title + file.extension().u8string());

            //* Opus, m4a and video are converted now, so the first click does not freeze. Cancel still works here
            const auto converted = work / ".cache.flac";
            auto convert = Audio::needsConversion(added.u8string());
            if (convert)
            {
                Globals::gGui->onDownloadProgressed(100, "");
                convert = run(Audio::conversionCommand(file.u8string(), converted.u8string()), ticket);
                std::lock_guard lock(downloadMutex);
                success = !closing && ticket == cancelled;
            }

            if (success)
            {
                std::filesystem::rename(file, added, error);
                success = !error;
            }
            if (success && convert)
            {
                //* The cache may be on another disk, so it is copied and only then given its real name
                std::error_code ignored;
                const auto cached = Audio::cachePath(added.u8string());
                const auto partial = cached.u8string() + ".download";
                std::filesystem::create_directories(cached.parent_path(), ignored);
                if (std::filesystem::copy_file(converted, partial, std::filesystem::copy_options::overwrite_existing,
                                               ignored))
                {
                    std::filesystem::rename(partial, cached, ignored);
                }
            }
        }
        std::filesystem::remove_all(work, error);
        return success;
    }
    std::optional<nlohmann::json> YoutubeDl::getWaveform(const std::string &link)
    {
        namespace fs = std::filesystem;
        const auto url = trimmed(link);
        setup();
        if (!isAvailable || !std::regex_match(url, urlRegex))
        {
            return std::nullopt;
        }

        //* Stopping the previous one, taking a number and preparing the folder happen in one step
        const auto folder = trimFolder();
        std::error_code error;
        std::uint64_t ticket = 0;
        {
            std::lock_guard lock(downloadMutex);
            dropWaveform();
            if (closing)
            {
                return std::nullopt;
            }
            ticket = waveTicket;
            fs::create_directories(folder, error);
        }
        const auto base = std::to_string(ticket);

        //* A cancelled or failed download leaves partial files behind, which can be large
        const auto failed = [&]() -> std::optional<nlohmann::json> {
            std::error_code ignored;
            std::vector<fs::path> leftovers;
            for (fs::directory_iterator it(folder, ignored), last; !ignored && it != last; it.increment(ignored))
            {
                if (it->path().filename().string().rfind(base + ".", 0) == 0)
                {
                    leftovers.push_back(it->path());
                }
            }
            for (const auto &leftover : leftovers)
            {
                fs::remove(leftover, ignored);
            }
            return std::nullopt;
        };

        const auto exec = [&](const std::vector<std::string> &command,
                              const std::function<void(const char *, std::size_t)> &output) {
            std::unique_lock lock(downloadMutex);
            if (closing || ticket != waveTicket)
            {
                return false;
            }
            const auto process = std::make_shared<TinyProcessLib::Process>(command, "", output);
            waveProcess = process;
            processes.emplace(process);
            lock.unlock();

            const auto success = process->get_exit_status() == 0;

            lock.lock();
            if (waveProcess == process)
            {
                waveProcess.reset();
            }
            processes.erase(process);
            finished.notify_all();
            return success && ticket == waveTicket;
        };

        if (!exec({"/usr/bin/env", binary, "--no-playlist", "--playlist-items", "1", "--no-warnings", "-q",
                   "--match-filters", "!is_live", "-f", "wa*[abr>=40]/ba/b", "-o",
                   (folder / (base + ".%(ext)s")).string(), "--", url},
                  [](const char *, std::size_t) {}))
        {
            return failed();
        }

        fs::path file;
        for (const auto &entry : fs::directory_iterator(folder, error))
        {
            if (entry.path().stem() == base)
            {
                file = entry.path();
            }
        }
        if (file.empty())
        {
            return failed();
        }

        //* 8 kHz mono, keeping only the loudest sample of every 50 ms
        constexpr std::size_t window = 400;
        std::vector<int> loudest;
        std::size_t samples = 0;
        int peak = 0;
        std::string rest;
        if (!exec({"/usr/bin/env", "ffmpeg", "-nostdin", "-v", "error", "-i", file.string(), "-vn", "-ac", "1", "-ar",
                   "8000", "-f", "s16le", "-"},
                  [&](const char *data, std::size_t length) {
                      rest.append(data, length);
                      const auto usable = rest.size() & ~std::size_t(1);
                      for (std::size_t i = 0; i < usable; i += 2)
                      {
                          const auto sample = static_cast<std::int16_t>(static_cast<unsigned char>(rest[i]) |
                                                                        static_cast<unsigned char>(rest[i + 1]) << 8);
                          peak = std::max(peak, std::abs(static_cast<int>(sample)));
                          if (++samples % window == 0)
                          {
                              loudest.push_back(peak);
                              peak = 0;
                          }
                      }
                      rest.erase(0, usable);
                  }) ||
            samples == 0)
        {
            return failed();
        }
        if (samples % window != 0)
        {
            loudest.push_back(peak);
        }

        const auto bars = std::min<std::size_t>(600, loudest.size());
        const auto top = std::max(1, *std::max_element(loudest.begin(), loudest.end()));
        std::vector<int> peaks;
        for (std::size_t i = 0; i < bars; i++)
        {
            const auto from = i * loudest.size() / bars;
            const auto to = (i + 1) * loudest.size() / bars;
            peaks.push_back(*std::max_element(loudest.begin() + from, loudest.begin() + to) * 100 / top);
        }

        return nlohmann::json{
            {"peaks", peaks}, {"length", static_cast<double>(samples) / 8000}, {"file", file.string()}};
    }
    void YoutubeDl::dropWaveform()
    {
        waveTicket++;
        if (waveProcess)
        {
            waveProcess->kill(true);
        }
        std::error_code error;
        std::filesystem::remove_all(trimFolder(), error);
    }
    void YoutubeDl::stopWaveform()
    {
        std::lock_guard lock(downloadMutex);
        dropWaveform();
    }
    void YoutubeDl::killDownload()
    {
        std::lock_guard lock(downloadMutex);
        cancelled++;
        if (currentDownload)
        {
            currentDownload->kill(true); //* SIGINT can be ignored, depending on how we were started
            Fancy::fancy.logTime().message() << "Stopping download" << std::endl;
        }
    }
    void YoutubeDl::destroy()
    {
        std::unique_lock lock(downloadMutex);
        closing = true;
        for (const auto &process : processes)
        {
            process->kill(true);
        }
        finished.wait_for(lock, std::chrono::seconds(5), [this] { return processes.empty(); });
        std::error_code error;
        std::filesystem::remove_all(trimFolder(), error);
    }
    bool YoutubeDl::available()
    {
        setup();
        return isAvailable;
    }
} // namespace Soundux::Objects