[Español](README.md) · [English](README.en.md) · **Français** · [Deutsch](README.de.md)

# Sistema IA Ñ 1.0

Un système d'exploitation original pour PC x86-64 : noyau en assembleur, modules en C et intelligence artificielle intégrée.

Le système est écrit en espagnol. Ses écrans peuvent passer en anglais, français, allemand, italien, portugais, russe ou chinois avec les drapeaux de l'écran d'accueil ; les commandes de la console restent en espagnol.

![Écran d'accueil](capturas/inicio.png)

![Les « lamas » (lamelles) : toutes les applications](capturas/lamas.png)

## Nouveautés (25 décembre 2026)

- **Volume :** un haut-parleur avec une barre sur l'écran d'accueil et au pied des lamas. Un clic sur le haut-parleur coupe le son, un autre le rétablit. Dans la console, `volumen N`.
- **Température :** nouvelle fenêtre dans Herramientas (Outils), avec le minimum, le maximum et les 10 dernières minutes. Dans la console, `termico`.
- **Économiseur d'écran :** une horloge sur fond noir qui change de place après 5 minutes sans utilisation, sans arrêter les programmes. Dans la console, `pantalla`.
- **Batterie (portable testé) :** avertissement avec bips et message à 20 %, puis toutes les 2 minutes à partir de 10 %, jusqu'au branchement. Dans la console, `bateria prueba`.
- **Voix :** le programme vocal et l'IA répondent chacun à leur nom, Tomás et Lucía. En cours d'essai.
- **IA qui voit les images :** elle s'entraîne seule, en comparant ce qu'elle décrit avec des descriptions correctes, et essaie ses propres règles pour s'améliorer. En cours d'essai.
- **IA de programmation :** niveau 14 d'exercices de QBASIC, et elle se souvient d'un redémarrage à l'autre de ceux qu'elle n'a pas réussis.
- **Navigateur :** changements dans le son, la vidéo, le clavier et le bouton de réduction.
- **Navigateur, pointeur et barre :** le pointeur se déplace avec fluidité même quand la page travaille, et la barre de défilement n'apparaît plus en double.

## Étape franchie : il fonctionne sur deux PC (22 décembre 2026)

Sistema IA Ñ ne dépend plus d'une seule machine. Il a été installé depuis une clé USB sur un deuxième PC, un portable actuel, où fonctionnent son Wi-Fi interne, le pavé tactile, le son, le microphone, la batterie, le navigateur et l'IA.

## Informations de base

- **Version :** 1.0, du 17 décembre 2026 : la première distribuée sous licence libre. Les suivantes seront 1.1, 1.2… pour des améliorations et 2.0 pour de grands changements.
- **Auteur :** Roberto Ibañez Murillo, avec l'aide de Codex (OpenAI) et Claude (Anthropic). Voir `AUTORES.md`.
- **Licence :** GNU GPL version 3 ou ultérieure. Voir `LICENSE`. Les éléments d'autres auteurs sont dans `TERCEROS.md`.
- **Sans garantie :** il est distribué tel quel, sans aucune garantie.

## Compiler

Il faut Python 3 et clang (LLVM) pour x86-64.

```
cd nucleo2
python build.py
```

Le résultat est `SystemAI_NUCLEO2.img`, dans le dossier au-dessus de `nucleo2`. On peut l'écrire sur une clé USB ou le démarrer dans QEMU.

Pour l'installer sur d'autres PC, créez ensuite l'image avec démarrage UEFI et installateur :

```
python uefi/hacer_uefi.py
```

Le résultat est `SystemAI_UEFI.img`. Elle démarre en UEFI et en BIOS, et ne contient pas la clé de service.

## Sur quelles machines il fonctionne

**Testé sur deux PC réels :**

- **HP de bureau** avec chipset Intel Q87 : démarrage BIOS, disque SATA, réseau Intel I217-LM, son Intel HD Audio et un adaptateur Wi-Fi USB à puce Realtek RTL8811CU.
- **Portable HP 15-fc1002nsx** (AMD Ryzen 5 7520U, 16 Go), avec l'image pour les autres PC (`SystemAI_UEFI.img`) : démarrage UEFI, disque NVMe, Wi-Fi interne Realtek RTL8852BT, pavé tactile ELAN par I2C, son, microphone interne AMD et niveau de la batterie.

Il n'a été testé sur aucune autre machine. Si vous l'essayez, dites dans Issues de quelle machine il s'agit et ce qui s'est passé.

**Wi-Fi interne RTL8852BT :** il a besoin du firmware de Realtek, absent de ce paquet. Téléchargez `rtw89/rtw8852bt_fw.bin` du projet linux-firmware et placez-le dans `nucleo2/otros_pc/wifi2/` avant de créer l'image. Sans ce fichier, l'image est créée quand même, mais sans ce Wi-Fi.

**Batterie :** pour l'instant, elle n'est lue que sur ce modèle de portable.

En plus des machines réelles, voici ce qui a été testé dans QEMU et ce qui est écrit mais pas testé :

| | Testé dans QEMU | Écrit, non testé |
|---|---|---|
| Démarrage | UEFI et BIOS | |
| Disques | SATA (AHCI) et NVMe | |
| Réseau filaire | Intel e1000 et 82574L, Realtek 8139C+ | Intel 82579, I217-V, I218 et I219 ; Realtek RTL8111/8168 et RTL8125 |
| USB | Clavier, souris et clés par xHCI (USB 3) | |

**Il faut :** un processeur x86-64. Pour l'IA et la voix, un modèle avec AVX2 (2013 ou plus récent) et assez de mémoire pour le modèle.

**Ne fonctionne pas encore :** Secure Boot (il faut le désactiver), les disques en mode RAID ou à secteurs de 4096 octets, le Wi-Fi interne avec d'autres puces, les pavés tactiles différents de celui testé et les ports USB des machines sans xHCI.

## Installer sur un disque

1. Écrivez `SystemAI_UEFI.img` sur une clé USB et démarrez le PC avec elle. L'utiliser depuis la clé n'efface pas le disque du PC.
2. Sur l'écran d'accueil, appuyez sur Esc pour aller à la console et tapez `instalar` : les disques du PC s'affichent.
3. Tapez `instalar` et le numéro du disque. Il demande d'écrire `BORRAR` (effacer) avant de continuer : **tout ce qui se trouve sur ce disque est perdu**. S'il contient déjà Sistema IA Ñ, il demande `ACTUALIZAR` (mettre à jour) et conserve vos fichiers.

## Modèles d'IA

Les modèles ne sont pas dans ce paquet : ils pèsent plusieurs Go et sont l'œuvre d'autres auteurs. Tous trois viennent de Qwen (Alibaba), sous licence Apache 2.0, et se téléchargent gratuitement sur Hugging Face. Il faut les mettre à la racine du disque de données de Sistema IA Ñ, avec le nom indiqué dans le tableau.

| Usage | Téléchargement (Hugging Face) | Nom sur le disque de données | Taille |
|---|---|---|---|
| IA principale (se charge seule) | [Qwen/Qwen3-4B-GGUF](https://huggingface.co/Qwen/Qwen3-4B-GGUF), fichier `Qwen3-4B-Q4_K_M.gguf` | `qwen3-4b.gguf` | 2,5 Go |
| IA principale, plus capable et plus lente (facultatif) | [Qwen/Qwen3-8B-GGUF](https://huggingface.co/Qwen/Qwen3-8B-GGUF), fichier `Qwen3-8B-Q4_K_M.gguf` | `qwen3-8b.gguf` | 5 Go |
| IA de programmation (facultatif) | [Qwen/Qwen2.5-Coder-7B-Instruct-GGUF](https://huggingface.co/Qwen/Qwen2.5-Coder-7B-Instruct-GGUF), fichier `qwen2.5-coder-7b-instruct-q4_k_m.gguf` (le fichier entier, pas les deux parties) | `qwen2.5-coder-7b.gguf` | 4,7 Go |

**Comment les mettre sur le disque de données**, de l'une de ces deux façons :

- **Avec une clé USB :** copiez le fichier, avec son nouveau nom, sur une clé USB puis, dans la console de Sistema IA Ñ (touche Esc), tapez `pen traer qwen3-4b.gguf`. Une clé en FAT32 n'accepte que des fichiers de moins de 4 Go : pour le 8B et celui de programmation, il faut la formater en exFAT.
- **Par le réseau local :** sur un autre ordinateur, dans le dossier du fichier, lancez `python -m http.server 8000`. Ensuite, dans Sistema IA Ñ, tapez `bajar http://IP-DE-CET-ORDINATEUR:8000/qwen3-4b.gguf qwen3-4b.gguf`.

**Comment les utiliser :** l'IA principale charge `qwen3-4b.gguf` toute seule. Pour passer au 8B, tapez `ia cargar qwen3-8b.gguf`. Celle de programmation s'allume avec `ia encender coder` ou avec son bouton sur l'écran d'accueil.

## Clé de service

Le service réseau signe ses ordres avec une clé propre à chaque machine, gardée dans `web5/servicio/clave.bin`. Ce paquet ne contient aucune clé : la première compilation en crée une au hasard. Ne partagez ni votre clé ni les images compilées avec elle.
