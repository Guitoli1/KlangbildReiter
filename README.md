# Klangbild Reiter

Automatischer Pegel-Reiter: fährt den Fader so, wie es ein Toningenieur bei der Mischung von Hand tun würde –
leise Silben hoch, laute runter, Atmer und Pausen bleiben, wo sie sind. Ideal **vor** dem Kompressor: der muss dann
viel weniger arbeiten und der Gesang bleibt natürlich. Audio Unit für Logic Pro (außerdem VST3 und Standalone), gebaut mit [JUCE](https://juce.com).

![Klangbild Reiter](docs/screenshot.png)

## Bedienung

| Regler | Wirkung |
|---|---|
| **Zielpegel** | gewünschter mittlerer Pegel (−36 … −6 dB RMS) |
| **Tempo** | wie schnell nachgeregelt wird: langsam (2 s, wie ein Mensch) bis schnell (60 ms, Silbe für Silbe) |
| **Max. anheben / Max. absenken** | wie weit der Fader höchstens fährt (je 0 – 12 dB) |
| **Pause ab** | darunter gilt das Signal als Pause oder Atmer – der Fader bleibt stehen und zieht kein Rauschen hoch |
| **Detektor** | *STIMME*: misst nur den Sprach-/Gesangsbereich · *BREIT*: ganzes Spektrum (Bass, Instrumente) |
| **Musik-Bezug** | mit Sidechain: der Zielpegel folgt der Musik – der Gesang bleibt immer **Über der Musik** (−12 … +12 dB) |
| **Ausgang** | ±12 dB |

Die Anzeige zeigt die letzten 10 Sekunden: Pegel vorher (grau), nachher (weiß), Ziel (gold) und die Fader-Fahrt (blau);
rechts fährt ein Motorfader mit. Keine Latenz.

### Musik-Bezug in Logic
Im Plugin-Fenster oben rechts unter **Side Chain** die Musik-Spur (oder einen Bus mit dem Playback) wählen und **Musik-Bezug: AN**.

### Presets
Gesang – Standard · Gesang – Ballade, sanft · Gesang – Soul & Blues, lebendig · Rap & schnelle Passagen ·
Sprache – Podcast & Moderation · Gesang über der Musik (Sidechain) · Bass – gleichmäßig · Akustikgitarre · Bläser & Solo-Instrument

## Installation in Logic Pro

Am einfachsten über den [Klangbild-Installer](https://github.com/Guitoli1/KlangbildInstaller):

```bash
curl -fsSL https://raw.githubusercontent.com/Guitoli1/KlangbildInstaller/main/install.sh | bash
```

## Selbst bauen

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```
