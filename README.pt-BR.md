<div align="center">
  <img src="assets/quackdux.png" width="110" alt="Quackdux">
  <h1>Quackdux</h1>
  <p>Soundboard para Linux: toca sons no microfone dos seus apps.</p>
  <p><a href="README.md">English</a> | Português (Brasil)</p>
</div>

Feito por [Trent](https://github.com/tty1323).

O Quackdux é uma versão modificada do [Soundux](https://github.com/Soundux/Soundux), que foi criado por Curve, D3SOX e [outras pessoas](https://github.com/Soundux/Soundux/graphs/contributors). Quem mexe nele desde dezembro de 2026 sou eu, [Trento](https://github.com/tty1323). Eles não têm ligação com esta versão e não dão suporte a ela.

## Achou um erro?

Sou novo em programação e também em vibe coding. Fiz o Quackdux com ajuda de IA (Claude Code), então você pode achar alguns erros. Sempre que achar um, coloque nas [Issues](https://github.com/tty1323/quackdux/issues) aqui do GitHub, contando o que você fez, o que aconteceu e qual distribuição você usa. Até agora só testei no CachyOS com niri.

## O que mudou em relação ao Soundux

- Visual novo, com temas Gruvbox, Catppuccin, Nord, Dracula, Tokyo Night e Rosé Pine
- Atalhos que funcionam no Wayland
- Reconecta sozinho ao app que você escolheu quando ele reabre o microfone
- Arrastar sons entre abas, mudar a ordem das abas, renomear e pausar
- Ordem dos sons do seu jeito: é só arrastar (a lista rola sozinha nas bordas), e o cadeado trava quando você terminar
- "Ouvir só eu", para testar um som sem os outros escutarem
- Filtros, contagem e separação por tipo, duração ou letra
- Download com yt-dlp em áudio original, Opus, M4A, FLAC, MP3 ou vídeo (até 1080p), com nome à sua escolha, inteiro ou só um trecho
- Também toca ogg, oga, opus, m4a, aac, wma, mp4, webm e mkv

## Erros corrigidos

Esta lista cresce conforme os erros aparecem.

- A busca rola até o som encontrado
- Ligar os dois volumes copia o controle que você mexeu por último
- Som apagado não aparece mais na busca
- Os menus Ordenar e Modo playlist continuam com a opção marcada
- Repassar o mesmo app duas vezes não cria uma segunda linha
- As setas não trocam de aba com um menu aberto
- Abas e favoritos são salvos na hora, e não só quando você fecha o app
- Pasta ausente ou sem permissão não apaga mais os atalhos e favoritos dela
- Baixar algo que já está na aba cria uma cópia numerada, em vez de não fazer nada
- A resposta atrasada de um link antigo não troca mais a prévia do link novo
- Miniaturas de vídeo que apareciam como um quadrado cinza agora carregam
- Ícones e botões respondem na hora, sem aparecer aos poucos em 0,3 s
- Alguns ícones que não combinavam com o botão foram trocados
- Tocar um som não trava mais em abas com uns 1.000 sons
- Link de playlist ou canal agora baixa só o primeiro item, em vez de baixar tudo para guardar um arquivo
- Links com vírgula e outros símbolos não são mais recusados
- Títulos de vídeo incomuns não podem mais fechar o app na leitura do progresso
- Um início depois do fim não adiciona mais um som vazio
- Pular para outro ponto de um mp3 longo agora é na hora (levava quase um segundo num arquivo de uma hora)
- Tocar, pausar e pular respondem mais rápido
- Pular com o som pausado não volta mais para o ponto antigo quando você retoma
- Um som muito curto não fica mais marcado como tocando
- Segurar Espaço não fica mais alternando entre tocar e pausar
- A primeira vez que toca um Opus, M4A ou vídeo baixado não trava mais a janela
- Em um ambiente sem bandeja, fechar o app com "minimizar para a bandeja" não deixa mais ele escondido sem como voltar
- Menus, abas, controles e cliques não esperam mais animação, e os ícones aparecem junto com a janela
- Compila no Debian e no Ubuntu, que só têm a biblioteca de bandeja nova. O Ubuntu também recusava uma linha que eu tinha escrito

## Problemas conhecidos

- Dois apps com o mesmo nome de fluxo de áudio podem aparecer como um só na lista de saída (ainda não confirmei)

## O que falta melhorar

- Pacote pronto para as outras distros
- Conferir o pass through de apps num computador de verdade
- Testar no GNOME, KDE e XFCE: ícone da bandeja, atalhos, mandar som para outro app e o baixador

## Instalar

Vou colocar um pacote para cada distribuição assim que possível. O pacote abaixo é para o Arch e distribuições baseadas nele, como CachyOS, EndeavourOS e Manjaro. No Debian 13, Ubuntu 24.04 e Fedora eu conferi que compila, mas ainda não abri o app neles.

No Arch e derivados, dá para montar um pacote e instalar pelo pacman:

```sh
git clone https://github.com/tty1323/quackdux
cd quackdux/packaging/arch
makepkg -si
```

Ou compile na mão:

```sh
sudo pacman -S --needed base-devel git cmake ninja gtk3 webkit2gtk-4.1 libappindicator libwnck3 pipewire libpulse libx11 libxi libxtst ffmpeg yt-dlp
git clone --recursive https://github.com/tty1323/quackdux
cd quackdux
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build
sudo cmake --install build
```

No Debian e no Ubuntu:

```sh
sudo apt install git build-essential cmake pkg-config libgtk-3-dev libwebkit2gtk-4.1-dev libayatana-appindicator3-dev libwnck-3-dev libpipewire-0.3-dev libpulse-dev libx11-dev libxi-dev libxtst-dev ffmpeg yt-dlp
git clone --recursive https://github.com/tty1323/quackdux
cd quackdux
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build -j
sudo cmake --install build
```

No Fedora:

```sh
sudo dnf install git gcc-c++ make cmake pkgconf-pkg-config gtk3-devel webkit2gtk4.1-devel libappindicator-gtk3-devel libwnck3-devel pipewire-devel pulseaudio-libs-devel libX11-devel libXi-devel libXtst-devel ffmpeg-free yt-dlp
git clone --recursive https://github.com/tty1323/quackdux
cd quackdux
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build -j
sudo cmake --install build
```

O yt-dlp que vem no Debian e no Ubuntu costuma ser velho demais para o YouTube. Se um download falhar, instale um mais novo com `pipx install yt-dlp`.

Depois é só abrir o Quackdux pelo menu de aplicativos.

No GNOME o ícone da bandeja só aparece com a extensão AppIndicator.

Para os atalhos funcionarem no Wayland, seu usuário precisa estar no grupo `input` (`sudo usermod -aG input $USER`, depois saia e entre de novo). Com isso, qualquer programa aberto no seu usuário consegue ler o que você digita, então veja se vale a pena.

## Créditos

- O [Soundux](https://github.com/Soundux/Soundux) é a base deste projeto.
- A interface é a versão compilada do [soundux-ui](https://github.com/Soundux/soundux-ui/tree/8fc20ba11bbc97587c47932b01bb7f580498d892) (GPLv3), com as minhas mudanças por cima.
- As cores dos temas vêm de [Gruvbox](https://github.com/morhetz/gruvbox) (do Pavel Pertsev), [Catppuccin](https://github.com/catppuccin/catppuccin), [Nord](https://github.com/nordtheme/nord), [Dracula](https://github.com/dracula/dracula-theme), [Tokyo Night](https://github.com/folke/tokyonight.nvim) e [Rosé Pine](https://github.com/rose-pine/rose-pine-theme).
- Os desenhos das telas vazias são do [unDraw](https://undraw.co).

## Licença

O Quackdux usa a [GPLv3](LICENSE), como o Soundux, e não tem garantia. Se você compartilhar o programa, compartilhe o código-fonte junto.
