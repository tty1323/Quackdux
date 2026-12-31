#if defined(__linux__) && __has_include(<X11/Xlib.h>)
#include <X11/keysym.h>
#include <core/global/globals.hpp>
#include "../hotkeys.hpp"
#include <X11/X.h>
#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/extensions/XI2.h>
#include <X11/extensions/XInput2.h>
#include <X11/extensions/XTest.h>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <linux/input.h>
#include <map>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <cstdlib>
#include <fancy.hpp>
#include <thread>

using namespace std::chrono_literals;

namespace Soundux::Objects
{
    Display *display = nullptr;

    namespace
    {
        //* Reads the keyboards directly, X11 only sees keys while an X11 window is focused when running on Wayland.
        class EvdevReader
        {
            std::map<std::string, int> devices;

            static bool hasKeys(int fd)
            {
                unsigned char types[EV_MAX / 8 + 1] = {};
                return ioctl(fd, EVIOCGBIT(0, sizeof(types)), types) >= 0 && (types[EV_KEY / 8] & (1 << (EV_KEY % 8)));
            }

            //* Same numbering as X11 so that hotkeys which are already configured keep working
            static int toX11(int code)
            {
                switch (code)
                {
                case BTN_LEFT:
                    return 1;
                case BTN_MIDDLE:
                    return 2;
                case BTN_RIGHT:
                    return 3;
                case BTN_SIDE:
                    return 8;
                case BTN_EXTRA:
                    return 9;
                default:
                    return code < BTN_MISC ? code + 8 : 0;
                }
            }

          public:
            EvdevReader() = default;
            EvdevReader(const EvdevReader &) = delete;
            EvdevReader &operator=(const EvdevReader &) = delete;
            ~EvdevReader()
            {
                for (const auto &[path, fd] : devices)
                    close(fd);
            }

            bool scan()
            {
                std::error_code error;
                for (const auto &entry : std::filesystem::directory_iterator("/dev/input", error))
                {
                    const auto path = entry.path().string();
                    if (path.find("/event") == std::string::npos || devices.count(path))
                        continue;

                    const int fd = open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC); // NOLINT
                    if (fd < 0)
                        continue;

                    if (hasKeys(fd))
                        devices.emplace(path, fd);
                    else
                        close(fd);
                }
                return !devices.empty();
            }

