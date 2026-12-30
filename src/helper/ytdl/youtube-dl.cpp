#include "youtube-dl.hpp"
#include <core/global/globals.hpp>
#include <fancy.hpp>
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
            if (json.find("thumbnails") != json.end())
            {
                j["thumbnails"] = json.at("thumbnails");
            }
            if (json.find("title") != json.end())
            {
                j["title"] = json.at("title");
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
    bool YoutubeDl::download(const std::string &url)
    {
        setup();
        if (!isAvailable)
        {
            Globals::gGui->onError(Enums::ErrorCode::YtdlNotFound);
            return false;
        }

        killDownload();

        if (!std::regex_match(url, urlRegex))
        {
            Fancy::fancy.logTime().warning() << "Bad url " >> url << std::endl;
            Globals::gGui->onError(Enums::ErrorCode::YtdlInvalidUrl);
            return false;
        }

        auto currentTab = Globals::gData.getTab(Globals::gSettings.selectedTab);

        if (currentTab)
        {
            std::unique_lock lock(downloadMutex);
            if (closing)
            {
                return false;
            }
            const auto download = std::make_shared<TinyProcessLib::Process>(
                std::vector<std::string>{"/usr/bin/env", binary, "--no-playlist", "--newline", "--extract-audio",
                                         "--audio-format", "mp3", "--audio-quality", "0", "--no-mtime", "-P",
                                         currentTab->path, "-o", "%(title).150B.%(ext)s", "--", url},
                                    "", [](const char *rawData, std::size_t dataLen) {
                                        std::string data(rawData, dataLen);
                                        static const std::regex progressRegex(R"(([0-9.,]+)%.*(ETA (.+)))");

                                        std::smatch match;
                                        if (std::regex_search(data, match, progressRegex))
                                        {
                                            if (match[1].matched && match[3].matched)
                                            {
                                                Globals::gGui->onDownloadProgressed(std::stof(match[1]), match[3]);
                                            }
                                        }
                                    });

            Fancy::fancy.logTime().success() << "Started download of " >> url << std::endl;
            currentDownload = download;
            processes.emplace(download);
            lock.unlock();

            //* Only this thread waits for the process, `killDownload` just asks it to stop
            const auto success = download->get_exit_status() == 0;

            lock.lock();
            if (currentDownload == download)
            {
                currentDownload.reset();
            }
            processes.erase(download);
            finished.notify_all();
            return success;
        }

        Globals::gGui->onError(Enums::ErrorCode::TabDoesNotExist);
        return false;
    }
    void YoutubeDl::killDownload()
    {
        std::lock_guard lock(downloadMutex);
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