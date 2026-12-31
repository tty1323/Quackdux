#include "youtube-dl.hpp"
#include <core/global/globals.hpp>
#include <algorithm>
#include <chrono>
#include <fancy.hpp>
#include <filesystem>
#include <helper/misc/misc.hpp>
#include <optional>

namespace Soundux::Objects
{
    const std::regex YoutubeDl::urlRegex(
        R"(https?:\/\/(www\.)?[-a-zA-Z0-9@:%._\+~#=]{1,256}\.[a-zA-Z0-9()]{1,6}\b([-a-zA-Z0-9()@:%_\+.~#?&\/\/=]*))");

    /* Perguntar a versão ao yt-dlp leva uns 250 ms: roda em paralelo à abertura, e quem precisar espera */
    void YoutubeDl::setup()
    {
        std::call_once(checked, [this] { check(); });
    }
    void YoutubeDl::check()
    {
        const auto works = [](const std::vector<std::string> &command) {
            TinyProcessLib::Process process(
                command, "", [](const char *, std::size_t) {}, [](const char *, std::size_t) {});
            return process.get_exit_status() == 0;
        };

        for (const auto *candidate : {"yt-dlp", "youtube-dl"})
        {
            if (works({"/usr/bin/env", candidate, "--version"}))
            {
                binary = candidate;
                break;
            }
        }

        isAvailable = !binary.empty() && works({"/usr/bin/env", "ffmpeg", "-version"});
        if (isAvailable)
        {
            Fancy::fancy.logTime().message() << "Downloader: " << binary << std::endl;
        }
        else
        {
            Fancy::fancy.logTime().warning() << "yt-dlp or ffmpeg is not available!" << std::endl;
        }
    }
    std::optional<nlohmann::json> YoutubeDl::getInfo(const std::string &url)
    {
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
            std::vector<std::string>{"/usr/bin/env", binary, "--no-playlist", "--no-warnings", "-j", "--", url}, "",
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
    /* O nome vira parte do caminho e do modelo do yt-dlp: sem barras, sem ponto na frente e com o % dobrado */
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
    /* Um nome escolhido que já existe ganha um número, para não pular o download nem apagar o som antigo */
    static std::string freeName(const std::string &folder, const std::string &name)
    {
        const auto taken = [&](const std::string &candidate) {
            for (const auto *extension : {".mp3", ".opus", ".m4a", ".ogg", ".wav", ".flac", ".aac", ".mp4", ".webm"})
            {
                std::error_code error;
                if (std::filesystem::exists(std::filesystem::u8path(folder) / std::filesystem::u8path(candidate + extension),
                                            error))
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
                static const std::regex progressRegex(R"(([0-9.,]+)%.*(ETA (.+)))");

                std::smatch match;
                //* yt-dlp is done downloading and is converting: the UI says so at 100%
                if (data.find("[ExtractAudio]") != std::string::npos)
                {
                    Globals::gGui->onDownloadProgressed(100, "");
                    return;
                }
                if (std::regex_search(data, match, progressRegex))
                {
                    if (match[1].matched && match[3].matched)
                    {
                        Globals::gGui->onDownloadProgressed(std::stof(match[1]), match[3]);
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
    bool YoutubeDl::download(const std::string &url, const DownloadOptions &options)
    {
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
        const auto mp3 = options.format != "original";
        const auto normalize = mp3 && options.normalize;
        const auto volume = std::clamp(options.volume, 100, 300);

        auto name = cleanName(options.name);
        for (std::size_t i = 0; (i = name.find('%', i)) != std::string::npos; i += 2)
        {
            name.insert(i, "%");
        }
        if (name.empty())
        {
            name = "%(title).140B";
        }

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

        std::vector<std::string> command{"/usr/bin/env",   binary,
                                         "--no-playlist",  "--newline",
                                         "--no-mtime",     "--concurrent-fragments",
                                         "4",              "--extract-audio",
                                         "--audio-format", mp3 ? "mp3" : "best"};
        if (mp3)
        {
            command.insert(command.end(), {"--audio-quality", "0"});
        }
        command.insert(command.end(), {"-P", work.u8string(), "-o", name + ".%(ext)s", "--", url});

        Fancy::fancy.logTime().success() << "Started download of " >> url << std::endl;
        auto success = !error && run(command, ticket);

        std::filesystem::path file;
        if (success)
        {
            for (std::filesystem::directory_iterator it(work, error), last; !error && it != last; it.increment(error))
            {
                file = it->path();
            }
            success = !file.empty();
        }

        if (success && (normalize || volume > 100 || !start.empty() || !end.empty()))
        {
            const auto result = work / (".pronto" + file.extension().u8string());
            std::vector<std::string> edit{"/usr/bin/env", "ffmpeg", "-y", "-loglevel", "error"};
            if (!start.empty())
            {
                edit.insert(edit.end(), {"-ss", start});
            }
            if (!end.empty())
            {
                edit.insert(edit.end(), {"-to", end});
            }
            edit.insert(edit.end(), {"-i", file.u8string()});
            std::string filters;
            if (normalize)
            {
                filters = "loudnorm=I=-16:TP=-1.5";
            }
            if (volume > 100)
            {
                //* The limiter keeps the peaks from distorting, and `level=0` stops it from raising them again
                filters += (filters.empty() ? "" : ",") + std::string("volume=") + std::to_string(volume) +
                           "/100,alimiter=limit=0.95:level=0";
            }
            edit.emplace_back("-vn");
            if (filters.empty())
            {
                edit.insert(edit.end(), {"-c", "copy"});
            }
            else
            {
                edit.insert(edit.end(), {"-af", filters, "-ar", "48000"});
                if (file.extension() == ".mp3")
                {
                    edit.insert(edit.end(), {"-q:a", "0"});
                }
                else
                {
                    edit.insert(edit.end(), {"-b:a", "192k"});
                }
            }
            edit.emplace_back(result.u8string());

            Globals::gGui->onDownloadProgressed(100, "");
            success = run(edit, ticket);
            if (success)
            {
                std::filesystem::rename(result, file, error);
                success = !error;
            }
        }

        if (success)
        {
            const auto title = freeName(currentTab->path, file.stem().u8string());
            std::filesystem::rename(file, folder / std::filesystem::u8path(title + file.extension().u8string()), error);
            success = !error;
        }
        std::filesystem::remove_all(work, error);
        return success;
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
    }
    bool YoutubeDl::available()
    {
        setup();
        return isAvailable;
    }
} // namespace Soundux::Objects