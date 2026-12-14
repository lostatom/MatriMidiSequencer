# MatriMidiSequencer

**An Open-Source 16-Step Analog Pin-Matrix MIDI Sequencer (Audio Unit MIDI FX `aumi` & Standalone) for Logic Pro & macOS**  
*Un séquenceur MIDI analogique matriciel 16 pas open-source (Audio Unit MIDI FX `aumi` & Standalone) pour Logic Pro et macOS*

![MatriMidiSequencer in Logic Pro](docs/screenshot.png)

---

## Dedication / Hommage

> **English**  
> For forty years, the music of **Jean-Michel Jarre** has been a guiding light—from the hypnotic, cosmic pulse of *Équinoxe* to the timeless architecture of electronic sound.  
> **MatriMidiSequencer** is a humble, heartfelt open-source tribute from a devoted 40-year fan to **Jean-Michel Jarre**, and a respectful nod to **Michel Geiss**, whose legendary 1978 **Matrisequencer 250** taught us that music can be sculpted with pins, light, and electricity.
>
> **Français**  
> Depuis quarante ans, la musique de **Jean-Michel Jarre** illumine mon chemin — de la pulsation cosmique et hypnotique d'*Équinoxe* à l'architecture intemporelle du son électronique.  
> **MatriMidiSequencer** est un modeste et sincère hommage open-source d'un admirateur fidèle depuis 40 ans à **Jean-Michel Jarre**, ainsi qu'un salut respectueux à **Michel Geiss**, dont le légendaire **Matrisequencer 250** de 1978 nous a montré que la musique pouvait se sculpter avec des fiches, de la lumière et de l'électricité.

---

## English

### About the Project
**MatriMidiSequencer** reimagines the tactile spirit of the 1978 French-lab **Matrisequencer 250** as a modern, sample-accurate **Logic Pro MIDI FX (`aumi`)** plugin and **Standalone** macOS application built in **C++20 / JUCE 8**.

### Key Features
- **Interactive Ghielmetti Pin-Matrix Board**:
  - Click or drag across the 16-step × pitch grid to insert 3D color-coded pins (`Ivory` = Note, `Red` = Accent, `Cyan` = Slide, `Gold` = Accent + Slide).
  - Click an active pin to remove it (rest), or **Right-Click / `Cmd+Click`** to cycle pin articulation modes.
  - Vintage red LED step chaser rail & live quantized pitch ruler on the left.
- **1978 French-Lab Hardware Aesthetic**:
  - Walnut wood side cheeks, dark slate metallic chassis, and `GEISS // MATRISEQUENCER 250 — EQUINOXE EDITION` nameplate.
- **4 Master Control Modules**:
  - **CLOCK**: `RUN/STOP`, `RESET`, `Host / Free` sync, `TEMPO (30–300 BPM)`, `RATE (1/4 – 1/32, Triplet, Dotted)`, `SWING (50%–75%)`.
  - **SEQUENCE**: `FWD / REV / PEND / RAND / DRUNK`, `START / END` loop range, `GATE LEN`.
  - **QUANTIZER**: 12 scales (Chromatic, Major, Natural Minor, Pentatonic, Dorian, Phrygian, Hirajoshi, etc.), `ROOT`, `OCTAVE`, `RANGE (1–3 Oct)`.
  - **MOD & MIDI**: Row B target (`Velocity`, `CC 74`, `CC 1`, `CC 71`, `CC 11`, `Vel + CC 74`), MIDI Channel (`1–16`), `MIDI IN` (`Transpose`, `Gate+Trans`, `Thru`, `Ignore`), `GLIDE CC 65`.
- **8-Slot Multi-Pattern Bank (`P1`–`P8`)**:
  - Instant pattern switching with auto-save, `SAVE`, `COPY`, `PASTE`, `CLR`, 9 factory presets (starting with *Equinoxe Matrix*), Logic Pro `Active Pattern` track automation, and full `.logicx` project state persistence.
