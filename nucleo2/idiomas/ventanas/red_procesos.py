# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""PROCESOS.MOD, PUERTOS.MOD and TRAZA.MOD. Pieces as they put them together (put_s). Column headers keep their columns.
V = {spanish: (en, fr, de, it, pt, ru, zh)}"""
import re
def _cells(t): return sum(2 if ord(c) >= 0x2E80 else 1 for c in t)
def cols(es, *langs):
    """A column header in each language, each word at the column the Spanish one has."""
    at = [m.start() for m in re.finditer(r'\S+(?: \S+)*', es)]
    out = []
    for words in langs:
        s = ''
        for w, c in zip(words, at):
            if _cells(s) < c: s += ' ' * (c - _cells(s))
            elif s: s += ' '
            s += w
        out.append(s)
    return tuple(out)
V = {
    # procesos
    '(sin nombre)': ('(no name)', '(sans nom)', '(ohne Namen)', '(senza nome)', '(sem nome)', '(без имени)', '（无名称）'),
    'Sin uso': ('Unused', 'Inutilisé', 'Unbenutzt', 'Inutilizzato', 'Sem uso', 'Не занято', '空闲'),
    'CPU en uso: ': ('CPU in use: ', 'CPU utilisé : ', 'CPU belegt: ', 'CPU in uso: ', 'CPU em uso: ', 'CPU занят: ', 'CPU 使用：'),
    ' %      RAM: ': (' %      RAM: ', ' %      RAM : ', ' %      RAM: ', ' %      RAM: ', ' %      RAM: ', ' %      ОЗУ: ', ' %      内存：'),
    ' MiB usados de ': (' MiB used of ', ' Mio utilisés sur ', ' MiB belegt von ', ' MiB usati di ', ' MiB usados de ', ' МиБ занято из ', ' MiB 已用，共 '),
    ' MiB (': (' MiB (', ' Mio (', ' MiB (', ' MiB (', ' MiB (', ' МиБ (', ' MiB（'),
    ' libres)': (' free)', ' libres)', ' frei)', ' liberi)', ' livres)', ' свободно)', ' 空闲）'),
    'en marcha': ('running', 'en cours', 'läuft', 'attivo', 'a correr', 'работает', '运行中'),
    'residente': ('resident', 'résident', 'resident', 'residente', 'residente', 'в памяти', '常驻'),
    'detenido': ('stopped', 'arrêté', 'angehalten', 'fermato', 'parado', 'остановлен', '已停止'),
    'sistema': ('system', 'système', 'System', 'sistema', 'sistema', 'система', '系统'),
    'reposo': ('idle', 'repos', 'Ruhe', 'riposo', 'repouso', 'простой', '空闲'),
    '¿Sí o no?': ('Yes or no?', 'Oui ou non ?', 'Ja oder nein?', 'Sì o no?', 'Sim ou não?', 'Да или нет?', '是还是否？'),
    'Reanudar': ('Resume', 'Reprendre', 'Fortsetzen', 'Riprendi', 'Retomar', 'Продолжить', '恢复'),
    'Detener': ('Stop', 'Arrêter', 'Anhalten', 'Ferma', 'Parar', 'Остановить', '停止'),
    'Flechas o clic eligen; Supr o el botón lo detiene o lo reanuda. Esc cierra.': ('Arrows or click choose; Del or the button stops or resumes it. Esc closes.',
        'Flèches ou clic pour choisir ; Suppr ou le bouton l\'arrête ou le reprend. Échap ferme.', 'Pfeile oder Klick wählen; Entf oder die Taste hält an oder setzt fort. Esc schließt.',
        'Frecce o clic scelgono; Canc o il pulsante lo ferma o lo riprende. Esc chiude.', 'Setas ou clique escolhem; Del ou o botão para-o ou retoma-o. Esc fecha.',
        'Стрелки или щелчок выбирают; Del или кнопка останавливает или продолжает. Esc закрывает.', '方向键或单击选择；Del 或按钮停止或恢复。Esc 关闭。'),
    'Administrador de procesos': ('Process manager', 'Gestionnaire de processus', 'Prozessverwaltung', 'Gestione processi', 'Gestor de processos', 'Диспетчер процессов', '进程管理器'),
    'Proceso        Estado          CPU      Memoria  Tareas': cols('Proceso        Estado          CPU      Memoria  Tareas',
        ('Process', 'State', 'CPU', 'Memory', 'Tasks'), ('Processus', 'État', 'CPU', 'Mémoire', 'Tâches'), ('Prozess', 'Status', 'CPU', 'Speicher', 'Aufg.'),
        ('Processo', 'Stato', 'CPU', 'Memoria', 'Compiti'), ('Processo', 'Estado', 'CPU', 'Memória', 'Tarefas'), ('Процесс', 'Состояние', 'CPU', 'Память', 'Задачи'),
        ('进程', '状态', 'CPU', '内存', '任务')),
    ' ya no estaba en memoria.': (' was no longer in memory.', " n'était plus en mémoire.", ' war nicht mehr im Speicher.', ' non era più in memoria.', ' já não estava em memória.',
        ' уже не было в памяти.', ' 已不在内存中。'),
    ' reanudado (': (' resumed (', ' repris (', ' fortgesetzt (', ' ripreso (', ' retomado (', ' продолжен (', ' 已恢复（'),
    ' cosas en marcha).': (' things running).', ' choses en cours).', ' Dinge laufen).', ' cose attive).', ' coisas a correr).', ' дел запущено).', ' 项在运行）。'),
    ' no se puede detener: sin él no se maneja el sistema.': (' cannot be stopped: without it the system cannot be used.', " ne peut pas être arrêté : sans lui le système ne marche pas.",
        ' kann nicht angehalten werden: ohne ihn ist das System nicht bedienbar.', ' non si può fermare: senza di esso il sistema non si usa.',
        ' não se pode parar: sem ele não se usa o sistema.', ' нельзя остановить: без него системой не управлять.', ' 不能停止：没有它就无法操作系统。'),
    'El núcleo y el reposo no se detienen.': ('The kernel and idle are not stopped.', 'Le noyau et le repos ne s\'arrêtent pas.', 'Kern und Ruhe werden nicht angehalten.',
        'Il kernel e il riposo non si fermano.', 'O núcleo e o repouso não se param.', 'Ядро и простой не останавливаются.', '内核和空闲进程不能停止。'),
    '¿Detener ': ('Stop ', 'Arrêter ', 'Anhalten: ', 'Fermare ', 'Parar ', 'Остановить ', '停止 '),
    '? Se paran sus tareas y temporizadores. S/N': ('? Its tasks and timers stop. Y/N (S/N)', ' ? Ses tâches et minuteurs s\'arrêtent. S/N', '? Seine Aufgaben und Timer halten an. S/N',
        '? Si fermano compiti e timer. S/N', '? Param-se as suas tarefas e temporizadores. S/N', '? Его задачи и таймеры встанут. S/N', '？它的任务和定时器都会停止。S/N'),
    ' no tenía tareas ni temporizadores en marcha.': (' had no tasks or timers running.', " n'avait ni tâches ni minuteurs en cours.", ' hatte keine laufenden Aufgaben oder Timer.',
        ' non aveva compiti né timer attivi.', ' não tinha tarefas nem temporizadores a correr.', ' не имел работающих задач и таймеров.', ' 没有运行中的任务或定时器。'),
    ' detenido (': (' stopped (', ' arrêté (', ' angehalten (', ' fermato (', ' parado (', ' остановлен (', ' 已停止（'),
    ' cosas en pausa; Reanudar las devuelve).': (' things paused; Resume brings them back).', ' choses en pause ; Reprendre les relance).', ' Dinge pausiert; Fortsetzen holt sie zurück).',
        ' cose in pausa; Riprendi le riporta).', ' coisas em pausa; Retomar devolve-as).', ' дел на паузе; «Продолжить» вернёт их).', ' 项已暂停；“恢复”可还原）。'),
    # puertos
    'hace ': ('', 'il y a ', 'vor ', '', 'há ', '', ''),
    ' d': (' d', ' j', ' T', ' g', ' d', ' дн', ' 天'),
    ' h': (' h', ' h', ' Std', ' h', ' h', ' ч', ' 小时'),
    ' min': (' min', ' min', ' Min', ' min', ' min', ' мин', ' 分钟'),
    ' s': (' s', ' s', ' s', ' s', ' s', ' с', ' 秒'),
    'hora (ntp)': ('time (ntp)', 'heure (ntp)', 'Zeit (ntp)', 'ora (ntp)', 'hora (ntp)', 'время (ntp)', '时间 (ntp)'),
    'escritorio rem.': ('remote desktop', 'bureau à dist.', 'Remotedesktop', 'desktop remoto', 'ambiente rem.', 'удал. рабочий стол', '远程桌面'),
    'servicio': ('service', 'service', 'Dienst', 'servizio', 'serviço', 'служба', '服务'),
    'Escuchando todos los puertos desde ': ('Listening on every port for ', 'Écoute de tous les ports depuis ', 'Höre auf alle Ports seit ', 'In ascolto su tutte le porte da ',
        'A escutar todas as portas há ', 'Слушаю все порты уже ', '监听所有端口已有 '),
    ' intentos de ': (' attempts from ', ' tentatives de ', ' Versuche von ', ' tentativi da ', ' tentativas de ', ' попыток с ', ' 次尝试，来自 '),
    ' origenes/puertos': (' sources/ports', ' origines/ports', ' Quellen/Ports', ' origini/porte', ' origens/portas', ' источников/портов', ' 个来源/端口'),
    'Nadie ha intentado entrar todavia.': ('Nobody has tried to get in yet.', "Personne n'a encore essayé d'entrer.", 'Noch hat niemand versucht hereinzukommen.',
        'Nessuno ha ancora provato a entrare.', 'Ninguém tentou entrar ainda.', 'Пока никто не пытался войти.', '还没有人尝试进入。'),
    'Filas ': ('Rows ', 'Lignes ', 'Zeilen ', 'Righe ', 'Linhas ', 'Строки ', '行 '),
    ' (flechas, Re Pag, Av Pag)   ': (' (arrows, PgUp, PgDn)   ', ' (flèches, Pg préc., Pg suiv.)   ', ' (Pfeile, Bild auf, Bild ab)   ', ' (frecce, PagSu, PagGiù)   ',
        ' (setas, PgUp, PgDn)   ', ' (стрелки, PgUp, PgDn)   ', '（方向键、PgUp、PgDn）   '),
    'B borra la lista. Esc cierra.': ('B clears the list. Esc closes.', 'B efface la liste. Échap ferme.', 'B leert die Liste. Esc schließt.', "B cancella l'elenco. Esc chiude.",
        'B apaga a lista. Esc fecha.', 'B очищает список. Esc закрывает.', 'B 清空列表。Esc 关闭。'),
    'Borrar lista': ('Clear list', 'Effacer la liste', 'Liste leeren', 'Cancella elenco', 'Apagar lista', 'Очистить', '清空列表'),
    'Puertos: quién intenta entrar': ('Ports: who tries to get in', 'Ports : qui essaie d\'entrer', 'Ports: wer hereinwill', 'Porte: chi prova a entrare', 'Portas: quem tenta entrar',
        'Порты: кто пытается войти', '端口：谁在尝试进入'),
    'Dirección IP      Proto  Puerto  Servicio         Veces    Ultima vez': cols('Dirección IP      Proto  Puerto  Servicio         Veces    Ultima vez',
        ('IP address', 'Proto', 'Port', 'Service', 'Times', 'Last time'), ('Adresse IP', 'Proto', 'Port', 'Service', 'Fois', 'Dernière'),
        ('IP-Adresse', 'Proto', 'Port', 'Dienst', 'Mal', 'Zuletzt'), ('Indirizzo IP', 'Proto', 'Porta', 'Servizio', 'Volte', 'Ultima volta'),
        ('Endereço IP', 'Proto', 'Porta', 'Serviço', 'Vezes', 'Última vez'), ('IP-адрес', 'Прот.', 'Порт', 'Служба', 'Раз', 'Последний'),
        ('IP 地址', '协议', '端口', '服务', '次数', '最近')),
    # traza
    'Ruta (F5)': ('Route (F5)', 'Route (F5)', 'Route (F5)', 'Percorso (F5)', 'Rota (F5)', 'Путь (F5)', '路线 (F5)'),
    'Mundo (F5)': ('World (F5)', 'Monde (F5)', 'Welt (F5)', 'Mondo (F5)', 'Mundo (F5)', 'Мир (F5)', '世界 (F5)'),
    'Destino:': ('Target:', 'Cible :', 'Ziel:', 'Destinazione:', 'Destino:', 'Цель:', '目标：'),
    'Trazar': ('Trace', 'Tracer', 'Verfolgen', 'Traccia', 'Traçar', 'Трасса', '追踪'),
    'PC ': ('PC ', 'PC ', 'PC ', 'PC ', 'PC ', 'ПК ', '电脑 '),
    '*  (no contesta)': ('*  (no answer)', '*  (pas de réponse)', '*  (keine Antwort)', '*  (non risponde)', '*  (não responde)', '*  (не отвечает)', '*  （无响应）'),
    'este PC': ('this PC', 'ce PC', 'dieser PC', 'questo PC', 'este PC', 'этот ПК', '本机'),
    'Traza de red': ('Network trace', 'Traceroute', 'Netzwerkpfad', 'Traccia di rete', 'Rastreio de rede', 'Трассировка', '网络路由追踪'),
    '(traceroute con mapa)': ('(traceroute with map)', '(traceroute avec carte)', '(Traceroute mit Karte)', '(traceroute con mappa)', '(traceroute com mapa)', '(traceroute с картой)', '（带地图的路由追踪）'),
    'Salto  Dirección        Tiempo  Lugar': cols('Salto  Dirección        Tiempo  Lugar', ('Hop', 'Address', 'Time', 'Place'), ('Saut', 'Adresse', 'Temps', 'Lieu'),
        ('Hop', 'Adresse', 'Zeit', 'Ort'), ('Salto', 'Indirizzo', 'Tempo', 'Luogo'), ('Salto', 'Endereço', 'Tempo', 'Lugar'), ('Шаг', 'Адрес', 'Время', 'Место'),
        ('跳', '地址', '时间', '地点')),
    'ip-api.com no contesta: ': ('ip-api.com does not answer: ', 'ip-api.com ne répond pas : ', 'ip-api.com antwortet nicht: ', 'ip-api.com non risponde: ', 'ip-api.com não responde: ',
        'ip-api.com не отвечает: ', 'ip-api.com 无响应：'),
    '(red local)': ('(local network)', '(réseau local)', '(lokales Netz)', '(rete locale)', '(rede local)', '(локальная сеть)', '（局域网）'),
    'Hecho. Lugares de ip-api.com; F5 cambia entre la ruta y el mundo.': ('Done. Places from ip-api.com; F5 switches between the route and the world.',
        'Terminé. Lieux de ip-api.com ; F5 passe de la route au monde.', 'Fertig. Orte von ip-api.com; F5 wechselt zwischen Route und Welt.',
        'Fatto. Luoghi da ip-api.com; F5 passa dal percorso al mondo.', 'Feito. Lugares de ip-api.com; F5 alterna entre a rota e o mundo.',
        'Готово. Места от ip-api.com; F5 переключает путь и мир.', '完成。地点来自 ip-api.com；F5 在路线和世界之间切换。'),
    'Buscando ': ('Looking up ', 'Recherche de ', 'Suche ', 'Cerco ', 'A procurar ', 'Ищу ', '正在查找 '),
    'No encuentro ese destino: ': ('I cannot find that target: ', 'Cible introuvable : ', 'Ziel nicht gefunden: ', 'Non trovo quella destinazione: ', 'Não encontro esse destino: ',
        'Не нахожу эту цель: ', '找不到该目标：'),
    'Trazando hasta ': ('Tracing to ', 'Traçage vers ', 'Verfolge bis ', 'Traccia fino a ', 'A traçar até ', 'Трассирую до ', '正在追踪到 '),
    'No sale: ': ('It does not go out: ', 'Pas de sortie : ', 'Kommt nicht hinaus: ', 'Non esce: ', 'Não sai: ', 'Нет выхода: ', '出不去：'),
    'Situando los saltos en el mapa (ip-api.com)...': ('Placing the hops on the map (ip-api.com)...', 'Placement des sauts sur la carte (ip-api.com)...',
        'Setze die Hops auf die Karte (ip-api.com)...', 'Colloco i salti sulla mappa (ip-api.com)...', 'A situar os saltos no mapa (ip-api.com)...',
        'Размещаю шаги на карте (ip-api.com)...', '正在把各跳标到地图上 (ip-api.com)...'),
    'Escribe el destino y pulsa Intro (o Trazar). Esc cierra.': ('Type the target and press Enter (or Trace). Esc closes.', 'Tapez la cible et appuyez sur Entrée (ou Tracer). Échap ferme.',
        'Ziel eingeben und Enter drücken (oder Verfolgen). Esc schließt.', 'Scrivi la destinazione e premi Invio (o Traccia). Esc chiude.',
        'Escreve o destino e carrega em Enter (ou Traçar). Esc fecha.', 'Введи цель и нажми Enter (или «Трасса»). Esc закрывает.', '输入目标并按回车（或“追踪”）。Esc 关闭。'),
}
