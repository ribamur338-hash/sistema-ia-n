# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Damas, ajedrez, cuatro en raya y bloques (DAMAS, AJEDREZ, CUATRO, BLOQUES .MOD).
V = {spanish as drawn (numbers '#'): (en, fr, de, it, pt, ru, zh)}"""
V = {
    '¡Has ganado!': ('You win!', 'Vous avez gagné !', 'Du hast gewonnen!', 'Hai vinto!', 'Ganhaste!', 'Ты победил!', '你赢了！'),
    'Gana el ordenador': ('The computer wins', "L'ordinateur gagne", 'Der Computer gewinnt', 'Vince il computer', 'Ganha o computador', 'Компьютер победил', '电脑赢了'),
    'Tablas: # jugadas sin capturas': ('Draw: # moves without captures', 'Nulle : # coups sans prise', 'Remis: # Züge ohne Schlagen',
                                       'Patta: # mosse senza catture', 'Empate: # jogadas sem capturas', 'Ничья: # ходов без взятий', '和棋：# 步无吃子'),
    'Pensando...': ('Thinking...', 'Réflexion...', 'Denke nach...', 'Penso...', 'A pensar...', 'Думаю...', '思考中...'),
    'Tu turno: captura obligatoria': ('Your turn: you must capture', 'À vous : prise obligatoire', 'Du bist dran: Schlagpflicht',
                                      'Tocca a te: presa obbligatoria', 'A tua vez: captura obrigatória', 'Твой ход: взятие обязательно', '轮到你：必须吃子'),
    'Tu turno (blancas)': ('Your turn (white)', 'À vous (blancs)', 'Du bist dran (Weiß)', 'Tocca a te (bianco)', 'A tua vez (brancas)', 'Твой ход (белые)', '轮到你（白方）'),
    'Blancas #   Negras #': ('White #   Black #', 'Blancs #   Noirs #', 'Weiß #   Schwarz #', 'Bianco #   Nero #', 'Brancas #   Pretas #', 'Белые #   Чёрные #', '白方 #   黑方 #'),
    'Nueva partida': ('New game', 'Nouvelle partie', 'Neues Spiel', 'Nuova partita', 'Novo jogo', 'Новая игра', '新游戏'),
    'Jaque mate: ¡has ganado!': ('Checkmate: you win!', 'Échec et mat : vous avez gagné !', 'Schachmatt: du hast gewonnen!',
                                 'Scacco matto: hai vinto!', 'Xeque-mate: ganhaste!', 'Мат: ты победил!', '将死：你赢了！'),
    'Jaque mate: gana el ordenador': ('Checkmate: the computer wins', "Échec et mat : l'ordinateur gagne", 'Schachmatt: der Computer gewinnt',
                                      'Scacco matto: vince il computer', 'Xeque-mate: ganha o computador', 'Мат: компьютер победил', '将死：电脑赢了'),
    'Tablas: rey ahogado': ('Draw: stalemate', 'Nulle : pat', 'Remis: Patt', 'Patta: stallo', 'Empate: rei afogado', 'Ничья: пат', '和棋：逼和'),
    'Tablas: posición repetida': ('Draw: repeated position', 'Nulle : position répétée', 'Remis: Stellungswiederholung',
                                  'Patta: posizione ripetuta', 'Empate: posição repetida', 'Ничья: повторение позиции', '和棋：局面重复'),
    'Tablas: material insuficiente': ('Draw: insufficient material', 'Nulle : matériel insuffisant', 'Remis: zu wenig Material',
                                      'Patta: materiale insufficiente', 'Empate: material insuficiente', 'Ничья: недостаточно фигур', '和棋：子力不足'),
    '¡Jaque! Tu turno': ('Check! Your turn', 'Échec ! À vous', 'Schach! Du bist dran', 'Scacco! Tocca a te', 'Xeque! A tua vez', 'Шах! Твой ход', '将军！轮到你'),
    'Jugada ': ('Move ', 'Coup ', 'Zug ', 'Mossa ', 'Jogada ', 'Ход ', '第 '),
    'Tú: ': ('You: ', 'Vous : ', 'Du: ', 'Tu: ', 'Tu: ', 'Ты: ', '你：'),
    'Ordenador: ': ('Computer: ', 'Ordi : ', 'Computer: ', 'Computer: ', 'Computador: ', 'ПК: ', '电脑：'),
    'Tablas: tablero lleno': ('Draw: board full', 'Nulle : grille pleine', 'Remis: Brett voll', 'Patta: griglia piena', 'Empate: tabuleiro cheio', 'Ничья: поле заполнено', '和棋：棋盘已满'),
    'Tu turno (rojas)': ('Your turn (red)', 'À vous (rouges)', 'Du bist dran (Rot)', 'Tocca a te (rosso)', 'A tua vez (vermelhas)', 'Твой ход (красные)', '轮到你（红方）'),
    'Flechas e Intro, #-# o clic': ('Arrows and Enter, #-# or click', 'Flèches et Entrée, #-# ou clic', 'Pfeile und Enter, #-# oder Klick',
                                    'Frecce e Invio, #-# o clic', 'Setas e Enter, #-# ou clique', 'Стрелки и Enter, #-# или щелчок', '方向键和回车、#-# 或点击'),
    'Fin de la partida': ('Game over', 'Partie terminée', 'Spiel vorbei', 'Partita finita', 'Fim do jogo', 'Игра окончена', '游戏结束'),
    'En pausa (P sigue)': ('Paused (P resumes)', 'En pause (P reprend)', 'Pause (P weiter)', 'In pausa (P riprende)', 'Em pausa (P continua)', 'Пауза (P — дальше)', '暂停（P 继续）'),
    'Flechas: mover': ('Arrows: move', 'Flèches : bouger', 'Pfeile: bewegen', 'Frecce: muovi', 'Setas: mover', 'Стрелки: двигать', '方向键：移动'),
    'Arriba / Z: girar': ('Up / Z: rotate', 'Haut / Z : tourner', 'Hoch / Z: drehen', 'Su / Z: ruota', 'Cima / Z: rodar', 'Вверх / Z: вращать', '上 / Z：旋转'),
    'Abajo: bajar': ('Down: lower', 'Bas : descendre', 'Runter: senken', 'Giù: scendi', 'Baixo: descer', 'Вниз: опустить', '下：下移'),
    'Espacio: soltar': ('Space: drop', 'Espace : lâcher', 'Leertaste: fallen', 'Spazio: lascia', 'Espaço: largar', 'Пробел: сбросить', '空格：落下'),
    'P: pausa  N: nueva': ('P: pause  N: new', 'P : pause  N : nouv.', 'P: Pause  N: neu', 'P: pausa  N: nuova', 'P: pausa  N: novo', 'P: пауза  N: новая', 'P：暂停  N：新局'),
    'Esc: cerrar': ('Esc: close', 'Esc : fermer', 'Esc: schließen', 'Esc: chiudi', 'Esc: fechar', 'Esc: закрыть', 'Esc：关闭'),
}
