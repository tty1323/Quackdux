/* Quackdux, modificação do Soundux (GPLv3) feita por Trento em 2026: contagem, filtros, arrastar, temas e menus */
(function () {
  /* Usuário do Discord ou link de convite mostrado em Ajuda. Vazio = não aparece */
  var CONTACT = '';
  var LOGO = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64"><rect width="64" height="64" rx="14" class="sx-l1"/><path class="sx-l2" d="M27 9a13 13 0 0 1 12.600 16.200c-.6 2.500-1.900 4.600-3.600 6.300 7.500-.6 12.500 3.800 20.500.3C57 44 50.500 54 40.500 54H26.500C17.500 54 12 48 12 41.500c0-5 2.500-8.500 6-11.500-1.700-1.600-3-3.700-3.600-6C10.500 24.500 6.500 22 6 16.800c3 1 6 .8 8.600-.7A13 13 0 0 1 27 9Z"/><circle cx="21" cy="19" r="2" class="sx-l3"/><g fill="none" class="sx-l4" stroke-linecap="round"><path stroke-width="3" d="M31.500 20C31.500 15 30.500 12 28 9.300"/><path stroke-width="8" d="M31.500 20.500v3"/><path stroke-width="4" d="M25.500 41v4M32.500 37.500v11M39.500 40v6"/></g></svg>';
  var F, t = window.sxText;
  document.documentElement.classList.add('sx-loading');

  /* Tamanho do texto, em pixels da letra base. Aplicado aqui para a tela já abrir no tamanho certo */
  var SIZES = [[14, 'small'], [16, 'normal'], [18, 'large'], [20, 'huge']], size = { px: 16 };
  try { size.px = Number(localStorage.getItem('sx-size')) || 16; } catch (x) { /* sem armazenamento */ }
  var resize = function () { document.documentElement.style.fontSize = size.px + 'px'; };
  resize();
  window.sxSizes = function () { return SIZES.map(function (s) { return { id: s[0], name: t(s[1]) }; }); };
  window.sxSize = function (px) {
    if (px) {
      size.px = px;
      resize();
      try { localStorage.setItem('sx-size', px); } catch (x) { /* sem armazenamento */ }
    }
    return size.px;
  };
  /* Linhas entre os sons, na cor do tema */
  var lines = { on: false };
  try { lines.on = localStorage.getItem('sx-lines') === '1'; } catch (x) { /* sem armazenamento */ }
  var rule = function () { document.documentElement.classList.toggle('sx-lines', lines.on); };
  rule();
  window.sxLines = function (on) {
    if (on !== undefined) {
      lines.on = !!on;
      rule();
      try { localStorage.setItem('sx-lines', on ? '1' : '0'); } catch (x) { /* sem armazenamento */ }
    }
    return lines.on;
  };
  /* Linhas entre os botões da coluna, ligadas até a pessoa desligar */
  var between = { on: true };
  try { between.on = localStorage.getItem('sx-side-lines') !== '0'; } catch (x) { /* sem armazenamento */ }
  var betweenRule = function () { document.documentElement.classList.toggle('sx-side-lines', between.on); };
  betweenRule();
  window.sxSideLines = function (on) {
    if (on !== undefined) {
      between.on = !!on;
      betweenRule();
      try { localStorage.setItem('sx-side-lines', on ? '1' : '0'); } catch (x) { /* sem armazenamento */ }
    }
    return between.on;
  };
  var plain = function (s) { return s.normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase(); };
  var ext = function (s) { return (s.path.split('.').pop() || '').toLowerCase(); };
  var hasKey = function (s) { return !!(s.hotkeys && s.hotkeys.length); };
  var reset = function () { F.q = ''; F.type = ''; F.fav = false; F.key = false; };

  function groupOf(s) {
    if (F.group === 'type') return [ext(s), ext(s)];
    if (F.group === 'favorite') return s.isFavorite ? ['0', t('favorite')] : ['1', t('others')];
    if (F.group === 'letter') { var c = plain(s.name.trim()).charAt(0); return /[a-z]/.test(c) ? [c, c.toUpperCase()] : ['', '#']; }
    var d = F.length[s.path], n = !d ? 'dx' : d <= 10000 ? 'd0' : d <= 60000 ? 'd1' : d <= 300000 ? 'd2' : 'd3';
    return [n, t(n)];
  }

  /* Devolve a aba só com o que deve aparecer. Os sons são os mesmos objetos, só a lista muda. */
  /* Espera a aba aparecer antes de rolar: escondida, a posição do som é zero */
  window.sxScrollTo = function (el) {
    var box = el.closest('#list-view,#grid-view,#launchpad-view'), tries = 0;
    var go = function () {
      if (!el.offsetParent && tries++ < 40) return requestAnimationFrame(go);
      if (box) box.scrollTop += el.getBoundingClientRect().top - box.getBoundingClientRect().top - (box.clientHeight - el.offsetHeight) / 2;
    };
    requestAnimationFrame(go);
  };
  var matching = function (q) {
    return function (s) { return (!q || plain(s.name).includes(q)) && (!F.type || ext(s) === F.type) && (!F.fav || s.isFavorite) && (!F.key || hasKey(s)); };
  };
  window.sxView = function (tab) {
    if (!F || !tab || tab.id !== F.tab) return tab;
    var q = plain(F.q.trim());
    /* Sem filtro devolve a mesma aba, assim a lista não é redesenhada ao trocar de pasta */
    if (!q && !F.type && !F.fav && !F.key && !F.group) return tab;
    var sounds = tab.sounds.filter(matching(q));
    var heads = {};
    if (F.group) {
      var groups = {};
      sounds.forEach(function (s) { var g = groupOf(s); (groups['_' + g[0]] = groups['_' + g[0]] || { label: g[1], list: [] }).list.push(s); });
      sounds = [];
      Object.keys(groups).sort(function (a, b) {
        /* Tipos na mesma ordem dos botões: do que tem mais sons para o que tem menos */
        return (F.group === 'type' ? groups[b].list.length - groups[a].list.length : 0) || (a < b ? -1 : 1);
      }).forEach(function (k) {
        var g = groups[k];
        heads[g.list[0].id] = { label: g.label, count: g.list.length };
        sounds = sounds.concat(g.list);
      });
    }
    return Object.assign({}, tab, { sounds: sounds, heads: heads });
  };
  /* A playlist segue o que está na tela, a não ser que o som tocando não esteja nela */
  window.sxQueue = function (tab, id) {
    var seen = window.sxView(tab).sounds;
    return seen.some(function (s) { return s.id === id; }) ? seen : tab.sounds;
  };

  /* Temas: 0 sistema, 1 escuro, 2 claro. Daqui em diante, a posição na lista + 3; as outras cores ficam no fork.css */
  var PALETTES = [
    ['gruvbox', 'Gruvbox', '#fe8019', true, 'dark'],
    ['gruvbox', 'Gruvbox', '#af3a03', false, 'light'],
    ['mocha', 'Catppuccin Mocha', '#cba6f7', true],
    ['latte', 'Catppuccin Latte', '#8839ef', false],
    ['nord', 'Nord', '#88c0d0', true],
    ['dracula', 'Dracula', '#bd93f9', true],
    ['tokyo', 'Tokyo Night', '#7aa2f7', true],
    ['rosepine', 'Rosé Pine', '#ebbcba', true]
  ];
  window.sxThemes = function () {
    return PALETTES.map(function (p, i) { return { id: i + 3, name: p[1] + (p[4] ? ' ' + t(p[4]) : ''), icon: p[3] ? 'mdi-palette' : 'mdi-palette-outline', color: p[2] }; });
  };
  /* Os desenhos da interface original são repintados: o verde vira a cor do tema, o resto sai do fundo e do texto */
  var art = document.createElement('style'), painting, painted = '';
  var blend = function (a, b, part) {
    var x = parseInt(a.slice(1), 16), y = parseInt(b.slice(1), 16);
    return '#' + [16, 8, 0].map(function (bit) { return Math.round((x >> bit & 255) * part + (y >> bit & 255) * (1 - part)).toString(16).padStart(2, '0'); }).join('');
  };
  var paint = function (accent) {
    var app = document.querySelector('.v-application');
    if (!app) { painting = setTimeout(paint, 100, accent); return; }
    var css = getComputedStyle(app), text = css.getPropertyValue('--text').trim(), bg = css.getPropertyValue('--bg').trim();
    /* É chamado a cada troca de aba, e reescrever os desenhos faz a tela recalcular tudo */
    if (art.isConnected && painted === accent + text + bg) return;
    painted = accent + text + bg;
    var swap = { '#52b18c': accent };
    [[0.14, ['#e6e6e6', '#f2f2f2', '#dce6f2', '#d0cde1', '#ffffff']], [0.22, ['#cccccc']], [0.3, ['#2f2e41', '#2d293d']], [0.4, ['#3f3d56', '#444053']], [0.48, ['#3a3768', '#4c4981', '#575a89']]].forEach(function (tone) {
      tone[1].forEach(function (from) { swap[from] = blend(text, bg, tone[0]); });
    });
    art.textContent = Object.keys(window.sxArt).map(function (name) {
      var svg = window.sxArt[name].replace(/#[0-9a-f]{6}\b/gi, function (c) { return swap[c.toLowerCase()] || c; });
      /* Três deles são fundo de tela vazia, os outros são imagens */
      var where = { undraw_compose_music_ovo2: '.no-sounds', undraw_Loving_it_re_jfh4: '.no-favorites', undraw_empty_xct9: '.no-tabs' }[name] || '.v-image__image[style*="' + name + '"]';
      return '.v-application ' + where + '{background-image:url("data:image/svg+xml,' + encodeURIComponent(svg) + '")!important}';
    }).join('');
    if (!art.isConnected) document.head.appendChild(art);
  };
  var themed = null, systemDark = window.matchMedia('(prefers-color-scheme: dark)');
  window.sxTheme = function (framework, theme) {
    themed = [framework, theme];
    var palette = PALETTES[theme - 3], dark = palette ? palette[3] : theme === 1 || (theme !== 2 && systemDark.matches), root = document.documentElement.classList;
    framework.theme.themes[dark ? 'dark' : 'light'].primary = palette ? palette[2] : '#52b18c';
    framework.theme.dark = dark;
    /* Só mexe na classe que muda: tirar e pôr a mesma recalculava a tela inteira a cada troca de aba */
    PALETTES.forEach(function (p) { root.toggle('sx-' + p[0], !!palette && p[0] === palette[0]); });
    root.toggle('sx-palette', !!palette);
    clearTimeout(painting);
    painting = setTimeout(paint, 0, palette ? palette[2] : '#52b18c');
  };
  systemDark.addListener(function () { if (themed) window.sxTheme(themed[0], themed[1]); });

  var previews = {};
  window.sxWasPreview = function (id) { return !!previews[id]; };
  window.sxPreview = function (id) {
    window.previewSound(id).then(function (playing) { if (!playing) return;
      previews[playing.id] = true;
      window.sxStore.commit('addToCurrentlyPlaying', playing);
    });
  };
  var askName = function (title, now, done) {
    var box = document.createElement('dialog');
    box.className = 'sx-dialog';
    box.innerHTML = '<form method="dialog"><h2></h2><input type="text" maxlength="180" spellcheck="false"><div><button type="button"></button><button type="submit" class="sx-main"></button></div></form>';
    var input = box.querySelector('input'), buttons = box.querySelectorAll('button');
    box.querySelector('h2').textContent = title;
    input.setAttribute('aria-label', title);
    buttons[0].textContent = t('cancel');
    buttons[1].textContent = t('save');
    input.value = now;
    buttons[0].addEventListener('click', function () { box.close(); });
    var from = document.activeElement;
    box.addEventListener('close', function () { box.remove(); if (from && from.isConnected) from.focus(); });
    box.addEventListener('submit', function () {
      var name = input.value.trim();
      if (name && name !== now) done(name);
    });
    document.querySelector('.v-application').appendChild(box);
    box.showModal();
    input.select();
  };
  window.sxRename = function (sound) {
    askName(t('renameTitle'), sound.name, function (name) {
      window.renameSound(sound.id, name).then(function (ok) { return reload().then(function () { say(t(ok ? 'renamed' : 'renameFail')); }); });
    });
  };
  /* Só o nome da aba muda, a pasta no disco continua igual */
  window.sxRenameTab = function (tab) {
    askName(t('renameTab'), tab.name, function (name) { window.renameTab(tab.id, name).then(reload); });
  };

  /* Informações do sistema: o programa manda "@chave=valor" e aqui entra o nome no idioma escolhido */
  window.sxInfo = function (text) {
    return text.replace(/^@(\w+)=/gm, function (all, key) { return (t('info') || {})[key] ? t('info')[key] + ': ' : all; });
  };

  /* Tempo que segue o mouse enquanto o botão está apertado na barra do som */
  var seek = null, clock = null, clockTimer = null;
  var time = function (ms) {
    var s = Math.floor(ms / 1000), m = Math.floor(s / 60), h = Math.floor(m / 60), two = function (n) { return String(n).padStart(2, '0'); };
    return (h ? h + ':' + two(m % 60) : m) + ':' + two(s % 60);
  };
  var hideClock = function () { if (clock) clock.remove(); clearInterval(clockTimer); clock = clockTimer = seek = null; };
  var rowAt = function (e) {
    var slider = e.target.closest && e.target.closest('[data-sx-length] .v-slider');
    return slider ? { track: slider, row: slider.closest('[data-sx-length]') } : null;
  };
  var showClock = function (e) {
    if (!seek) return;
    var box = seek.track.getBoundingClientRect(), part = Math.max(0, Math.min(1, (e.clientX - box.left) / box.width));
    var ms = part * Number(seek.row.dataset.sxLength), back = ms < seek.now;
    if (!clock) {
      clock = document.createElement('div');
      clock.className = 'sx-clock';
      clock.innerHTML = '<i class="mdi" aria-hidden="true"></i><span></span>';
      document.querySelector('.v-application').appendChild(clock);
      /* O som pode acabar com o mouse parado em cima da barra */
      clockTimer = setInterval(function () { if (!seek || !seek.row.isConnected) hideClock(); }, 250);
    }
    clock.firstChild.className = 'mdi ' + (back ? 'mdi-rewind' : 'mdi-fast-forward');
    clock.lastChild.textContent = time(ms);
    var x = box.left + part * box.width, half = clock.offsetWidth / 2 + 4;
    clock.style.transform = 'translate(' + (Math.max(half, Math.min(innerWidth - half, x)) - clock.offsetWidth / 2) + 'px,' + Math.max(4, box.top + box.height / 2 - clock.offsetHeight - 14) + 'px)';
  };
  document.addEventListener('pointerdown', function (e) {
    var at = e.button === 0 && rowAt(e);
    if (!at) return;
    hideClock();
    seek = at;
    seek.now = Number(at.row.dataset.sxNow);
    showClock(e);
  }, true);
  document.addEventListener('pointermove', function (e) { if (seek && !(e.buttons & 1)) hideClock(); showClock(e); }, true);
  document.addEventListener('pointerup', hideClock, true);
  window.addEventListener('blur', hideClock);

  /* Mover e arrastar */
  var reload = function () {
    return window.getTabs().then(function (tabs) { window.sxStore.commit('setTabs', tabs); return window.sxStore.dispatch('getFavorites'); });
  };
  var note, noteTimer;
  var say = function (text, keep) {
    if (!note) { note = document.createElement('div'); note.className = 'sx-note'; note.setAttribute('role', 'status'); document.getElementById('app').appendChild(note); }
    clearTimeout(noteTimer);
    note.textContent = text;
    note.classList.toggle('sx-show', !!text);
    if (text && !keep) noteTimer = setTimeout(function () { note.classList.remove('sx-show'); }, 2500);
  };
  window.sxMove = function (sound, tabId) {
    var name = window.sxStore.getters.tabs[tabId].name;
    return window.moveSound(sound, tabId).then(function (ok) {
      return reload().then(function () { say(ok ? t('moved') + ' ' + name : t('moveFail')); });
    });
  };
  /* Só conta como pausado se nenhuma cópia desse som ainda estiver tocando */
  window.sxPaused = function (paused) {
    window.sxStore.commit('updateSoundPlayback', { currentPlayingSounds: window.sxStore.getters.currentPlayingSounds, paused: paused });
  };

  var writable = function (el) { return !!el && el.matches('input:not([readonly]):not([type=checkbox]),textarea'); };
  var dragged = null, over = null;
  var mark = function (el) { if (over !== el) { if (over) over.classList.remove('sx-drop'); over = el; if (el) el.classList.add('sx-drop'); } };
  var tabAt = function (e) {
    var el = e.target.closest && e.target.closest('.v-tab');
    return el ? { el: el, id: Array.prototype.indexOf.call(el.parentNode.querySelectorAll('.v-tab'), el) } : null;
  };
  var hasFiles = function (e) { return dragged === null && Array.prototype.some.call(e.dataTransfer.types, function (x) { return x === 'Files' || x === 'text/uri-list'; }); };
  /* Mover sons é feito aqui e não com o arrastar do WebKit, que falha no Wayland */
  var press = null, chip = null, scroller = null, side = '', frame = 0, at = null, chipSize = null;
  /* Com muitas abas, parar numa ponta da barra mostra as que estão escondidas */
  var scrollTabs = function (e) {
    var bar = document.querySelector('.v-tabs-bar'), box = bar && bar.getBoundingClientRect();
    var next = !box || e.clientY < box.top || e.clientY > box.bottom ? '' : e.clientX < box.left + 48 ? 'prev' : e.clientX > box.right - 48 ? 'next' : '';
    /* Só recomeça a contagem ao mudar de ponta, senão a mão tremendo nunca deixava a barra andar */
    if (next === side) return;
    side = next;
    clearInterval(scroller);
    if (side) scroller = setInterval(function () { var arrow = bar.querySelector('.v-slide-group__' + side + ':not(.v-slide-group__' + side + '--disabled)'); if (arrow) arrow.click(); }, 450);
  };
  var findSound = function (id) {
    var found = null;
    window.sxStore.getters.tabs.forEach(function (tab) { tab.sounds.forEach(function (s) { if (s.id === id) found = s; }); });
    return found;
  };
  var tabUnder = function (e) { var el = document.elementFromPoint(e.clientX, e.clientY); return el && tabAt({ target: el }); };
  /* Mudar a ordem das abas: a marca mostra de que lado a aba vai entrar */
  var slot = null;
  var aim = function (e) {
    var tab = tabUnder(e);
    if (slot) slot.el.classList.remove('sx-before', 'sx-after');
    slot = null;
    if (!tab) return;
    var box = tab.el.getBoundingClientRect(), after = e.clientX > box.left + box.width / 2;
    slot = { el: tab.el, index: tab.id + (after ? 1 : 0) };
    tab.el.classList.add(after ? 'sx-after' : 'sx-before');
  };
  var moveTab = function (from, to) {
    var store = window.sxStore, order = store.getters.tabs.slice(), active = store.getters.currentTab;
    if (to > from) to--;
    if (to === from) return;
    order.splice(to, 0, order.splice(from, 1)[0]);
    store.commit('setTabs', order);
    store.dispatch('setActiveTabIndex', Math.max(0, order.indexOf(active)));
    store.dispatch('moveTabs');
  };
  /* Ordem manual: só dentro da aba aberta, sem agrupar, porque agrupada a posição não apareceria */
  var spot = null;
  var clearSpot = function () {
    if (spot) spot.el.classList.remove('sx-above', 'sx-below', 'sx-before', 'sx-after');
    spot = null;
  };
  var aimSound = function (e) {
    clearSpot();
    var store = window.sxStore, tab = store.getters.currentTab;
    if (!tab || !window.sxCanOrder()) return;
    var has = function (id) { return tab.sounds.some(function (s) { return s.id === id; }); };
    var under = document.elementFromPoint(e.clientX, e.clientY), el = under && under.closest('[id^="sound-"]');
    var id = el && Number(el.id.slice(6));
    if (!el || id === dragged || !has(id) || !has(dragged)) return;
    var box = el.getBoundingClientRect(), wide = box.width > innerWidth / 2;
    var after = wide ? e.clientY > box.top + box.height / 2 : e.clientX > box.left + box.width / 2;
    el.classList.add(wide ? (after ? 'sx-below' : 'sx-above') : (after ? 'sx-after' : 'sx-before'));
    spot = { el: el, tab: tab.id, id: id, after: after };
  };
  /* O som muda de lugar na hora, e a gravação vai por trás sem recarregar as abas */
  var orderSound = function (sound, to) {
    var store = window.sxStore, tab = store.getters.tabs[to.tab];
    var sounds = tab.sounds.slice(), from = sounds.findIndex(function (s) { return s.id === sound; });
    if (from < 0) return;
    var moved = sounds.splice(from, 1)[0];
    sounds.splice(sounds.findIndex(function (s) { return s.id === to.id; }) + (to.after ? 1 : 0), 0, moved);
    store.commit('setTabSounds', { tab: tab, sounds: sounds });
    store.commit('setSortMode', 4);
    window.setSoundOrder(to.tab, sounds.map(function (s) { return s.id; })).then(function (ok) { if (!ok) reload(); });
  };
  /* Perto do topo ou do fim a lista rola sozinha, mais depressa quanto mais fundo na borda */
  var list = null, rolled = 0;
  var scrollList = function (e, now) {
    var box = list && window.sxCanOrder() && list.getBoundingClientRect(), edge = 56, depth = 0;
    if (box && e.clientX > box.left && e.clientX < box.right) {
      if (e.clientY > box.top && e.clientY < box.top + edge) depth = -(box.top + edge - e.clientY) / edge;
      else if (e.clientY > box.bottom - edge) depth = Math.min(1, (e.clientY - box.bottom + edge) / edge);
    }
    var before = depth ? list.scrollTop : 0;
    if (depth) list.scrollTop += depth * 1.4 * (rolled ? Math.min(50, now - rolled) : 16);
    var moving = !!depth && list.scrollTop !== before;
    rolled = moving ? now : 0;
    return moving;
  };
  var stopDrag = function () {
    clearSpot();
    if (chip) chip.remove();
    if (dragged !== null) { mark(null); say(''); }
    clearInterval(scroller);
    cancelAnimationFrame(frame);
    side = '';
    frame = 0;
    document.documentElement.classList.remove('sx-dragging', 'sx-moving');
    if (slot) slot.el.classList.remove('sx-before', 'sx-after');
    slot = null;
    press = chip = dragged = list = null;
    rolled = 0;
  };
  /* O mouse avisa muito mais vezes do que a tela desenha, então tudo é feito uma vez por quadro */
  var follow = function (now) {
    frame = 0;
    if (!chip) return;
    var x = Math.max(0, Math.min(at.clientX + 14, innerWidth - chipSize[0] - 4)), y = Math.max(0, Math.min(at.clientY + 14, innerHeight - chipSize[1] - 4));
    chip.style.transform = 'translate3d(' + x + 'px,' + y + 'px,0)';
    if (dragged === 'tab') aim(at);
    else {
      var tab = tabUnder(at);
      mark(tab && tab.el);
      if (scrollList(at, now)) frame = requestAnimationFrame(follow);
      aimSound(at);
    }
    scrollTabs(at);
  };
  document.addEventListener('wheel', function () { if (chip && !frame) frame = requestAnimationFrame(follow); }, { capture: true, passive: true });
  var swallow = function (e) { e.preventDefault(); e.stopPropagation(); };
  document.addEventListener('dragstart', function (e) { if (e.target.closest && e.target.closest('[id^="sound-"],img,a')) e.preventDefault(); }, true);
  document.addEventListener('pointerdown', function (e) {
    stopDrag();
    var el = e.button === 0 && e.target.closest && e.target.closest('[id^="sound-"]');
    var inner = el && e.target.closest('button,input');
    if (el && (!inner || inner.contains(el))) press = { el: el, id: Number(el.id.slice(6)), x: e.clientX, y: e.clientY };
    var tab = e.button === 0 && !(e.target.closest && e.target.closest('.v-icon')) && tabAt(e);
    if (tab) press = { el: tab.el, id: 'tab', tab: tab.id, x: e.clientX, y: e.clientY };
  }, true);
  /* Sem isto, arrastar por cima do filtro vira seleção de texto e ele rouba o foco dos atalhos */
  document.addEventListener('mousedown', function (e) {
    if (!press) return;
    e.preventDefault();
    if (writable(document.activeElement)) document.activeElement.blur();
  }, true);
  document.addEventListener('pointermove', function (e) {
    if (!press) return;
    if (!(e.buttons & 1)) return stopDrag();
    if (dragged === null) {
      if (Math.hypot(e.clientX - press.x, e.clientY - press.y) < 8) return;
      var sound = press.id === 'tab' ? window.sxStore.getters.tabs[press.tab] : findSound(press.id);
      if (!sound) return stopDrag();
      dragged = press.id;
      list = press.el.closest('#list-view,#grid-view');
      press.el.dispatchEvent(new Event('mouseleave'));
      try { document.documentElement.setPointerCapture(e.pointerId); } catch (x) { /* segue sem captura */ }
      document.documentElement.classList.add('sx-dragging');
      if (press.id !== 'tab') { document.documentElement.classList.add('sx-moving'); say(t(window.sxCanOrder() ? 'dropOrder' : 'dropHint'), true); }
      chip = document.createElement('div');
      chip.className = 'sx-grab';
      chip.textContent = sound.name;
      (document.querySelector('.v-application') || document.body).appendChild(chip);
      chipSize = [chip.offsetWidth, chip.offsetHeight];
    }
    at = { clientX: e.clientX, clientY: e.clientY };
    if (!frame) frame = requestAnimationFrame(follow);
  }, true);
  document.addEventListener('pointerup', function (e) {
    if (dragged === null) { press = null; return; }
    if (dragged === 'tab') aim(e);
    if (dragged !== 'tab') aimSound(e);
    var tab = tabUnder(e), sound = dragged, from = press && press.tab, to = slot, place = spot;
    stopDrag();
    /* O soltar também conta como clique, e tocaria o som */
    document.addEventListener('click', swallow, true);
    setTimeout(function () { document.removeEventListener('click', swallow, true); }, 50);
    if (sound === 'tab') { if (to) moveTab(from, to.index); return; }
    if (place) return orderSound(sound, place);
    var target = tab && window.sxStore.getters.tabs[tab.id];
    if (target && !target.sounds.some(function (s) { return s.id === sound; })) window.sxMove(sound, tab.id);
  }, true);
  document.addEventListener('pointercancel', stopDrag, true);
  window.addEventListener('blur', stopDrag);
  window.addEventListener('keydown', function (e) { if (e.key === 'Escape' && dragged !== null) { swallow(e); stopDrag(); } }, true);

  var fileOver = function (e) {
    if (!hasFiles(e)) return;
    document.documentElement.classList.add('sx-files');
    var tab = tabAt(e), tabs = window.sxStore.getters.tabs;
    mark(tab && tab.el);
    var target = tabs[tab ? tab.id : window.sxStore.getters.activeTabIndex];
    say(target ? t('copyTo') + ' ' + target.name : t('newTab'));
    e.preventDefault();
    e.dataTransfer.dropEffect = 'copy';
  };
  /* Ao trocar de elemento o WebKit só manda dragenter, e o dragover fica para o próximo movimento */
  document.addEventListener('dragenter', fileOver, true);
  document.addEventListener('dragover', fileOver, true);
  document.addEventListener('dragleave', function (e) { if (!e.relatedTarget && dragged === null) { document.documentElement.classList.remove('sx-files'); mark(null); say(''); } }, true);
  document.addEventListener('drop', function (e) {
    if (!hasFiles(e)) return;
    var tab = tabAt(e);
    e.preventDefault();
    e.stopPropagation();
    document.documentElement.classList.remove('sx-files');
    mark(null);
    var id = tab ? tab.id : window.sxStore.getters.activeTabIndex, target = window.sxStore.getters.tabs[id], before = window.sxStore.getters.tabs.length;
    window.importDropped(id).then(function (ok) {
      return reload().then(function () { var added = window.sxStore.getters.tabs[before]; say(!ok ? t('copyFail') : added ? t('added') + ' ' + added.name : target ? t('copied') + ' ' + target.name : ''); });
    });
  }, true);

  /* Se o som acaba com o botão apertado na barra, ela some sem avisar que o arrasto terminou */
  var letGo = function () {
    setTimeout(function () { if (window.sxStore && window.sxStore.getters.isDraggingSeekbar) window.sxStore.commit('setIsDraggingSeekbar', false); }, 100);
  };
  document.addEventListener('pointerup', letGo, true);
  window.addEventListener('blur', letGo);
  /* Com uma janela aberta, espaço, setas e letras não podem mexer no que está atrás */
  window.sxModal = function () { return !!document.querySelector('.v-dialog--active,dialog[open],.v-menu__content.menuable__content__active,.sx-menu'); };
  /* Fecha os menus do botão direito (os de posição solta). As listas das configurações ficam de fora, senão o Esc fechava a janela junto */
  var closeMenus = function () {
    Array.prototype.forEach.call(document.querySelectorAll('.v-menu__content.menuable__content__active .v-list'), function (list) {
      var menu = list.__vue__;
      while (menu && menu.$options.name !== 'v-menu') menu = menu.$parent;
      if (menu && menu.absolute) menu.isActive = false;
    });
  };
  /* Eles não pegam o foco, então o Esc do Vuetify não chega neles */
  document.addEventListener('keydown', function (e) {
    if (e.key !== 'Escape') return;
    /* Visto antes de fechar: fechando, a opção perde o foco */
    var inside = cameFrom && contextItems().indexOf(document.activeElement) >= 0;
    closeMenus();
    if (inside) { swallow(e); setTimeout(goBack); }
  }, true);
  /* Outro botão direito não fecha o que já está aberto, e eles se empilhavam */
  document.addEventListener('contextmenu', function (e) { if (!e.target.closest('.v-menu__content')) closeMenus(); }, true);
  /* O mesmo menu pelo teclado: tecla Menu ou Shift+F10 abre, setas andam, Enter escolhe, Esc e Tab voltam */
  var cameFrom = null;
  var contextItems = function () {
    var all = document.querySelectorAll('.v-menu__content.menuable__content__active .v-list');
    for (var i = 0; i < all.length; i++) {
      var menu = all[i].__vue__;
      while (menu && menu.$options.name !== 'v-menu') menu = menu.$parent;
      if (menu && menu.absolute) return [].slice.call(all[i].querySelectorAll('.v-list-item[tabindex="0"]'));
    }
    return [];
  };
  var goBack = function () { if (cameFrom && cameFrom.isConnected) cameFrom.focus(); cameFrom = null; };
  document.addEventListener('keydown', function (e) {
    if (e.key === 'ContextMenu' || (e.shiftKey && e.key === 'F10')) {
      var target = e.target.closest && e.target.closest('[id^="sound-"],.v-tab');
      if (!target) return;
      swallow(e);
      /* O WebKit mira o canto de baixo do elemento, que numa linha da lista cai fora dela */
      var box = target.getBoundingClientRect(), tries = 0;
      target.dispatchEvent(new MouseEvent('contextmenu', { bubbles: true, cancelable: true, button: 2, clientX: box.left + 16, clientY: box.top + box.height / 2 }));
      cameFrom = e.target;
      var enter = function () {
        var first = contextItems()[0];
        if (first) first.focus();
        if ((!first || document.activeElement !== first) && tries++ < 30) requestAnimationFrame(enter);
      };
      requestAnimationFrame(enter);
      return;
    }
    if (!cameFrom) return;
    var items = contextItems(), at = items.indexOf(document.activeElement);
    if (at < 0) return;
    var to = { ArrowDown: at + 1, ArrowUp: at - 1, Home: 0, End: items.length - 1 }[e.key];
    if (to !== undefined) { swallow(e); items[(to + items.length) % items.length].focus(); }
    else if (e.key === 'Tab') { swallow(e); closeMenus(); goBack(); }
    else if (e.key === 'Enter' || e.key === ' ') {
      swallow(e);
      /* Volta antes de escolher: se a opção abrir uma janela, é para cá que o foco retorna */
      var item = items[at];
      goBack();
      item.click();
    }
  }, true);
  /* Arrastar o volume manda dezenas de valores por segundo, e cada um regrava a configuração */
  var volume = null, volumeTimer = null;
  window.sxVolume = function (settings) {
    volume = settings;
    if (!volumeTimer) volumeTimer = setTimeout(function () { volumeTimer = null; window.changeSettings(volume); }, 80);
  };
  /* O download grava na aba em que começou, mesmo que a pessoa troque de aba no meio */
  window.sxRefresh = function (index) { return window.refreshTab(index).then(reload); };
  window.sxReset = function () { if (F) reset(); };
  window.sxMeta = function (s) {
    var ms = F && F.length[s.path], sec = Math.max(1, Math.round(ms / 1000));
    return { type: ext(s), length: ms ? Math.floor(sec / 60) + ':' + String(sec % 60).padStart(2, '0') : '' };
  };

  window.sxInit = function (Vue) {
    var saved = '';
    try { saved = localStorage.getItem('sx-group') || ''; } catch (e) { /* sem armazenamento */ }
    Vue.observable(size);
    Vue.observable(lines);
    Vue.observable(between);
    /* Cada linha olha so o proprio estado: tocar um som nao redesenha a aba inteira */
    var rows = {}, lit = [];
    var row = function (id) { return rows[id] || (rows[id] = Vue.observable({ s: '' })); };
    window.sxRow = function (id) { var s = row(id).s; return { 'sx-playing': s !== '', 'sx-paused': s === 'paused' }; };
    setTimeout(function () {
      window.sxStore.watch(function (state, getters) {
        return getters.currentPlaying.map(function (p) { return p.sound ? p.sound.id + ':' + (p.paused ? 1 : 0) : ''; }).join();
      }, function () {
        var next = {};
        window.sxStore.getters.currentPlaying.forEach(function (p) {
          if (p.sound) next[p.sound.id] = p.paused && next[p.sound.id] !== 'playing' ? 'paused' : 'playing';
        });
        lit.concat(Object.keys(next)).forEach(function (id) { row(id).s = next[id] || ''; });
        lit = Object.keys(next);
      }, { immediate: true });
    }, 0);
    var lockSaved = '';
    try { lockSaved = localStorage.getItem('sx-lock') || ''; } catch (e) { /* sem armazenamento */ }
    var L = Vue.observable({ on: lockSaved === '1' });
    window.sxLocked = function () { return L.on; };
    window.sxCanOrder = function () { return !L.on && !F.group && !window.sxStore.getters.showFavorites; };
    Vue.component('SxLock', { render: function (h) {
      return h('button', { class: ['v-btn', 'v-size--default', 'mb-2'], attrs: { type: 'button', 'aria-pressed': String(L.on) }, on: { click: function () {
        L.on = !L.on;
        try { localStorage.setItem('sx-lock', L.on ? '1' : ''); } catch (e) { /* sem armazenamento */ }
      } } }, [h('span', { class: 'v-btn__content' }, [h('i', { class: ['v-icon', 'v-icon--left', 'mdi', L.on ? 'mdi-lock' : 'mdi-lock-open-variant'], attrs: { 'aria-hidden': 'true' } }), t(L.on ? 'locked' : 'unlocked')])]);
    } });
    F = Vue.observable({ tab: null, q: '', type: '', fav: false, key: false, group: saved, length: {} });
    /* Medir opus e m4a abre um ffprobe por arquivo, então a duração fica guardada enquanto o arquivo não mudar */
    var known = {};
    try { known = JSON.parse(localStorage.getItem('sx-lengths')) || {}; } catch (e) { /* sem armazenamento */ }

    /* Os atalhos globais não podem disparar enquanto se escreve */
    var typingTimer;
    var typing = function (on) {
      clearInterval(typingTimer);
      if (window.setTyping) window.setTyping(on);
      /* Um campo que some da tela nem sempre avisa que perdeu o foco */
      if (on) typingTimer = setInterval(function () { if (!document.hasFocus() || !writable(document.activeElement)) typing(false); }, 500);
    };
    /* Escrever num campo não pode acionar as teclas da janela (espaço, setas, launchpad) */
    document.body.addEventListener('keydown', function (e) { if (writable(e.target) && !e.ctrlKey) e.stopPropagation(); });
    document.addEventListener('focusin', function (e) { typing(writable(e.target)); });
    document.addEventListener('focusout', function () { typing(false); });
    window.addEventListener('blur', function () { typing(false); });
    window.addEventListener('focus', function () { typing(writable(document.activeElement)); });

    Vue.component('SxPause', { render: function (h) {
      var playing = this.$store.getters.currentPlayingSounds, paused = playing.some(function (s) { return s.paused; });
      var label = t(paused ? 'resume' : 'pause');
      return h('button', { class: 'sx-pause', attrs: { type: 'button', title: label, 'aria-label': label, disabled: !playing.length }, on: { click: function () {
        window.toggleSoundPlayback().then(window.sxPaused);
      } } }, [h('i', { class: ['mdi', paused ? 'mdi-play' : 'mdi-pause'], attrs: { 'aria-hidden': 'true' } })]);
    } });

    /* Aviso de microfone mudo, com botão para falar por cima do áudio */
    var note0 = null;
    try { note0 = localStorage.getItem('sx-mute-note'); } catch (e) { /* sem armazenamento */ }
    var MN = Vue.observable({ on: note0 !== '0', dismissed: false, talking: false });
    var notified = false, quietTimer;
    window.sxMuteNote = function () { return MN.on; };
    window.sxSetMuteNote = function (on) {
      MN.on = !!on;
      if (on) MN.dismissed = false;
      try { localStorage.setItem('sx-mute-note', on ? '1' : '0'); } catch (e) { /* sem armazenamento */ }
    };
    var talk = function (on) { MN.talking = on; window.talkOver(on); };
    Vue.component('SxMute', {
      computed: {
        state: function () {
          /* A prévia não mexe no microfone */
          var playing = this.$store.getters.currentPlayingSounds.filter(function (s) { return !window.sxWasPreview(s.id); });
          if (!playing.length) return 'quiet';
          if (!this.$store.getters.settings.muteDuringPlayback) return 'open';
          if (MN.talking) return playing.some(function (s) { return !s.paused; }) ? 'talking' : 'held';
          return playing.some(function (s) { return !s.paused; }) ? 'muted' : 'open';
        }
      },
      watch: {
        state: function (now) {
          clearTimeout(quietTimer);
          /* Trocar de áudio passa um instante sem nada tocando, isso não encerra a conversa */
          if (now === 'quiet') quietTimer = setTimeout(function () { MN.dismissed = false; if (MN.talking) talk(false); }, 700);
          /* Desligar a opção nas configurações também encerra o falar por cima */
          if (now === 'open' && MN.talking) talk(false);
          this.tell();
        }
      },
      mounted: function () { window.addEventListener('blur', this.tell); },
      beforeDestroy: function () { window.removeEventListener('blur', this.tell); },
      methods: {
        /* Notificação do sistema, uma vez, para quem está com outra janela na frente */
        tell: function () {
          if (notified || !MN.on || this.state !== 'muted' || document.hasFocus()) return;
          notified = true;
          window.notify('Quackdux', t('mnBody'));
        }
      },
      render: function (h) {
        var button = function (label, main, click) {
          /* O espaço aperta o botão em foco, sem chegar no atalho de pausar */
          return h('button', { class: ['sx-chip', { 'sx-active': main }], attrs: { type: 'button' }, on: { click: function (e) { e.currentTarget.blur(); click(); }, keydown: function (e) { if (e.code === 'Space') e.stopPropagation(); } } }, t(label));
        };
        var bar = function (text, buttons) {
          return h('div', { class: 'sx-mutebar', attrs: { role: 'status' } }, [h('i', { class: ['mdi', text === 'mnMuted' ? 'mdi-volume-mute' : 'mdi-volume-high'], attrs: { 'aria-hidden': 'true' } }), h('span', t(text))].concat(buttons));
        };
        if (this.state === 'talking' || this.state === 'held') return bar(this.state === 'held' ? 'mnTalkPause' : 'mnTalking', [button('mnAgain', true, function () { talk(false); })]);
        if (this.state !== 'muted' || !MN.on || MN.dismissed) return h();
        return bar('mnMuted', [
          button('mnTalk', true, function () { talk(true); }),
          button('mnOk', false, function () { MN.dismissed = true; }),
          button('mnNever', false, function () { window.sxSetMuteNote(false); })
        ]);
      }
    });

    /* Adicionar aba, abrir a pasta e recarregar num botão só */
    Vue.component('SxTabMenu', {
      data: function () { return { open: false, place: {} }; },
      mounted: function () {
        var self = this;
        this.away = function (e) {
          if (!self.open || (e.type === 'keydown' ? e.key !== 'Escape' : self.$el.contains(e.target))) return;
          self.open = false;
          /* Quem estava no menu pelo teclado volta para o botão */
          if (e.type === 'keydown' && self.$el.contains(document.activeElement)) self.$el.querySelector('.sx-tabmenu-btn').focus();
        };
        document.addEventListener('pointerdown', this.away, true);
        document.addEventListener('keydown', this.away, true);
      },
      beforeDestroy: function () {
        document.removeEventListener('pointerdown', this.away, true);
        document.removeEventListener('keydown', this.away, true);
      },
      render: function (h) {
        var self = this, store = this.$store, tabs = store.getters.tabs, tab = store.getters.currentTab;
        var button = function (cls, icon, label, disabled, click, extra) {
          var attrs = { type: 'button', disabled: disabled };
          Object.keys(extra || {}).forEach(function (k) { attrs[k] = extra[k]; });
          /* detail é 0 quando o clique vem do teclado, e aí o foco não pode sumir */
          return h('button', { class: cls, attrs: attrs, on: { click: function (e) { if (e.detail) e.currentTarget.blur(); click(e); } } },
            [h('span', { class: 'v-btn__content' }, [h('i', { class: ['v-icon', 'v-icon--left', 'mdi', icon], attrs: { 'aria-hidden': 'true' } }), label])]);
        };
        var main = ['v-btn', 'v-size--default', 'mb-2'];
        /* Sem nenhuma aba o botão adiciona direto, que é o que a tela de boas-vindas pede */
        if (!tabs.length) return button(main, 'mdi-folder-plus', this.$t('actions.addTab'), false, function () { store.dispatch('addTab'); });
        var item = function (icon, label, disabled, click) {
          return button(['sx-menu-item'], icon, label, disabled, function () { self.open = false; click(); });
        };
        var leave = function (e) { if (e.relatedTarget && !self.$el.contains(e.relatedTarget)) self.open = false; };
        return h('div', { class: 'sx-tabmenu', on: { focusout: leave } }, [
          button(main.concat('sx-tabmenu-btn'), 'mdi-folder-plus', t('mnTabs'), false, function (e) {
            /* Fixo na janela: a coluna dos botões corta o que passa da largura dela */
            var at = self.$el.getBoundingClientRect();
            self.place = { top: at.top + 42 + 'px', right: window.innerWidth - at.right + 'px' };
            self.open = !self.open;
            if (self.open && !e.detail) self.$nextTick(function () { self.$el.querySelector('.sx-menu-item').focus(); });
          }, { 'aria-expanded': String(this.open) }),
          this.open ? h('div', { class: 'sx-menu', style: this.place }, [
            item('mdi-folder-plus', this.$t('actions.addTab'), false, function () { store.dispatch('addTab'); }),
            item('mdi-folder', this.$t('actions.openFolder'), !tab || store.getters.showFavorites, function () { window.openFolder(tab.id); }),
            item('mdi-folder-refresh-outline', this.$t('actions.reloadSounds'), false, function () { store.dispatch('refreshTab'); })
          ]) : null
        ]);
      }
    });

    Vue.component('SxLogo', { render: function (h) {
      return h('span', { class: 'sx-logo', attrs: { role: 'img', 'aria-label': 'Quackdux' }, domProps: { innerHTML: LOGO } });
    } });

    /* Opções do download: formato e volume ficam guardados, nome e trecho valem só para o próximo */
    var keep = function (k, v) { try { if (v === undefined) return localStorage.getItem(k); localStorage.setItem(k, v); } catch (e) { return null; } };
    var D = Vue.observable({ format: ['original', 'opus', 'm4a', 'flac', 'mp3', 'video'].indexOf(keep('sx-dl-format')) >= 0 ? keep('sx-dl-format') : 'original', name: '', start: '', end: '' });
    var timeOk = function (v) { return !v.trim() || /^(\d{1,4}:){0,2}\d{1,5}(\.\d+)?$/.test(v.trim()); };
    var secs = function (v) { return v.trim().split(':').reduce(function (n, p) { return n * 60 + Number(p); }, 0); };
    window.sxDlValid = function (length) {
      if (!timeOk(D.start) || !timeOk(D.end)) return false;
      if (length && D.start.trim() && secs(D.start) >= length) return false;
      return !D.end.trim() || secs(D.end) > secs(D.start);
    };
    window.sxDlReset = function () { D.name = D.start = D.end = ''; };
    window.sxDownload = function (url) { return window.startYoutubeDLDownload(url, D.format, D.name.trim(), D.start.trim(), D.end.trim()); };
    window.sxTime = function (sec) { sec = Math.round(sec || 0); return sec ? ' · ' + time(sec * 1000) : ''; };
    /* Corte pela ondinha: baixa só o áudio e os dois marcadores preenchem "começa em" e "termina em" */
    var W = Vue.observable({ url: '', state: 'idle', peaks: [], length: 0, file: '', playing: false });
    var trimmed = ''; /* link ao qual pertencem os tempos de começo e fim */
    var clock = function (v) {
      var tenths = Math.round(v * 10), h = Math.floor(tenths / 36000), m = Math.floor(tenths / 600) % 60, s = (tenths % 600) / 10;
      return (h ? h + ':' + String(m).padStart(2, '0') : m) + ':' + (s < 10 ? '0' : '') + s;
    };
    Vue.component('SxTrim', { props: { url: String, open: Boolean },
      watch: { url: function () { this.drop(); }, open: function (v) { if (!v) this.release(); } },
      /* Com a janela escondida na bandeja não há onde apertar parar */
      mounted: function () { document.addEventListener('visibilitychange', this.hush); },
      beforeDestroy: function () {
        document.removeEventListener('visibilitychange', this.hush);
        this.release();
        trimmed = '';
      },
      /* O botão apertado some quando o estado muda, e o foco do teclado ia junto */
      beforeUpdate: function () { this.focused = !!this.$el.contains && this.$el.contains(document.activeElement); },
      updated: function () {
        if (!this.focused || this.$el.contains(document.activeElement)) return;
        var next = this.$el.querySelector && this.$el.querySelector('button');
        if (next) next.focus();
      },
      methods: {
        /* Ao fechar a janela ou trocar o link: para a prévia e o download, e apaga o áudio baixado */
        release: function () {
          this.hush();
          if (this.audio) { this.audio.removeAttribute('src'); this.audio.load(); this.audio = null; }
          if (W.state === 'idle') return;
          W.state = 'idle'; W.url = ''; W.file = ''; W.peaks = [];
          window.stopWaveform();
        },
        drop: function () {
          var url = (this.url || '').trim();
          /* Só apaga os tempos escolhidos na onda de outro link. O que foi digitado antes de colar fica */
          if (trimmed && url !== trimmed) { D.start = D.end = ''; trimmed = ''; }
          if (W.url !== url) this.release();
        },
        load: function () {
          var url = this.url.trim();
          W.url = url; W.state = 'loading';
          window.getWaveform(url).then(function (r) {
            if (W.url !== url || W.state !== 'loading') return;
            if (!r) { W.state = 'error'; return; }
            W.peaks = r.peaks; W.length = r.length; W.file = r.file; W.state = 'ready';
            trimmed = url;
          }, function () { if (W.url === url) W.state = 'error'; });
        },
        span: function () {
          var a = D.start.trim() && timeOk(D.start) ? secs(D.start) : 0;
          var b = D.end.trim() && timeOk(D.end) ? secs(D.end) : W.length;
          a = Math.min(Math.max(a, 0), W.length);
          return [a, Math.min(Math.max(b, a), W.length)];
        },
        move: function (which, at) {
          var s = this.span(), gap = Math.min(0.5, W.length);
          this.hush();
          if (which === 0) { at = Math.max(0, Math.min(at, s[1] - gap)); D.start = at < 0.05 ? '' : clock(at); }
          else { at = Math.min(W.length, Math.max(at, s[0] + gap)); D.end = at > W.length - 0.05 ? '' : clock(at); }
        },
        at: function (e) {
          var box = this.$refs.wave.getBoundingClientRect();
          return Math.min(1, Math.max(0, (e.clientX - box.left) / box.width)) * W.length;
        },
        down: function (e) {
          if (e.button) return;
          var s = this.span(), at = this.at(e);
          this.drag = Math.abs(at - s[0]) <= Math.abs(at - s[1]) ? 0 : 1;
          this.$refs.wave.setPointerCapture(e.pointerId);
          this.move(this.drag, at);
          e.preventDefault();
          /* Num vídeo longo o arrasto é grosso: o marcador já fica com o foco para acertar pelas setas */
          var grip = this.$el.querySelectorAll('.sx-wave-grip')[this.drag];
          if (grip) grip.focus();
        },
        slide: function (e) {
          if (this.drag == null) return;
          if (!(e.buttons & 1)) return this.lift();
          this.move(this.drag, this.at(e));
        },
        lift: function () { this.drag = null; },
        key: function (which, e) {
          var step = e.shiftKey ? 5 : 0.5, now = this.span()[which];
          var to = { ArrowLeft: now - step, ArrowDown: now - step, ArrowRight: now + step, ArrowUp: now + step,
            PageDown: now - 60, PageUp: now + 60, Home: 0, End: W.length }[e.key];
          /* Esc continua fechando a janela e Tab continua andando */
          if (to === undefined) return;
          e.stopPropagation();
          e.preventDefault();
          this.move(which, to);
        },
        hush: function () {
          if (this.audio) this.audio.pause();
          cancelAnimationFrame(this.frame);
          W.playing = false;
        },
        play: function () {
          if (W.playing) return this.hush();
          var self = this, s = this.span(), audio = this.audio || (this.audio = new Audio());
          var src = 'file://' + encodeURI(W.file).replace(/#/g, '%23').replace(/\?/g, '%3F');
          if (audio.sxFile !== src) audio.sxFile = audio.src = src;
          /* play() precisa sair de dentro do clique: chamado depois, o WebKit bloqueia */
          audio.currentTime = s[0];
          audio.volume = Math.min(1, Math.max(0, this.$store.getters.settings.localVolume / 100));
          W.playing = true;
          audio.play().catch(function () { audio.sxFile = ''; self.hush(); });
          /* Os quadros param com a janela escondida, e a prévia passava do fim */
          audio.ontimeupdate = function () { if (audio.currentTime >= s[1]) self.hush(); };
          var tick = function () {
            if (self.$refs.head) self.$refs.head.style.left = Math.max(s[0], audio.currentTime) / W.length * 100 + '%';
            if (audio.ended || audio.currentTime >= s[1]) return self.hush();
            self.frame = requestAnimationFrame(tick);
          };
          tick();
        }
      },
      render: function (h) {
        var self = this, url = (this.url || '').trim();
        if (!/^https?:\/\/\S+$/.test(url)) return null;
        var button = function (icon, text, click) {
          return h('button', { class: 'sx-trim-btn', attrs: { type: 'button' }, on: { click: click } }, [h('i', { class: ['mdi', icon], attrs: { 'aria-hidden': 'true' } }), text]);
        };
        if (W.url !== url || W.state === 'idle') return h('div', { class: 'sx-trim' }, [button('mdi-waveform', t('trimOpen'), this.load)]);
        if (W.state === 'loading') return h('div', { class: 'sx-trim sx-trim-row' }, [h('span', { attrs: { role: 'status' } }, t('trimLoading')), button('mdi-close', t('trimCancel'), this.release)]);
        if (W.state === 'error') return h('div', { class: 'sx-trim sx-trim-row' }, [h('span', { class: 'sx-trim-bad', attrs: { role: 'alert' } }, t('trimFail')), button('mdi-refresh', t('trimOpen'), this.load)]);
        var s = this.span(), pct = function (v) { return v / W.length * 100 + '%'; };
        var d = W.peaks.map(function (p, i) { var y = Math.max(1, p * 0.48); return 'M' + (i + 0.5) + ' ' + (50 - y) + 'V' + (50 + y); }).join('');
        var handle = function (which) {
          return h('button', { class: ['sx-wave-grip', which ? 'sx-wave-end' : ''], style: { left: pct(s[which]) },
            attrs: { type: 'button', role: 'slider', 'aria-label': t(which ? 'trimTo' : 'trimFrom'), 'aria-valuemin': '0', 'aria-valuemax': String(Math.round(W.length)), 'aria-valuenow': String(Math.round(s[which])), 'aria-valuetext': clock(s[which]) },
            on: { keydown: function (e) { self.key(which, e); } } });
        };
        return h('div', { class: 'sx-trim' }, [
          h('div', { ref: 'wave', class: 'sx-wave', on: { pointerdown: this.down, pointermove: this.slide, pointerup: this.lift, pointercancel: this.lift } }, [
            h('svg', { attrs: { viewBox: '0 0 ' + W.peaks.length + ' 100', preserveAspectRatio: 'none', 'aria-hidden': 'true' } }, [h('path', { attrs: { d: d } })]),
            h('div', { class: 'sx-wave-out', style: { left: '0', width: pct(s[0]) } }),
            h('div', { class: 'sx-wave-out', style: { left: pct(s[1]), right: '0' } }),
            h('div', { ref: 'head', class: 'sx-wave-head', style: { display: W.playing ? '' : 'none' } }),
            handle(0), handle(1)
          ]),
          h('div', { class: 'sx-trim-row' }, [
            button(W.playing ? 'mdi-stop' : 'mdi-play', t(W.playing ? 'trimStop' : 'trimPlay'), this.play),
            h('span', { class: 'sx-trim-time' }, clock(s[0]) + '  →  ' + clock(s[1]) + '  (' + clock(s[1] - s[0]) + ')'),
            D.start || D.end ? button('mdi-arrow-expand-horizontal', t('trimAll'), function () { self.hush(); D.start = D.end = ''; }) : null
          ]),
          /* Acima de 10 minutos o arrasto não chega no segundo certo */
          W.length > 600 ? h('div', { class: 'sx-trim-row' }, t('trimKeys')) : null
        ]);
      }
    });

    Vue.component('SxDlOptions', { props: { url: String, open: Boolean }, render: function (h) {
      var field = function (key, label, hint, wrong) {
        return h('label', { class: ['sx-dl-field', { 'sx-dl-wrong': wrong }] }, [h('span', t(label)),
          h('input', { attrs: { type: 'text', placeholder: hint, spellcheck: 'false' }, domProps: { value: D[key] }, on: { input: function (e) { D[key] = e.target.value; } } })]);
      };
      var pick = function (value, label) {
        return h('button', { class: { 'sx-on': D.format === value }, attrs: { type: 'button', 'aria-pressed': String(D.format === value) }, on: { click: function () { D.format = value; keep('sx-dl-format', value); } } }, label);
      };
      var url = this.url, open = this.open;
      return h('div', { class: 'sx-dl' }, [
        h('div', { class: 'sx-dl-row' }, [h('div', { class: 'sx-dl-format' }, [pick('original', t('dlOriginal')), pick('opus', 'Opus'), pick('m4a', 'M4A'), pick('flac', 'FLAC'), pick('mp3', 'MP3'), pick('video', t('dlVideo'))])]),
        h('div', { class: 'sx-dl-row' }, [field('name', 'dlName', ''), field('start', 'dlStart', '0:00', !timeOk(D.start)), field('end', 'dlEnd', '0:00', !timeOk(D.end))]),
        h('SxTrim', { props: { url: url, open: open } })
      ]);
    } });

    Vue.component('SxAbout', { props: { open: { type: Function, required: true } }, render: function (h) {
      var open = this.open;
      var link = function (icon, text, click) {
        return h('button', { class: 'sx-link', attrs: { type: 'button' }, on: { click: click } }, [h('i', { class: ['mdi', icon], attrs: { 'aria-hidden': 'true' } }), text]);
      };
      var to = function (url) { return function () { open(url); }; };
      return h('div', { class: 'sx-about' }, [
        h('div', { class: 'sx-me' }, [h('SxLogo'), h('div', [h('strong', 'Quackdux'), h('p', t('madeBy'))])]),
        CONTACT ? link('mdi-discord', t('contact') + ' ' + CONTACT, function () {
          if (/^https:/.test(CONTACT)) return open(CONTACT);
          var field = document.createElement('textarea');
          field.value = CONTACT;
          document.querySelector('.sx-about').appendChild(field);
          field.select();
          document.execCommand('copy');
          field.remove();
          say(t('copied2') + ' ' + CONTACT);
        }) : null,
        link('mdi-github', 'github.com/tty1323', to('https://github.com/tty1323')),
        link('mdi-github', t('myCode'), to('https://github.com/tty1323/Quackdux')),
        h('p', { class: 'sx-origin' }, t('basedOn')),
        link('mdi-discord', t('origDiscord'), to('https://discord.gg/4HwSGN4Ec2')),
        link('mdi-github', t('origCode'), to('https://github.com/Soundux/Soundux')),
        link('mdi-web', t('origSite'), to('https://soundux.rocks')),
        link('mdi-coffee-outline', t('origSupport'), to('https://ko-fi.com/soundux')),
        link('mdi-scale-balance', t('license'), to('https://www.gnu.org/licenses/gpl-3.0.html'))
      ]);
    } });

    /* Escolha do app que recebe o som. Nada é escolhido sozinho: a lista só mostra o que está aberto */
    Vue.component('SxOutput', {
      data: function () { return { open: false }; },
      computed: {
        apps: function () { return this.$store.getters.outputs; },
        picked: function () { return this.$store.getters.selectedOutputs; },
        many: function () { return this.$store.getters.settings.allowMultipleOutputs; },
        off: function () { return this.$store.getters.settings.useAsDefaultDevice; }
      },
      mounted: function () {
        var self = this;
        this.load();
        this.slow = setInterval(function () { if (!self.open && !document.hidden) self.load(); }, 5000);
        this.away = function (e) { if (self.open && !self.$el.contains(e.target)) self.toggle(false); };
        this.keys = function (e) { if (self.open && e.key === 'Escape') { swallow(e); self.toggle(false); self.$refs.button.focus(); } };
        document.addEventListener('pointerdown', this.away, true);
        window.addEventListener('keydown', this.keys, true);
      },
      beforeDestroy: function () {
        clearInterval(this.slow);
        clearInterval(this.fast);
        document.removeEventListener('pointerdown', this.away, true);
        window.removeEventListener('keydown', this.keys, true);
      },
      methods: {
        load: function () {
          var store = this.$store;
          return window.getOutputs().then(function (list) { if (list && JSON.stringify(list) !== JSON.stringify(store.getters.outputs)) store.commit('setOutputs', list); });
        },
        toggle: function (on) {
          clearInterval(this.fast);
          this.open = on;
          if (on) { this.load(); this.fast = setInterval(this.load, 1500); }
        },
        has: function (app) { return this.picked.some(function (p) { return p.application === app.application; }); },
        pick: function (app) {
          var rest = this.picked.filter(function (p) { return !app || p.application !== app.application; });
          var next = !app ? [] : !this.many ? [app] : this.has(app) ? rest : rest.concat([app]);
          this.$store.dispatch('setSelectedOutputs', next);
          if (!this.many) this.toggle(false);
        }
      },
      render: function (h) {
        var self = this, picked = this.picked, seen = {};
        var live = function (app) { return self.apps.some(function (a) { return a.application === app.application && a.active; }); };
        var apps = this.apps.filter(function (a) { return seen[a.application] ? false : (seen[a.application] = true); });
        var face = function (app) {
          return app && app.appIcon ? h('img', { attrs: { src: 'data:image/png;base64,' + app.appIcon, alt: '' } })
            : h('span', { class: 'sx-face', attrs: { 'aria-hidden': 'true' } }, app ? app.application.charAt(0).toUpperCase() : [h('i', { class: 'mdi mdi-headphones' })]);
        };
        var row = function (app, on) {
          var ready = app && live(app);
          return h('button', { key: app ? app.application : '', class: ['sx-app', { 'sx-active': on }], attrs: { type: 'button', role: self.many && app ? 'menuitemcheckbox' : 'menuitemradio', 'aria-checked': String(on) }, on: { click: function () { self.pick(app); } } }, [
            face(app),
            h('span', { class: 'sx-names' }, [h('b', app ? app.application : t('nobody')), h('small', { class: { 'sx-live': ready } }, app ? t(ready ? 'open' : 'closed') : t('nobodyHint'))]),
            h('i', { class: ['mdi', on ? (self.many && app ? 'mdi-checkbox-marked' : 'mdi-check') : (self.many && app ? 'mdi-checkbox-blank-outline' : '')], attrs: { 'aria-hidden': 'true' } })
          ]);
        };
        var name = this.off ? t('asMic') : !picked.length ? t('nobody') : picked.length === 1 ? picked[0].application : picked.length + ' ' + t('apps');
        return h('div', { class: ['sx-output', { 'sx-open': this.open }] }, [
          h('button', { ref: 'button', class: 'sx-output-button', attrs: { type: 'button', disabled: this.off, 'aria-haspopup': 'menu', 'aria-expanded': String(this.open) }, on: { click: function () { self.toggle(!self.open); } } }, [
            face(picked.length ? this.apps.filter(function (a) { return a.application === picked[0].application; })[0] || picked[0] : null),
            h('span', { class: 'sx-names' }, [h('small', t('send')), h('b', name)]),
            picked.length ? h('span', { class: ['sx-dot', { 'sx-live': picked.some(live) }], attrs: { title: t(picked.some(live) ? 'open' : 'closed') } }) : null,
            h('i', { class: 'mdi mdi-chevron-down', attrs: { 'aria-hidden': 'true' } })
          ]),
          this.open ? h('div', { class: 'sx-panel', attrs: { role: 'menu', 'aria-label': t('send') } }, [
            row(null, !picked.length)
          ].concat(apps.map(function (a) { return row(a, self.has(a)); }), apps.some(live) ? [] : [h('p', t('noApps'))], [
            h('label', { class: 'sx-many' }, [h('span', t('many')), h('input', { attrs: { type: 'checkbox' }, domProps: { checked: this.many }, on: { change: function (e) { self.$store.commit('setAllowMultipleOutputs', e.target.checked); self.$store.dispatch('saveSettings'); } } })])
          ])) : null
        ]);
      }
    });

    /* Lista própria: a do sistema abria com outra fonte */
    var GROUPS = [['', 'none'], ['type', 'type'], ['duration', 'duration'], ['letter', 'letter'], ['favorite', 'favorite']];
    Vue.component('SxSplit', {
      data: function () { return { open: false }; },
      mounted: function () {
        var self = this;
        this.away = function (e) { if (self.open && !self.$el.contains(e.target)) self.open = false; };
        this.keys = function (e) {
          if (!self.open) return;
          var items = [].slice.call(self.$el.querySelectorAll('[role=menuitemradio]')), at = items.indexOf(document.activeElement);
          if (e.key === 'Escape') { swallow(e); self.toggle(false); }
          else if (e.key === 'ArrowDown') { swallow(e); items[(at + 1) % items.length].focus(); }
          else if (e.key === 'ArrowUp') { swallow(e); items[(at - 1 + items.length) % items.length].focus(); }
          else if (e.key === 'Tab') self.open = false;
        };
        document.addEventListener('pointerdown', this.away, true);
        window.addEventListener('keydown', this.keys, true);
      },
      beforeDestroy: function () {
        document.removeEventListener('pointerdown', this.away, true);
        window.removeEventListener('keydown', this.keys, true);
      },
      methods: {
        toggle: function (on) {
          var self = this;
          this.open = on;
          this.$nextTick(function () { var el = on ? self.$el.querySelector('.sx-active') : self.$refs.button; if (el) el.focus(); });
        },
        pick: function (group) {
          F.group = group;
          try { localStorage.setItem('sx-group', group); } catch (x) { /* sem armazenamento */ }
          this.toggle(false);
        }
      },
      render: function (h) {
        var self = this, now = GROUPS.filter(function (g) { return g[0] === F.group; })[0] || GROUPS[0];
        return h('div', { class: 'sx-split' }, [
          h('span', { class: 'sx-split-label' }, t('split')),
          h('button', { ref: 'button', class: 'sx-split-button', attrs: { type: 'button', 'aria-haspopup': 'menu', 'aria-expanded': String(this.open), 'aria-label': t('split') + ' ' + t(now[1]) }, on: { click: function () { self.toggle(!self.open); } } }, [
            t(now[1]), h('i', { class: 'mdi mdi-chevron-down', attrs: { 'aria-hidden': 'true' } })
          ]),
          this.open ? h('div', { class: 'sx-panel', attrs: { role: 'menu', 'aria-label': t('split') } }, GROUPS.map(function (g) {
            var on = g === now;
            return h('button', { key: g[0], class: ['sx-app', { 'sx-active': on }], attrs: { type: 'button', role: 'menuitemradio', 'aria-checked': String(on) }, on: { click: function () { self.pick(g[0]); } } }, [h('span', t(g[1])), h('i', { class: ['mdi', on ? 'mdi-check' : ''], attrs: { 'aria-hidden': 'true' } })]);
          })) : null
        ]);
      }
    });

    return {
      name: 'SxBar',
      props: { tab: { type: Object, required: true } },
      computed: {
        paths: function () { return this.tab.sounds.map(function (s) { return s.path; }); },
        types: function () {
          var c = {};
          this.tab.sounds.forEach(function (s) { c[ext(s)] = (c[ext(s)] || 0) + 1; });
          return Object.keys(c).sort(function (a, b) { return c[b] - c[a] || a.localeCompare(b); }).map(function (k) { return [k, c[k]]; });
        }
      },
      watch: {
        'tab.id': { immediate: true, handler: function (id) { F.tab = id; reset(); } },
        types: function (now) { if (F.type && !now.some(function (x) { return x[0] === F.type; })) F.type = ''; },
        paths: { immediate: true, handler: function () {
          var missing = [], stamps = {}, found = {};
          this.tab.sounds.forEach(function (s) {
            if (s.path in F.length) return;
            var k = known[s.path];
            if (k && k[0] === s.modifiedDate) found[s.path] = k[1];
            else { missing.push(s.path); stamps[s.path] = s.modifiedDate; }
          });
          if (Object.keys(found).length) F.length = Object.assign({}, F.length, found);
          if (missing.length && window.getDurations) window.getDurations(missing).then(function (r) {
            if (!r) return;
            F.length = Object.assign({}, F.length, r);
            missing.forEach(function (p) { if (r[p]) known[p] = [stamps[p], r[p]]; });
            try { localStorage.setItem('sx-lengths', JSON.stringify(known)); } catch (e) { /* sem armazenamento */ }
          });
        } }
      },
      mounted: function () { window.addEventListener('resize', this.fade); this.fade(); },
      updated: function () { this.fade(); },
      beforeDestroy: function () { window.removeEventListener('resize', this.fade); },
      methods: {
        /* Some aos poucos do lado em que ainda tem botão escondido */
        fade: function () {
          var box = this.$refs.chips;
          if (!box) return;
          box.classList.toggle('sx-more-left', box.scrollLeft > 1);
          box.classList.toggle('sx-more-right', box.scrollLeft + box.clientWidth < box.scrollWidth - 1);
        }
      },
      render: function (h) {
        var sounds = this.tab.sounds;
        if (!sounds.length) return h();
        var chip = function (label, count, on, click) {
          return h('button', { class: ['sx-chip', { 'sx-active': on }], attrs: { type: 'button', 'aria-pressed': String(on) }, on: { click: click } }, [label, h('span', { class: 'sx-count' }, String(count))]);
        };
        var favs = sounds.filter(function (s) { return s.isFavorite; }).length, keys = sounds.filter(hasKey).length;
        var chips = [chip(t('all'), sounds.length, !F.type && !F.fav && !F.key && !F.q, reset)];
        var kinds = [];
        if (this.types.length > 1 || F.type) this.types.forEach(function (x) { kinds.push(chip(x[0], x[1], F.type === x[0], function () { F.type = F.type === x[0] ? '' : x[0]; })); });
        if (this.tab.id !== -1 && (favs || F.fav)) chips.push(chip(t('fav'), favs, F.fav, function () { F.fav = !F.fav; }));
        if (keys || F.key) chips.push(chip(t('key'), keys, F.key, function () { F.key = !F.key; }));
        if (kinds.length) chips = chips.concat(h('span', { class: 'sx-rule', attrs: { 'aria-hidden': 'true' } }), kinds);
        /* Para no primeiro que passa no filtro, sem filtrar e agrupar tudo uma segunda vez */
        var empty = !sounds.some(matching(plain(F.q.trim())));
        return h('div', { class: ['sx-bar', { 'sx-by-type': F.group === 'type' }] }, [
          h('label', { class: 'sx-filter' }, [
            h('i', { class: 'mdi mdi-filter-variant', attrs: { 'aria-hidden': 'true' } }),
            h('input', { attrs: { type: 'text', placeholder: t('filter'), 'aria-label': t('filter'), spellcheck: 'false' }, domProps: { value: F.q }, on: {
              input: function (e) { F.q = e.target.value; },
              keydown: function (e) { if (e.key === 'Escape') { F.q = ''; e.target.blur(); } if (!e.ctrlKey) e.stopPropagation(); }
            } })
          ]),
          h('div', { ref: 'chips', class: 'sx-chips', on: { '&scroll': this.fade, wheel: function (e) { var box = e.currentTarget; if (box.scrollWidth > box.clientWidth && !e.deltaX) { e.preventDefault(); box.scrollLeft += e.deltaY; } } } }, chips),
          h('SxSplit'),
          empty ? h('div', { class: 'sx-empty' }, [h('p', t('empty')), h('button', { class: 'sx-chip sx-active', attrs: { type: 'button' }, on: { click: reset } }, t('clear'))]) : null
        ]);
      }
    };
  };
})();
