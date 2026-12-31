<div align="center">
  <img src="assets/quackdux.png" width="110" alt="Quackdux">
  <h1>Quackdux</h1>
  <p>A soundboard for Linux: it plays sounds through your apps' microphone.</p>
  <p>English | <a href="README.pt-BR.md">Português (Brasil)</a></p>
</div>

Made by [Trent](https://github.com/tty1323).

Quackdux is a modified version of [Soundux](https://github.com/Soundux/Soundux), which was created by Curve, D3SOX and [other people](https://github.com/Soundux/Soundux/graphs/contributors). I started changing it in December 2026. The original authors are not affiliated with this version and don't support it.

## Download

Ready packages for Arch (and CachyOS, EndeavourOS, Manjaro), Debian 13, Ubuntu 24.04 and Fedora are on the [releases page](https://github.com/tty1323/Quackdux/releases/latest), with the command to install each one.

## Screenshots

A sound playing into a game, with the bar that says your mic is muted:

<p align="center"><img src="assets/previews/main-en.png" width="760" alt="Quackdux playing a sound, with a bar saying the microphone is muted"></p>

Settings:

<p align="center"><img src="assets/previews/settings-en.png" width="760" alt="Quackdux settings window"></p>

Four of the themes (Catppuccin Mocha, Nord, Tokyo Night and Rosé Pine):

<p align="center"><img src="assets/previews/themes.png" width="760" alt="Quackdux in four color themes"></p>

## Found a bug?

I'm new to programming (and to vibe coding too, lol). I made Quackdux with help from AI (Claude Code), so you may run into some bugs. Whenever you do, please report it in the [Issues](https://github.com/tty1323/Quackdux/issues) here on GitHub, saying what you did, what happened and which distro you use. So far I have only tested it on CachyOS with niri.

## What changed compared to Soundux

- New look, with Gruvbox, Catppuccin, Nord, Dracula, Tokyo Night and Rosé Pine themes
- Hotkeys that work on Wayland
- Reconnects on its own to the app you picked when it opens the microphone again
- Drag sounds between tabs, reorder tabs, rename and pause
- Put your sounds in your own order by dragging them (the list scrolls by itself near the edges), then lock it
- "Play only for me", to try a sound without others hearing it
- While a sound has your mic muted, a bar tells you and lets you talk over it. If the window is not in front, you get one notification.
- Add tab, open folder and reload are in a single menu
- Filters, counts and grouping by type, length or letter
- Downloads with yt-dlp as the original audio, Opus, M4A, FLAC, MP3 or video (up to 1080p), with a name of your choice, all of it or only part
- Trim a download on its waveform: drag the two markers, listen to the selection and download only that part. It works on videos of any length, except live ones. On long ones, the arrow keys and Page Up/Page Down move the markers precisely.
- The right-click menus also open from the keyboard, with the Menu key or Shift+F10
- Also plays ogg, oga, opus, m4a, aac, wma, mp4, webm and mkv

## Fixed bugs

This list grows as bugs turn up.

### Playing

- Jumping inside a long mp3 is instant. In a one hour file it used to take almost a second.
- Play, pause and jumps are heard sooner
- If you jump while paused, it resumes from the new point
- Very short sounds don't get stuck as "playing" anymore
- The log warned that PipeWire 1.x was too old
- With "mute microphone during playback" on, the mic stayed muted after you paused a sound, or if you shut the PC down while one was playing
- Pausing a "play only for me" sound could mute your mic. So could one still playing after the other sounds ended.
- Turning on "mute microphone during playback" with everything paused muted the mic right away
- Space on "Talk over it" paused the sound instead of pressing the button
- If you paused a sound while talking over it, the bar still said it was playing
- The mic could stay muted if the last sound ended at the same moment as a pause or resume. I fixed this from reading the code and could not reproduce it.
- Holding Space used to flip between play and pause over and over
- Tabs with around 1,000 sounds used to lag when you played something

### Interface

- The language setting could be left blank. It now has an Automatic option.
- Menus, tabs, sliders and clicks respond right away, with no animation in between
- The icons show up together with the window
- Some buttons had icons that didn't match them
- Video thumbnails showed up as a gray box
- Search scrolls to the sound it found, and deleted sounds are gone from it
- The Sort and Playlist mode menus keep their selection
- Arrow keys switched tabs while a menu was open
- Esc did not close the right-click menus
- Right-clicking something else left the old menu open, and they piled up
- Linking the two volumes copies the slider you moved last

### Downloads

- Opus, M4A and video are converted as soon as they download, so the first play doesn't freeze the window. You can play other sounds meanwhile, and Cancel stops it.
- A link pasted with the mouse, or with a space at the end, left the Download button greyed out
- A playlist or channel link downloads only its first item (it used to download everything and keep one file)
- Links with commas and other symbols are accepted
- Unusual video titles could crash the app
- A start time past the end added an empty sound
- Downloading something you already have adds a numbered copy
- A late answer about an old link could replace the preview of the new one
- .mov, .flv and similar videos are saved as .mp4. Before, the download failed.
- Trimming a video works with Fedora's ffmpeg, which has no libx264

### Tabs, mic and other desktops

- Tabs and favorites are saved right away, so you don't lose them if the app closes badly
- A missing or unreadable folder keeps its hotkeys and favorites
- Passing the same app through twice added a second row
- The mic connection could read an audio port before PipeWire had described it
- Without a tray (stock GNOME, for example), closing or starting hidden left the app with no way to get it back
- It builds on Debian and Ubuntu, which only ship the newer tray library. Ubuntu's compiler also rejected a line I had written.

## Known issues

- While "mute microphone during playback" is muting you, your desktop's mic icon may still show the microphone as on
- Without PipeWire or PulseAudio running, the window never opens
- Two apps with the same audio stream name may show up as one in the output list (not confirmed yet)

## To improve

- Check app pass through on a real desktop
- Run it on GNOME, KDE and XFCE: tray icon, hotkeys, sending sound to another app and the downloader

## Install

You only need this to build it yourself. On Debian 13, Ubuntu 24.04 and Fedora I have installed the ready package on a clean system and opened it on a virtual screen, but I have not used it day to day there.

On Arch and derivatives, you can build a package and install it with pacman:

```sh
git clone https://github.com/tty1323/Quackdux
cd Quackdux/packaging/arch
makepkg -si
```

Or build it by hand:

```sh
sudo pacman -S --needed base-devel git cmake ninja gtk3 webkit2gtk-4.1 libappindicator libwnck3 pipewire libpulse libx11 libxi libxtst ffmpeg yt-dlp gst-plugins-good gst-libav
git clone --recursive https://github.com/tty1323/Quackdux
cd Quackdux
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build
sudo cmake --install build
```

On Debian and Ubuntu:

```sh
sudo apt install git build-essential cmake pkg-config libgtk-3-dev libwebkit2gtk-4.1-dev libayatana-appindicator3-dev libwnck-3-dev libpipewire-0.3-dev libpulse-dev libx11-dev libxi-dev libxtst-dev ffmpeg yt-dlp gstreamer1.0-plugins-good gstreamer1.0-libav
git clone --recursive https://github.com/tty1323/Quackdux
cd Quackdux
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build -j
sudo cmake --install build
```

On Fedora:

```sh
sudo dnf install git gcc-c++ make cmake pkgconf-pkg-config gtk3-devel webkit2gtk4.1-devel libappindicator-gtk3-devel libwnck3-devel pipewire-devel pulseaudio-libs-devel libX11-devel libXi-devel libXtst-devel ffmpeg-free yt-dlp gstreamer1-plugins-good gstreamer1-plugin-libav
git clone --recursive https://github.com/tty1323/Quackdux
cd Quackdux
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
