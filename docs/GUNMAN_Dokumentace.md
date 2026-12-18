# GUNMAN 1.1 – dokumentace

GUNMAN je VST3 nástroj (Windows, macOS) pro tvorbu tearout dubstep „gun“ basů. Vezme libovolný zvuk (oběť), roztrhá ho na čtyři vrstvy, prožene řetězcem efektů a výsledek zahraje na MIDI notu – přeladěný na danou notu. Hotový zvuk exportuje jako WAV nebo ho přetáhneš rovnou do DAW.

### Novinky ve verzi 1.1
- **Presety:** 9 továrních (Hollow Point, Anvil Cannon, Marimba Mauler, Timpani Thunder, Glock Laser, Log Drum Riot, Scrap Yard, Talking Shell, Clean Sub Gun), ◀ ▶ a **SAVE** vlastních presetů.
- **Body knihovna:** 110 tonálních perkusí (marimba, xylofon, zvonkohra, tympány, log drums, hand drums, kov) – výchozí oběť je Marimba 05, ne šum.
- **Sub** hraje stále stejně (bez decay) a prochází vlastní **tube saturací a kompresorem**; v **MASH** se pak drtí společně s gunem.
- **The Barrel (master):** MASH + **phaser** (výchozí nastavení podle Serum: 4 póly, rate 0,2 Hz, depth 10 %, depth 2 10 %, freq 80 Hz, feedback 10 %, phase 180°, mix 100 %).
- **Convolvery** pracují jen od **210 Hz** výš a mají výraznější mix; IR se přepíná šipkami ◀ ▶.
- **Fade in / fade out samplu** (The Victim), všechny fady **lineární**.
- Krotší výchozí distorze (TANH místo FOLD, Distortion B vypnutá), comb na základní notě (stabilnější výška tónu).
- **Bez ocasů:** sub a gun končí přesně na LENGTH, reverb je nad 210 Hz a utlumí se do 0,3 s.
- Změna samplu se projeví hned – rozpracovaný render se zahodí, nikdy se nepřehraje stará verze.
- Šipky u vlastního samplu procházejí soubory ve stejné složce na disku.
- Tlumenější barvy, tučnější písmo; **automatická kontrola aktualizací**.

---

## 1. Instalace

| | Windows | macOS (Apple Silicon + Intel) |
|---|---|---|
| Spuštění instalace | `Install-GUNMAN.bat` (povolit admin práva) | pravý klik na `install_mac.command` → Otevřít |
| VST3 | `C:\Program Files\Common Files\VST3\GUNMAN.vst3` | `~/Library/Audio/Plug-Ins/VST3/GUNMAN.vst3` |
| Knihovna | `C:\Users\Public\Documents\GUNMAN\Library` | `/Users/Shared/GUNMAN/Library` |

Po instalaci nech DAW přeskenovat pluginy a načti **GUNMAN** jako nástroj (Instrument).
Knihovnu můžeš mít kdekoli jinde – v pluginu klikni na **LIBRARY** a vyber složku; volba platí pro všechny projekty.

macOS: build je podepsaný ad-hoc (není notarizovaný). Instalátor odstraní karanténu; kdyby ho macOS přesto blokoval:
`xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/GUNMAN.vst3`

---

## 2. Jak GUNMAN funguje

```
 THE VICTIM (tvůj sample) ──► THE TORTURE (efekty samplu) ──► BODY (drive, fold, comb) ─┐
 TRANSIENT (knihovna / synth / input / user) ──────────────────────────────────────────┤
 NOISE     (knihovna / synth / input / user) ──────────────────────────────────────────┼──► THE RITUAL (11 efektů)
                                                                                       │        │
 SUB (sinus, key-tracked) ─────────────────────────────────────────────────────────────┼──► fade in/out + length ─► reverb ─► clipper ─► normalizace
```

- **Zvuk hraje jen z MIDI** (klaviatura v DAW, MIDI controller, nebo klaviatura v pluginu / klávesy počítače A–K).
- **Každá nota se renderuje celá dopředu** (offline, 48 kHz) na pozadí. Noty ±2 oktávy kolem ROOT se po každé změně předrenderují do zásoby, takže hrají okamžitě. Nota mimo zásobu zazní s malým zpožděním (desetiny sekundy).
- **Přeladění podle noty:** nastavení platí pro **ROOT** notu. Zahraješ-li jinou notu, posune se o stejný interval Body (sample + comb + formant + filtr + FM), Sub a key-tracked Convolver. **Transient a Noise se nepřelaďují.** Uložené hodnoty se nemění.
- Ve **MONO** nová nota utne předchozí (5 ms fade), v **POLY** se guny překrývají (max. 8).

---

## 3. Ovládání

Knoby: tah nahoru/dolů, **Shift** = jemně, **dvojklik** = výchozí hodnota. Všechny knoby jsou automatizovatelné v DAW.

### Hlavička
| Prvek | Funkce |
|---|---|
| ROOT | nota, pro kterou je zvuk navržen (a která se exportuje), C1–B3, výchozí F#1 |
| LIBRARY | výběr složky knihovny |
| ROLL DICE | náhodný gun (parametry + samply) |
| RESET | vše na výchozí hodnoty |
| 50–150 % | velikost okna (lze i tahem za pravý dolní roh) |

