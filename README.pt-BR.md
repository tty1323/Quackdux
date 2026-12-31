<div align="center">
  <img src="assets/quackdux.png" width="110" alt="Quackdux">
  <h1>Quackdux</h1>
  <p>Soundboard para Linux: toca sons no microfone dos seus apps.</p>
  <p><a href="README.md">English</a> | Português (Brasil)</p>
</div>

Feito por [Trent](https://github.com/tty1323).

O Quackdux é uma versão modificada do [Soundux](https://github.com/Soundux/Soundux), que foi criado por Curve, D3SOX e [outras pessoas](https://github.com/Soundux/Soundux/graphs/contributors). Comecei a mexer nele em dezembro de 2026. Os autores originais não têm ligação com esta versão e não dão suporte a ela.

## Baixar

Tem pacote pronto para Arch (e CachyOS, EndeavourOS, Manjaro), Debian 13, Ubuntu 24.04 e Fedora na [página de releases](https://github.com/tty1323/Quackdux/releases/latest), com o comando para instalar cada um.

## Prévias

Um som tocando pra dentro de um jogo, com o aviso de que o seu microfone está mudo:

<p align="center"><img src="assets/previews/main-pt.png" width="760" alt="Quackdux tocando um som, com um aviso de microfone mudo"></p>

Configurações:

<p align="center"><img src="assets/previews/settings-pt.png" width="760" alt="Janela de configurações do Quackdux"></p>

Quatro dos temas (Catppuccin Mocha, Nord, Tokyo Night e Rosé Pine):

<p align="center"><img src="assets/previews/themes.png" width="760" alt="Quackdux em quatro temas de cores"></p>

## Achou um erro?

Sou novo em programação e também em vibe coding. Fiz o Quackdux com ajuda de IA (Claude Code), então você pode achar alguns erros. Sempre que achar um, coloque nas [Issues](https://github.com/tty1323/Quackdux/issues) aqui do GitHub, contando o que você fez, o que aconteceu e qual distribuição você usa. Até agora só testei no CachyOS com niri.

## O que mudou em relação ao Soundux

- Visual novo, com temas Gruvbox, Catppuccin, Nord, Dracula, Tokyo Night e Rosé Pine
- Atalhos que funcionam no Wayland
- Reconecta sozinho ao app que você escolheu quando ele reabre o microfone
- Arrastar sons entre abas, mudar a ordem das abas, renomear e pausar
- Ordem dos sons do seu jeito: é só arrastar (a lista rola sozinha nas bordas), e o cadeado trava quando você terminar
- "Ouvir só eu", para testar um som sem os outros escutarem
- Enquanto um som deixa seu microfone mudo, uma faixa avisa e deixa você falar por cima. Se a janela não estiver na frente, chega uma notificação.
- Adicionar aba, abrir pasta e recarregar ficam num menu só
- Filtros, contagem e separação por tipo, duração ou letra
- Download com yt-dlp em áudio original, Opus, M4A, FLAC, MP3 ou vídeo (até 1080p), com nome à sua escolha, inteiro ou só um trecho
- Cortar o download na ondinha: arraste os dois marcadores, ouça o trecho e baixe só ele. Funciona com vídeo de qualquer duração, menos ao vivo. Nos longos, as setas e Page Up/Page Down movem os marcadores com precisão.
- Os menus do botão direito também abrem pelo teclado, com a tecla Menu ou Shift+F10
- Também toca ogg, oga, opus, m4a, aac, wma, mp4, webm e mkv

## Erros corrigidos

Esta lista cresce conforme os erros aparecem.

### Tocar

- Pular dentro de um mp3 longo é na hora. Num arquivo de uma hora levava quase um segundo.
- Tocar, pausar e pular são ouvidos mais rápido
- Se você pular com o som pausado, ele continua do ponto novo
- Som muito curto não fica mais preso como "tocando"
- O log avisava que o PipeWire 1.x era antigo demais
- Com "silenciar o microfone durante a reprodução" ligado, o microfone continuava mudo depois de pausar um som, ou se você desligasse o PC com um tocando
- Pausar um som do "ouvir só eu" podia deixar o microfone mudo. Um deles ainda tocando depois que os outros acabavam também.
- Ligar o "silenciar o microfone durante a reprodução" com tudo pausado já silenciava na hora
- O Espaço em cima de "Falar por cima" pausava o som em vez de apertar o botão
- Se você pausasse o som enquanto falava por cima, a faixa continuava dizendo que ele estava tocando
- O microfone podia ficar mudo se o último som acabasse no mesmo instante de uma pausa ou retomada. Corrigi lendo o código e não consegui reproduzir.
- Segurar Espaço ficava alternando entre tocar e pausar
- Abas com uns 1.000 sons travavam na hora de tocar

### Interface

- O campo de idioma podia ficar em branco. Agora tem a opção Automático.
- Menus, abas, controles e cliques respondem na hora, sem animação no meio
- Os ícones aparecem junto com a janela
- Alguns botões tinham ícone que não combinava
- Miniatura de vídeo aparecia como um quadrado cinza
- A busca rola até o som encontrado, e som apagado some dela
- Os menus Ordenar e Modo playlist continuam com a opção marcada
- As setas trocavam de aba com um menu aberto
- O Esc não fechava os menus do botão direito
- Clicar com o botão direito em outra coisa deixava o menu antigo aberto, e eles se empilhavam
- Ligar os dois volumes copia o controle que você mexeu por último

### Downloads

- Opus, M4A e vídeo são convertidos logo depois de baixar, então a primeira tocada não trava a janela. Dá pra tocar outros sons enquanto isso, e o Cancelar para a conversão.
- Um link colado com o mouse, ou com um espaço no fim, deixava o botão Baixar apagado
- Link de playlist ou canal baixa só o primeiro item (antes baixava tudo para guardar um arquivo)
- Links com vírgula e outros símbolos são aceitos
- Título de vídeo diferente podia fechar o app
- Um início depois do fim adicionava um som vazio
- Baixar algo que você já tem cria uma cópia numerada
- A resposta atrasada de um link antigo podia trocar a prévia do link novo
- Vídeos .mov, .flv e parecidos são salvos como .mp4. Antes o download falhava.
- Cortar vídeo funciona com o ffmpeg do Fedora, que não tem o libx264

### Abas, microfone e outros ambientes

- Abas e favoritos são salvos na hora, então não se perdem se o app fechar errado
- Pasta ausente ou sem permissão mantém os atalhos e favoritos dela
- Repassar o mesmo app duas vezes criava uma segunda linha
- A ligação com o microfone podia ler uma porta de áudio antes de o PipeWire descrever ela
- Sem bandeja (o GNOME puro, por exemplo), fechar ou abrir escondido deixava o app sem como voltar
- Compila no Debian e no Ubuntu, que só têm a biblioteca de bandeja nova. O compilador do Ubuntu também recusava uma linha que eu tinha escrito.

## Problemas conhecidos

- Enquanto o "silenciar o microfone durante a reprodução" está silenciando você, o ícone de microfone do sistema pode continuar mostrando que ele está ligado
- Sem o PipeWire ou o PulseAudio rodando, a janela nunca abre
- Dois apps com o mesmo nome de fluxo de áudio podem aparecer como um só na lista de saída (ainda não confirmei)

## O que falta melhorar

- Conferir o pass through de apps num computador de verdade
- Testar no GNOME, KDE e XFCE: ícone da bandeja, atalhos, mandar som para outro app e o baixador

## Instalar

Isto é só para quem quer compilar. No Debian 13, Ubuntu 24.04 e Fedora eu instalei o pacote pronto num sistema zerado e abri numa tela virtual, mas ainda não usei no dia a dia neles.

No Arch e derivados, dá para montar um pacote e instalar pelo pacman:

```sh
git clone https://github.com/tty1323/Quackdux
cd Quackdux/packaging/arch
makepkg -si
```

Ou compile na mão:

```sh
sudo pacman -S --needed base-devel git cmake ninja gtk3 webkit2gtk-4.1 libappindicator libwnck3 pipewire libpulse libx11 libxi libxtst ffmpeg yt-dlp gst-plugins-good gst-libav
git clone --recursive https://github.com/tty1323/Quackdux
cd Quackdux
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build
sudo cmake --install build
```

No Debian e no Ubuntu:

```sh
sudo apt install git build-essential cmake pkg-config libgtk-3-dev libwebkit2gtk-4.1-dev libayatana-appindicator3-dev libwnck-3-dev libpipewire-0.3-dev libpulse-dev libx11-dev libxi-dev libxtst-dev ffmpeg yt-dlp gstreamer1.0-plugins-good gstreamer1.0-libav
git clone --recursive https://github.com/tty1323/Quackdux
cd Quackdux
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build -j
sudo cmake --install build
```

No Fedora:

```sh
sudo dnf install git gcc-c++ make cmake pkgconf-pkg-config gtk3-devel webkit2gtk4.1-devel libappindicator-gtk3-devel libwnck3-devel pipewire-devel pulseaudio-libs-devel libX11-devel libXi-devel libXtst-devel ffmpeg-free yt-dlp gstreamer1-plugins-good gstreamer1-plugin-libav
git clone --recursive https://github.com/tty1323/Quackdux
cd Quackdux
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
