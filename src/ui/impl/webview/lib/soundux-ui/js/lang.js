/* Quackdux: textos novos, consertos nas traduções do Soundux e escolha do idioma (GPLv3) */
(function () {
  var TXT = {
    pt: {
      langAuto: 'Automático (sistema)', trimOpen: 'Cortar com a ondinha', trimLoading: 'Baixando o áudio para desenhar a onda…', trimFail: 'Não deu para ler o áudio. Vídeos ao vivo não funcionam.', trimKeys: 'Setas movem 0,5 s (com Shift, 5 s). Page Up e Page Down movem 1 minuto.', mnTalkPause: 'Microfone ligado, o áudio está pausado', trimCancel: 'Cancelar', trimPlay: 'Ouvir o trecho', trimStop: 'Parar', trimAll: 'Usar inteiro', trimFrom: 'Começo do trecho', trimTo: 'Fim do trecho',
      mnNote: "Avisar quando o microfone estiver mudo", mnMuted: "Seu microfone está mudo", mnTalk: "Falar por cima", mnOk: "OK", mnNever: "Não mostrar mais", mnTalking: "Microfone ligado, o áudio continua", mnAgain: "Silenciar de novo", mnBody: "Seu microfone está mudo enquanto o áudio toca.", mnTabs: "Abas",
      lines: 'Linhas entre os sons',
      sideLines: 'Linhas entre os botões',
      dlVideo: 'Vídeo', dlOriginal: 'Original (mais rápido)', dlName: 'Nome (opcional)', dlStart: 'Começa em', dlEnd: 'Termina em', downloadFail: 'O download falhou. Confira o link e a internet.', renameTab: 'Renomear aba', closeTab: 'Fechar aba',
      size: 'Tamanho do texto', small: 'Pequeno', normal: 'Normal', large: 'Grande', huge: 'Muito grande',
      info: { os: 'Sistema', kernel: 'Kernel', cpu: 'Processador', gpu: 'Placa de vídeo', ram: 'Memória', desktop: 'Ambiente', session: 'Sessão', app: 'Quackdux', settings: 'Configurações do app' },
      filter: 'Filtrar sons', all: 'Todos', fav: 'Favoritos', key: 'Com atalho', split: 'Separar por', none: 'Nada', type: 'Tipo', duration: 'Duração', letter: 'Letra', favorite: 'Favoritos', others: 'Outros sons',
      empty: 'Nenhum som com esse filtro.', clear: 'Limpar filtros', d0: 'Até 10 segundos', d1: 'De 10 segundos a 1 minuto', d2: 'De 1 a 5 minutos', d3: 'Mais de 5 minutos', dx: 'Duração desconhecida',
      pauseKey: 'Atalho de pausar', pause: 'Pausar', resume: 'Continuar', moveTo: 'Mover para', moved: 'Movido para', moveFail: 'Não deu para mover esse som.', manual: 'Manual (arrastar)', locked: 'Ordem travada', unlocked: 'Ordem livre', dropOrder: 'Solte entre os sons para ordenar, ou em uma aba', dropHint: 'Solte em uma aba',
      copyTo: 'Solte para copiar para', copied: 'Copiado para', copyFail: 'Alguns arquivos não entraram. Use sons, vídeos ou pastas.', newTab: 'Solte uma pasta para criar uma aba', added: 'Aba adicionada:',
      secSound: 'Som', secKeys: 'Atalhos', secLook: 'Aparência', secApp: 'Aplicativo', listen: 'Ouvir os sons em', mic: 'Microfone (muda em todo o sistema)', sysDefault: 'Padrão do sistema', offline: 'desconectado', dark: 'escuro', light: 'claro',
      preview: 'Ouvir só eu', rename: 'Renomear', renameTitle: 'Renomear som', save: 'Salvar', cancel: 'Cancelar', renamed: 'Som renomeado', renameFail: 'Não deu para renomear. O nome já existe, começa com ponto ou tem uma barra (/).',
      send: 'Enviar som para', nobody: 'Ninguém', nobodyHint: 'Só você ouve', open: 'Microfone aberto', closed: 'Fechado, conecta quando abrir', many: 'Enviar para vários apps', asMic: 'Usado como microfone', apps: 'apps', noApps: 'Abra o microfone num app e ele aparece aqui.',
      myCode: 'GitHub oficial do Quackdux', madeBy: 'Feito por Trent', contact: 'Discord do Trent:', copied2: 'Discord copiado:', basedOn: 'Feito a partir do Soundux, de Curve, D3SOX e colaboradores', origDiscord: 'Discord dos criadores do Soundux', origSite: 'Site do Soundux', origCode: 'Código do Soundux', origSupport: 'Apoiar os criadores do Soundux', license: 'Software livre, licença GPLv3, sem garantia' },
    en: {
      langAuto: 'Automatic (system)', trimOpen: 'Trim on the waveform', trimLoading: 'Downloading the audio to draw the wave…', trimFail: 'Could not read the audio. Live videos do not work.', trimKeys: 'Arrows move 0.5 s (5 s with Shift). Page Up and Page Down move 1 minute.', mnTalkPause: 'Microphone on, the sound is paused', trimCancel: 'Cancel', trimPlay: 'Play the selection', trimStop: 'Stop', trimAll: 'Use all of it', trimFrom: 'Selection start', trimTo: 'Selection end',
      mnNote: "Warn me when the mic is muted", mnMuted: "Your microphone is muted", mnTalk: "Talk over it", mnOk: "OK", mnNever: "Don't show again", mnTalking: "Microphone on, the sound keeps playing", mnAgain: "Mute again", mnBody: "Your microphone is muted while the sound plays.", mnTabs: "Tabs",
      lines: 'Lines between sounds',
      sideLines: 'Lines between buttons',
      dlVideo: 'Video', dlOriginal: 'Original (faster)', dlName: 'Name (optional)', dlStart: 'Starts at', dlEnd: 'Ends at', downloadFail: 'Download failed. Check the link and your connection.', renameTab: 'Rename tab', closeTab: 'Close tab',
      size: 'Text size', small: 'Small', normal: 'Normal', large: 'Large', huge: 'Very large',
      info: { os: 'System', kernel: 'Kernel', cpu: 'Processor', gpu: 'Graphics card', ram: 'Memory', desktop: 'Desktop', session: 'Session', app: 'Quackdux', settings: 'App settings' },
      filter: 'Filter sounds', all: 'All', fav: 'Favorites', key: 'With hotkey', split: 'Group by', none: 'Nothing', type: 'Type', duration: 'Length', letter: 'Letter', favorite: 'Favorites', others: 'Other sounds',
      empty: 'No sound matches this filter.', clear: 'Clear filters', d0: 'Up to 10 seconds', d1: '10 seconds to 1 minute', d2: '1 to 5 minutes', d3: 'Over 5 minutes', dx: 'Unknown length',
      pauseKey: 'Pause hotkey', pause: 'Pause', resume: 'Resume', moveTo: 'Move to', moved: 'Moved to', moveFail: 'This sound could not be moved.', manual: 'Manual (drag)', locked: 'Order locked', unlocked: 'Order unlocked', dropOrder: 'Drop between sounds to reorder, or on a tab', dropHint: 'Drop on a tab',
      copyTo: 'Drop to copy to', copied: 'Copied to', copyFail: 'Some files were not added. Use sounds, videos or folders.', newTab: 'Drop a folder to create a tab', added: 'Tab added:',
      secSound: 'Sound', secKeys: 'Hotkeys', secLook: 'Appearance', secApp: 'Application', listen: 'Listen on', mic: 'Microphone (changes the whole system)', sysDefault: 'System default', offline: 'disconnected', dark: 'dark', light: 'light',
      preview: 'Play only for me', rename: 'Rename', renameTitle: 'Rename sound', save: 'Save', cancel: 'Cancel', renamed: 'Sound renamed', renameFail: 'Could not rename. The name is taken, starts with a dot or has a slash (/).',
      send: 'Send sound to', nobody: 'Nobody', nobodyHint: 'Only you hear it', open: 'Microphone open', closed: 'Closed, connects when it opens', many: 'Send to several apps', asMic: 'Used as microphone', apps: 'apps', noApps: 'Open the microphone in an app and it shows up here.',
      myCode: 'Official Quackdux GitHub', madeBy: 'Made by Trent', contact: "Trent's Discord:", copied2: 'Discord copied:', basedOn: 'Based on Soundux, by Curve, D3SOX and contributors', origDiscord: "Soundux creators' Discord", origSite: 'Soundux website', origCode: 'Soundux source code', origSupport: 'Support the Soundux creators', license: 'Free software, GPLv3 license, no warranty' },
    es: {
      langAuto: 'Automático (sistema)', trimOpen: 'Recortar en la onda', trimLoading: 'Descargando el audio para dibujar la onda…', trimFail: 'No se pudo leer el audio. Los directos no funcionan.', trimKeys: 'Las flechas mueven 0,5 s (con Shift, 5 s). Re Pág y Av Pág mueven 1 minuto.', mnTalkPause: 'Micrófono activo, el audio está en pausa', trimCancel: 'Cancelar', trimPlay: 'Escuchar el fragmento', trimStop: 'Parar', trimAll: 'Usar entero', trimFrom: 'Inicio del fragmento', trimTo: 'Fin del fragmento',
      mnNote: "Avisar cuando el micrófono esté silenciado", mnMuted: "Tu micrófono está silenciado", mnTalk: "Hablar encima", mnOk: "OK", mnNever: "No mostrar más", mnTalking: "Micrófono activo, el audio sigue", mnAgain: "Silenciar otra vez", mnBody: "Tu micrófono está silenciado mientras suena el audio.", mnTabs: "Pestañas",
      lines: 'Líneas entre los sonidos',
      sideLines: 'Líneas entre los botones',
      dlVideo: 'Vídeo', dlOriginal: 'Original (más rápido)', dlName: 'Nombre (opcional)', dlStart: 'Empieza en', dlEnd: 'Termina en', downloadFail: 'La descarga falló. Revisa el enlace y la conexión.', renameTab: 'Cambiar nombre de la pestaña', closeTab: 'Cerrar pestaña',
      size: 'Tamaño del texto', small: 'Pequeño', normal: 'Normal', large: 'Grande', huge: 'Muy grande',
      info: { os: 'Sistema', kernel: 'Kernel', cpu: 'Procesador', gpu: 'Tarjeta gráfica', ram: 'Memoria', desktop: 'Escritorio', session: 'Sesión', app: 'Quackdux', settings: 'Ajustes de la app' },
      filter: 'Filtrar sonidos', all: 'Todos', fav: 'Favoritos', key: 'Con atajo', split: 'Agrupar por', none: 'Nada', type: 'Tipo', duration: 'Duración', letter: 'Letra', favorite: 'Favoritos', others: 'Otros sonidos',
      empty: 'Ningún sonido coincide con el filtro.', clear: 'Quitar filtros', d0: 'Hasta 10 segundos', d1: 'De 10 segundos a 1 minuto', d2: 'De 1 a 5 minutos', d3: 'Más de 5 minutos', dx: 'Duración desconocida',
      pauseKey: 'Atajo para pausar', pause: 'Pausar', resume: 'Reanudar', moveTo: 'Mover a', moved: 'Movido a', moveFail: 'No se pudo mover este sonido.', manual: 'Manual (arrastrar)', locked: 'Orden bloqueado', unlocked: 'Orden libre', dropOrder: 'Suelta entre los sonidos para ordenar, o en una pestaña', dropHint: 'Suéltalo en una pestaña',
      copyTo: 'Suelta para copiar a', copied: 'Copiado a', copyFail: 'Algunos archivos no se añadieron. Usa sonidos, vídeos o carpetas.', newTab: 'Suelta una carpeta para crear una pestaña', added: 'Pestaña añadida:',
      secSound: 'Sonido', secKeys: 'Atajos', secLook: 'Apariencia', secApp: 'Aplicación', listen: 'Escuchar en', mic: 'Micrófono (cambia en todo el sistema)', sysDefault: 'Predeterminado del sistema', offline: 'desconectado', dark: 'oscuro', light: 'claro',
      preview: 'Escuchar solo yo', rename: 'Renombrar', renameTitle: 'Renombrar sonido', save: 'Guardar', cancel: 'Cancelar', renamed: 'Sonido renombrado', renameFail: 'No se pudo renombrar. El nombre ya existe, empieza con punto o tiene una barra (/).',
      send: 'Enviar sonido a', nobody: 'Nadie', nobodyHint: 'Solo lo oyes tú', open: 'Micrófono abierto', closed: 'Cerrada, se conecta al abrirse', many: 'Enviar a varias aplicaciones', asMic: 'Usado como micrófono', apps: 'aplicaciones', noApps: 'Abre el micrófono en una aplicación y aparecerá aquí.',
      myCode: 'GitHub oficial de Quackdux', madeBy: 'Hecho por Trent', contact: 'Discord de Trent:', copied2: 'Discord copiado:', basedOn: 'Basado en Soundux, de Curve, D3SOX y colaboradores', origDiscord: 'Discord de los creadores de Soundux', origSite: 'Web de Soundux', origCode: 'Código de Soundux', origSupport: 'Apoyar a los creadores de Soundux', license: 'Software libre, licencia GPLv3, sin garantía' },
    fr: {
      langAuto: 'Automatique (système)', trimOpen: 'Découper sur la forme d’onde', trimLoading: 'Téléchargement de l’audio pour dessiner l’onde…', trimFail: 'Impossible de lire l’audio. Les directs ne fonctionnent pas.', trimKeys: 'Les flèches déplacent de 0,5 s (5 s avec Maj). Page préc. et Page suiv. déplacent d’1 minute.', mnTalkPause: 'Micro activé, le son est en pause', trimCancel: 'Annuler', trimPlay: 'Écouter l’extrait', trimStop: 'Arrêter', trimAll: 'Tout garder', trimFrom: 'Début de l’extrait', trimTo: 'Fin de l’extrait',
      mnNote: "Me prévenir quand le micro est coupé", mnMuted: "Votre micro est coupé", mnTalk: "Parler par-dessus", mnOk: "OK", mnNever: "Ne plus afficher", mnTalking: "Micro activé, le son continue", mnAgain: "Recouper le micro", mnBody: "Votre micro est coupé pendant la lecture du son.", mnTabs: "Onglets",
      lines: 'Lignes entre les sons',
      sideLines: 'Lignes entre les boutons',
      dlVideo: 'Vidéo', dlOriginal: 'Original (plus rapide)', dlName: 'Nom (facultatif)', dlStart: 'Début', dlEnd: 'Fin', downloadFail: 'Le téléchargement a échoué. Vérifiez le lien et la connexion.', renameTab: 'Renommer l’onglet', closeTab: 'Fermer l’onglet',
      size: 'Taille du texte', small: 'Petite', normal: 'Normale', large: 'Grande', huge: 'Très grande',
      info: { os: 'Système', kernel: 'Noyau', cpu: 'Processeur', gpu: 'Carte graphique', ram: 'Mémoire', desktop: 'Bureau', session: 'Session', app: 'Quackdux', settings: 'Réglages de l’app' },
      filter: 'Filtrer les sons', all: 'Tous', fav: 'Favoris', key: 'Avec raccourci', split: 'Grouper par', none: 'Rien', type: 'Type', duration: 'Durée', letter: 'Lettre', favorite: 'Favoris', others: 'Autres sons',
      empty: 'Aucun son ne correspond à ce filtre.', clear: 'Effacer les filtres', d0: "Jusqu'à 10 secondes", d1: 'De 10 secondes à 1 minute', d2: 'De 1 à 5 minutes', d3: 'Plus de 5 minutes', dx: 'Durée inconnue',
      pauseKey: 'Raccourci de pause', pause: 'Pause', resume: 'Reprendre', moveTo: 'Déplacer vers', moved: 'Déplacé vers', moveFail: "Ce son n'a pas pu être déplacé.", manual: 'Manuel (glisser)', locked: 'Ordre verrouillé', unlocked: 'Ordre libre', dropOrder: 'Déposez entre les sons pour les ranger, ou sur un onglet', dropHint: 'Déposez-le sur un onglet',
      copyTo: 'Déposez pour copier vers', copied: 'Copié vers', copyFail: "Certains fichiers n'ont pas été ajoutés. Utilisez des sons, des vidéos ou des dossiers.", newTab: 'Déposez un dossier pour créer un onglet', added: 'Onglet ajouté :',
      secSound: 'Son', secKeys: 'Raccourcis', secLook: 'Apparence', secApp: 'Application', listen: 'Écouter sur', mic: 'Microphone (change tout le système)', sysDefault: 'Par défaut du système', offline: 'déconnecté', dark: 'sombre', light: 'clair',
      preview: 'Écouter seul', rename: 'Renommer', renameTitle: 'Renommer le son', save: 'Enregistrer', cancel: 'Annuler', renamed: 'Son renommé', renameFail: 'Impossible de renommer. Le nom existe déjà, commence par un point ou contient une barre (/).',
      send: 'Envoyer le son à', nobody: 'Personne', nobodyHint: "Vous seul l'entendez", open: 'Microphone ouvert', closed: "Fermée, se connecte à l'ouverture", many: 'Envoyer à plusieurs applications', asMic: 'Utilisé comme microphone', apps: 'applications', noApps: 'Ouvrez le microphone dans une application et elle apparaîtra ici.',
      myCode: 'GitHub officiel de Quackdux', madeBy: 'Fait par Trent', contact: 'Discord de Trent :', copied2: 'Discord copié :', basedOn: 'Basé sur Soundux, de Curve, D3SOX et leurs contributeurs', origDiscord: 'Discord des créateurs de Soundux', origSite: 'Site de Soundux', origCode: 'Code de Soundux', origSupport: 'Soutenir les créateurs de Soundux', license: 'Logiciel libre, licence GPLv3, sans garantie' },
    de: {
      langAuto: 'Automatisch (System)', trimOpen: 'Auf der Wellenform zuschneiden', trimLoading: 'Audio wird für die Wellenform geladen…', trimFail: 'Das Audio konnte nicht gelesen werden. Livestreams gehen nicht.', trimKeys: 'Pfeiltasten verschieben um 0,5 s (mit Umschalt 5 s). Bild auf und Bild ab um 1 Minute.', mnTalkPause: 'Mikrofon an, der Ton ist pausiert', trimCancel: 'Abbrechen', trimPlay: 'Auswahl anhören', trimStop: 'Stopp', trimAll: 'Alles verwenden', trimFrom: 'Anfang der Auswahl', trimTo: 'Ende der Auswahl',
      mnNote: "Warnen, wenn das Mikrofon stumm ist", mnMuted: "Dein Mikrofon ist stumm", mnTalk: "Darüber sprechen", mnOk: "OK", mnNever: "Nicht mehr anzeigen", mnTalking: "Mikrofon an, der Ton läuft weiter", mnAgain: "Wieder stummschalten", mnBody: "Dein Mikrofon ist stumm, während der Ton läuft.", mnTabs: "Tabs",
      lines: 'Linien zwischen den Sounds',
      sideLines: 'Linien zwischen den Knöpfen',
      dlVideo: 'Video', dlOriginal: 'Original (schneller)', dlName: 'Name (optional)', dlStart: 'Beginnt bei', dlEnd: 'Endet bei', downloadFail: 'Download fehlgeschlagen. Prüfe den Link und die Verbindung.', renameTab: 'Tab umbenennen', closeTab: 'Tab schließen',
      size: 'Textgröße', small: 'Klein', normal: 'Normal', large: 'Groß', huge: 'Sehr groß',
      info: { os: 'System', kernel: 'Kernel', cpu: 'Prozessor', gpu: 'Grafikkarte', ram: 'Arbeitsspeicher', desktop: 'Desktop', session: 'Sitzung', app: 'Quackdux', settings: 'App-Einstellungen' },
      filter: 'Sounds filtern', all: 'Alle', fav: 'Favoriten', key: 'Mit Tastenkürzel', split: 'Gruppieren nach', none: 'Nichts', type: 'Typ', duration: 'Länge', letter: 'Buchstabe', favorite: 'Favoriten', others: 'Andere Sounds',
      empty: 'Kein Sound passt zu diesem Filter.', clear: 'Filter löschen', d0: 'Bis 10 Sekunden', d1: '10 Sekunden bis 1 Minute', d2: '1 bis 5 Minuten', d3: 'Über 5 Minuten', dx: 'Unbekannte Länge',
      pauseKey: 'Tastenkürzel für Pause', pause: 'Pause', resume: 'Fortsetzen', moveTo: 'Verschieben nach', moved: 'Verschoben nach', moveFail: 'Dieser Sound konnte nicht verschoben werden.', manual: 'Manuell (ziehen)', locked: 'Reihenfolge gesperrt', unlocked: 'Reihenfolge frei', dropOrder: 'Zwischen Sounds ablegen zum Ordnen, oder auf einen Tab', dropHint: 'Auf einem Tab ablegen',
      copyTo: 'Ablegen zum Kopieren nach', copied: 'Kopiert nach', copyFail: 'Einige Dateien wurden nicht hinzugefügt. Verwende Sounds, Videos oder Ordner.', newTab: 'Ordner ablegen, um einen Tab zu erstellen', added: 'Tab hinzugefügt:',
      secSound: 'Ton', secKeys: 'Tastenkürzel', secLook: 'Aussehen', secApp: 'Anwendung', listen: 'Anhören über', mic: 'Mikrofon (ändert das ganze System)', sysDefault: 'Systemstandard', offline: 'getrennt', dark: 'dunkel', light: 'hell',
      preview: 'Nur für mich abspielen', rename: 'Umbenennen', renameTitle: 'Sound umbenennen', save: 'Speichern', cancel: 'Abbrechen', renamed: 'Sound umbenannt', renameFail: 'Umbenennen nicht möglich. Der Name ist vergeben, beginnt mit einem Punkt oder enthält einen Schrägstrich (/).',
      send: 'Ton senden an', nobody: 'Niemand', nobodyHint: 'Nur du hörst es', open: 'Mikrofon offen', closed: 'Geschlossen, verbindet beim Öffnen', many: 'An mehrere Apps senden', asMic: 'Als Mikrofon verwendet', apps: 'Apps', noApps: 'Öffne das Mikrofon in einer App, dann erscheint sie hier.',
      myCode: 'Offizielles Quackdux-GitHub', madeBy: 'Von Trent', contact: 'Discord von Trent:', copied2: 'Discord kopiert:', basedOn: 'Basiert auf Soundux von Curve, D3SOX und Mitwirkenden', origDiscord: 'Discord der Soundux-Entwickler', origSite: 'Soundux-Website', origCode: 'Soundux-Quellcode', origSupport: 'Soundux-Entwickler unterstützen', license: 'Freie Software, GPLv3-Lizenz, ohne Garantie' },
    it: {
      langAuto: 'Automatica (sistema)', trimOpen: 'Taglia sulla forma d’onda', trimLoading: 'Scarico l’audio per disegnare l’onda…', trimFail: 'Impossibile leggere l’audio. Le dirette non funzionano.', trimKeys: 'Le frecce spostano di 0,5 s (con Maiusc 5 s). Pag su e Pag giù di 1 minuto.', mnTalkPause: 'Microfono acceso, l’audio è in pausa', trimCancel: 'Annulla', trimPlay: 'Ascolta il pezzo', trimStop: 'Ferma', trimAll: 'Usa tutto', trimFrom: 'Inizio del pezzo', trimTo: 'Fine del pezzo',
      mnNote: "Avvisami quando il microfono è muto", mnMuted: "Il tuo microfono è muto", mnTalk: "Parla sopra", mnOk: "OK", mnNever: "Non mostrare più", mnTalking: "Microfono acceso, l'audio continua", mnAgain: "Disattiva di nuovo", mnBody: "Il tuo microfono è muto mentre l'audio suona.", mnTabs: "Schede",
      lines: 'Linee tra i suoni',
      sideLines: 'Linee tra i pulsanti',
      dlVideo: 'Video', dlOriginal: 'Originale (più veloce)', dlName: 'Nome (facoltativo)', dlStart: 'Inizia a', dlEnd: 'Finisce a', downloadFail: 'Download non riuscito. Controlla il link e la connessione.', renameTab: 'Rinomina scheda', closeTab: 'Chiudi scheda',
      size: 'Dimensione del testo', small: 'Piccola', normal: 'Normale', large: 'Grande', huge: 'Molto grande',
      info: { os: 'Sistema', kernel: 'Kernel', cpu: 'Processore', gpu: 'Scheda video', ram: 'Memoria', desktop: 'Desktop', session: 'Sessione', app: 'Quackdux', settings: 'Impostazioni dell’app' },
      filter: 'Filtra suoni', all: 'Tutti', fav: 'Preferiti', key: 'Con scorciatoia', split: 'Raggruppa per', none: 'Niente', type: 'Tipo', duration: 'Durata', letter: 'Lettera', favorite: 'Preferiti', others: 'Altri suoni',
      empty: 'Nessun suono corrisponde al filtro.', clear: 'Togli i filtri', d0: 'Fino a 10 secondi', d1: 'Da 10 secondi a 1 minuto', d2: 'Da 1 a 5 minuti', d3: 'Oltre 5 minuti', dx: 'Durata sconosciuta',
      pauseKey: 'Scorciatoia per la pausa', pause: 'Pausa', resume: 'Riprendi', moveTo: 'Sposta in', moved: 'Spostato in', moveFail: 'Impossibile spostare questo suono.', manual: 'Manuale (trascina)', locked: 'Ordine bloccato', unlocked: 'Ordine libero', dropOrder: 'Rilascia tra i suoni per ordinarli, o su una scheda', dropHint: 'Rilascia su una scheda',
      copyTo: 'Rilascia per copiare in', copied: 'Copiato in', copyFail: 'Alcuni file non sono stati aggiunti. Usa suoni, video o cartelle.', newTab: 'Rilascia una cartella per creare una scheda', added: 'Scheda aggiunta:',
      secSound: 'Audio', secKeys: 'Scorciatoie', secLook: 'Aspetto', secApp: 'Applicazione', listen: 'Ascolta su', mic: 'Microfono (cambia in tutto il sistema)', sysDefault: 'Predefinito del sistema', offline: 'scollegato', dark: 'scuro', light: 'chiaro',
      preview: 'Ascolta solo io', rename: 'Rinomina', renameTitle: 'Rinomina suono', save: 'Salva', cancel: 'Annulla', renamed: 'Suono rinominato', renameFail: 'Impossibile rinominare. Il nome esiste già, inizia con un punto o contiene una barra (/).',
      send: 'Invia audio a', nobody: 'Nessuno', nobodyHint: 'Lo senti solo tu', open: 'Microfono aperto', closed: "Chiusa, si collega all'apertura", many: 'Invia a più applicazioni', asMic: 'Usato come microfono', apps: 'applicazioni', noApps: "Apri il microfono in un'applicazione e comparirà qui.",
      myCode: 'GitHub ufficiale di Quackdux', madeBy: 'Fatto da Trent', contact: 'Discord di Trent:', copied2: 'Discord copiato:', basedOn: 'Basato su Soundux, di Curve, D3SOX e collaboratori', origDiscord: 'Discord dei creatori di Soundux', origSite: 'Sito di Soundux', origCode: 'Codice di Soundux', origSupport: 'Sostieni i creatori di Soundux', license: 'Software libero, licenza GPLv3, senza garanzia' }
  };

  /* Consertos nas traduções originais: textos que faltavam, errados ou com {marcadores} traduzidos, que somem na tela */
  var FIX = {
    pt_BR: {
      settings: { allowMultipleOutputs: 'Enviar som para vários apps', audioBackend: 'Sistema de áudio', viewMode: { gridView: 'Grade', launchpadMode: 'Launchpad', listView: 'Lista' }, muteDuringPlayback: 'Silenciar o microfone enquanto toca', minimizeToTray: 'Minimizar para a bandeja', deleteToTrash: 'Apagar para a lixeira', allowOverlapping: 'Tocar vários sons ao mesmo tempo', tabHotkeysOnly: 'Atalhos só da aba aberta', language: 'Idioma', pushToTalkKeys: 'Tecla de apertar para falar' },
      empty: { noFavorites: 'Você ainda não tem favoritos. Favorite alguns sons e eles aparecem aqui.', noSounds: 'Nenhum som encontrado na pasta {path}. Formatos aceitos: mp3, wav, flac, ogg, opus, m4a, mp4 e webm.', nothingToShow: 'Nada para mostrar' },
      favorites: { favorite: 'Favoritar' },
      deleteSound: { 'delete': 'Apagar', question: 'Quer apagar o som {soundName}?' }, removeTab: { question: 'Quer remover a aba {tabName}?' },
      actions: { playlistMode: 'Modo playlist', addTab: 'Adicionar aba', refresh: 'Atualizar', dismiss: 'Fechar' },
      welcome: { windowsGuide2: 'no nosso site', windowsGuide1: 'Siga os passos de instalação {seenOnWebsite}', windowsDetected: 'Você está no Windows.', linuxGuide2: 'Não precisa trocar o dispositivo de entrada nem de saída.', linuxGuide1: 'Para tocar sons num app, escolha ele no canto superior direito.', linuxDetected: 'Você está no Linux.', noTabs: 'Nenhuma aba aberta. Clique em {addTab}, no lado direito.', title: 'Boas-vindas ao {programName}' },
      errors: { 1: 'Falha ao mudar o tempo do som', 4: 'Falha ao continuar', 5: 'Falha ao enviar o som para o app', 10: 'Falha ao repassar o app', 11: 'Falha ao devolver o som para a saída normal', 12: 'Falha ao parar de repassar o app', 13: 'Falha ao voltar para o microfone padrão', 14: 'Falha ao definir o microfone padrão', 16: 'Link inválido', 17: 'Falha ao ler a resposta do yt-dlp', 18: 'Erro desconhecido no yt-dlp', 19: 'Falha ao apagar o arquivo', 20: 'Falha ao silenciar o microfone', 21: 'Falha ao definir o volume do som', backendFunctionMissing: 'Função interna faltando: {functionName}' },
      windows: { administrativePrivilegesNeeded: 'É preciso abrir como administrador', selectMic: 'Escolha o seu microfone e continue', virtualAudioCableMisconfiguration: 'O Virtual Audio Cable não está configurado direito.', badConfiguration: 'Configuração com problema', detectedMisconfiguration: 'O VB-Cable está mal configurado' },
      systemInfo: { description: 'Envie estas informações junto quando relatar um erro' },
      update: { latestVersion: 'Última versão', title: 'Tem uma atualização disponível' },
      downloader: { startDownload: 'Baixar', cancelDownload: 'Cancelar', eta: 'Tempo restante', placeholder: 'Cole um link', notAvailable: '{youtube-dl} e/ou {ffmpeg} não estão instalados' },
      sort: { alphabeticalDescending: 'Nome, Z a A', alphabeticalAscending: 'Nome, A a Z', modifiedDescending: 'Mais recentes primeiro', modifiedAscending: 'Mais antigos primeiro', title: 'Ordenar' },
      search: { jumpToSelected: '{enter} para ir até o som selecionado', changeSelection: '{arrowKeys} para mudar a seleção' },
      input: { ctrl: 'Ctrl' },
      appPassThrough: { noOutputSelected: 'Escolha antes um app em "Enviar som para"', noAppsFound: 'Nenhum app encontrado', title: 'Repassar o som de um app' },
      help: { viewSourceCode: 'Ver o código-fonte', reloadSounds: { text: '{ctrl} + {r} para {reload}' }, appPassThrough: { show: 'repassar o som de um app', text: '{ctrl} + {g} para {show}' }, togglePlayback: { playPause: 'pausar ou continuar os sons', text: '{space} para {playPause}' }, options: { moreOptions: 'ver mais opções' }, search: { text: '{ctrl} + {f} para {search}' } },
      hotkeys: { setFor: 'Atalho de {soundName}', title: 'Definir atalho' },
      noAudioBackend: { choose: 'Escolha uma opção', notDetected: 'Não encontramos PipeWire nem PulseAudio no seu sistema.', title: 'Nenhum sistema de áudio encontrado' },
      customVolume: { setFor: 'Volume de {soundName}', context: 'Definir volume' }
    },
    es: {
      settings: { theme: { light: 'Claro' }, stopHotkey: 'Atajo para detener', language: 'Idioma' }, outputApp: 'Enviar sonido a', downloader: { title: 'Descargar' },
      actions: { appPassThrough: 'Retransmitir app', addTab: 'Añadir pestaña', playlistMode: 'Modo playlist' }, noAudioBackend: { title: 'No se ha encontrado ningún sistema de audio', choose: 'Elige una opción' }, windows: { selectMic: 'Selecciona tu micrófono y continúa' },
      deleteSound: { question: '¿Quieres eliminar el sonido {soundName}?' }, removeTab: { question: '¿Quieres cerrar la pestaña {tabName}?' }, empty: { nothingToShow: 'No hay nada que mostrar' },
      help: { supportUs: 'Apóyanos', appPassThrough: { text: 'Presiona {ctrl} + {g} para {show}', show: 'retransmitir el sonido de una aplicación' } }, appPassThrough: { title: 'Retransmitir el sonido de una aplicación' },
      sort: { modifiedAscending: 'Más antiguos primero', modifiedDescending: 'Más recientes primero', alphabeticalAscending: 'Nombre, A a Z', alphabeticalDescending: 'Nombre, Z a A' },
      errors: { 1: 'Fallo al cambiar el tiempo del sonido', 4: 'Fallo al reanudar', 5: 'Fallo al enviar el sonido a la aplicación', 10: 'Fallo al retransmitir la aplicación', 12: 'Fallo al dejar de retransmitir la aplicación', 14: 'Fallo al definir el micrófono predeterminado', 15: 'yt-dlp no encontrado', 16: 'Enlace no válido', 17: 'Fallo al leer la respuesta de yt-dlp', 18: 'Error desconocido de yt-dlp', 19: 'Fallo al eliminar el archivo', 20: 'Fallo al silenciar', 21: 'Fallo al definir el volumen', error: 'Error', backendFunctionMissing: 'Falta una función interna: {functionName}' }
    },
    nl: {
      actions: { ignore: 'Negeren', dismiss: 'Sluiten' }, settings: { language: 'Taal' }, customVolume: { context: 'Volume instellen', setFor: 'Volume instellen voor {soundName}' }, input: { space: 'Spatie' },
      help: { togglePlayback: { text: 'Druk op {space} om {playPause}', playPause: 'de geluiden te pauzeren of te hervatten' } }, errors: { 20: 'Dempen mislukt', 21: 'Volume instellen mislukt' }
    },
    it: { customVolume: { setFor: 'Imposta il volume per {soundName}' }, hotkeys: { setFor: 'Imposta il tasto di scelta rapida per {soundName}' }, help: { search: { text: 'Premi {ctrl} + {f} per {search}' } } },
    id: { help: { appPassThrough: { text: 'Tekan {ctrl} + {g} untuk {show}' }, togglePlayback: { text: 'Tekan {space} untuk {playPause}' }, options: { text: '{rightClick} untuk {moreOptions}' }, play: { text: '{leftClick} untuk {play}' }, search: { text: 'Tekan {ctrl} + {f} untuk {search}' }, reloadSounds: { text: 'Tekan {ctrl} + {r} untuk {reload}' } } },
    nb_NO: { removeTab: { question: 'Ønsker du å fjerne fanen {tabName}?' } },
    eo: { welcome: { title: 'Bonvenon al {programName}' } },
    ru: { settings: { pushToTalkKeys: 'Клавиши «нажми и говори»' } }
  };

  var i18n = null;
  window.sxText = function (key) { return (TXT[i18n && i18n.locale.split('_')[0]] || TXT.en)[key]; };

  /* Os arquivos usam pt_BR e o sistema informa pt-BR, pt ou pt-PT: acha o mais próximo, ou inglês */
  window.sxLocale = function (wanted) {
    var all = i18n.availableLocales, short = '', found = 'en';
    [wanted, navigator.language].some(function (name) {
      name = String(name || '').replace('-', '_');
      short = name.split('_')[0];
      var match = !name ? '' : all.indexOf(name) >= 0 ? name : all.indexOf(short) >= 0 ? short : all.filter(function (x) { return x.split('_')[0] === short; })[0];
      if (match) found = match;
      return !!match;
    });
    /* Chamado a cada troca de aba: só grava se o idioma mudou */
    var tag = found.replace('_', '-');
    if (document.documentElement.lang !== tag) document.documentElement.lang = tag;
    return found;
  };
  window.sxLang = function (instance) {
    i18n = instance;
    /* O bávaro está pela metade: o que falta vem do alemão, e só depois do inglês */
    i18n.fallbackLocale = { bar: ['de', 'en'], default: ['en'] };
    /* Texto vazio na tradução também conta como faltando */
    var clean = function (o) { Object.keys(o).forEach(function (k) { if (o[k] && typeof o[k] === 'object') clean(o[k]); else if (!o[k]) delete o[k]; else o[k] = String(o[k]).replace(/(^|[^{])youtube-dl/g, '$1yt-dlp'); }); return o; };
    i18n.availableLocales.forEach(function (name) { i18n.setLocaleMessage(name, clean(JSON.parse(JSON.stringify(i18n.getLocaleMessage(name))))); });
    Object.keys(FIX).forEach(function (name) { i18n.mergeLocaleMessage(name, FIX[name]); });
    i18n.locale = window.sxLocale(window.sxBoot ? window.sxBoot.language : '');
    return i18n;
  };
})();
