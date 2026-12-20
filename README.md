# World Family Fighters

**Chema #0002 vs. Larry #0001** – Kampfspiel in der Neon-Bar-Arena der
World Family Bar (Fisterra). Blender + Unreal Engine 5.8 auf Lars' AX16.
Ehrlich: kein AAA, keine kopierten Tekken-Assets – alles prozedural gebaut.

## Starten (AX16)

- **Spielen:** `C:\Users\Lars\WorldFamilyFightersUE\spielen.bat`
- **Im Editor öffnen:** `C:\Users\Lars\WorldFamilyFightersUE\editor.bat`
  (Level `Arena`, dann Play-Button)
- Blender-Dateien: `C:\Users\Lars\world-family-fighters-blender\`
  (`blender\` Skripte, `export\` GLB/.blend/Previews, `sounds\` WAVs)

## Steuerung

| Aktion | Spieler 1 (Chema) | Spieler 2 (Larry) | Gamepad (P1) |
|---|---|---|---|
| Bewegen | A / D | ← / → | Stick / D-Pad |
| Sprung | W | ↑ | A |
| Block | S (halten) | ↓ (halten) | B (halten) |
| Schlag | F | , oder Numpad 1 | X |
| Tritt | G | . oder Numpad 2 | Y |

- **Enter:** KI ↔ 2 Spieler lokal umschalten (im Match-Ende: Revanche)
- **P:** Larry Pink-Skin an/aus (pinkes Hemd + pinke Sneakers)
- **F1 / F2 / F3:** Sprache ES / DE / EN
- **R:** Runde neu starten

Regeln: Best-of-3 Runden, 60 Sekunden, Regenbogen-Lebensbalken,
Schlag 6 Schaden, Tritt 9, Block = 1 Chip-Schaden (kein K.O. durch Block).

## Aufbau

- `blender/build_fighters.py` – Chema (stämmig, dunkelblauer Pullover,
  Jeans, Sonnenbrille im Haar), Larry (schlanker, türkises Hemd, Jeans,
  weiße Sneakers), Larry Pink. Detaillierte Figuren mit Gesicht/Haaren/
  Kleidung/Fäusten, Gelenk-Objekte mit Pivots (keine Armature).
  Export: `<name>.glb` (Unreal), `<name>_anim.glb` (Blender-Actions
  Idle/Punch/Kick/Block/Hit/KO/Win), `<name>.blend`, Preview-PNG,
  `manifest.json`, `poses.json` (Gelenkwinkel aller Kampfposen).
- `blender/build_arena.py` – Arena: reflektierende Tanzfläche,
  Regenbogen-Ring, Neon-Logo „THE WORLD FAMILY“ mit Regenbogenbogen,
  Publikum auf Tribüne, Discokugel mit Lichtkegeln, Bar mit
  Flaschenregalen, DJ-Pult, Tische/Hocker, Poster (Karaoke/Bingo).
  Kampffläche |x| < 3,2 m bleibt frei. Export `arena.glb/.blend`.
- `sounds/make_sounds.py` – prozedurale WAVs: Schlag/Tritt/Block/Treffer/
  Whoosh, Rundenglocke, K.O.-Sting, Publikum-Loop. Keine Samples.
- `ue/` – Unreal-Projekt (C++): `FighterActor` baut die Gelenk-Hierarchie
  aus den importierten Meshes und animiert die Posen prozedural,
  `WFFGameMode` = Runden/Timer/KI/2P/Eingaben/Effekte,
  `WFFHUD` = Regenbogen-Balken, Timer, ROUND-Banner (ES/DE/EN).
  `ue/Scripts/setup_project.py` importiert GLBs/WAVs und baut das Level
  (Arena, Neon-Lichter, Kamera, beide Kämpfer) – idempotent.
  `build_editor.bat` kompiliert, `setup_assets.bat` importiert/baut Level.

## Neu bauen

```bat
"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe" --background --factory-startup --python C:\Users\Lars\world-family-fighters-blender\blender\build_fighters.py
"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe" --background --factory-startup --python C:\Users\Lars\world-family-fighters-blender\blender\build_arena.py
C:\Users\Lars\WorldFamilyFightersUE\build_editor.bat
C:\Users\Lars\WorldFamilyFightersUE\setup_assets.bat
```

Hinweis: Workbench/Eevee-Render crasht headless per SSH auf dem AX16,
Previews laufen deshalb über Cycles CPU.