### The Victim (vstup)
Sample, ze kterého vzniká **Body**. Načti tlačítkem **LOAD / DROP ANY SOUND**, přetažením souboru do okna (mimo sloupce Transient/Noise), nebo vyber z knihovny (◀ ▶ = předchozí/další).

| Knob | Rozsah | Funkce |
|---|---|---|
| START | 0–400 ms | odkud se sample začne číst |
| TUNE | ±24 st | ladění samplu |
| GAIN | ±12 dB | hlasitost samplu před zpracováním |
| FADE IN | 0–500 ms | lineární náběh samplu |
| FADE OUT | 0–1000 ms | lineární doznění, končí na konci samplu nebo gunu |

Seznam ◀ ▶ nabízí složku **Body** (tonální perkuse). Pokud nahraješ vlastní soubor, šipky skáčou mezi soubory ve stejné složce na disku.

### Anatomy of the Gun (4 vrstvy)
Každá vrstva má **M** (mute) a **S** (solo).

**I TRANSIENT** – zdroj INPUT (prvních 60 ms tvého samplu) / SYNTH (klik + šum) / LIB / USER (vlastní soubor – klik na USER nebo přetažení souboru na sloupec).
| LEVEL | TONE (highpass 100 Hz–9 kHz) | PITCH (pitch drop 0–48 st) | DECAY (5–400 ms) |

**II NOISE** – zdroj INPUT / SYNTH (bílý šum) / LIB / USER.
| LEVEL | COLOR (střed pásma 200 Hz–14 kHz) | WIDTH (Q) | DECAY (20–1500 ms) | GATE (sekání 0–64 Hz) |

**III BODY** – tvůj sample, přeladěný na notu.
| LEVEL | DRIVE (0–48 dB) | FOLD (tanh ↔ sine-fold) | WIDTH (stereo šířka) |

**IV SUB** – pluck: sinus na frekvenci noty → TUBE saturace → kompresor → lineární fade-out přes LENGTH (vždy, nezávisle na délce gunu).
| LEVEL | PUNCH (pitch úder 0–24 st) | LENGTH (20–2000 ms, lineární doznění) | TUBE (0–36 dB) | COMP (síla komprese) | X-OVER (40–300 Hz; Body pod touto frekvencí se ořízne) |

### The Weapon (výstup)
| Knob | Funkce |
|---|---|
| CALIBER | posun ladění celého gunu ±12 st |
| RECOIL | síla úderu: násobí pitch envelope a hlasitost transientu |
| CARNAGE | celková agrese: násobí drive Body, Distortion A/B a hloubku OTT |
| LENGTH | délka gunu 0,1–2 s |
| FADE IN / FADE OUT | náběh 0–250 ms / doznění 1–800 ms (konec délky) |
| EXPORT WAV | uloží gun na ROOT notě (48 kHz, 24-bit, stereo) |
| DRAG ⇢ DAW | táhni myší do stopy v DAW – vloží se stejný WAV |

### The Torture (efekty samplu – jen Body, před DRIVE)
| # | Modul | Parametry |
|---|---|---|
| 01 | FM MOD | tvar SINE/TRIANGLE/SAW/SQUARE, RATIO (0,25–8× frekvence noty), DEPTH, MIX – fázová modulace samplu |
| 02 | DISTORTION | režim (7), DRIVE, ASYM, MIX |
| 03 | OTT | DEPTH, TIME |
| 04 | CONVOLVER | IR z knihovny (vždy key-tracked), MIX |
| 05 | FILTER | LOW/BAND/HIGH PASS, NOTCH, PEAK; FREQ (key-tracked), RES, ENV (sweep ±4 oktávy na začátku) |

### The Ritual (řetězec efektů – Body + Transient + Noise)
| # | Modul | Parametry |
|---|---|---|
| 01 | PITCH ENV | AMOUNT (0–48 st), TIME – rychlý pád výšky Body („pew“) |
| 02 | COMB | FEEDBACK, MIX, TUNE (−12 až +24 st; výchozí 0 = na notě) – dává tónovost |
| 03 | DISTORTION A | režim, DRIVE (0–48 dB), ASYM, TONE (lowpass), MIX |
| 04 | DISTORTION B | dtto – druhá stage za A |
| 05 | CONVOLVER | IR (◀ ▶), MIX, KEY-TRACK – zpracovává jen pásmo nad 210 Hz |
| 06 | OTT | DEPTH, TIME (rychlost reakce), UPWARD, DOWNWARD – 3 pásma 120 Hz / 2,5 kHz |
| 07 | FORMANT | samohlásky UH>I, A>O, I>U, O>A, U>A; MIX, SWEEP |
| 08 | RING MOD | FREQ, MIX |
| 09 | GATE | CHOP (sekání 0–64 Hz) |
| 10 | REVERB | prostor (IR), MIX |
| 11 | CLIPPER | DRIVE – tvrdý ořez |

