# World Family Fighters – Status 20.12.2026, ca. 02:10 Uhr

## Fertig und verifiziert

- **Blender (AX16, Blender 5.2):** Chema #0002, Larry #0001, Larry Pink-Skin
  als detaillierte Figuren (Gesicht/Haare/Kleidung/Fäuste, Chema mit
  Sonnenbrille im Haar), je ca. 6.100 Tris, Gelenk-Objekte mit Pivots,
  Actions Idle/Punch/Kick/Block/Hit/KO/Win.
  Dateien: `C:\Users\Lars\world-family-fighters-blender\export\`
  (`chema/larry/larry_pink .glb + _anim.glb + .blend + _preview.png`,
  `manifest.json`, `poses.json`). Preview-Renders per Cycles CPU
  sichtgeprüft (Guard-Pose, Fäuste, Kleidung).
- **Arena:** Neon-Bar, Regenbogen-Ring/-Logo „THE WORLD FAMILY“,
  Publikum, Discokugel, Bar/DJ/Tische/Poster, 117.948 Tris,
  `arena.glb/.blend/arena_preview.png`, Preview sichtgeprüft.
- **Sounds:** 8 prozedurale WAVs (Schlag/Tritt/Block/Treffer/Whoosh/
  Glocke/K.O./Publikum-Loop) in `...\world-family-fighters-blender\sounds\`.
- **Unreal 5.8 C++:** Projekt `C:\Users\Lars\WorldFamilyFightersUE\`,
  Module **erfolgreich kompiliert** (VS 18 / MSVC 14.50), inkl. FK-Gelenk-
  Animation mit Pivot-Kompensation (Import-Geometrie ist welt-gebaked,
  per Mesh-Bounds verifiziert).
- **Import + Level (1. Setup-Lauf):** alle GLBs/WAVs importiert,
  `/Game/Maps/Arena` mit Arena, Neon-Lichtern, Kamera, beiden Kämpfern
  gebaut und gespeichert (`SETUP FERTIG` im Log).
- **GitHub:** Skripte/README/C++ gepusht und zurückgelesen:
  `Larchu/world-family-fighters` Commit e95de266,
  `Larchu4711/world-family-fighters` Commit 85df01ad
  (bestehende Ordner arcade/design/src/ue5 erhalten, private Links nur
  im privaten Repo). Binäre GLBs/.blend/WAVs gehen per Connector nicht
  mit, sie liegen auf dem AX16.

## Spielbar: so startet Lars

1. Falls nötig einmalig: `C:\Users\Lars\WorldFamilyFightersUE\setup_assets.bat`
   (idempotent, baut Level mit korrekter Arena-Ausrichtung neu;
   der 2. Setup-Lauf war gestartet, Abschluss wegen AX16-Abbruch
   nicht mehr verifizierbar).
2. Spielen: `C:\Users\Lars\WorldFamilyFightersUE\spielen.bat`
   oder Editor: `editor.bat` → Level Arena → Play.
3. Steuerung: P1 A/D, W Sprung, S Block, F Schlag, G Tritt;
   P2 Pfeile, ↓ Block, ,/. Schlag/Tritt; Enter KI↔2P, P Pink-Skin,
   F1 ES / F2 DE / F3 EN, R Runde neu. Gamepad P1: Stick/D-Pad,
   A Sprung, B Block, X Schlag, Y Tritt.
   Best-of-3, 60 s, Regenbogen-Lebensbalken, Timer, ROUND-Banner.

## Noch nicht verifiziert (ehrlich)

- AX16 seit ca. 01:55 Uhr per SSH/Tailscale nicht erreichbar
  (Proxy CONNECT geschlossen, parallele GTA-Arbeit). Deshalb:
  Abschluss des 2. Setup-Laufs, erster Spielstart (`[WFF] match started`
  im Log) und In-Game-Screenshot stehen aus. Editor konnte nicht
  sichtbar auf Lars' Desktop geöffnet werden (SSH-Session).
- Posen-Rotationsvorzeichen sind aus Bounds/Mathematik abgeleitet,
  aber noch nicht im laufenden Spiel sichtgeprüft; falls Arme gespiegelt
  wirken, nur Vorzeichen in `FighterActor.cpp` (B2UE) drehen.
- Kein AAA, keine kopierten Assets. Publikum = Silhouetten,
  Lichtkegel ggf. noch zu deckend, Sound/KI/Gamepad auf Gerät ungetestet.
