# Outfits

Costumes for anime-style characters: pieces worn by slot (body, hair, face), colour variants, pieces to unlock and three saved looks. You write the list as text; the module keeps what each player wears, so everyone sees the same.

- Version 0.1.1, engine 0.9.74 or later, requires the `sim` engine module
- State: `outfits::Wardrobe`, one per player
- Code: `sim/Outfits.h` (rules and saving), `sim/OutfitSystem.cpp` (registered system), `view/OutfitsView.h` (screen), `editor/Demo.cpp` (demo in the editor)

## Adding

```
tools\module.ps1 add -Project <your project> outfits
```

Copy `modules/outfits/docs/examples/school.outfit` to your project's `assets/outfit/` and edit it.

## Writing outfits

```
@format outfit 1

outfit uniform
  title School uniform
  slot body
  colors 3
```

| Line | Meaning |
|---|---|
| `slot` | Needed. A name; up to 8 slots in all files together. One piece per slot |
| `title` | What the screen shows: a strings key or the text (default: the name) |
| `colors` | Colour variants, 1 to 8. What each looks like is your game's job |
| `locked` | `yes`: has to be unlocked first |

At most 64 outfits. A mistake is reported with its file and line, and there are then no outfits at all.

## Designer surface

```
kind Pawn
  use outfits
order
  outfits
```

| | Names |
|---|---|
| Events | `worn`, `removed`, `unlocked`, `refused` (`from` picks an outfit) |
| Actions | `wear`, `remove`, `unlock` (with an outfit), `color` (with an outfit, amount = colour from 1), `keep` and `dress` (amount = look 1 to 3) |

**Respawns.** A component on `kind Pawn` belongs to one character: a character that respawns starts over. If your characters can fall or die, have the game declare a `Player` kind and put the system there (`kind Player` in game.compose). That takes a little code: `systems.setup(composition, {"Pawn", "Player"}, ...)`, `systems.place(state.parts, "Player", slot, tick)` for every player at match start and when one joins, and `mealkit::sim::Id<PlayerSlot>{slot, 1}` as the id for `systems.act`.

## From code

```cpp
#include "outfits/sim/OutfitSystem.h"
// in your PlayerSlot
MEALKIT_FIELD(outfits::Wardrobe, wardrobe, {}, "Outfits");

outfits::wear(slot.wardrobe, files.book, command.item); // from the player's confirmed command
```

Between matches, keep `outfits::save(slot.wardrobe, files.book)` in your save file and bring it back with `outfits::load`. Pieces are found by name, so editing the files does not shuffle a player's wardrobe.

## The screen

`assets/ui/wardrobe.ui` lists the pieces. Fill it with `outfits::fill(vm, wardrobe, files, ctx.strings)`. The `outfits.wear` action's list index is the piece; send it to the simulation as a command (`mealkit::sim::sendCommand`). The screen code takes the engine's strings, so include `mealkit/loc/Strings.h` there.

## Version history

- 0.1.2: the game text in Japanese, Chinese (Simplified and Traditional), Spanish, French, German and Brazilian Portuguese (machine translated)
- 0.1.1: the docs say how to keep what a player has through a respawn, and what the screen code includes
- 0.1.0: first version
