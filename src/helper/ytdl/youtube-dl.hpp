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
            std::once_flag checked;

          public:
            void setup();
            void check();
            void destroy();
            void killDownload();
            bool available();
            bool download(const std::string &);
            std::optional<nlohmann::json> getInfo(const std::string &);
        };
    } // namespace Objects
} // namespace Soundux