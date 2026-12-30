# Sources, credits and permissions

Who made what, what is in the repository, and what is not.

## Hotline Miami and the original project

**Hotline Miami** was made by **Jonatan Söderström** and **Dennis Wedin**
(Dennaton Games) and published by **Devolver Digital**. This is an unofficial
fan port, not connected to or endorsed by them; the game, its art, music and
text belong to their owners. If you like the game, buy it:
<https://store.steampowered.com/app/219150/Hotline_Miami/>.

The source project in `data/gmx/` is the community GameMaker: Studio 1.4
conversion from [`Pi0h1/HotlineMiami.gmx`](https://github.com/Pi0h1/HotlineMiami.gmx)
(commit `d7dc510`). As stated in the repository `README.md` (Permissions &
Legal Notice), the GameMaker version was developed with informal permission
from the original game's developer; this project builds exclusively on that
permitted version, for personal, non-commercial use only, with no
monetization, paid distribution or commercial exploitation.

The original game's `HotlineMiami_GL.wad` is read locally by
`tools/extract_languages.py` for language strings and fonts from the owner's
own copy; the extracted `data/lang/` is ignored by git and is not part of the
repository. `tools/gm7/` and `spike/` hold experiments and speed/rendering
probes, not shipped code.

The port is a fork of
[`jorgechavezxyz/hotline-psp`](https://github.com/jorgechavezxyz/hotline-psp)
(upstream `v1.3`, `12466cd`) with the maintainer's own changes. The source
project, its assets and the C++ generated from it are not open-source
material to redistribute; keep repository/release access private and do not
publish game content separately. See `docs/PLAN.md` for the original scope
and decisions.

## What is generated and ignored

`data/lang/`, `data/ach/`, `data/pack/`, `data/psp/` and `data/music/` are
generated from the source project and/or the owner's game files. They are
ignored by git (see `.gitignore`). The achievement icons are 64x64 images
cached from the owner's Steam client or Steam's public image CDN and reduced to
a small palette by `tools/export_pack.py`; `data/ach/` is not part of the
repository. `build/` holds generated translation, objects, EBOOTs,
recordings and logs and is ignored as well. `docs/NEXT.md` is the
maintainer's private local work queue and is ignored.

## Tools and components

| Component | Used for |
|---|---|
| **pspdev / PSPSDK** (v20261203 in `make_port.command`) | PSP compiler, `sceGu`, audio, controls, EBOOT packaging, zlib |
| **PPSSPP / PPSSPPHeadless** | Development emulator and automated PSP checks |
| **Python 3**, **NumPy**, **Pillow** | Translator, asset conversion and test scripts |
| **ffmpeg** (via **imageio-ffmpeg** in the Mac builder) | Music conversion |
| **`spike/third_party/me-mist`** and **`me-core-mapper`** (m-c/d, MIT-style licence in their `LICENSE.md`) | Early Media Engine experiments in `spike/`; not part of the normal runtime |
| **`tools/pspmodel/mx.cpp`** | The maintainer's PSP instruction/cache timing model |

Each dependency keeps its own licence; see its own files. `spike/third_party/`
keeps the original notices where present.

## Rule

Do not add third-party game content, extracted assets, keys or data-bearing
releases outside the repository's existing private tree, and do not change
the credits or the Permissions & Legal Notice in `README.md` / `INSTALL.txt`
without the maintainer's explicit request.