**Režimy distorze:** TANH (měkký), HARD CLIP, FOLD (wavefolder), SINE FOLD, RECTIFY (přidá oktávu), TUBE (asymetrický), CRUSH (bitcrush).

### The Barrel (master)
| Prvek | Funkce |
|---|---|
| MASH | sub + gun společně přes tube saturaci a OTT – „crunchy“ textura (0 = vypnuto) |
| PHASER | RATE (0,01–20 Hz), POLES (2/4/6/8/12), DEPTH, DEPTH 2 (rozestup zářezů), FREQ (20 Hz–18 kHz), FEEDBACK, PHASE (posun LFO pravého kanálu), MIX |

### Presety
Hlavička: ◀ seznam ▶ a **SAVE**. Uživatelské presety (`.gunman`) se ukládají do `Library/Presets/User/` a objeví se v seznamu pod Factory. Preset obsahuje všechny knoby i výběr samplů; vlastní soubory jsou uložené cestou na disku.

### Aktualizace
Při otevření okna GUNMAN jednou za spuštění DAW zkontroluje GitHub Releases. Je-li novější verze, objeví se v hlavičce tlačítko **UPDATE** → Download stáhne zip pro tvůj systém do složky Stažené soubory a ukáže ho; zavři DAW a spusť v něm instalátor. (Plugin se nemůže přepsat sám, když je načtený v DAW.)

### The Trigger
MONO / POLY, oktáva klaviatury (− / +). Klávesy počítače A W S E D F T G Y H U J K hrají, když má plugin fokus.

---

## 4. Knihovna

```
Library/
  Body/        Glockenspiel, Hand Drums, Log Drums, Marimba, Metal, Timpani, Xylophone
  Transients/  Anvil, Clicks, Cracks, Mechanical, Metal, Snaps, Wood
  Noise/       Air, Crunch, Grit, Hiss, Scrape, Static
  IR/          Machine, Metal, Organic, Spaces, Synthetic
  User/        tvoje vlastní (instalátor je nepřepisuje)
  _Raw/        originální nahrávky (plugin nečte)
  library.json, README.md, CREDITS.md
```
284 samplů (z toho 110 tonálních perkusí v `Body/`), 48 kHz / 24-bit, peak −1 dBFS. **Kategorie = složka** – přidáš WAV do složky (nebo novou složku) a po restartu pluginu / novém výběru LIBRARY je v seznamu.

**Licence samplů:** Kenney (CC0), VSCO 2 CE (CC0), Oculus Audio Pack 01 (**CC BY 4.0 – v About/manuálu uveď autora**, text v `CREDITS.md`), zbytek vlastní syntéza.

---

## 5. Technická specifikace

- Formát: VST3 instrument, stereo výstup, MIDI vstup. Windows x64 (MSVC, statický runtime), macOS 10.13+ universal (arm64 + x86_64).
- Engine: offline render celého gunu na notu při 48 kHz; přehrávání s lineárním převzorkováním na vzorkovací frekvenci DAW.
- Cache: 128 slotů (nota → buffer) s verzí parametrů; renderovací vlákno priorita: hrané noty → ROOT → ROOT ±1…±24. Audio vlákno nikdy nečeká (try-lock), nehotová nota zazní, jakmile je buffer připravený.
- DSP: RBJ biquady, 4× oversampling všech waveshaperů (polyfázový IIR), FFT konvoluce celého signálu (Web Audio normalizace IR), 3pásmový kompresor s auto-makeup, fázová modulace přes modulovanou delay linku, normalizace výstupu na −0,3 dBFS.
- Stav projektu: všechny parametry + výběry z knihovny + cesty k vlastním souborům (soubory musí na disku zůstat).
- Framework: JUCE 8.0.10 (stahuje se automaticky). Licence JUCE: GPLv3, nebo komerční licence JUCE – před prodejem pluginu nutné vyřešit.

## 6. Build a vydání

- Každý push do `main` → GitHub Actions: render test (Linux), VST3 Windows, VST3 macOS → **Actions → Artifacts** (`GUNMAN-Windows-x64.zip`, `GUNMAN-macOS-Universal.zip`).
- Tag `v1.0.0` (`git tag v1.0.0 && git push --tags`) → automaticky GitHub Release se zipy.
- Lokálně: viz `README.md` (CMake ≥ 3.22, VS 2022 / Xcode / GCC).

## 7. Známá omezení 1.0

- macOS build není notarizovaný (vyžaduje Apple Developer účet) – instalátor řeší karanténu.
- Nepředrenderovaná nota daleko od ROOT zazní se zpožděním (≈ 0,1 s podle CPU).
- Kontrola aktualizací funguje jen když jsou GitHub Releases veřejné (veřejný repozitář nebo samostatný veřejný repozitář pro vydání – nastavitelné `GUNMAN_UPDATE_REPO` v CMake).
- UPWARD v OTT je aproximace (zesílení tichých částí přes nízký práh + makeup), ne plná upward komprese.
- AU / AAX formáty nejsou součástí 1.0 (AU lze přidat jedním řádkem v CMake – `FORMATS VST3 AU`).
