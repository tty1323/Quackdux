#include "check.hpp"

std::optional<Soundux::Objects::VersionStatus> VersionCheck::getStatus()
{
    //* This fork is updated by hand, the upstream releases are older than this code
    return std::nullopt;
}
