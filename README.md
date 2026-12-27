# mod-challenge-modes

Fork of [mod-challenge-modes](https://github.com/ZhengPeiRu21/mod-challenge-modes) by ZhengPeiRu21, which lets a new character take on rule sets such as Hardcore for rewards. This fork reworks most of it.

<!-- screenshot: The challenge list in the Journal (docs/mod-challenge-modes.png) -->

- Challenges: Hardcore (one life), Self-Made, Threadbare (low-quality gear only), The Long Road (x1 XP), Wayfarer (quest XP only), Exiled (no GM Island), and Progression.
- A dead Hardcore character is held on GM Island until a GM pardons it.
- Optional rules keep challengers grouping and trading with each other.

## Install

Clone into your AzerothCore source: `git clone https://github.com/Tofu-Worldview-AzerothCore/mod-tofu-challenge-modes modules/mod-challenge-modes`, re-run CMake, and rebuild. Copy `conf/challenge_modes.conf.dist` to `challenge_modes.conf`. Set `EnablePlayerSettings = 1` in `worldserver.conf`.

Requires the Tofu Worldview forks of mod-forever-journal (where challenges are taken) and mod-individual-progression, and spell 900083 on server and client.

License: MIT. Maintained for [Tofu Worldview](https://github.com/Tofu-Worldview-AzerothCore).
