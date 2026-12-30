<div align="center">
  <img src="assets/quackdux.png" width="110" alt="Quackdux">
  <h1>Quackdux</h1>
  <p>A soundboard for Linux: it plays sounds through your apps' microphone.</p>
  <p><a href="README.md">Brazilian Portuguese</a> | English</p>
</div>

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
- Downloads with yt-dlp, and support for ogg, opus, m4a, mp4 and webm
- Several bugs fixed

## Install

I will add a version for each distro as soon as possible. For now, you can build it on Arch and on any distro based on it, such as CachyOS, EndeavourOS and Manjaro. It may also work on other distros, but the package names differ and I have not tested it yet.

On Arch and derivatives:

```sh
sudo pacman -S --needed base-devel git cmake ninja gtk3 webkit2gtk-4.1 libappindicator libwnck3 pipewire libpulse libx11 libxi ffmpeg yt-dlp
git clone --recursive https://github.com/tty1323/quackdux
cd quackdux
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build
sudo cmake --install build
```

Then open Quackdux from your app menu.

For hotkeys to work on Wayland, your user has to be in the `input` group (`sudo usermod -aG input $USER`, then log out and back in). With that, any program running as your user can read what you type, so decide whether it is worth it.

## License

[GPLv3](LICENSE), the same as Soundux, with no warranty. If you distribute the program, ship the source code with it. The interface is the compiled version of [soundux-ui](https://github.com/Soundux/soundux-ui/tree/8fc20ba11bbc97587c47932b01bb7f580498d892) (GPLv3), with my changes on top.

The themes use the colors of [Gruvbox](https://github.com/morhetz/gruvbox) (Pavel Pertsev), [Catppuccin](https://github.com/catppuccin/catppuccin), [Nord](https://github.com/nordtheme/nord), [Dracula](https://github.com/dracula/dracula-theme), [Tokyo Night](https://github.com/folke/tokyonight.nvim) and [Rosé Pine](https://github.com/rose-pine/rose-pine-theme). The drawings on the empty screens are from [unDraw](https://undraw.co).
