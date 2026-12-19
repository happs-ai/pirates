# Sid Meier's Pirates! (2004) with voices: the hibachirat mod

This is a fork of [Pannoniae/pirates](https://github.com/Pannoniae/pirates), Pan's rebuild of the 2004 Firaxis
*Sid Meier's Pirates!* as a native 64-bit game (widescreen, instant alt-tab, WASD, controllers, bug fixes: see
[The rebuild underneath](#the-rebuild-underneath)). The branch `voice` adds a mod on top of it, made as a gift for a
few old Pirates! players:

- **Spoken dialogue.** Governors, daughters, bartenders, barmaids, villains and many others speak their lines in
  English with their nation's accent, and your captain speaks the replies you choose. About 24,700 voice clips.
- **Better-looking characters and rooms.** Repainted, sharper textures for the people you meet in town and for the
  governors' rooms and taverns.
- **Small additions:** your captain ages more slowly and gets two more heads for old age, four logbook events the
  original never wrote, and a few settings.

Your saves work in it and in the original. Nothing of the game's own files is replaced: the mod's files sit beside
them, and `Pirates!.exe` keeps working as before.

None of it would exist without Pan's work: the whole game decompiled and rebuilt in C++, function by function, so
that it can be changed at all. Thank you, Pan.

Problems with the mod go here, not to Pannoniae's project: see [Reporting a problem](#reporting-a-problem).

## Contents

- [Installing](#installing)
- [Settings](#settings)
- [Who speaks](#who-speaks)
- [What to expect](#what-to-expect)
- [The art](#the-art)
- [Other changes](#other-changes)
- [The rebuild underneath](#the-rebuild-underneath)
- [Reporting a problem](#reporting-a-problem)
- [Everything that differs from upstream](#everything-that-differs-from-upstream)
- [Building it yourself](#building-it-yourself)

## Installing

You need the game itself: the Steam, GOG or CD version. Its data is not included.

Downloads are on this fork's [Releases](https://github.com/happs-ai/pirates/releases) page. A release is named after
the upstream version it is built on plus `-rat` (for example `Pirates64 1.3.1-rat`); the mod's own version is the tag
(`rat-0.7.0`).

### Windows

1. Download `Pirates64-<version>-rat.7z` (about 900 MB: the program, the voices and the art).
2. Unpack it into your Pirates! folder, the one with `Pirates!.exe` and `Assets` in it (7-Zip opens `.7z`). Let it
   overwrite when asked: it only overwrites its own files from an earlier release.
3. Run `pirates64.exe` from that folder.

Updating: when a new release changes only the program, `Pirates64-<version>-rat-program.7z` (about 26 MB) is enough;
the release notes say when the voices or art changed.

Removing it: delete `pirates64.exe` and the other files the archive added, plus the folders `Assets\voice` and
`Assets\mods`. The original game is untouched.

**Graphics:** the mod uses Windows' own Direct3D 9, which runs on almost any card. (Upstream uses DXVK, which needs a
Vulkan 1.4 driver; many older Intel, AMD and Mac Boot Camp machines lack it.) To try DXVK, see
[Settings](#settings).

### Linux (x86-64): new, not yet played

1. Download `Pirates64-<version>-rat-assets.7z` and unpack it into your Pirates! folder (copied from a Windows,
   Steam or GOG install).
2. Download `Pirates64-<version>-rat-x86_64.AppImage`, `chmod +x` it and run it. The first time, it asks for the
   Pirates! folder.

It needs a graphics driver with Vulkan 1.3 or newer.

### macOS (Apple Silicon, macOS 12 or later): new, not yet played

1. Copy your Windows Pirates! folder to the Mac and unpack `Pirates64-<version>-rat-assets.7z` into it (The
   Unarchiver or Keka open `.7z`).
2. Unzip `Pirates64-<version>-rat-macOS-arm64.zip`. The app is not notarized by Apple: the first time, open it, then
   go to System Settings > Privacy & Security and choose Open Anyway (or run
   `xattr -dr com.apple.quarantine Pirates64.app`).
3. On its first start it asks for the Pirates! folder.

## Settings

All of upstream's options are there. The mod adds three settings, saved in `Config.ini` under `[HibachiratMod]`.

| Where | Setting | Choices |
|---|---|---|
| Options > Audio Settings | **Character Vocals** | On (the default): characters speak the mod's voices. Off: nothing of the mod is said, and the original's sung gibberish plays as it always did. |
| Options > Challenge Settings | **Forced Retirement** | Delayed (the default): your captain ages more slowly and retires at 51. Original: the game's own ageing, retiring at 39. See [Other changes](#other-changes). |
| `Config.ini` only | `WindowsDirect3D` | `1` (the default): Windows' own Direct3D 9. `0`: DXVK (Vulkan) from the next start, as upstream does; if DXVK finds no card it can use, the game falls back to Windows' own. |

## Who speaks

| Where | Who | Voices |
|---|---|---|
| The opening movies | The narrator reads the subtitles | 1 |
| A new career's tavern | The narrator, the barkeep, the ship's captain | one captain per nation |
| Governor's mansion | The governor: greetings, war and peace, your deeds, promotions, letters of marque, amnesty, land, missions, farewells | Spanish, English, French, Dutch |
| | His daughter: every scene, including cheers while you dance with her | 4 nations |
| | The priest at a wedding | 1 |
| Tavern | The bartender: news, remarks, trade and daughter gossip, delivery rumours, villain sightings | 4 nations + pirate havens (used in other towns too) |
| | The barmaid: all her rumours | 4 nations + pirate havens |
| | The captain of the guard, the mysterious traveller, a daughter you rescued | 1 each |
| Town leaders | The abbot, the mayor, the Indian chief, the pirate haven's pirate, a famous pirate in his base | mayor: 4 nations |
| Duels | Montalban, Raymondo, Mendoza, the Marquis' criminals, the famous pirates; the narrator between their lines | 1 each |
| Your captain | Speaks the choice you pick in a box (about 85 lines: "Attack the town." becomes "To arms, lads! We take the town!"); his voice deepens and slows as he ages | 1 |

What they say is generally the game's own text, word for word, with names and numbers filled in: towns, the 20 pirate
havens, the famous pirates, villains, other captains' ships, sums of gold. Logbook news ("Word is, ...") is said in
the voice of whoever is telling it. A few lines differ slightly from the box: some small wording changes crept in,
and some speakers leave out a ship's name. Your captain's replies are spoken lines written for him, not the menu text.

Not voiced (the original's sounds play there as before): the merchant and the shipwright, sailing and sea battles,
menus, Yes/No and the list of ports to sail to, battle commands, and the traveller's "(You currently have N gold)".

## What to expect

**Your name and your ship's name are never spoken.** They are whatever you typed, so there is no recording of them.
Characters call you by your rank ("Captain"). Other captains' ships are named.

**Sentences with names and numbers are put together from pieces.** "Word is, Captain Kidd sails out of Tortuga" is
three recordings joined: the words before the name, the name, and the rest. Each speaker has the words around every
name recorded, and the joins are cross-faded, so most sound like one sentence. Things you may still notice:

- a slight change of tone or speed at a name or number;
- a tiny gap or a clipped edge where two pieces meet;
- the bartender sounding more halting than the others: his names are still recorded on their own, not cut out of
  whole sentences like everyone else's (the next thing to fix);
- a number said a little oddly ("fourteen hundred" for 1,400, as people in a tavern say it).

**Accents vary.** The voices are designed, not copied from anyone: each was made from a short description of the
character with ElevenLabs' voice design, and a designed voice can lose some of its accent on some lines. Place
names may be mispronounced (each name is spelled out phonetically where the voice got it wrong, but not every one has
been heard).

**The original's sung gibberish is muted only while a voiced box is up.** You will still hear it from anyone the mod
does not voice, and from crowds such as the tavern's recruits.

**Some boxes have no voice yet** (see [Who speaks](#who-speaks)). A box that names something with no recording, such
as one of the Indian villages or missions, may say the sentence without the name.

**Town leaders and the new duel lines** have been made and checked by tool, but played less than the governors and
taverns.

## The art

Textures repainted from the game's own (with Stable Diffusion, then checked against the original by eye), at higher
resolution. The models and their animations are the game's, except the English governor's, which is smoothed.

- **People:** all 24 governors' daughters; the governors (Spanish, English, French, Dutch); bartenders, barmaids and
  captains of the guard in every nation; four of the five mysterious travellers; the villains Raymondo, Mendoza,
  Montalban and two of the foreign villains; merchants and shipwrights in every nation and the pirate havens.
- **Your captain:** a new young head and the English captain's coat, and two new heads for old age (from 44 and 51;
  with Forced Retirement set to Delayed). Your other ranks and nations still wear the original.
- **Rooms:** the governors' studies and ballrooms (4 nations) and the taverns (4 nations and the pirate havens): 115
  textures, sharper up close, with repainted portraits and paintings and a sea view in the study windows.
- **The town's dock screen:** the painted backdrops of each nation's towns.

Not done yet: mayors, the Indian chief, the butler, ship captains, lost relatives, the streets of a town you sneak
into, forts, and the towns seen from the sea.

## Other changes

**Ageing (Forced Retirement: Delayed, the default).** Your captain's health falls more slowly than in the original:
excellent from 18, then fine at 23, good at 28, fair at 32, poor at 36 and 40, failing at 44, and he retires at 51
when he divides the plunder (the original: one step every 3 years, retiring at 39). His fencing speed and recruiting
follow his health, as in the original. His face follows his age: young to 27, middle-aged 28-35, old 36-43, then two
new heads, greying at 44 and white-haired at 51. Medicine and the Challenge Settings' ageing rate slow all of it.
Set it to Original for the game's own.

**Four logbook events the original had text for but never wrote:** the crew's mutiny at the start of a career
becomes your first deed; a famous pirate's base, when the barmaid tells you of it; a price on your head, when the
barmaid tells you; and gold strikes (about one month in twelve, a colony's economy booms).

**Cheat console** (the key left of 1; type `help`): `save <slot>` saves to a slot of the Save page, and `voice <key>`
says a keyed line (`voice dance:delighted`, `voice reply:sailaway`). The console is also kept inside the picture on
screens where the pause menu shows black bars.

## The rebuild underneath

Everything in this section is Pan's work ([Pannoniae/pirates](https://github.com/Pannoniae/pirates)), and it is in
every release of the mod. From upstream's README:

The 2004 Firaxis remake of Sid Meier's Pirates!, decompiled function by function into C++ and rebuilt as a native
64-bit game. The reconstruction plays the same as the original; on top of it come the things the original gets wrong
on a modern PC, each one kept identifiable as a change:

- **Widescreen at any aspect ratio**, ultrawide included, with the mouse landing where you click, and modern
  resolutions in the options (the original offers 4:3 only).
- **Instant alt-tab.** Upstream gets it by running Direct3D 9 on Vulkan through
  [DXVK](https://github.com/doitsujin/dxvk); the mod uses Windows' own Direct3D 9 by default, in a borderless window,
  where alt-tab is instant too (see [Settings](#settings)).
- **WASD controls** as an alternative to the number pad, and **controllers** (Xbox, PlayStation, Switch Pro and most
  others) with on-screen button prompts.
- **Fixes for the original's bugs.** Fixes that change how the game plays are on by default and can each be turned
  off in Options, "Gameplay Fixes...".
- **Challenge settings**, off by default: Adam Milazzo's Challenge Pack, rebuilt in the game's code.
- Anisotropic filtering, antialiasing, multi-monitor, a resizable window, Steam presence, crash and freeze reports.

`changelog.txt` lists every difference from the original, newest first. The `README.txt` in the release archive
covers settings, controls, saves and what to send when it crashes.

The rebuild without the mod is on upstream's own releases page,
[Pannoniae/pirates64](https://github.com/Pannoniae/pirates64/releases). The mod follows upstream's releases: each of
its releases names the upstream version it is built on.

## Reporting a problem

Report problems as an [issue on this fork](https://github.com/happs-ai/pirates/issues), or send them to hibachirat
directly. Please don't report them to Pannoniae's project: the mod is not theirs. If the game itself misbehaves
without the mod (Character Vocals off does not change anything), it may be upstream's; say so and we'll pass it on.

### Voice problems: turn on the voice log

The game can write down every box it shows and what it tried to say. That log is how voice bugs get found.

1. In `Assets\voice\` in your Pirates! folder, create an empty file named `debug.txt`.
2. Delete `Assets\voice\voice.log` if there is one (the log only grows).
3. Play until you hear the problem, and note who was speaking, where (town and nation), and roughly what the box said.
4. Quit, and send `Assets\voice\voice.log` with your report (zip it if it is large).
5. Delete `debug.txt` again when you're done.

In the log, each box shows its text, the speaker it picked, the values it filled in (names, numbers), and each clip
it played or could not find.

### What to tell us

- **What the box said**, word for word if you can (a screenshot is ideal).
- **Who was speaking**, and where: the town, its nation, the room (mansion, tavern, duel...).
- **What was wrong.** One of:
  - *silent*: a line that should be spoken was not;
  - *wrong words*: it said something other than the box;
  - *mispronounced*: which word, and how it should sound;
  - *wrong voice*: the wrong character, nation or accent;
  - *bad join*: a gap, a clipped or repeated syllable, or a jump in tone where a name or number goes in;
  - *timing*: overlapping another sound, cut off when the box closed, or a long pause;
  - *other*: crashes, volume, anything else.
- **Your platform** (Windows, Linux or macOS) and the release (the tag, e.g. `rat-0.7.0`).
- **The voice log**, as above.

For a crash, also send the crash report the game offers to save (upstream's crash reporter; see its `README.txt` in
the release).

## Everything that differs from upstream

All of it is under two compile-time switches, so the fork can follow upstream's frequent releases with few
conflicts: `PIRATES_VOICE` (the mod as a whole) and `PIRATES_RESTORED` (the restored logbook events). Both are on in
the 64-bit modern build on Windows, Linux and macOS.

| Area | Files | What |
|---|---|---|
| Voice engine | `src/audio/Voice.h/.cpp` (new) | Records each text the game formats; when a box opens, looks its formats up in `Assets/voice/manifest.tsv`, recovers the values filled in, joins the clips into one sound (12 ms cross-fades) and plays it on its own Miles sample until the box closes. Clips are Ogg Vorbis, decoded by Miles' own codec. The captain's replies, the ageing voice, the scene's speaker for shared lines, duel texts remembered until shown, the voice log. |
| Hooks | `core/TextFormat.cpp`, `ui/MessageBox.cpp`, `town/TownGossip.cpp`, `town/TownLeaders.cpp`, `town/Tavern.cpp`, `menu/IntroScene.cpp`, `platform/MovieAndGamepad.cpp`, `duel/Duel.cpp`, `duel/DuelIntro.cpp`, `dance/Dance.cpp` | Where boxes, captions, subtitles and duel texts are shown and who speaks them. |
| Stock vocals | `audio/SoundNames.cpp`, `audio/AudioManager.cpp` | The original's gibberish skipped while a voiced box is up; the mod's samples released when the game restarts its audio. |
| Settings | `menu/OptionsMenu.cpp`, `platform/WinMain.cpp` | Character Vocals, Forced Retirement, `[HibachiratMod]` in `Config.ini`. |
| Ageing | `game/GameState.cpp`, `render/SceneModelSetup.cpp`, `scene/MaroonAndPrison.cpp` | Health and head by age, the two new heads. |
| Larger pictures | `render/HudDraw.cpp`, `render/InterfaceTexture.cpp`, `Assets/mods/hd_sizes.txt` | An enlarged 2D picture is measured at its original size, so it draws in the same place. |
| Direct3D | `render/D3D9Loader.*` (new), `render/Renderer.cpp` | Windows' own Direct3D 9 by default, DXVK on request, with a fallback when DXVK fails. |
| Restored | `game/EventLog.cpp`, `game/MonthlyUpdate.cpp`, `sailing/SailingLoop.cpp`, `town/Tavern.cpp` | The four logbook events. |
| Console | `cheats/CheatCommands.cpp`, `cheats/Console.cpp`, `render/Widescreen.cpp` | `save`, `voice`; laid out inside the picture. |
| Linux and macOS | `linux/common.cmake`, `linux/sources.cmake`, `linux/miles/src/ogg.cpp` (new), `linux/miles/third_party/stb_vorbis.c` (vendored), `linux/miles/test/miles_test.cpp` | The mod on in both builds; Ogg clips decoded with stb_vorbis in place of Miles' Windows codec, and a test that checks they decode exactly. |
| Build and release | `pirates.vcxproj`, `.github/workflows/packages.yml` | The switches; the PDB named without the build folder's path; a hand-started workflow that builds Windows, Linux and macOS packages with the voices and art and drafts a release. |

The voices and the art themselves are not in this repository. They are made with tools in a separate project, which
keeps each character's voice description, the spoken wording of every line, the name tables and the art pipeline,
and they are packed into the releases from a third repository.

## Building it yourself

From the branch `voice`, exactly as upstream builds (from upstream's README):

Needs Visual Studio 2022 or newer with the C++ desktop workload, Python 3.11 or newer, and Git on the `PATH`.
Everything else is in the repository: the engine's source, the libraries and their DLLs.

    python build.py --dev               # Release x64 -> build/msbuild/x64/Release/pirates64.exe
    python build.py --dev --debug       # Debug
    python build.py -b                  # build Release x64 and pack release/Pirates64.7z (needs 7-Zip)

The first build also builds the engine (Gamebryo 1.2.2, from `third_party/gamebryo-1.2.2/source` with
`port.patch`), which takes a few minutes; later builds reuse it. (When upstream changes `port.patch`, move
`build/gamebryo` aside so the engine is built again.)

To run or debug what you built, the game needs its data beside the exe. Copy `pirates.user.props.example` to
`pirates.user.props` and set `PiratesAssetsDir` to a folder holding a **copy** of your install's `Assets` and `custom`
(the build links them in; the game writes its settings beside them, so not your real install), and `PiratesGameDir`
for the debugger's working directory.

The mod's switches are on wherever upstream's `PIRATES_MODERN` is (every normal build), and off in the matching build
the gate compiles. The build gives the program only: for the voices and art, unpack a release's `-assets.7z` (or the Windows `.7z`) into the
Assets copy you run it against. The Linux and macOS builds are upstream's (`linux/README.md`, `macos/`), with the mod
on.

### How the rebuild was made (from upstream's README)

The target is the GOG `Pirates!.exe` (v1.0.2.0, compiled 2007-02-16, MSVC 7.1 with link-time code generation, no
PDB). Its code is half statically linked libraries, Gamebryo 1.1.2 and D3DX, matched byte for byte and named; the
other half, the game's own 2,895 functions, is the reconstruction.

Each function in `src/` is tied to its original by a row in `checks/claims/`. The gate (`tools/gate/`) compiles each
source file with the game's own compiler, Visual C++ .NET 2003, and compares every function with the original,
instruction by instruction. The gate is a way to find mistakes, not the goal: the goal is that the game behaves the
same. The mod's code, being new, is outside the gate.

The game shipped against a modified Gamebryo 1.1.2, which exists only as 32-bit libraries. The 64-bit build uses
Gamebryo 1.2.2 built from source instead, with Firaxis's changes ported into it (`docs/engine_changes.md`).

| path | what |
|---|---|
| `src/` | the game, by subsystem (`STYLE.md` says how it is written); the mod's code is in it, under `PIRATES_VOICE` / `PIRATES_RESTORED` |
| `checks/` | which original function each source function is, and the known exceptions |
| `tools/` | the analysis (scripted Ghidra, the function map between compiles, the library matcher), the gate, the asset tools, the packager |
| `third_party/` | Gamebryo 1.2.2 (source), D3DX 9, Miles 9.3, Bink, SDL3, DXVK, Steamworks; the mod adds stb_vorbis under `linux/miles/third_party/` |
| `docs/` | the feature designs (`docs/features/`), the engine changes, what earlier Pirates! projects established (`docs/prior/`) |
| `results/` | the gate's verdicts |
| `NOTES.md`, `LEDGER.md` | upstream's lab notebook and the state of things (the mod's notes are kept in its own project) |
