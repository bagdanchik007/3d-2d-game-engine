# 3D Game Engine

Ein 3D-Editor in C++20 mit eigener Szenenverwaltung, Entity-Component-System, OpenGL-Renderer und Dear ImGui. Version **0.4.0** ergänzt direkte Auswahl im Viewport, Achsengriffe und einen Transformationsverlauf. Der [ursprüngliche 2D-/3D-Stand](https://github.com/bagdanchik007/3d-2d-game-engine/releases/tag/v0.1.0) bleibt abrufbar.

[Version 0.4.0 herunterladen](https://github.com/bagdanchik007/3d-2d-game-engine/releases/tag/v0.4.0) · [Speicherstände und Migration](docs/EDITOR.md)

## In fünf Minuten zur ersten Szene

1. Unter Windows nach der [Build-Anleitung](docs/BUILD.md) die Werkzeuge installieren und `./build.ps1` ausführen.
2. `./Sandbox.exe` starten. **Open Project** öffnet den Ordner `Examples/Cube`. Für eigene Änderungen eine Kopie unter `Projects` verwenden.
3. Den Würfel auswählen und im Skripteditor `rotate 0 1 0 45` eintragen. Mit **Apply** übernehmen.
4. **Playtest** starten. Der Würfel dreht sich um die Y-Achse. Mit **Stop Playtest** zur Ausgangsszene zurückkehren.

## Was funktioniert?

| Stand | Bereich |
| --- | --- |
| Getestet | Catch2 prüft unter anderem ECS, Mathematik, Physik, Szenenspeicherung, Terrain und Verhaltensbefehle. |
| Implementiert | [Editor](docs/EDITOR.md), [3D-Rendering](docs/RENDERING.md), Projektordner, lokale Assets, Playtest |
| Experimentell | [Lineare Graphen und Verse-Teilmenge](docs/VISUAL_SCRIPTING.md), Windows-Softwaredemo |
| Getestet | Versionierte Speicherstände, Projektkopien und Wiederherstellung |
| Geplant | [Native C++-Skripte](docs/CPP_SCRIPTING.md), [Spiel-Export](docs/GAME_EXPORT.md) |

[Architektur](docs/ARCHITECTURE.md) · [Roadmap](ROADMAP.md) · [Changelog](CHANGELOG.md) · [Mitwirken](CONTRIBUTING.md) · [CI-Läufe](https://github.com/bagdanchik007/3d-2d-game-engine/actions/workflows/engine.yml)

Die grafische Oberfläche erfordert OpenGL 3.3. Für Windows gibt es mit `Sandbox.exe --software` eine eingeschränkte Demo. Team-Synchronisation und ein Online-Marktplatz sind noch offen.