- **Double-Click Keyboard Entry**:
  - Double-click any step note, `VEL/CC`, or master numeric readout to type values directly (Logic Pro `C3 = MIDI 60` note names, MIDI numbers, or relative semitones) and press `Enter`.

### Using in Logic Pro
1. Create a **Software Instrument** track in Logic Pro and load any synthesizer (e.g., Retro Synth, Alchemy, ES2).
2. Click the **MIDI FX** slot on the channel strip.
3. Choose **Audio Units > Choon Works > My Dream Sequencer**.
4. Press Play (`Space`) — the sequencer locks tightly to Logic Pro's tempo and PPQ.

### Build & Validation (macOS `arm64`)
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/SequencerTests
auval -v aumi Mds6 Chwk
```

---

## Français

### À propos du projet
**MatriMidiSequencer** réinterprète l'esprit tactile du **Matrisequencer 250** (1978) sous la forme d'un plugin **Logic Pro MIDI FX (`aumi`)** et d'une application **Standalone** macOS moderne, développés en **C++20 / JUCE 8** avec une précision d'horloge à l'échantillon près.

### Fonctionnalités principales
- **Matrice à fiches Ghielmetti interactive** :
  - Cliquez ou glissez sur la grille 16 pas × hauteurs pour insérer des fiches 3D colorées (`Ivoire` = Note, `Rouge` = Accent, `Cyan` = Slide, `Or` = Accent + Slide).
  - Cliquez sur une fiche active pour la retirer (silence), ou faites **Clic droit / `Cmd+Clic`** pour faire défiler les modes d'articulation.
  - Rampe supérieure de LED rouges de suivi des pas et règle de hauteurs quantifiées en temps réel.
- **Esthétique laboratoire français 1978** :
  - Flancs en noyer, châssis gris ardoise métallisé et plaque `GEISS // MATRISEQUENCER 250 — EQUINOXE EDITION`.
- **4 modules de contrôle principaux** :
  - **CLOCK** : `RUN/STOP`, `RESET`, synchro `Host / Free`, `TEMPO (30–300 BPM)`, `RATE (1/4 – 1/32, Triolet, Pointé)`, `SWING (50%–75%)`.
  - **SEQUENCE** : `FWD / REV / PEND / RAND / DRUNK`, boucle `START / END`, `GATE LEN`.
  - **QUANTIZER** : 12 gammes (Chromatique, Majeure, Mineure naturelle, Pentatonique, Dorien, Phrygien, Hirajoshi, etc.), `ROOT`, `OCTAVE`, `RANGE (1–3 Oct)`.
  - **MOD & MIDI** : cible Row B (`Velocity`, `CC 74`, `CC 1`, `CC 71`, `CC 11`, `Vel + CC 74`), canal MIDI (`1–16`), `MIDI IN` (`Transpose`, `Gate+Trans`, `Thru`, `Ignore`), `GLIDE CC 65`.
- **Banque multi-motifs à 8 emplacements (`P1`–`P8`)** :
  - Changement instantané avec sauvegarde automatique, `SAVE`, `COPY`, `PASTE`, `CLR`, 9 presets d'usine (à commencer par *Equinoxe Matrix*), automation Logic Pro (`Active Pattern`) et sauvegarde complète dans les projets `.logicx`.
- **Saisie clavier par double-clic** :
  - Double-cliquez sur n'importe quelle note, valeur `VEL/CC` ou paramètre maître pour saisir directement au clavier (`C3 = MIDI 60`, numéros MIDI ou demi-tons relatifs) et valider avec `Entrée`.

---

## Open Source & Disclaimer / Projet Ouvert & Avertissement
- Licensed under **GNU AGPLv3** ([LICENSE](LICENSE)), compatible with JUCE 8. Pull requests, forks, and creative ideas are warmly welcome!
- *Unofficial, non-commercial fan-made open-source tribute. Not affiliated with or endorsed by Jean-Michel Jarre or Michel Geiss.*
