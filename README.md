# Pixel Quest: The Eight Powers

Een 2D pixel-art platformer in C. Kael en zijn lichtgeest Lumi reizen door acht werelden om de krachten van Aetheria terug te winnen van Malgrath.

## Starten

1. Download `PixelQuest.exe` (of `PixelQuest-Windows.zip`) bij **Releases** van deze repository.
2. Dubbelklik `PixelQuest.exe`. Je hoeft niets te installeren, alles zit in de exe en het verhaal werkt volledig offline (alleen "Samen spelen" heeft internet nodig).

Andere platformen (allemaal bij Releases, elke build opnieuw):

| Platform | Bestand | Installeren |
|---|---|---|
| Windows | `PixelQuest.exe` | dubbelklikken |
| Linux (x64) | `PixelQuest-Linux.tar.gz` | uitpakken, `./pixelquest` (eenmalig `sudo apt install libsdl2-2.0-0`) |
| Android (telefoon/tablet) | `PixelQuest-Android.apk` | APK openen en installeren; knoppen op het scherm |
| Meta Quest (flatscreen) | `PixelQuest-Quest.apk` | sideloaden met SideQuest; speelt als gewoon venster, het fijnst met een Bluetooth-controller |
| Nintendo Switch (homebrew) | `PixelQuest.nro` | in `/switch/` op de SD-kaart, starten via het Homebrew Menu |
| Xbox 360 (RGH/JTAG) | `PixelQuest-Xbox360.zip` | map `PixelQuest` met `default.xex` naar de console, starten vanuit Aurora/FreeStyle/XeXMenu |
| iPad (iOS 9+, jailbreak) | `PixelQuest-iPad.ipa` | installeren met AppSync (bijv. via Filza) |

De Xbox 360-versie is gemaakt met [xsdk](https://github.com/xenosworks/xsdk) (MIT), zonder Microsoft-code. Online samen spelen en de wereldranglijst werken op elk platform met internet, met dezelfde build.

Of speel in de browser, ook op je telefoon of tablet: https://ikbenyfer.github.io/pixel-quest/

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
| Naar je maatje teleporteren (Samen spelen) | T | Select / Back |
| Pauze / inventaris | Esc / P | Start |
| Dialoog overslaan | Esc | Start |
| Volledig scherm | F11 of Alt+Enter | – |

Combinaties: een dash met een andere kracht geselecteerd geeft een combo-dash (vorst-, vlam-, storm-, golf-, fase-, chrono- of lichtdash). Een vlamdash brandt in één keer door brandbare muren en steekt fakkels aan.

Controllers (Xbox, PlayStation en andere) worden automatisch herkend, ook als je ze tijdens het spelen aansluit.
Op een telefoon of tablet verschijnen in de browser een joystick en knoppen op het scherm (springen, zwaard, kracht, dash, wisselen, Nova, maatje, pauze). Draai je scherm liggend.

## Samen spelen (online)

Kies "Samen spelen" in het hoofdmenu. De een maakt een spel en krijgt een code van 4 letters, de ander kiest "Meedoen met een code" en typt die in.
De website en de Windows-app kunnen met elkaar spelen, zolang ze hetzelfde buildnummer hebben (dat staat in het titelscherm).

- 32 nieuwe levels (8 werelden × 4) met dezelfde krachten, los van je verhaalvoortgang
- Drukplaten: als één speler erop staat, gaat er een poort open of verschijnt een brug voor de ander
- Een level is klaar als jullie allebei bij de uitgang staan
- De verbinding loopt via een gratis openbare server (HiveMQ). Iedereen die de code weet kan meedoen, dus deel hem alleen met je maatje.
- Laat de browsertab op de voorgrond: een tab op de achtergrond pauzeert het spel.

## Inhoud

- 8 werelden × 5 levels: 32 levels plus 8 baasgevechten
- 8 permanente, wisselbare krachten. Latere levels hebben poorten die eerdere krachten nodig hebben.
- Munten, verborgen kamers, 32 lumenscherven, checkpoints, bewegende, brekende en verende platforms
- Verhaal met intro, dialogen, terugkerende personages (Fenn, Halvard, Ignis, Nerea, Mara), baas-scènes, finale en epiloog
- Fenn's winkel op de wereldkaart: koop extra hartcontainers met je munten
- Hulp van Lumi: ga je 5 keer dood in één level, dan biedt Lumi aan het level voor je te spelen. Druk op Esc om het zelf weer over te nemen.
- Speedrun: zet de Speedrun-timer aan bij Instellingen (leveltijd in honderdsten, totale speeltijd en je record). In het hoofdmenu staat "Speedrun tijden": de top 3 per level en de top 5 voor het hele spel. Je eigen tijden worden lokaal bewaard. Kies bij "Speedrun tijden" een naam (N, of Y op de controller), dan gaan je beste tijden ook naar de online wereldranglijst: per level het wereldrecord (WR, ook in beeld tijdens het spelen) en de wereld top 10 voor het hele spel. Website, Windows, Linux en Xbox 360 delen dezelfde ranglijst. Runs met hulp van Lumi tellen niet mee.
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
