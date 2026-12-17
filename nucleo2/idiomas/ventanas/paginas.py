# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""The browser's own pages (nav.c hput, 2026-12-05): favourites, history and the error pages. Keys are "pag|" + the
Spanish as nav.c writes it. The page font is code page 437 only: Russian and Chinese get the English text there.
Also the tab title "Documento" (drawn with the windows' font, so it has Russian and Chinese).
E = [(spanish, en, fr, de, it, pt)]"""
E = [
    ('Favoritos de la sesion', 'Favourites of this session', 'Favoris de la session', 'Favoriten dieser Sitzung', 'Preferiti della sessione', 'Favoritos da sessão'),
    ('Historial', 'History', 'Historique', 'Verlauf', 'Cronologia', 'Histórico'),
    ('Todavia no has visitado ninguna pagina.', 'You have not visited any page yet.', "Vous n'avez encore visité aucune page.", 'Sie haben noch keine Seite besucht.', 'Non hai ancora visitato nessuna pagina.', 'Ainda não visitou nenhuma página.'),
    ('No se pudo cargar', 'Could not load', 'Chargement impossible', 'Konnte nicht geladen werden', 'Impossibile caricare', 'Não foi possível carregar'),
    ('Redireccion rechazada.', 'Redirect refused.', 'Redirection refusée.', 'Weiterleitung abgelehnt.', 'Reindirizzamento rifiutato.', 'Redirecionamento recusado.'),
    ('Pagina sin contenido visible', 'Page with no visible content', 'Page sans contenu visible', 'Seite ohne sichtbaren Inhalt', 'Pagina senza contenuto visibile', 'Página sem conteúdo visível'),
    ('Esta pagina se construye con JavaScript, que este navegador todavia no ejecuta.', 'This page is built with JavaScript, which this browser does not run yet.',
        "Cette page est construite avec JavaScript, que ce navigateur n'exécute pas encore.", 'Diese Seite wird mit JavaScript aufgebaut, das dieser Browser noch nicht ausführt.',
        'Questa pagina è costruita con JavaScript, che questo browser non esegue ancora.', 'Esta página é construída com JavaScript, que este navegador ainda não executa.'),
    ('No se pudo cargar la pagina', 'Could not load the page', 'Impossible de charger la page', 'Die Seite konnte nicht geladen werden', 'Impossibile caricare la pagina', 'Não foi possível carregar a página'),
    ('Red sin configurar o sin controlador compatible.', 'Network not set up or no compatible driver.', 'Réseau non configuré ou sans pilote compatible.', 'Netz nicht eingerichtet oder kein passender Treiber.', 'Rete non configurata o senza driver compatibile.', 'Rede sem configurar ou sem controlador compatível.'),
    ('El servidor envio la pagina comprimida en un formato no admitido.', 'The server sent the page compressed in an unsupported format.', 'Le serveur a envoyé la page compressée dans un format non pris en charge.',
        'Der Server hat die Seite in einem nicht unterstützten Format komprimiert.', 'Il server ha inviato la pagina compressa in un formato non supportato.', 'O servidor enviou a página comprimida num formato não suportado.'),
    ('HTTPS rechazado: conexion, certificado, fecha o entropia no validos.', 'HTTPS refused: connection, certificate, date or entropy not valid.', 'HTTPS refusé : connexion, certificat, date ou entropie non valides.',
        'HTTPS abgelehnt: Verbindung, Zertifikat, Datum oder Entropie ungültig.', 'HTTPS rifiutato: connessione, certificato, data o entropia non validi.', 'HTTPS recusado: ligação, certificado, data ou entropia inválidos.'),
    ('Tiempo de espera agotado.', 'Timed out.', "Délai d'attente dépassé.", 'Zeitüberschreitung.', 'Tempo di attesa scaduto.', 'Tempo de espera esgotado.'),
    ('No se encontro el servidor (DNS).', 'Server not found (DNS).', 'Serveur introuvable (DNS).', 'Server nicht gefunden (DNS).', 'Server non trovato (DNS).', 'Servidor não encontrado (DNS).'),
    ('Solicitud detenida.', 'Request stopped.', 'Requête arrêtée.', 'Anfrage angehalten.', 'Richiesta interrotta.', 'Pedido parado.'),
    ('Error HTTP/HTTPS, codigo #.', 'HTTP/HTTPS error, code #.', 'Erreur HTTP/HTTPS, code #.', 'HTTP/HTTPS-Fehler, Code #.', 'Errore HTTP/HTTPS, codice #.', 'Erro HTTP/HTTPS, código #.'),
]
V = {'pag|' + e[0]: (e[1], e[2], e[3], e[4], e[5], e[1], e[1]) for e in E}
V['Documento'] = ('Document', 'Document', 'Dokument', 'Documento', 'Documento', 'Документ', '文档')
# The editor's bold, italic and underline buttons (editor.c FB_LABEL: N, K, S), one letter each.
V['editor|N'] = ('B', 'G', 'F', 'G', 'N', 'Ж', '粗')
V['editor|K'] = ('I', 'I', 'K', 'C', 'I', 'К', '斜')
V['editor|S'] = ('U', 'S', 'U', 'S', 'S', 'Ч', '下')
