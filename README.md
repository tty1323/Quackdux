<div align="center">
  <img src="assets/quackdux.png" width="110" alt="Quackdux">
  <h1>Quackdux</h1>
  <p>Soundboard para Linux: toca sons no microfone dos seus apps.</p>
  <p><a href="#english">English</a></p>
</div>

O Quackdux é uma versão modificada do [Soundux](https://github.com/Soundux/Soundux), que foi criado por Curve, D3SOX e [outras pessoas](https://github.com/Soundux/Soundux/graphs/contributors). Comecei a mexer nele em dezembro de 2026. Eles não têm ligação com esta versão e não dão suporte a ela.

Fiz com ajuda de IA (Claude Code). Uso no CachyOS com niri, e só testei aí. Se quebrar no seu sistema, abra uma issue contando o que aconteceu.

## O que mudou em relação ao Soundux

- Visual novo, com temas Gruvbox, Catppuccin, Nord, Dracula, Tokyo Night e Rosé Pine
- Atalhos que funcionam no Wayland
- Reconecta sozinho ao app que você escolheu quando ele reabre o microfone
- Arrastar sons entre abas, mudar a ordem das abas, renomear e pausar
- "Ouvir só eu", para testar um som sem os outros escutarem
- Filtros, contagem e separação por tipo, duração ou letra
- Download com yt-dlp e suporte a ogg, opus, m4a, mp4 e webm
- Vários erros corrigidos

## Instalar no Arch ou CachyOS

```sh
sudo pacman -S --needed base-devel git cmake ninja gtk3 webkit2gtk-4.1 libappindicator libwnck3 pipewire libpulse libx11 libxi ffmpeg yt-dlp
git clone --recursive https://github.com/tty1323/quackdux
cd quackdux
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build
sudo cmake --install build
```

Para os atalhos funcionarem no Wayland, seu usuário precisa estar no grupo `input` (`sudo usermod -aG input $USER`, depois saia e entre de novo). Com isso, qualquer programa rodando no seu usuário consegue ler o que você digita, então veja se vale a pena.

## Licença

[GPLv3](LICENSE), a mesma do Soundux, sem garantia. Se você distribuir o programa, entregue o código-fonte junto. A interface é a versão compilada do [soundux-ui](https://github.com/Soundux/soundux-ui) (GPLv3), com as minhas mudanças por cima.

Os temas usam as cores de [Gruvbox](https://github.com/morhetz/gruvbox) (Pavel Pertsev), [Catppuccin](https://github.com/catppuccin/catppuccin), [Nord](https://github.com/nordtheme/nord), [Dracula](https://github.com/dracula/dracula-theme), [Tokyo Night](https://github.com/folke/tokyonight.nvim) e [Rosé Pine](https://github.com/rose-pine/rose-pine-theme). Os desenhos das telas vazias são do [unDraw](https://undraw.co).

## English

Quackdux is a soundboard for Linux that plays sounds through your apps' microphone. It is a modified version of [Soundux](https://github.com/Soundux/Soundux), created by Curve, D3SOX and contributors, who are not affiliated with this version and don't support it. I started changing it in December 2026, with help from AI (Claude Code). I only tested it on CachyOS with niri.

It adds a new look with extra themes, hotkeys on Wayland, automatic reconnection to the chosen app, dragging sounds between tabs, renaming, pausing, a private preview, filters, more audio formats and a number of bug fixes. Install steps are in the section above. Licensed under [GPLv3](LICENSE), with no warranty.
