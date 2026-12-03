# Wind Fan Controller

An ESP32 that controls a wind effect fan through a variable speed drive: soft start, speed cap, wind
presets, gusts and recorded patterns from a phone, with a physical arm switch and automatic stop if
the connection drops.

> **Status: prototype. Compiles for ESP32, but not yet tested on real hardware.** The control logic is unit
> tested on a computer and the page runs as a browser simulation.

![Control page in demo mode](docs/running.png)

**[Read the walkthrough](docs/WALKTHROUGH.md)** for wiring, drive setup, testing and safety.

- Try the simulation: open `web/index.html` in a browser.
- Run the logic tests: `./run_tests.sh`

## Credits

Built with Claude (Anthropic) using Claude Code.