            template <typename Down, typename Up> void read(int timeout, Down &&down, Up &&up)
            {
                std::vector<pollfd> fds;
                for (const auto &[path, fd] : devices)
                    fds.push_back({fd, POLLIN, 0});

                if (poll(fds.data(), fds.size(), timeout) <= 0)
                    return;

                for (const auto &item : fds)
                {
                    if (item.revents == 0)
                        continue;

                    input_event event{};
                    ssize_t size = 0;
                    while ((size = ::read(item.fd, &event, sizeof(event))) == sizeof(event))
                    {
                        const auto key = event.type == EV_KEY ? toX11(event.code) : 0;
                        if (key <= 1)
                            continue;
                        if (event.value == 1)
                            down(key);
                        else if (event.value == 0)
                            up(key);
                    }

                    if (size == 0 || (size < 0 && errno != EAGAIN && errno != EINTR))
                    {
                        for (auto it = devices.begin(); it != devices.end(); ++it)
                        {
                            if (it->second == item.fd)
                            {
                                close(it->second);
                                devices.erase(it);
                                break;
                            }
                        }
                    }
                }
            }
        };
    } // namespace

    void Hotkeys::listen()
    {
        auto *displayenv = std::getenv("DISPLAY"); // NOLINT
        auto *x11Display = XOpenDisplay(displayenv);

        if (!x11Display)
        {
            Fancy::fancy.logTime().warning() << "DISPLAY is not set, defaulting to :0" << std::endl;
            if (!(x11Display = XOpenDisplay(":0")))
            {
                //* The keyboards can still be read directly, only key names and push to talk need X11
                Fancy::fancy.logTime().failure() << "Could not open X11 Display" << std::endl;
            }
        }
        else
        {
            Fancy::fancy.logTime().message() << "Using DISPLAY " << displayenv << std::endl;
        }
        display = x11Display;

        if (EvdevReader reader; reader.scan())
        {
            Fancy::fancy.logTime().message() << "Reading hotkeys directly from the keyboard" << std::endl;

            auto lastScan = std::chrono::steady_clock::now();
            while (!kill)
            {
                reader.read(
                    200, [this](int key) { onKeyDown(key); }, [this](int key) { onKeyUp(key); });

                if (std::chrono::steady_clock::now() - lastScan > 3s)
                {
                    reader.scan();
                    lastScan = std::chrono::steady_clock::now();
                }
            }
            return;
        }
        Fancy::fancy.logTime().warning() << "No access to /dev/input, falling back to X11 hotkeys" << std::endl;
        if (!display)
        {
            return;
        }

        int major_op = 0, event_rtn = 0, ext_rtn = 0;
        if (!XQueryExtension(display, "XInputExtension", &major_op, &event_rtn, &ext_rtn))
        {
            Fancy::fancy.logTime().failure() << "Failed to find XInputExtension" << std::endl;
            return;
        }

        ::Window root = DefaultRootWindow(display); // NOLINT

        XIEventMask mask;
        mask.deviceid = XIAllMasterDevices;
        mask.mask_len = XIMaskLen(XI_LASTEVENT);
        mask.mask = static_cast<unsigned char *>(calloc(mask.mask_len, sizeof(char)));

        XISetMask(mask.mask, XI_RawKeyPress);
        XISetMask(mask.mask, XI_RawKeyRelease);
        XISetMask(mask.mask, XI_RawButtonPress);
        XISetMask(mask.mask, XI_RawButtonRelease);
        XISelectEvents(display, root, &mask, 1);

        XSync(display, 0);
        free(mask.mask);

        while (!kill)
        {
            if (XPending(display) != 0)
            {
                XEvent event;
                XNextEvent(display, &event);
                auto *cookie = reinterpret_cast<XGenericEventCookie *>(&event.xcookie);

                if (XGetEventData(display, cookie) && cookie->type == GenericEvent && cookie->extension == major_op &&
                    (cookie->evtype == XI_RawKeyPress || cookie->evtype == XI_RawKeyRelease ||
                     cookie->evtype == XI_RawButtonPress || cookie->evtype == XI_RawButtonRelease))
                {
                    auto *data = reinterpret_cast<XIRawEvent *>(cookie->data);
                    auto key = data->detail;

                    if (key == 1)
                        continue;

                    if (cookie->evtype == XI_RawKeyPress || cookie->evtype == XI_RawButtonPress)
                    {
                        onKeyDown(key);
                    }
                    else if (cookie->evtype == XI_RawKeyRelease || cookie->evtype == XI_RawButtonRelease)
                    {
                        onKeyUp(key);
                    }
                }
            }
            else
            {
                //* Sleeps until X has something to say, waking now and then to see if the app is closing
                pollfd socket{ConnectionNumber(display), POLLIN, 0};
                poll(&socket, 1, 200);
            }
        }
    }

    std::string Hotkeys::getKeyName(const int &key)
    {
        // TODO(curve): There is no Keysym for the mouse buttons and I couldn't find any way to get the name for the
        // mouse buttons so they'll just be named KEY_1 (1 is the Keycode). Maybe someone will be able to help me but I
        // just can't figure it out

        KeySym s = display ? XkbKeycodeToKeysym(display, key, 0, 0) : NoSymbol;

        if (s == NoSymbol)
        {
            return "KEY_" + std::to_string(key);
        }

        if (s == XK_space)
        {
            return Soundux::Globals::gSettings.language.value_or("").rfind("pt", 0) == 0 ? "Espa\u00e7o" : "Space";
        }

        static const std::map<KeySym, std::string> names = {
            {XK_Control_L, "Ctrl"},        {XK_Control_R, "Ctrl R"},     {XK_Shift_L, "Shift"},
            {XK_Shift_R, "Shift R"},       {XK_Alt_L, "Alt"},            {XK_Alt_R, "Alt R"},
            {XK_ISO_Level3_Shift, "AltGr"}, {XK_Super_L, "Super"},       {XK_Super_R, "Super R"},
            {XK_Return, "Enter"},          {XK_Escape, "Esc"},           {XK_Prior, "Page Up"},
            {XK_Next, "Page Down"},        {XK_Caps_Lock, "Caps Lock"},  {XK_Num_Lock, "Num Lock"},
            {XK_BackSpace, "Backspace"},   {XK_dead_acute, "\u00b4"},    {XK_dead_grave, "`"},
            {XK_dead_tilde, "~"},          {XK_dead_circumflex, "^"},    {XK_dead_diaeresis, "\u00a8"}};

        if (auto name = names.find(s); name != names.end())
        {
            return name->second;
        }
        //* These symbols have the same number as their Latin-1 character
        if (s > 0x20 && s < 0x7f)
        {
            return std::string(1, static_cast<char>(s >= 'a' && s <= 'z' ? s - 'a' + 'A' : s));
        }
        if (s > 0xa0 && s <= 0xff)
        {
            return {static_cast<char>(0xc0 | (s >> 6)), static_cast<char>(0x80 | (s & 0x3f))};
        }

        auto *str = XKeysymToString(s);
        if (str == nullptr)
        {
            return "KEY_" + std::to_string(key);
        }

        std::string name = str;
        return name.rfind("KP_", 0) == 0 ? "Num " + name.substr(3) : name;
    }

    void Hotkeys::stop()
    {
        kill = true;
        listener.join();
    }

    void Hotkeys::pressKeys(const std::vector<int> &keys)
    {
        {
            std::lock_guard lock(keysMutex);
            keysToPress = keys;
        }
        if (!display)
        {
            return;
        }
        for (const auto &key : keys)
        {
            XTestFakeKeyEvent(display, key, True, 0);
        }
        XFlush(display); //* Nothing else sends the queued keys when the keyboards are read directly
    }

    void Hotkeys::releaseKeys(const std::vector<int> &keys)
    {
        {
            std::lock_guard lock(keysMutex);
            keysToPress.clear();
        }
        if (!display)
        {
            return;
        }
        for (const auto &key : keys)
        {
            XTestFakeKeyEvent(display, key, False, 0);
        }
        XFlush(display);
    }
} // namespace Soundux::Objects

#endif