#pragma once
#include <condition_variable>
#include <json.hpp>
#include <memory>
#include <mutex>
#include <optional>
#include <process.hpp>
#include <regex>
#include <set>
#include <string>

namespace Soundux
{
    namespace Objects
    {
        struct DownloadOptions
        {
            std::string format, name, start, end;
        };

        class YoutubeDl
        {
            std::string binary;
            bool isAvailable = false;
            static const std::regex urlRegex;
            std::mutex downloadMutex;
            std::condition_variable finished;
            std::shared_ptr<TinyProcessLib::Process> currentDownload;
            std::set<std::shared_ptr<TinyProcessLib::Process>> processes;
            bool closing = false;
            std::uint64_t cancelled = 0;
            std::once_flag checked;
            //* The waveform for trimming has its own cancel counter, so a download does not clash with it
            std::shared_ptr<TinyProcessLib::Process> waveProcess;
            std::uint64_t waveTicket = 0;
            void dropWaveform(); //* Needs downloadMutex

          public:
            void setup();
            void check();
            bool run(const std::vector<std::string> &, std::uint64_t);
            void destroy();
            void killDownload();
            bool available();
            bool download(const std::string &, const DownloadOptions &);
            std::optional<nlohmann::json> getInfo(const std::string &);
            std::optional<nlohmann::json> getWaveform(const std::string &);
            void stopWaveform();
        };
    } // namespace Objects
} // namespace Soundux