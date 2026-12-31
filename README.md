<div align="center">
  <img src="assets/quackdux.png" width="110" alt="Quackdux">
  <h1>Quackdux</h1>
  <p>A soundboard for Linux: it plays sounds through your apps' microphone.</p>
  <p>English | <a href="README.pt-BR.md">Português (Brasil)</a></p>
</div>

Made by [Trent](https://github.com/tty1323).

Quackdux is a modified version of [Soundux](https://github.com/Soundux/Soundux), which was created by Curve, D3SOX and [other people](https://github.com/Soundux/Soundux/graphs/contributors). I'm [Trento](https://github.com/tty1323), and I started changing it in December 2026. They are not affiliated with this version and don't support it.

## Found a bug?

I'm new to programming (and to vibe coding too, lol). I made Quackdux with help from AI (Claude Code), so you may run into some bugs. Whenever you do, please report it in the [Issues](https://github.com/tty1323/quackdux/issues) here on GitHub, saying what you did, what happened and which distro you use. So far I have only tested it on CachyOS with niri.

## What changed compared to Soundux

- New look, with Gruvbox, Catppuccin, Nord, Dracula, Tokyo Night and Rosé Pine themes
- Hotkeys that work on Wayland
- Reconnects on its own to the app you picked when it opens the microphone again
- Drag sounds between tabs, reorder tabs, rename and pause
- Put your sounds in your own order by dragging them (the list scrolls by itself near the edges), then lock it
- "Play only for me", to try a sound without others hearing it
- Filters, counts and grouping by type, length or letter
- Downloads with yt-dlp as the original audio, Opus, M4A, FLAC, MP3 or video (up to 1080p), with a name of your choice, all of it or only part
- Also plays ogg, oga, opus, m4a, aac, wma, mp4, webm and mkv

## Fixed bugs

This list grows as bugs turn up.

- Search scrolls to the sound it found
- Linking the two volumes copies the slider you moved last
- Deleted sounds no longer show up in search
- The Sort and Playlist mode menus keep their selection
- Passing the same app through twice no longer adds a second row
- Arrow keys no longer switch tabs while a menu is open
- Tabs and favorites are saved right away, not only when you close the app
- A folder that is missing or unreadable no longer erases its hotkeys and favorites
- Downloading something that is already in the tab adds a numbered copy instead of doing nothing
- A late answer about an old link no longer replaces the preview of the new one
- Video thumbnails that showed up as a gray placeholder now load
- Icons and buttons react right away instead of fading in over 0.3 s
- A few icons that did not match their button were replaced
- Playing a sound no longer lags in tabs with around 1,000 sounds
- A playlist or channel link now downloads only its first item, instead of downloading everything to keep one file
- Links with commas and other symbols are no longer rejected
- Unusual video titles can no longer crash the app while the progress is read
- A start time past the end no longer adds an empty sound
- Jumping to another point of a long mp3 is now instant (it took almost a second in a one hour file)
- Play, pause and jumps respond sooner
- A jump made while paused no longer goes back to the old position when you resume
- A very short sound can no longer stay marked as playing
- Holding Space no longer flips between play and pause
- The first play of a downloaded Opus, M4A or video file no longer freezes the window
- Closing to the tray on a desktop with no tray no longer leaves the app hidden with no way to get it back
- Menus, tabs, sliders and clicks no longer wait for an animation, and the icons show up together with the window
- It builds on Debian and Ubuntu, which only have the newer tray library. Ubuntu also rejected one line I had written

## Known issues

- Two apps with the same audio stream name may show up as one in the output list (not confirmed yet)

## To improve

- Ready-made packages for other distros
- Check app pass through on a real desktop
- Run it on GNOME, KDE and XFCE: tray icon, hotkeys, sending sound to another app and the downloader

## Install

I will add a package for each distro as soon as possible. The package below is for Arch and distros based on it, such as CachyOS, EndeavourOS and Manjaro. On Debian 13, Ubuntu 24.04 and Fedora I have checked that it compiles, but I have not run it there yet.

On Arch and derivatives, you can build a package and install it with pacman:

```sh
git clone https://github.com/tty1323/quackdux
cd quackdux/packaging/arch
makepkg -si
```

Or build it by hand:

```sh
sudo pacman -S --needed base-devel git cmake ninja gtk3 webkit2gtk-4.1 libappindicator libwnck3 pipewire libpulse libx11 libxi libxtst ffmpeg yt-dlp
git clone --recursive https://github.com/tty1323/quackdux
cd quackdux
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build
sudo cmake --install build
```

On Debian and Ubuntu:

```sh
sudo apt install git build-essential cmake pkg-config libgtk-3-dev libwebkit2gtk-4.1-dev libayatana-appindicator3-dev libwnck-3-dev libpipewire-0.3-dev libpulse-dev libx11-dev libxi-dev libxtst-dev ffmpeg yt-dlp
git clone --recursive https://github.com/tty1323/quackdux
cd quackdux
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build -j
sudo cmake --install build
```

On Fedora:

```sh
sudo dnf install git gcc-c++ make cmake pkgconf-pkg-config gtk3-devel webkit2gtk4.1-devel libappindicator-gtk3-devel libwnck3-devel pipewire-devel pulseaudio-libs-devel libX11-devel libXi-devel libXtst-devel ffmpeg-free yt-dlp
git clone --recursive https://github.com/tty1323/quackdux
cd quackdux
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build -j
sudo cmake --install build
```

The yt-dlp that comes with Debian and Ubuntu is often too old for YouTube. If a download fails, install a newer one with `pipx install yt-dlp`.

Then open Quackdux from your app menu.

On GNOME the tray icon only shows up with the AppIndicator extension.

For hotkeys to work on Wayland, your user has to be in the `input` group (`sudo usermod -aG input $USER`, then log out and back in). With that, any program running as your user can read what you type, so decide whether it is worth it.

## Credits

- [Soundux](https://github.com/Soundux/Soundux) is the base of this project.
- The interface is the compiled version of [soundux-ui](https://github.com/Soundux/soundux-ui/tree/8fc20ba11bbc97587c47932b01bb7f580498d892) (GPLv3), with my changes on top.
- Theme colors come from [Gruvbox](https://github.com/morhetz/gruvbox) (by Pavel Pertsev), [Catppuccin](https://github.com/catppuccin/catppuccin), [Nord](https://github.com/nordtheme/nord), [Dracula](https://github.com/dracula/dracula-theme), [Tokyo Night](https://github.com/folke/tokyonight.nvim) and [Rosé Pine](https://github.com/rose-pine/rose-pine-theme).
- The drawings on the empty screens come from [unDraw](https://undraw.co).

## License

Quackdux uses the [GPLv3](LICENSE), like Soundux, and comes with no warranty. If you share the program, share its source code too.
