# GUNMAN Factory Library – zdroje a licence

Knihovna obsahuje 284 souborů ze čtyř zdrojů:

| Zdroj | Licence | Souborů | Povinnost |
|---|---|---|---|
| Kenney – Impact Sounds + Interface Sounds (www.kenney.nl) | CC0 1.0 | 52 | žádná (kredit dobrovolný) |
| Oculus Audio Pack 01 – Oculus VR, LLC | CC BY 4.0 | 61 | **uvést autora** v pluginu (About / manuál) |
| GUNMAN syntéza (vygenerováno) | vlastní dílo | 61 | žádná |
| VSCO 2 Community Edition – Versilian Studios (tonální perkuse v `Body/`) | CC0 1.0 | 110 | žádná (kredit dobrovolný) |

## Povinný kredit (CC BY 4.0) – vložit do About okna a manuálu

> "Oculus Audio Pack 01" by Oculus VR, LLC (https://developers.meta.com/vr/downloads/package/oculus-audio-pack-1/), licensed under CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/). Sounds trimmed, normalized and renamed for GUNMAN.

## Dobrovolný kredit (CC0)

> Impact Sounds & Interface Sounds by Kenney (www.kenney.nl), CC0 1.0.

## Poznámky

- Oculus zvuky jsou zpracované z OGG náhledů v repozitáři github.com/facebookincubator/meta-open-sound (48 kHz). Plné 16-bit WAV originály jsou v GitHub Release téhož repa – před vydáním pluginu doporučeno přegenerovat z nich (`build_library.py`, stejné názvy).
- Kenney Impact Sounds jsou z portu github.com/Boyquotes/kenney-impact-sounds-for-godot (OGG), Interface Sounds z github.com/Calinou/kenney-interface-sounds (WAV).
- Licence u každého souboru je v `library.json` (pole `source`, `author`, `license`, `original`).
