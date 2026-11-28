# Route Lab

Find a route through a Geometry Dash level, watch the game verify it, and replay it whenever you want. Route Lab is NotYourKrixy's fork of [GD Solver](https://github.com/gdsolver/gdsolver).

## Start a run

Tap a level's Play button to open Route Lab.

- **Normal** lets you play the level yourself.
- **Replay** plays a route you've already saved.
- **Solve** searches for a new route and then shows the finished replay at normal speed.
- **Coins** asks Solve to route through every coin or Replay to use the saved coin route.
- **Options** gives you search controls in Solve and playback controls in Replay.

During a search, the game can run with rendering and audio off so it can test candidates faster. The overlay shows how the search is progressing. The replay brings back the level art and music. Route Lab labels automated replays **BOT REPLAY** in the HUD.

## Replay progress

**Record solution completion** lets finished solution replays count toward Geometry Dash progress, including eligible rewards and online reports. Search attempts leave game progress alone. Turn the setting off to watch a replay without recording its result.

## Compatibility

Route Lab targets Geometry Dash **2.2091** with **Geode 6.0.0**. The Android ARM64 port is experimental. The search is for classic auto-scrolling levels. Custom levels vary in what the solver can handle.

## Credits

Based on **GD Solver v0.8.1**. The GD Solver authors developed the solver, replay tools, and Geode integration. Route Lab is distributed under the MIT license.
