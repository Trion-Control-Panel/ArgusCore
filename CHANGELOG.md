# Changelog

All notable changes to ArgusCore are listed here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and version numbers follow [Semantic Versioning](https://semver.org/).

Commits use the `type(scope): summary` style described in [CONTRIBUTING.md](CONTRIBUTING.md), so `git log --oneline` gives the full detail between releases.

## [Unreleased]

## [0.1.0] - 2026-12-05

First tagged release. It covers about 630 commits since the fork from TrinityCore in May 2026.

### Added

- **Map Partitioning** (experimental, off by default): spreads the update of a busy continent over several CPU cores. See the README for setup and the `.partition` GM commands.
- **World Layering**: opens extra copies of the open world when a continent gets full and merges quiet layers back.
- Challenge mode (Mythic+) runs, enabled with `ChallengeMode.Enable`.
- Battle Pay shop with the Legion-era Blizzard shop catalogue, icons and 3D models on the tiles, and per-faction product limits.
- PROXY protocol support for the world, bnet and login REST ports.
- The servers listen on IPv4 and IPv6 by default.
- Missing class abilities for Demon Hunter, Monk, Shaman and other classes.
- Pandaren faction choice, garrison upgrades and follower assignment, arena skirmish queue, guild profession window, pet journal messages.
- Many Legion NPCs, quest givers, trainers, vendors and flight masters added to the world database.
- Modules that ship a config file can now be configured.

### Fixed

- More than 350 fixes to crashes, game mechanics, spells, scripts and world data. Recent examples:
  - releasing in an instance without a linked graveyard now revives the player at the entrance
  - 565 zones that had no graveyard are now linked to one, and 108 graveyards got a Spirit Healer
  - Darkheart Thicket creatures scale with the player on Normal difficulty
  - shop tiles with display data no longer crash the client

[Unreleased]: https://github.com/ArgusCore-Project/ArgusCore/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/ArgusCore-Project/ArgusCore/releases/tag/v0.1.0
