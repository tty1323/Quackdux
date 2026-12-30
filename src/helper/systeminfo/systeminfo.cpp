#include "systeminfo.hpp"
#include <core/global/globals.hpp>
#include <helper/json/bindings.hpp>

std::string SystemInfo::getSettingsInfo()
{
    auto settingsJson = nlohmann::json(Soundux::Globals::gSettings);

    std::string rtn;
    //* The icons of the picked apps are long base64 texts
    for (auto &output : settingsJson["outputs"])
    {
        if (output.is_object())
        {
            output.erase("appIcon");
        }
    }

    for (const auto &item : settingsJson.items())
    {
        rtn += item.key() + ": " + item.value().dump() + "\n";
    }

    return rtn;
}

std::string SystemInfo::getSummary()
{
    return getSystemInfo() + "@app=" + SOUNDUX_VERSION + "\n\n@settings=\n" + getSettingsInfo();
}