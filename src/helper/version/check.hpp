#pragma once
#include <optional>
#include <string>

namespace Soundux
{
    namespace Objects
    {
        struct VersionStatus
        {
            std::string current;
            std::string latest;
            bool outdated;
        };
    } // namespace Objects
} // namespace Soundux

class VersionCheck
{

  public:
    static std::optional<Soundux::Objects::VersionStatus> getStatus();
};