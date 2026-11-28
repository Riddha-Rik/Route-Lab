# Route Lab

Route Lab is a Geode mod for exploring how a Geometry Dash level can be played. Pick a classic level, search for an input sequence, and watch the game test it. Save a route to replay it again without repeating the search.

## Modes

| Mode | What it does |
| --- | --- |
| Normal | Play the level yourself. |
| Solve | Find a route, verify it in-game, and play back the finished run. |
| Replay | Watch a saved route with playback controls. |

Enable **Include coins** to search for a coin route. The Solve HUD tracks verified progress separately from the current search. On Android, **Preview** opens the route viewer during a solve.

Layer DP is the default search. Beam and Monte Carlo are experimental options in **Search setup**. Some custom levels use mechanics the solver does not cover. Platformer levels are outside its scope.

## Replay progress

**Record solution completion** controls whether a finished automated replay can count toward game progress, eligible rewards, and Geometry Dash’s normal online reports. Turn it off to use Route Lab as a practice and preview tool. Search attempts leave game progress alone. The HUD marks automated playback **BOT REPLAY**.

## Install or build

Route Lab targets **Geometry Dash 2.2091** with **Geode 6.0.0**. The Android ARM64 build is experimental.

- Pick a source version from [Tags](https://github.com/Riddha-Rik/Route-Lab/tags). See the [Route Lab changelog](changelog.md) for what changed.
- Build with the Geode SDK and Geode CLI. For Android ARM64, follow the [Android build instructions](docs/ANDROID.md).
- Install `rik.routelab.geode` in Geode’s `mods` folder. Disable GD Solver before enabling Route Lab to avoid competing gameplay hooks.

## Credits

Route Lab is maintained by **NotYourKrixy**. Its solver and Geode integration are based on [GD Solver v0.8.1](https://github.com/gdsolver/gdsolver/tree/v0.8.1). See the [MIT license](LICENSE) for the upstream copyright notice.
