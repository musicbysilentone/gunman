# GUNMAN Library

Knihovna originálních samplů, ze kterých GUNMAN čerpá pro vrstvy **TRANSIENT** a **NOISE** (režim LIB) a pro **Convolver** (impulzní odezvy).
Vrstvy BODY (vždy z uživatelova samplu) a SUB (sinus oscilátor) knihovnu nepoužívají.

## Struktura

```
GUNMAN_Library/
├── _Raw/                 originální nahrávky před úpravou (plugin tuhle složku NEČTE)
│   ├── Transients/
│   ├── Noise/
│   └── IR/
├── Transients/           hotové transienty → vrstva I (LIB)
│   ├── Metal/  Clicks/  Snaps/  Cracks/  Mechanical/  Wood/
├── Noise/                hotové šumy a textury → vrstva II (LIB)
│   ├── Static/  Grit/  Air/  Scrape/  Crunch/  Hiss/
├── IR/                   impulzní odezvy → Convolver (kategorie = názvy složek)
│   ├── Metal/  Machine/  Organic/  Spaces/  Synthetic/
├── User/                 sem plugin ukládá, co uživatel nahraje přes USER / drag & drop
│   ├── Transients/  Noise/  IR/
├── Presets/
│   ├── Factory/
│   └── User/
└── library.json          volitelná metadata (tagy, licence, autor)
```

**Pravidlo:** kategorie v UI = název podsložky. Novou kategorii přidáš prostě tím, že vytvoříš složku. Plugin knihovnu proskenuje při startu a po kliknutí na „Rescan“.

## Formát souborů

| Typ | Formát | Kanály | Délka | Poznámky |
|---|---|---|---|---|
| Transients | WAV, 48 kHz, 24-bit | mono | 5–300 ms | start přesně na nástupu (žádné ticho), fade-out 2–5 ms |
| Noise | WAV, 48 kHz, 24-bit | mono nebo stereo | 0,1–2 s | bez nástupního kliku, ideálně se dá loopovat |
| IR | WAV, 48 kHz, 24-bit | stereo (mono povoleno) | 0,05–6 s | dekonvolvovaná odezva, začátek na přímém zvuku |

- Normalizace: peak **−1 dBFS**.
- Jiné sample rate plugin převzorkuje při načtení; 48 kHz je standard knihovny.
- Žádné zpracování distorzí/kompresí – to dělá plugin. Knihovna má být „čistá surovina“.

## Pojmenování

`kategorie_popis_##.wav` – malá písmena, bez mezer a diakritiky.

Příklady: `metal_crack_01.wav`, `click_dry_03.wav`, `static_radio_02.wav`, `scrape_steel_01.wav`, `ir_steel_pipe_01.wav`.

## Licence – důležité

Samples v knihovně se budou **distribuovat spolu s pluginem**. Aktuální obsah a povinné kredity viz `CREDITS.md`. Sem patří jen:

1. **vlastní nahrávky** (nejlepší – kov, kliky, bouchání, cap guny, škrábání…),
2. zdroje s licencí výslovně povolující redistribuci (**CC0**; **CC BY** jen s uvedením autora v pluginu),
3. syntetické zvuky vytvořené vlastním softwarem.

Běžné komerční sample packy redistribuci obvykle nepovolují – nevkládat. U každého souboru zapiš zdroj a licenci do `library.json`.

## Workflow přidání samplu

1. Nahrávku ulož do `_Raw/<typ>/` beze změn.
2. Uprav (ořez nástupu, fade, normalizace −1 dBFS, export 48k/24-bit).
3. Ulož do správné kategorie podle pravidel pojmenování.
4. Přidej záznam do `library.json`.

## Umístění po instalaci (návrh)

- **Windows:** `C:\Users\Public\Documents\GUNMAN\Library`
- **macOS:** `/Users/Shared/GUNMAN/Library`

Cestu půjde změnit v nastavení pluginu (např. přesun na externí disk).
