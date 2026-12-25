[Español](README.md) · [English](README.en.md) · [Français](README.fr.md) · **Deutsch**

# Sistema IA Ñ 1.0

Ein eigenständiges Betriebssystem für x86-64-PCs: Kernel in Assembler, Module in C und eingebaute künstliche Intelligenz.

Das System selbst ist auf Spanisch geschrieben. Seine Bildschirme lassen sich mit den Flaggen auf dem Startbildschirm auf Englisch, Französisch, Deutsch, Italienisch, Portugiesisch, Russisch oder Chinesisch umstellen; die Konsolenbefehle bleiben spanisch.

![Startbildschirm](capturas/inicio.png)

![Die „Lamas“ (Lamellen): alle Anwendungen](capturas/lamas.png)

## Neuigkeiten (25. Dezember 2026)

- **Lautstärke:** Lautsprecher mit Regler auf dem Startbildschirm und am Fuß der Lamas. Ein Klick auf den Lautsprecher schaltet den Ton aus, ein weiterer wieder ein. In der Konsole `volumen N`.
- **Temperatur:** neues Fenster unter Herramientas (Werkzeuge) mit Minimum, Maximum und den letzten 10 Minuten. In der Konsole `termico`.
- **Bildschirmschoner:** eine Uhr auf Schwarz, die nach 5 Minuten ohne Benutzung den Platz wechselt, ohne die Programme anzuhalten. In der Konsole `pantalla`.
- **Akku (getestetes Notebook):** Warnung mit Pieptönen und Hinweis bei 20 %, ab 10 % alle 2 Minuten, bis das Ladegerät angeschlossen ist. In der Konsole `bateria prueba`.
- **Sprache:** Das Sprachprogramm und die KI hören jeweils auf ihren Namen, Tomás und Lucía. Wird noch getestet.
- **KI, die Bilder sieht:** Sie übt selbstständig, indem sie ihre Beschreibungen mit richtigen vergleicht, und probiert eigene Regeln aus, um besser zu werden. Wird noch getestet.
- **Programmier-KI:** Stufe 14 der QBASIC-Übungen; sie merkt sich über Neustarts hinweg, welche sie nicht gelöst hat.
- **Browser:** Änderungen bei Ton, Video, Tastatur und der Schaltfläche zum Minimieren.
- **Browser, Mauszeiger und Bildlaufleiste:** Der Mauszeiger bewegt sich flüssig, auch wenn die Seite arbeitet, und die Bildlaufleiste erscheint nicht mehr doppelt.

## Meilenstein: läuft jetzt auf zwei PCs (22. Dezember 2026)

Sistema IA Ñ hängt nicht mehr von einem einzigen Rechner ab. Es wurde von einem USB-Stick auf einem zweiten PC installiert, einem aktuellen Notebook, und dort funktionieren internes WLAN, Touchpad, Ton, Mikrofon, Akku, Browser und KI.

## Grunddaten

- **Version:** 1.0 vom 17. Dezember 2026: die erste, die unter einer freien Lizenz verteilt wird. Die nächsten heißen 1.1, 1.2… bei Verbesserungen und 2.0 bei großen Änderungen.
- **Autor:** Roberto Ibañez Murillo, mit Hilfe von Codex (OpenAI) und Claude (Anthropic). Siehe `AUTORES.md`.
- **Lizenz:** GNU GPL Version 3 oder später. Siehe `LICENSE`. Teile anderer Autoren stehen in `TERCEROS.md`.
- **Ohne Gewähr:** Es wird so verteilt, wie es ist, ohne jede Gewährleistung.

## Kompilieren

Benötigt werden Python 3 und clang (LLVM) für x86-64.

```
cd nucleo2
python build.py
```

Das Ergebnis ist `SystemAI_NUCLEO2.img` im Ordner oberhalb von `nucleo2`. Man kann es auf einen USB-Stick schreiben oder in QEMU starten.

Um es auf anderen PCs zu installieren, danach das Abbild mit UEFI-Start und Installationsprogramm erstellen:

```
python uefi/hacer_uefi.py
```

Das Ergebnis ist `SystemAI_UEFI.img`. Es startet über UEFI und BIOS und enthält den Dienstschlüssel nicht.

## Auf welchen Rechnern es läuft

**Auf zwei echten PCs getestet:**

- **HP-Desktop** mit Intel-Q87-Chipsatz: BIOS-Start, SATA-Festplatte, Netzwerk Intel I217-LM, Ton Intel HD Audio und ein USB-WLAN-Adapter mit Realtek-Chip RTL8811CU.
- **Notebook HP 15-fc1002nsx** (AMD Ryzen 5 7520U, 16 GB) mit dem Abbild für andere PCs (`SystemAI_UEFI.img`): UEFI-Start, NVMe-Laufwerk, internes WLAN Realtek RTL8852BT, ELAN-Touchpad über I2C, Ton, internes AMD-Mikrofon und Akkustand.

Auf jedem anderen Rechner ist es ungetestet. Wer es ausprobiert, kann unter Issues berichten, welcher Rechner es ist und was passiert ist.

