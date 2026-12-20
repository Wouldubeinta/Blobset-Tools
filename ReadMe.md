![Title Image](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/image.jpg?raw=true)

# Blobset Tools

**Extract and Modify BigAnt Games Blobset Files**

![Download Count](https://img.shields.io/github/downloads/Wouldubeinta/Blobset-Tools/total.svg)
![Latest Release](https://img.shields.io/github/v/release/Wouldubeinta/Blobset-Tools)

Blobset Tools opens the blobset archives of BigAnt's games, lets you browse, preview and extract every file, and puts
your mods back into the game. It's now built with **Qt 6 / C++** (the original was C#/WinForms) and adds a Mod
Manager, Vortex support, a command line, a Mesh Viewer, Xbox 360 textures and much more.

> **Unofficial fan-made tool.** Blobset Tools is not an official product of Big Ant Studios or Nacon and isn't
> affiliated with them, though Big Ant Studios has kindly helped with this modding work. See the
> [Disclaimer](#disclaimer).

---

## Supported Games

| Game | PC | PS3 | Xbox 360 |
|---|:-:|:-:|:-:|
| AFL Live | ✔ | ✔ | ✔ |
| Rugby League Live 2 | | ✔ | ✔ |
| Rugby League Live 2 - World Cup Edition | | ✔ | ✔ |
| Don Bradman Cricket 14 | ✔ | ✔ | ✔ |
| Rugby League Live 3 | ✔ | ✔ | ✔ |
| TableTop Cricket | ✔ | ✔ | ✔ |
| Casey Powell Lacrosse 16 | ✔ | | |
| Don Bradman Cricket 17 | ✔ | | |
| Masquerade - The Baubles of Doom | ✔ | | |
| Ashes Cricket | ✔ | | |
| Rugby League Live 4 | ✔ | | |
| AO International Tennis | ✔ | | |
| Casey Powell Lacrosse 18 | ✔ | | |
| Cricket 19 | ✔ | | |
| AO Tennis 2 | ✔ | | |
| Tennis World Tour 2 | ✔ | | |
| Cricket 22 | ✔ | | |
| AFL 23 | ✔ | | |
| Cricket 24 | ✔ | | |
| Tiebreak | ✔ | | |
| Rugby 25 | ✔ | | |
| AFL 26 | ✔ | | |
| Rugby League 26 | ✔ | | |
| Cricket 26 | ✔ | | |

---

## Features

- **Browse and preview** every file in a blobset: DDS textures (PC, PS3 and Xbox 360), TXPK / TXPL texture packs,
  M3MP packages, meshes (3D Mesh Viewer, skinned models and PSSG scenes too), BSB Flash UI screens, WEM / BNK / FSB / FMOD audio, string tables, Lua,
  text and a Hex Viewer for everything else.
- **Extract** a whole blobset or **Save As** single files (DDS or PNG, WEM or WAV, ...).
- **Modify** the game with your mods (the originals are backed up first) and **Restore** them any time. Drop files
  onto the Files panel to replace them; a `.png` replaces a texture in the texture's own DDS format, a `.wav` a sound.
- **Creators**: TXPK Creator, M3MP Creator and BSB Creator to rebuild packs from extracted files.
- **Editors**: File Mapping Editor, String Editor (the game's text, every table in every language), the Database
  Editor (teams, players and jerseys of Rugby League 26, Rugby League Live 4, Rugby League Live 3 and Rugby 25), the
  **Save Editor** and **Career Editor** (Academy and career saves of Rugby League 26, Rugby 25, Rugby League Live 4
  and Rugby League Live 3), the **3D Appearance Editor** (Rugby League 26, Rugby 25 and Rugby League Live 4 players
  built in 3D), the
  **Commentary Editor** and **Dialogue Editor** (the commentary lines and the names it can say in Rugby League 26,
  Rugby 25, AFL 23, Cricket 24 and Tiebreak) and the Lua editor (the games' LuaJIT scripts and their flat
  Lua data, decompiled to edit and compiled back).
- **glTF 2.0 export** (`.glb`, for Blender) from every Mesh Viewer and the 3D Appearance Editor: textures, shape keys
  and the game's rig as the armature.
- **The games' own OVR ratings** for players and teams in the Database, Save and Career Editors (Rugby League 26,
  Rugby 25, Rugby League Live 4 and Rugby League Live 3), worked out from the games' code and rating data.
- **Raw Databases** in the Database, Save and Career Editors: every player, team, roster, lineup, ... as a table to
  edit, with CSV export / import (the C# editors' CSV files import too).
- **Replace files** by drag and drop (files, whole folders, a `.wav` for any sound, also inside sound banks), and
  edit inside TXPK, M3MP and BNK files: the changes go into the mods folder.
- **New sounds from WAVs** (Rugby League 26): new WEMs with a new id, encoded as Wwise Vorbis like the game's own
  sounds by the built-in encoder (no Wwise needed), and new commentary lines that play them.
- **Mod Manager**: install mods from .zip / .7z / .rar or folders, enable / disable them, set the load order, see
  conflicts, then Build.
- **Blobset Mod Loader** support for the newer (V4) games: mods go into `<game>\BlobsetMods` and the game's files stay
  untouched. With it on, the workspace shows the modded files the way the game sees them.
- **Vortex Mod Manager** extensions for all the PC games.
- **Auto updater**: checks GitHub for a new version once a day.
- **Command line** for scripts and mod managers (`Blobset-Tools.exe --help`).

---

## Installing

1. Download **BlobsetTools-Setup-x.x.x.x.exe** from the [Releases](https://github.com/Wouldubeinta/Blobset-Tools/releases) page and run it.
2. Choose **Install for all users** (Program Files) or **Install for me only** (no admin needed).
3. **Tick the games you own.** Blobset Tools will only list those games. Run the setup again any time to add or
   remove games (your settings and mods are kept).
4. Optionally tick **Set up Vortex Mod Manager support** (only if you use Vortex).
5. Installing on another drive than Windows' (e.g. `D:\Games\Blobset Tools`)? **Keep my settings, game profiles,
   mods and backups in the install folder** (ticked there) keeps everything Blobset Tools writes next to the exe
   instead of in Documents - see below.

### Where your files go

The program folder is read only. Everything Blobset Tools writes lives in your Documents folder:

```
Documents\Blobset Tools\                (e.g. C:\Users\<you>\OneDrive\Documents\Blobset Tools)
    Settings.ini
    cli.log
    games\<Game>\<Platform>\
        GameInfo.ini                    the game's location
        data\                           file mapping
        backup\                         original files replaced by Modify
        mods\                           your modded files (workspace)
        mod_library\                    mods installed with the Mod Manager
        txpk\  m3mp\                    TXPK / M3MP Creator work folders
        data-0.blobset.pc\              extracted files (Blobset > Extract)
```

Use **Options > Open Data Folder** to open it. Uninstalling Blobset Tools leaves this folder alone.

> **Upgrading from an older version?** The first time the new version starts it moves your old `games` folder and
> `Settings.ini` from next to the exe into `Documents\Blobset Tools` (extracted blobsets are left behind; run Extract
> again if you need them).
>
> **Installed on another drive?** With **Keep my settings, game profiles, mods and backups in the install folder**
> (offered by the setup when the install folder isn't on the Windows drive), `Settings.ini`, `cli.log` and the
> `games` folder live in the install folder instead (e.g. `D:\Games\Blobset Tools\games\<Game>\<Platform>\`). An
> existing `Documents\Blobset Tools` is moved over the first time Blobset Tools starts (extracted blobsets are left
> behind). Run the setup again without the option to go back to Documents; your data is moved back the same way.
>
> **Want a portable copy?** Put an empty file called `portable.txt` next to `Blobset-Tools.exe` and everything stays
> next to the exe, like before (the setup option above does just that).

---

## How to Use

> # **$$\color{red}Important:$$**
> Ensure you have a fresh game installation without mods before proceeding.

### Backup and Update Process

1. **Restore Backup Files**: This puts the game's original files back. Use it before updating the game if an update
   is available.

2. **Steam Settings**:
   - Open Steam and click on **Steam** in the top left corner.
   - Navigate to **Settings** > **Downloads**.
   - Change **Update to installed games** to **Only update at game launch**.

3. **Launching the Game**: Always run the game from within Steam, not from the desktop icon, to prevent automatic
   updates.

4. **Updating the Game**:
   - If an update is available when you launch Steam, open Blobset Tools, go to **Options**, and select
     **Restore Backup Files**.
   - After updating the game, return to Blobset Tools and select **Options > Update File Mapping Data**.

5. **Verification**: If the update fails, run **Options > Validate Steam Files** (or **Verify Integrity of Game
   Files** in Steam) so the game is fresh, then start the process again.

> **Note**: For older games (AFL Live to RLL4), these steps are not required.
>
> **Tip**: With **Mod Loader: On** (V4 games) the game's files are never changed, so game updates don't need a restore.

---

### Selecting Your Game

Pick the system platform (PC, PS3 or Xbox 360), select your game and click **Load Blobset Tools**. The first time,
Blobset Tools asks you to find the game's blobset file (e.g. `data-0.blobset.pc`); it's remembered after that.

![Image 1](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/1.jpg?raw=true)

### First-Time Setup

On your first use, run **Update File Mapping Data** from the Options menu and allow it to complete. (Blobset Tools
does this by itself when there's no mapping yet or the game was updated.)

---

## Working with Blobset Files

### For Older BigAnt Games (Version One Blobset Files)

- Select the game and platform on the game selection screen; Blobset Tools asks for the blobset file to load.
- To return to the main game selection screen, select **File > Game Selection**.

![Image 2](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/2.jpg?raw=true)

---

On the left side, you will see the **Folders** panel. Select a folder to view its contents in the **Files** panel.
Use the search box to find files by name (Enter: next, Shift+Enter: previous). The mouse wheel anywhere over the
Files panel scrolls it left / right.

### Viewing Files

- **Double-click** a file to open it in the matching viewer:
  - `.dds` in the DDS Viewer (PC, PS3 and Xbox 360 textures)
  - `.txpk` / `.txpl` in the TXPK Viewer
  - `.m3mp` in the M3MP Viewer
  - `.mesh` in the Mesh Viewer
  - `.bsb` in the BSB Viewer
  - `.wem`, `.bnk`, `.fsb`, `.bank`, `.fev` in the audio viewers
  - `.str`, `.lua`, `.txt` as text
  - `flatluadata.blob.dat` / `flatluadata.init.blob.luadata` in the Lua editor (see [Lua scripts](#replacing-files))
  - anything else in the Hex Viewer

![Image 3](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/3.jpg?raw=true)

- **Right-click** a file to **Save As...** (DDS or PNG for textures, WEM or WAV for audio).

### Mesh Viewer

- Besides the static `.mesh` files it shows Rugby League 26's skinned models (`.modelcomponent.mdl` with their
  `.blendshapes.mdat`), Rugby League Live 3 / 4's skinned parts, and Rugby League Live 2 / AFL Live models (PSSG
  scenes in `.model.m3mp`: stadiums, props, generated heads) with their decal layers (logos, numbers).
- Rugby League Live 2's morph packs (`heads\<player>.morphpack`) show the base head and hair they morph, with the
  pack's morphs as sliders (**Morphs**, **Reset**).
- Meshes are shown with their textures (**Textures: On / Off**): each part gets the colour texture of its material
  (Rugby League Live 3 / 4: the `.material.mat` next to the mesh; Rugby League 26 and the other V4 games: the
  material inside the mesh). Rugby League 26's player heads get their own scanned face textures
  (`characters\heads\textures\<head>_col_*`), as the game picks them. They load in the background with a progress bar
  in the status bar.
- **Left drag** orbits, **middle drag** moves, the **wheel** zooms - once you're close it keeps going forward, so you
  can zoom into a stadium. **Reset View** brings the mesh back.
- **Extract > Wavefront .obj + textures** writes `<name>.obj`, `<name>.mtl` and the textures each part uses as PNGs
  in `<name>_textures`, so the model opens textured in Blender and the like. **Extract > glTF 2.0 .glb** writes one
  file with everything Blender can import (File > Import > glTF 2.0): every part with its materials and textures,
  both UV sets, vertex colours, the blend shapes / morphs as shape keys and, for skinned models, the game's rig as the
  armature with its skin weights. **Extract > Original file** saves the file as it is.

![Image 4](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/4.jpg?raw=true)

### Image Preview

- Right-click the image preview to **Flip Image** or toggle the **Alpha** channel.

![Image 5](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/5.jpg?raw=true)

### Extracting Files

To extract all files, click **Extract**. The files are saved to:
**`Documents\Blobset Tools\games\<Game Folder>\<Game Platform (pc-ps3-xbox360)>\<Name of Blobset (data-0.blobset.pc)>\`**

### Modifying Blobset Files

1. **Place Your Modded Files**:
   - Navigate to:
     **`Documents\Blobset Tools\games\<The Game You Picked Folder>\<Game Platform (pc-ps3-xbox360)>\mods\`**
   - Make sure your modded files are in the same folders they have in the blobset.

2. **Modify the Blobset**:
   - Once your files are in place, click **Modify**. The original files are backed up first.

> **Note for Older BigAnt Games with Version One Blobset Files**:
> To create a new blobset file, place your modded files in the same `mods` folder and click **Create**.
> **$$\color{red}Important:$$** Make sure the main blobset file is loaded before creating a new one; don't have the
> update (DLC) blobset loaded.

![Image 6](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/6.jpg?raw=true)

---

### Replacing Files

The quickest way to mod a single file:

- **Drag and drop** files or whole folders onto the **Files** panel. Each file replaces the file it matches: by its
  path (a dropped `ui` folder's `ui\textures\x.dds` replaces `ui/textures/x.dds`, wherever you are browsing), or by its
  name (the open folder first, then a name that's unique in the game). A single file that matches nothing replaces
  the file you dropped it on.
- Or **right-click** a file > **Replace File...**.

The replacement is copied into the mods folder at the same path
(`Documents\Blobset Tools\games\<Game>\<Platform>\mods\...`) and the file gets a **MOD** badge. Click **Modify**
to put it into the game. Right-click > **Remove Replacement** takes it out of the mods folder again. The replacement
needs the same file type (a `.dds` for a `.dds`, ...), except for textures and sounds below.

**Textures from PNGs**: a `.png` can replace any `.dds` - drop it onto the texture, or drop `<name>.png` onto the
Files panel to replace `<name>.dds`. It's made into a `.dds` in the **same format as the texture it replaces** (BC1 /
DXT1, BC3 / DXT5, BC5 / ATI2, BC7, sRGB, B8G8R8A8, ...), with mip maps when the original has them (a full chain at
the PNG's size, or as many as the original has) and the same kind of header (DXT5 / ATI2 / DX10), so the game reads
it like its own. The PNG keeps its own size, so a texture can be made bigger. The status bar says what it was made
into (e.g. "BC7, 2048 x 2048, 12 mips"). Console textures are converted by **Modify** as usual.

**Sounds (V4 games)**: a `.wav` can replace any `.wem` - drop it onto the WEM, or drop `<id>.wav` onto the Files
panel. It's encoded as **Wwise Vorbis** by the built-in encoder (no Wwise install needed), exactly like the game's own
sounds: mono or stereo, at the sample rate of the sound it replaces (8,000 - 48,000 Hz; a WAV at another rate is
resampled). The new WEM keeps the original's id and header (its `hash` chunk), so the game finds it like the original.
A `.wem` you drop is used as it is. When the sound is streamed, its start (the prefetch copy the sound banks keep) is
replaced in those banks too, so the new sound plays from the first moment. In the **BNK viewer** you can do the same
for the WEMs inside a sound bank, then **Save Changes** rebuilds the bank into the mods folder.

**New sounds (Rugby League 26)**: drop `.wav` files into a sound folder where no sound has their name:

- In `sound\commentary\<speaker>` (or `sound\referee\<speaker>`), **New Line From WAV** opens in the Commentary
  Editor: pick the sound's name and the category (or a new one), and it makes the WEM and a commentary line that plays
  it, with the path hash the game looks for. The game picks it up with no sound bank changes. For a new commentary
  name, add the name in the Dialogue Editor too, and untick "whole sentence" for name lines.
- In any other sound folder each WAV becomes a standalone WEM with a new id (one no sound of the game uses), a path
  hash and a `hash` chunk, which you can edit before it's made.

New files show straight away in the folders and files with a **MOD** badge; **Modify** puts them into the game.

**Inside a TXPK or M3MP**: open it (double-click), then drag textures / files onto the ones they replace, or
right-click > **Replace** (in a TXPK a `.png` works too: it's made into a `.dds` like the texture it replaces).
Replaced files show a **MOD** badge and the preview shows the new texture. Click
**Save Changes** to rebuild the TXPK / M3MP into the mods folder (with the `.xml` Modify needs), then **Modify**. The
next time you open it, the viewer shows your edited copy, so you can keep adding to it.

**Lua scripts**: the games' scripts are LuaJIT bytecode inside M3MPs. Double-click a `.lua` in the M3MP viewer (or
right-click > **Edit Script**) and it's decompiled into the Lua editor (line numbers, colours, Find with Ctrl+F, Go to
Line with Ctrl+G). **Check** (F7) compiles it to find mistakes, and **Save to Mods** (Ctrl+S) compiles it back to
LuaJIT bytecode, puts it into the M3MP and rebuilds the M3MP into the mods folder; then click **Modify**. Opening the
script again shows your text as you saved it. Decompiled scripts have numbered names for locals (`var_3_1`) and may
write some conditions differently, but they compile to the same code. The editor is read only for bytecode Blobset Tools
can't write back (LuaJIT 2.0, 32 bit or console scripts) and for M3MPs not opened from the game's files.

**Flat Lua data** (Rugby League 26, Rugby 25, AFL 23, Cricket 24 and Tiebreak, and the older Rugby League Live 3,
Rugby League Live 4 and Don Bradman Cricket 17, PC versions): the game's script-config tables (`flatluadata.blob.dat`
with `flatluadata.init.blob.luadata`) aren't scripts but packed tables. Double-click either file and they're
decompiled into the Lua editor as one Lua table per config module. **Check** (F7) compiles it, and **Save to Mods**
compiles it back and writes the three flatluadata files into the mods folder; then click **Modify**. Your edited copy
opens next time.

---

### Creating TXPK Files

1. **Prepare the TXPK Folder**:
   - Make sure the `txpk` folder is empty:
     **`Documents\Blobset Tools\games\<The Game You Picked Folder>\<Game Platform (pc-ps3-xbox360)>\txpk\`**

2. **Select a TXPK File**:
   - In the Files panel, open the `dds_txpk` folder and double-click the `.txpk` file to load it into the TXPK Viewer.

3. **Extract the TXPK**:
   - Click **Extract All** (or **Extract Selected**) and choose the `txpk` folder above. Next to the textures it
     writes `TXPK_List.xml`, the list the TXPK Creator rebuilds from: one entry per texture, by its path in the TXPK.

![Image 7](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/7.jpg?raw=true)

4. **Modify DDS Files**:
   - Edit the `.dds` files in the `txpk` folder.

5. **Create the TXPK**:
   - Click **Tools > TXPK Creator**, then **Create TXPK** and save it to:
     **`Documents\Blobset Tools\games\<The Game You Picked Folder>\<Game Platform (pc-ps3-xbox360)>\mods\dds_txpk\`**
   - You can name the TXPK file as you wish, but the matching `.xml` file must have the same name.

![Image 8](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/8.jpg?raw=true)

![Image 9](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/9.jpg?raw=true)

### Creating an M3MP File

1. **Prepare the M3MP Folder**:
   - Make sure the `m3mp` folder is empty:
     **`Documents\Blobset Tools\games\<The Game You Picked Folder>\<Game Platform (pc-ps3-xbox360)>\m3mp\`**

2. **Select the M3MP File**:
   - In the Files panel, open the `m3mp\uncompressed` or `m3mp\compressed` folder.
   - Double-click the `.m3mp` file to load it into the M3MP Viewer.

3. **Extract the M3MP File**:
   - Click **Extract All** (or **Extract Selected**) and choose the `m3mp` folder above.

![Image 10](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/10.jpg?raw=true)

4. **Modify the Extracted Files** in the `m3mp` folder.

5. **Create the M3MP File**:
   - Click **Tools > M3MP Creator**, then **Create M3MP** and save it to:
     **`Documents\Blobset Tools\games\<The Game You Picked Folder>\<Game Platform (pc-ps3-xbox360)>\mods\m3mp\uncompressed\`**
     (if it was extracted from the uncompressed folder).
   - You can name the `.m3mp` file as you wish, but the matching `.xml` file must have the same name.

![Image 11](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/11.jpg?raw=true)

### BSB Creator

**Tools > BSB Creator** rebuilds a BSB (Flash UI screen) from its extracted movie and textures. Save the result into
the matching folder under `mods\` and click **Modify**.

### Database Editor

Rugby League 26, Rugby League Live 4, Rugby League Live 3 and Rugby 25: **Tools > Database Editor** (or double click
the database M3MP) edits the game's team and player databases, laid out like the game's own editor. The newer databases describe their
own fields, so each game shows the fields it has; Rugby League Live 3's older layout is read the way Wouldy's RLL3
Database Editor reads it.

- **Teams**: names, team type, affiliation, logo, colours, supporters, commentary, home grounds (with custom names),
  the squad (up to 64 players), every lineup the game has (NRL 2026, League, Nines, Union, ...; Rugby 25: its Union
  lineup) with shirt numbers, captain / goal kicker / play makers, and the feeder clubs (not Rugby 25, which doesn't
  use them).
- **Jerseys**: each team's uniforms (up to 20 in RL26, 8 in RLL4 / Rugby 25, 6 in RLL3): add a copy, remove, rename,
  hide, pick which one the game uses for home, away, the special rounds and Nines, and edit the jersey, shorts and socks
  layers and colours, the decals (position, scale, rotation, flip), the name and number fonts and colours, and the
  headwear. Export / Import copies a team's whole set of jerseys to another team. Drag the splitter between the
  jersey list and its fields to give the fields more room.
- **Players**: identity (names, jersey name and number, date of birth, height, weight, club, positions, countries,
  State of Origin / City v Country / All Stars, contract, commentary name), the ratings, personality and perk,
  career numbers and match stats, and the **Appearance** (face, hair, body, gear, tattoos), also in 3D with the
  [3D Appearance Editor](#3d-appearance-editor).
  **Randomize** rolls star, average or rookie stats for the player's position (rugby league games).
- **Overall ratings (OVR)** are the games' own, worked out from each game's code and rating data (the same in the
  Save and Career Editors):

  | Game | Player OVR (by primary position) |
  |---|---|
  | Rugby League 26 | Physicality, Movement, Kicking, Handling and Evasion: each the position's weighted stats (with its position modifiers), then the position's category weights |
  | Rugby 25 | the position's weighted stats over its weighted caps (all 23 union and league positions) |
  | Rugby League Live 4 | the stats the position counts over that position's caps |
  | Rugby League Live 3 | the position's weights (backs, halves, hooker, forwards) of the 7 main stats |

  A team's OVR is the average of its lineup's players (the 13 and the interchange), as the game shows it.
- Search and filter teams and players (by name, id, gender, position or a team's squad), and export both lists
  as CSV.
- **Raw Databases**: the database as tables (see [Raw Databases](#raw-databases)).
- **Save to Mods** writes `defaultdata_clubs` and `defaultdata_players` back into the M3MP in the mods folder; click
  **Modify** to put it into the game. Next time the editor opens your edited copy.

Team logos come from the game's blobset (`ui\club_logos\large_mirrored\<logo>.pc.dds`), and the commentary names
from the sound M3MP (`sound\dialogue.mempack.m3mp` in RL26 / Rugby 25, `sound\ui.mempack.m3mp` in RLL3 / RLL4).
Jersey and appearance fields whose names the games' files don't give away are shown as "Unknown 0x...". RLL3
jerseys show the name, manufacturer, licensed jersey and the name / number styles (colours are palette numbers);
RLL3's logo, supporters, countries, manufacturer and licensed jersey, and RLL4's logos, supporters, commentary,
stadiums, countries, manufacturer and licensed jersey are picked by name from Wouldy's lists. Rugby 25's team type,
affiliation and stadium, and its players' positions (the 23 union and league roles), countries, movement profile,
temperament, conversion style and photogrammetry status are drop downs too (Wouldy's R25 lists); Rugby 25 doesn't
use State of Origin, City v Country, All Stars, the Origin rep numbers, feeder clubs or its League / Nines lineups,
so they aren't shown.

Based on Wouldy's RL26 and RLL3 Database Editors (C#).

### Save Editor

**Tools > Save Editor** opens the game's Academy save, the custom teams and players made in the game:

| Game | Save |
|---|---|
| Rugby League 26 | `Saved Games\Rugby League 26\Profile\AcademyData000.SAV` |
| Rugby 25 | `Saved Games\Rugby 25\Profile\AcademyData000.SAV` |
| Rugby League Live 4 | `Documents\My Games\Rugby League Live 4\Profile\AcademyData000.SAV` |
| Rugby League Live 3 | `Documents\My Games\Rugby League Live 3\FED000.SAV` |

- **Teams**: names, colours, logo (Rugby League 26: from `save_editor\logos.txt` and the game's blobset, or the
  game's own vector logos from `Decals\DecalData.SAV`), supporters, commentary, stadiums (custom stadium names from
  `Levels\LevelData.SAV`), jerseys, roster and lineups / roles (what each game has).
- **Players**: details, ratings, appearance and stats; add players from the game's database or the save's Academy
  players (Rugby 25: the game's players come from the loaded blobset's database, with their club, position and
  rating).
- **Rugby 25**: the commentary names are drop downs of the names the game can say, a custom team made in the game
  shows its logo as Custom, custom logos (`Decals\DecalData.SAV`) and stadiums (`Levels\LevelData.SAV`) are picked
  by name, and only the Union lineups are listed (the game doesn't play its League / Nines ones). Names keep their
  accents (the save's text is UTF-8).
- Add and delete teams and players, save them as `.tem` / `.ply` files (not Rugby 25), and a **Raw** tab for each
  record's bytes.
- **Save** writes the save back (encoded and checksummed the way the game wants); the file you opened is backed up
  first.

Based on Wouldy's RLL3 and RLL4 Save Editors (C#).

### Career Editor

**Tools > Career Editor** opens a career save (`Career000\CareerData.SAV` in Rugby League 26, Rugby 25 and Rugby
League Live 4, `CAR000.SAV` in Rugby League Live 3): every team and player of the career, plus its **Settings**,
**Team / Player Selection**, **Player Status** (injuries, suspensions, Origin camps), **Contracts**, **Retirements**,
**Ladder** and **Fixtures** (click a played match for its stats and both teams' player stats and ratings).

Rugby 25:

- **Career Settings**: Half Length (5, 7, 10, 15, 20 or 40 minutes), Match Difficulty (Easiest - Hardest), Coach
  Recruiting Difficulty (Always Get Your Player / Realistic), Injuries (None / Reduced / Realistic) and Salary Cap
  Enforced, as the game shows them.
- **Ladder**: W, L, D, bonus points (BP), for / against, points and each team's last five results (Past 5), with
  each competition's own points and bonus point rules (Top 14 / Pro D2: a win by 3 or more tries more than the
  opponent and a loss by 5 or less; URC / Premiership: 4 or more tries and a loss by 7 or less).
- **Match stats**: the game's Match Summary (tries, conversions, penalty and drop goals, territory, possession,
  metres and kick metres gained, line breaks, tackles, missed tackles, penalties conceded, handling errors, lineout
  / scrum / ruck / maul wins and cards) and its player stats columns (MINS, AR, P, T, MT, TB, LB, K, KMG, TA, HE,
  PC, TRIES, C, FG, PG). Fixtures are shown at the home club's ground.

Based on Wouldy's RLL3 and RLL4 Career Save Editors (C#).

### 3D Appearance Editor

Rugby League 26, Rugby 25 and Rugby League Live 4: the **3D Appearance Editor** button on the Appearance tab of the Database,
Save and Career Editors builds the player in 3D from their appearance, the way the game does: the head, hair, beard,
body, kit and boots models, with the skin, eyes, hair, beard and cap textures made like the game's character creator
makes them. Players wear a team jersey: the **Kit** list has the player's teams' kits (RLL4: and the licensed
jerseys), Plain, and in Rugby League 26 every licensed kit of the game; it's in the **Jersey** section of the
appearance fields. The appearance fields are beside the player (sliders and the game's
lists of heads, hair styles, beards, boots, ...), and every change shows straight away.

- **Whole Body** / **Face** views, **Textures** and **Wireframe** on / off.
- **Left drag** orbits, **middle drag** moves, the **wheel** zooms.
- **Export glTF...** saves the player as shown as a glTF 2.0 `.glb` for Blender (File > Import > glTF 2.0): every
  part with its textures, the face and body shapes as shape keys, and the game's rig as the armature.
- The edits go into the editor that opened it, so they're saved with it. **Back** (or Esc) returns to the editor.

### Raw Databases

The **Raw Databases** button in the Database, Save and Career Editors shows the data as tables, like the C#
editors' Raw Database windows: players, player skills, teams, team players, lineups, Nines lineups, leagues,
player status, retirements, referees, feeder clubs and match stats, depending on the game and file.

- Double-click a cell (or just start typing) to edit it; changed cells are marked. **Save Changes** (Ctrl+S) writes
  the changed cells back, then save the file (or **Save to Mods**) as usual. A value that doesn't fit is reported with
  its row and column and isn't written.
- **Export CSV** / **Import CSV**: the grid as a CSV file (opens in Excel). Columns are matched by name, so CSV files
  exported by the C# editors import too; columns the file doesn't have keep what the grid had.
- **Find** (Ctrl+F) finds a row with the text in any cell. Rugby League Live 4 Save has **Repair IDs** for the team
  lists (custom players' ids become the ids of the game players they replace).

### Commentary Editor

**Tools > Commentary Editor** (or double click a lines file) edits the commentators', announcers', umpires' and
referees' lines:

| Game | Lines files |
|---|---|
| Rugby League 26 | `sound\lines.commentary.cmtry`, `sound\lines.referee.dat`, ... |
| Rugby 25 | commentary, announcer, TMO referee |
| AFL 23 | `sound\lines.commentary.dat` |
| Cricket 24 | commentary, announcer, career, ftue |
| Tiebreak | announcers, chair umpires, career |

Each speaker's categories and sub-categories, and every line's sounds, parts, subtitle text, pronoun and "whole
sentence" flag. **Sub-categories (conditions)** shows the game's dialogue conditions a line needs (it's only said
when every one holds) and what each one tests; pick from the game's conditions to add one. Add, copy, move and remove
lines and categories, search them, and make new lines from WAVs (**New Line From WAV**). **Save** writes the file into
the mods folder; click **Modify**.

### Dialogue Editor

Rugby League 26, Rugby 25, AFL 23, Cricket 24 and Tiebreak: **Tools > Dialogue Editor** (or double click
`sound\dialogue.mempack.m3mp` / `sound\ui.mempack.m3mp`) edits the names the commentary can say: player surnames,
team locations, team mascots and the team intro names (whichever lists the game has, from both mem packs). A
player's or team's commentary name in the database is one of these names. Add, remove and edit names (new names are
kept in alphabetical order), and export / import a list. **Save** writes each changed M3MP into the mods folder;
click **Modify**.

---

## Mod Manager

**Tools > Mod Manager** keeps a mod library for each game and platform.

- **Install Archive...** (.zip / .7z / .rar), **Install Folder...**, or drop archives and folders onto the page.
  Blobset Tools finds the mod's root folder itself, so wrapper folders inside archives don't matter.
- **Enable / disable** mods with the check box; disabled mods stay installed.
- **Load order**: mods lower in the list win when two of them have the same file. The **Conflicts** tab lists them.
- **Build** (the same as **Modify**) puts the `mods` folder and every enabled mod into the game. Mods you disabled
  or removed since the last build are taken out again.
- **DLL Mods...** (Rugby League 26, Rugby 25, Cricket 24, AFL 23, Tiebreak): `.dll` / `.asi` mods, kept in
  `games\<game>\pc\mods\dll_mods`. **Install DLL Mods** (or **Build**) copies them into `<game>\DLL_Mods` with the
  Blobset Mod Loader (`dinput8.dll`), which loads them into the game before it starts. Only use DLL mods you trust.

Mod authors can add a `blobsetmod.json` (name, author, version, description, url, image) and a `preview.png`
picture to the mod's root folder. The selected mod's picture shows large above its details; click it (or use
**Set Image...**) to give any installed mod a picture.
See [docs/MOD_MANAGER.md](docs/MOD_MANAGER.md) for the details.

### Vortex Mod Manager

1. Tick **Set up Vortex Mod Manager support** in the setup, or use **Mod Manager > Set Up Vortex** in Blobset Tools.
2. Restart Vortex and manage the game (Games > search for it).
3. Install mods in Vortex as usual. After every deploy / purge Vortex runs Blobset Tools to build them into the game.

Close the Blobset Tools window before deploying in Vortex.

### Command Line

```
Blobset-Tools.exe --list-games
Blobset-Tools.exe --game "Cricket 24" --build
Blobset-Tools.exe --game "Cricket 24" --install "C:\Downloads\Better Bats.zip" --build
Blobset-Tools.exe --game "Cricket 24" --disable "Better Bats" --list-mods
Blobset-Tools.exe --game "Rugby League Live 3" --restore
```

`Blobset-Tools.exe --help` lists every option. The output is also written to `Documents\Blobset Tools\cli.log`.

---

## Options

![Image 12](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/12.jpg?raw=true)
![Image 13](https://github.com/Wouldubeinta/Blobset-Tools/blob/qt6_master/readme/13.jpg?raw=true)

- **Update File Mapping Data**: Maps all files in the blobset so Blobset Tools knows each file. It runs by itself the
  first time and after a game update. When Blobset Tools is updated, the newer file mappings it ships are merged in,
  keeping the names you gave (File Mapping Editor, Resolve File Names).
- **Resolve File Names**: Works out the names of unknown (numbered) files from the names the game and its files use,
  and only renames those; the mapping stays sorted. It knows each game's own naming: the players' character parts,
  texture packs, animation sets, sound banks, commentary sounds, videos and more, from Rugby League Live 2 and AFL
  Live to Rugby League 26. Names one game has are tried in the other games of the same hash scheme. Add your own names to `games\<game>\<platform>\names.txt` (one per line) to try them too.
- **Load Game**: When on, the game starts after **Modify** / **Create** succeeds.
- **Validate Steam Files**: Asks Steam to verify the game's files and download any that changed.
- **Mod Loader** (V4 games): When on, **Modify** writes the mods to `<game>\BlobsetMods` for the Blobset Mod Loader
  instead of changing the game's files, and the folders and files show that build (a **BLOBSETMODS** badge on the Files
  panel): the modded files are read from `<game>\BlobsetMods\data`, the rest from the game's own files, the way the
  game sees them. Turning it off shows the game's own files again. The game's files are shown while there's no build
  yet, or when the game was updated since the last Modify (run Modify again).
- **Open Data Folder**: Opens `Documents\Blobset Tools`.
- **Restore Backup Files**: Puts back every original file that was replaced by mods, then reloads the game's files
  and the folders and files.
- **Check for Updates** (About): Looks for a newer release on GitHub. Blobset Tools also checks by itself once a day
  when it starts; **Download and Install** gets the new setup, closes Blobset Tools and runs it (your games, settings
  and mods are kept). **Skip This Version** stops the reminder for that release.

---

## Building from Source

Requirements:

- **Qt 6.11** (MinGW 64-bit) with Qt Quick, Qt Quick 3D, Qt Multimedia, Qt Concurrent and Qt Network
- **CMake 3.21+** (comes with Qt Creator)
- The third-party libraries in `lib` / `include` (FFmpeg, vgmstream, DirectXTex, zstd, liblzma, Ogg / Vorbis /
  Vorbisenc / Opus, ATRAC9, CELT, mpg123)
- LuaJIT 2.1 as `lib/libluajit.a` + `include/luajit`: put `tools/luajit/CMakeLists.txt` into a LuaJIT 2.1 folder, open
  it in Qt Creator with the same MinGW 64-bit kit and build Release; it copies the library and headers here (see
  `tools/luajit/README.txt`). The LuaJIT decompiler is in `src/thirdparty/ljd`.

Open `CMakeLists.txt` in Qt Creator and build the **Release** configuration. The build copies the DLLs,
`GameSelectionInfo.xml`, `assets\games`, `defaults` and `vortex` next to the exe and runs windeployqt.

### Building the Installer

1. Install [Inno Setup 6.3+](https://jrsoftware.org/isdl.php).
2. Build the Release configuration.
3. Run:

   ```
   installer\build_installer.bat
   ```

   (`-BuildDir`, `-QtBin` and `-Iscc` change the default folders.) The setup is written to
   `installer\output\BlobsetTools-Setup-<version>.exe`, with the version from `CMakeLists.txt`.

The Vortex extensions are generated with `python tools/make_vortex_extensions.py`.

---

## Special Thanks

- **Big Ant Studios**: For their ongoing support of the modding community and their help with this project.
- **Luigi Auriemma**: For his expertise over the years.
- **bartlomiejduda**: For PS3 and Xbox 360 image swizzling code - [bartlomiejduda](https://github.com/bartlomiejduda)
- **The Qt Project**: [Qt](https://www.qt.io/)
- **Microsoft**: [DirectXTex](https://github.com/microsoft/DirectXTex)
- **vgmstream**: For WEM / FSB / BNK audio decoding - [vgmstream](https://github.com/vgmstream/vgmstream)
- **FFmpeg**: [FFmpeg](https://ffmpeg.org/)
- **Facebook**: [Zstandard](https://github.com/facebook/zstd)
- **Lasse Collin and the XZ Utils team**: [liblzma](https://tukaani.org/xz/)
- **Xiph.Org**: [Ogg, Vorbis and Opus](https://xiph.org/)
- **hcs64**: For the Wwise Vorbis codebooks and format reference - [ww2ogg](https://github.com/hcs64/ww2ogg)
- **Thealexbarney**: [LibAtrac9](https://github.com/Thealexbarney/LibAtrac9)
- **Mike Pall**: [LuaJIT](https://luajit.org/)
- **marsinator358**: For the Lua script decompiler - [LuaJIT Decompiler v2](https://github.com/marsinator358/luajit-decompiler-v2)
- **mpg123**: [mpg123](https://www.mpg123.de/)
- **Xenia**: For the Xbox 360 texture tiling reference - [Xenia](https://github.com/xenia-project/xenia)
- **Everyone who helped with the original C# version**: FeudalNate (PackageIO), nickbabcock (Pfim), oleg-st
  (ZstdSharp), shravan2x (Gameloop.Vdf), JamesNK (Newtonsoft.Json), Crauzer (WEMSharp), knot3 (OggSharp) and
  lostromb (concentus.oggfile).

---

## Disclaimer

Blobset Tools is an **unofficial, fan-made modding tool**. It is **not an official product of Big Ant Studios Pty
Ltd, Nacon S.A., or any other developer or publisher of the games it supports, and it is not affiliated with,
sponsored by or officially endorsed by them** (including their subsidiaries and affiliates).

Big Ant Studios has generously supported this modding work and helped with it in the past, and that help is greatly
appreciated. That doesn't make Blobset Tools an official Big Ant Studios or Nacon product: they don't provide
customer support for it, and nothing here speaks for them. Please don't contact Big Ant Studios or Nacon support
about problems with Blobset Tools or with modded games; report them on this project's
[Issues](https://github.com/Wouldubeinta/Blobset-Tools/issues) page instead.

- All game names, titles, logos, artwork, characters, audio and other game content are the property of their
  respective owners. They are used here only to identify the games this tool works with, and no claim of ownership
  is made. Steam is a trademark of Valve Corporation; PlayStation is a trademark of Sony Interactive Entertainment;
  Xbox and Xbox 360 are trademarks of Microsoft Corporation. All other trademarks belong to their respective owners.
- Blobset Tools contains no game content. You need your own legitimately owned copy of each game, and you are
  responsible for using this tool, and any mods you make or share, in line with each game's licence agreement
  (EULA), its terms of service and the law where you live. Don't use mods in online or competitive play where
  they aren't allowed.
- Modifying game files can break the game, corrupt saves or stop it from updating. Keep backups, use
  **Restore Backup Files** before game updates, and use **Validate Steam Files** if something goes wrong.
- This software is provided **"as is", without warranty of any kind**, express or implied. The authors and
  contributors are not liable for any damage, data loss or other problems that come from using it. You use it at
  your own risk.
