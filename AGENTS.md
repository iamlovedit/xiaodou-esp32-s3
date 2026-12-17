# Repository Guidelines

## Project Structure

- `firmware/main/` contains ESP-IDF tasks, display and audio drivers, GPIO assignments in `board.h`, and PCM prompts in `voice/`. Keep the state machine and face renderer in `core/` portable across the ESP32-S3, host tests, and WebAssembly simulator.
- Edit the simulator in `simulator/src/`. Open the generated `simulator/DeskBot.html` directly in Chrome or Edge to try it offline.
- Open `hardware/XiaoDou/XiaoDou.eprj3` in EasyEDA Pro. Keep the entire project folder together. Manufacturing tables live in `hardware/assembly/` and `hardware/fabrication/`.
- See `docs/` for setup and board bring-up. Do not commit local outputs from `firmware/build/` or `out/`.

## Build and Development Commands

Run commands from the repository root with Python 3.10+.

| Command | Purpose |
| --- | --- |
| `python tools/deskbot.py build` | Build and verify `firmware/build/merged.bin` using ESP-IDF v5.5.3. |
| `python tools/deskbot.py check --built` | Verify the local image. Omit `--built` to check the bundled image in `releases/firmware/`. |
| `python tools/build_lab.py` | Regenerate `DeskBot.html` with Zig after changing simulator sources, shared C code, or prompts. |
| `python tools/check_hardware.py` | Cross-check the project index, designators, BOM, placement, and thermal via data. |

## Coding Style and Naming

Use four spaces in C and Python. Follow existing C conventions with opening braces on the same line, `snake_case` functions, `PascalCase` types, and `UPPER_SNAKE_CASE` constants. No repository-wide formatter or linter is configured.

## Testing Guidelines

Add C `assert` cases to `firmware/tests/test_robot.c`. Name functions `test_<behavior>` and call them from `main`. Cover changed behavior and edge cases. No coverage threshold is configured.

Run in PowerShell with Zig 0.14.1 on `PATH` and expect `PASS`.

```powershell
New-Item -ItemType Directory -Force -Path out | Out-Null
zig cc -std=c11 -O2 -Wall -Wextra -Werror -I firmware/main/core `
    firmware/tests/test_robot.c firmware/main/core/robot.c firmware/main/core/face.c -o out/test-robot.exe
if ($LASTEXITCODE -eq 0) { .\out\test-robot.exe }
```

For board changes, run ERC and DRC in EasyEDA Pro, refresh affected manufacturing tables, and synchronize GPIO changes with `board.h`. Preserve the UTF-16 tab-separated format of `Placement.csv`.

## Commits and Pull Requests

Use short, action-oriented Chinese commit subjects like `统一嘉立创工程名为 XiaoDou`. Mark hardware revisions with lowercase annotated tags such as `hw-b6`. Keep the project path stable.

Describe the change and its rationale, link related issues, and list checks run. Distinguish simulator results from physical board tests. Include screenshots for visible changes.
