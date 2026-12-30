#if defined(__linux__)
#include "../systeminfo.hpp"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <helper/misc/misc.hpp>
#include <sys/utsname.h>

namespace
{
    //* Value of the first "key<separator>value" line
    std::string readValue(const std::filesystem::path &file, const std::string &key, char separator)
    {
        std::ifstream stream(file);
        for (std::string line; std::getline(stream, line);)
        {
            auto position = line.find(separator);
            if (line.rfind(key, 0) != 0 || position == std::string::npos)
            {
                continue;
            }
            auto begin = line.find_first_not_of(" \t\"", position + 1);
            auto end = line.find_last_not_of(" \t\"");
            return begin == std::string::npos ? "" : line.substr(begin, end - begin + 1);
        }
        return "";
    }
    std::string getGraphics()
    {
        std::error_code ec;
        std::string rtn;
        for (const auto &gpu : std::filesystem::directory_iterator("/proc/driver/nvidia/gpus", ec))
        {
            auto model = readValue(gpu.path() / "information", "Model", ':');
            rtn += (rtn.empty() || model.empty() ? "" : ", ") + model;
        }
        if (!rtn.empty())
        {
            std::string driver;
            std::ifstream version("/sys/module/nvidia/version");
            std::getline(version, driver);
            return rtn + (driver.empty() ? "" : " (driver " + driver + ")");
        }
        auto [devices, success] = Soundux::Helpers::getResult("lspci");
        for (const auto &line : devices)
        {
            if (line.find("VGA compatible") != std::string::npos || line.find("3D controller") != std::string::npos)
            {
                rtn += (rtn.empty() ? "" : ", ") + line.substr(line.find(": ") + 2);
            }
        }
        return rtn;
    }
} // namespace

std::string SystemInfo::getSystemInfo()
{
    std::string rtn;
    auto add = [&rtn](const std::string &key, const std::string &value) {
        if (!value.empty())
        {
            rtn += "@" + key + "=" + value + "\n";
        }
    };
    auto env = [](const char *name) {
        auto *value = std::getenv(name); // NOLINT
        return std::string(value ? value : "");
    };

    add("os", readValue("/etc/os-release", "PRETTY_NAME", '='));

    utsname kernel{};
    if (uname(&kernel) == 0)
    {
        add("kernel", kernel.release);
    }

    add("cpu", readValue("/proc/cpuinfo", "model name", ':'));
    add("gpu", getGraphics());

    if (auto memory = std::atof(readValue("/proc/meminfo", "MemTotal", ':').c_str()); memory > 0)
    {
        char text[32];
        std::snprintf(text, sizeof(text), "%.0f GB", memory / 1024 / 1024);
        add("ram", text);
    }

    add("desktop", env("XDG_CURRENT_DESKTOP"));
    add("session", env("XDG_SESSION_TYPE"));

    return rtn;
}
#endif
