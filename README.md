# Pixel Quest: The Eight Powers

Een 2D pixel-art platformer in C. Kael en zijn lichtgeest Lumi reizen door acht werelden om de krachten van Aetheria terug te winnen van Malgrath.

## Starten

1. Download `PixelQuest.exe` (of `PixelQuest-Windows.zip`) bij **Releases** van deze repository.
2. Dubbelklik `PixelQuest.exe`. Je hoeft niets te installeren, alles zit in de exe en het spel werkt volledig offline.

Voortgang en instellingen worden automatisch opgeslagen in
`%APPDATA%\PixelQuest\EightPowers\` (`save.dat` en `settings.dat`).

## Besturing

| Actie | Toetsenbord | Controller |
|---|---|---|
| Lopen | Pijltjes / WASD | Linkerstick / D-pad |
| Springen (dubbel met Wind Glide, vasthouden = zweven) | Spatie / Z / K | A |
| Zwaard | X / J | X |
| Kracht gebruiken | C / L | B |
| Dash (Nature Dash) | Shift / I | RB / Y |
| Vorige / volgende kracht | Q / E | LB / RT |
| Kracht direct kiezen | 1 – 8 | – |
| Aether Nova (alle 8 krachten, meter vol) | V / O | LT + RT |
| Pauze / inventaris | Esc / P | Start |
| Dialoog overslaan | Esc | Start |
| Volledig scherm | F11 of Alt+Enter | – |

Combinaties: een dash met een andere kracht geselecteerd geeft een combo-dash (vorst-, vlam-, storm-, golf-, fase-, chrono- of lichtdash). Een vlamdash brandt in één keer door brandbare muren en steekt fakkels aan.

## Inhoud

- 8 werelden × 5 levels: 32 levels plus 8 baasgevechten
- 8 permanente, wisselbare krachten. Latere levels hebben poorten die eerdere krachten nodig hebben.
- Munten, verborgen kamers, 32 lumenscherven, checkpoints, bewegende, brekende en verende platforms
- Verhaal met intro, dialogen, terugkerende personages (Fenn, Halvard, Ignis, Nerea, Mara), baas-scènes, finale en epiloog
- Fenn's winkel op de wereldkaart: koop extra hartcontainers met je munten
- Hulp van Lumi: ga je 5 keer dood in één level, dan biedt Lumi aan het level voor je te spelen. Druk op Esc om het zelf weer over te nemen.
- Speedrun: zet de Speedrun-timer aan bij Instellingen (leveltijd in honderdsten, totale speeltijd en je record). In het hoofdmenu staat "Speedrun tijden": de top 3 per level en de top 5 voor het hele spel. Tijden worden lokaal bewaard; runs met hulp van Lumi tellen niet mee.
- Eigen muziek per wereld en per baas, plus geluidseffecten, allemaal real-time gesynthetiseerd

## Zelf bouwen

De GitHub Actions-workflow (`.github/workflows/build.yml`) bouwt bij elke push:

- **Linux-test**: compileert met gcc + SDL2, draait `--autotest` (alle 40 levels op bereikbaarheid gecontroleerd, alle 8 bazen door een testbot verslagen, opslaan/laden getest) en maakt screenshots met `--shots`.
- **Windows-exe**: kruiscompileert met MinGW-w64, linkt SDL2 2.30.9 statisch en zet `PixelQuest.exe` in een release.

Handmatig op Linux:

```
gcc -std=gnu11 -O2 $(sdl2-config --cflags) src/main.c -o pixelquest $(sdl2-config --libs) -lm
```

De hele game is één compilatie-eenheid: `src/main.c` bevat de andere bronbestanden.