**Internes WLAN RTL8852BT:** Es braucht die Firmware von Realtek, die nicht in diesem Paket liegt. `rtw89/rtw8852bt_fw.bin` aus dem Projekt linux-firmware herunterladen und vor dem Erstellen des Abbilds in `nucleo2/otros_pc/wifi2/` ablegen. Ohne diese Datei wird das Abbild trotzdem erstellt, aber ohne dieses WLAN.

**Akku:** Er wird vorerst nur auf diesem Notebook-Modell ausgelesen.

Neben den echten Rechnern wurde Folgendes in QEMU getestet beziehungsweise geschrieben, aber nicht getestet:

| | In QEMU getestet | Geschrieben, ungetestet |
|---|---|---|
| Start | UEFI und BIOS | |
| Laufwerke | SATA (AHCI) und NVMe | |
| Kabelnetzwerk | Intel e1000 und 82574L, Realtek 8139C+ | Intel 82579, I217-V, I218 und I219; Realtek RTL8111/8168 und RTL8125 |
| USB | Tastatur, Maus und Speicher über xHCI (USB 3) | |

**Voraussetzungen:** ein x86-64-Prozessor. Für KI und Sprache einer mit AVX2 (2013 oder neuer) und reichlich Speicher für das Modell.

**Funktioniert noch nicht:** Secure Boot (muss abgeschaltet werden), Laufwerke im RAID-Modus oder mit 4096-Byte-Sektoren, internes WLAN mit anderen Chips, Touchpads, die nicht dem getesteten entsprechen, und die USB-Anschlüsse von Rechnern ohne xHCI.

## Auf einem Laufwerk installieren

1. `SystemAI_UEFI.img` auf einen USB-Stick schreiben und den PC davon starten. Die Benutzung vom USB-Stick löscht das Laufwerk des PCs nicht.
2. Auf dem Startbildschirm Esc drücken, um zur Konsole zu gelangen, und `instalar` eingeben: Die Laufwerke des PCs werden angezeigt.
3. `instalar` und die Nummer des Laufwerks eingeben. Vor dem Fortfahren muss `BORRAR` (löschen) eingegeben werden: **Alles auf diesem Laufwerk geht verloren**. Ist Sistema IA Ñ dort schon vorhanden, wird `ACTUALIZAR` (aktualisieren) verlangt und die eigenen Dateien bleiben erhalten.

## KI-Modelle

Die Modelle liegen diesem Paket nicht bei: Sie sind mehrere GB groß und das Werk anderer Autoren. Alle drei stammen von Qwen (Alibaba), stehen unter der Lizenz Apache 2.0 und können kostenlos von Hugging Face heruntergeladen werden. Sie gehören in das Hauptverzeichnis des Datenlaufwerks von Sistema IA Ñ, mit dem Namen aus der Tabelle.

| Wofür | Download (Hugging Face) | Name auf dem Datenlaufwerk | Größe |
|---|---|---|---|
| Haupt-KI (wird von selbst geladen) | [Qwen/Qwen3-4B-GGUF](https://huggingface.co/Qwen/Qwen3-4B-GGUF), Datei `Qwen3-4B-Q4_K_M.gguf` | `qwen3-4b.gguf` | 2,5 GB |
| Haupt-KI, klüger und langsamer (optional) | [Qwen/Qwen3-8B-GGUF](https://huggingface.co/Qwen/Qwen3-8B-GGUF), Datei `Qwen3-8B-Q4_K_M.gguf` | `qwen3-8b.gguf` | 5 GB |
| Programmier-KI (optional) | [Qwen/Qwen2.5-Coder-7B-Instruct-GGUF](https://huggingface.co/Qwen/Qwen2.5-Coder-7B-Instruct-GGUF), Datei `qwen2.5-coder-7b-instruct-q4_k_m.gguf` (die ganze Datei, nicht die zwei Teile) | `qwen2.5-coder-7b.gguf` | 4,7 GB |

**So kommen sie auf das Datenlaufwerk**, auf einem dieser beiden Wege:

- **Mit einem USB-Stick:** Die Datei mit ihrem neuen Namen auf einen USB-Stick kopieren und in der Konsole von Sistema IA Ñ (Taste Esc) `pen traer qwen3-4b.gguf` eingeben. Ein Stick mit FAT32 nimmt nur Dateien unter 4 GB auf; für das 8B- und das Programmiermodell muss er mit exFAT formatiert sein.
- **Über das lokale Netzwerk:** Auf einem anderen Rechner im Ordner der Datei `python -m http.server 8000` ausführen. Danach in Sistema IA Ñ `bajar http://IP-DIESES-RECHNERS:8000/qwen3-4b.gguf qwen3-4b.gguf` eingeben.

**So werden sie benutzt:** Die Haupt-KI lädt `qwen3-4b.gguf` von selbst. Zum Wechsel auf das 8B-Modell `ia cargar qwen3-8b.gguf` eingeben. Die Programmier-KI wird mit `ia encender coder` oder mit ihrer Schaltfläche auf dem Startbildschirm eingeschaltet.

## Dienstschlüssel

Der Netzwerkdienst signiert seine Befehle mit einem eigenen Schlüssel für jeden Rechner, abgelegt in `web5/servicio/clave.bin`. Dieses Paket enthält keinen Schlüssel: Beim ersten Kompilieren wird ein zufälliger erzeugt. Weder den Schlüssel noch damit kompilierte Abbilder weitergeben.
