#if defined(__linux__)
#include "../trayhost.hpp"
#include <X11/Xlib.h>
#include <gio/gio.h>

namespace Soundux
{
    bool hasTrayHost()
    {
        bool found = false;
        //* Modern trays (KDE, waybar, noctalia) announce themselves on D-Bus
        if (auto *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, nullptr))
        {
            if (auto *reply = g_dbus_connection_call_sync(
                    bus, "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "NameHasOwner",
                    g_variant_new("(s)", "org.kde.StatusNotifierWatcher"), G_VARIANT_TYPE("(b)"),
                    G_DBUS_CALL_FLAGS_NONE, 500, nullptr, nullptr))
            {
                gboolean owned = FALSE;
                g_variant_get(reply, "(b)", &owned);
                found = owned;
                g_variant_unref(reply);
            }
            g_object_unref(bus);
        }

        //* Older bars (i3bar, polybar) take the X11 tray instead
        if (!found)
        {
            if (auto *display = XOpenDisplay(nullptr))
            {
                found = XGetSelectionOwner(display, XInternAtom(display, "_NET_SYSTEM_TRAY_S0", False)) != 0;
                XCloseDisplay(display);
            }
        }

        return found;
    }
} // namespace Soundux
#endif
