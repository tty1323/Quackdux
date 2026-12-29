#pragma once
#include <core/objects/data.hpp>
#include <core/objects/settings.hpp>
#include <string>

namespace Soundux
{
    namespace Objects
    {
        struct Config
        {
            Data data;
            Settings settings;

            void save();
            static void save(const Data &data, const Settings &settings);
            void load();
            static const std::string path;
        };
    } // namespace Objects
} // namespace Soundux