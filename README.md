# Christmas ASCII Animator (C + Python)

A unified repository containing matching **C99** (`christmas-anim-c`) and **Python** (`christmas-anim-py`) implementations of a highly animated, strictly **unicolor** Christmas ASCII show with synchronized **Jingle Bells** synthesized bell audio, full `0–255` RGB color customization, 8 built-in color presets, and minimal native GUIs.

## Animation Sequence (24 FPS)

1. **Swinging Bells & Beat Equalizer (Continuous):** Pendulum-animated bells synced to every *Jingle Bells* note strike with soundwave arcs, floating musical notes, and a live ASCII equalizer.
2. **1 → 2 → 3 Countdown:** Bouncing digits with expanding circular shockwaves, 6 orbiting sparkles, and a live progress bar.
3. **Physics Gift Opening:** Dropping & bouncing gift box with snow puffs, escalating shake & sparks, untying ribbon, spinning parabolic lid launch, rising light rays, and a 36-particle confetti fountain.
4. **Santa & Parallax Village Flight:** 4-frame galloping reindeer with blinking Rudolph nose, waving Santa with fluttering scarf and floating `HO! HO! HO!`, 24-particle magic stardust trail, 3-layer wind-blown snow, scrolling hills/pine trees/cottages with twinkling windows and chimney smoke, and a sine-wave `MERRY CHRISTMAS!` banner.

## Download Prebuilt Packages (GitHub Releases)

Every tagged release (`v*`) publishes separate packages for both the **C** and **Python** versions:

| Platform / Distro | C Package (`christmas-anim-c`) | Python Package (`christmas-anim-py`) |
|---|---|---|
| **Debian / Ubuntu** | `christmas-anim-c_*.deb` (`sudo apt install ./christmas-anim-c_*.deb`) | `christmas-anim-py_*.deb` (`sudo apt install ./christmas-anim-py_*.deb`) |
| **Fedora / RHEL / openSUSE** | `christmas-anim-c-*.rpm` (`sudo dnf install ./christmas-anim-c-*.rpm`) | `christmas-anim-py-*.rpm` (`sudo dnf install ./christmas-anim-py-*.rpm`) |
| **Arch Linux / Manjaro** | `christmas-anim-c-*.pkg.tar.zst` (`sudo pacman -U ./christmas-anim-c-*.pkg.tar.zst`) | `christmas-anim-py-*.pkg.tar.zst` (`sudo pacman -U ./christmas-anim-py-*.pkg.tar.zst`) |
| **Alpine Linux** | `christmas-anim-c_*.apk` (`sudo apk add --allow-untrusted ./christmas-anim-c_*.apk`) | `christmas-anim-py_*.apk` (`sudo apk add --allow-untrusted ./christmas-anim-py_*.apk`) |
| **Universal Linux** | `christmas-anim-c-*-linux-amd64.tar.gz` | `christmas-anim-py-*-linux-amd64.tar.gz` |
| **macOS** | `.dmg`, `.pkg`, `.tar.gz` | `.dmg`, `.pkg`, `.tar.gz` |
| **Windows** | `.msi` installer, `.zip` | `.msi` installer, `.zip` |
| **Python (Any OS)** | — | `pip install christmas_ascii_animator-*.whl` |

## Minimal Dependencies

- **Python CLI:** Zero external dependencies (Python 3.10+ standard library).
- **Python GUI (`--gui`):** Built-in `tkinter` (`python3-tk` on Debian/Ubuntu, `tk` on Arch/Alpine).
- **C CLI (`make USE_SDL2=0`):** Zero external dependencies (standard C99 + `libm` / `winmm`).
- **C GUI (`make USE_SDL2=1`):** `SDL2` only (uses an embedded 5×7 bitmap font — no `SDL_ttf` or font files needed).

## Build & Run from Source

```bash
make
make test

./christmas-anim-c
./christmas-anim-c --gui

python3 christmas_anim.py
python3 christmas_anim.py --gui
