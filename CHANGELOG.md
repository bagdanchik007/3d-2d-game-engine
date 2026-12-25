# Changelog

## 0.4.0 – 3D-Editor

- Farbige Achsengriffe und Kamerafokus mit F. Transformationen beginnen nur innerhalb des Viewport-Bildes.

- Auswahl im Viewport über die Dreiecke von Würfeln, Terrain und importierten Modellen.

- Edit bietet Undo und Redo für Position, Rotation und Skalierung. Ein Ziehen zählt als ein Schritt.

## 0.3.0 – Projektverwaltung

- Der Starttest prüft OpenGL und die Editoroberfläche. Unter Linux läuft er direkt aus dem entpackten CI-Paket.

- Save Project As erstellt unabhängige Projektkopien aus dem aktuellen Bearbeitungsstand. Zuletzt geöffnete Projekte sind lokal erreichbar.

- Gleichzeitige Speicherzugriffe sind gesperrt. Der Editor meldet Speicherfehler im Dialog und akzeptiert Skripte bis 8191 Bytes. Projektordner werden erst nach erfolgreicher Erstellung veröffentlicht.

- ProjectStore trennt Dateizugriffe vom Editor. Ordner und Manifest lassen sich direkt öffnen.
- Projektformat 2 legt für Szene und Skripte einen Speicherstand pro Speichervorgang an. Alte Projekte werden erst beim Speichern migriert.
- Open previous save öffnet den Vorgänger. Bei einem zwischenzeitlichen Speicherstand aus einem anderen Fenster wird das Speichern abgelehnt.

## 0.2.0 – 3D-Editor

- Der Editor unterstützt 3D-Projekte, Terrain, Materialien, lokale Assets, Playtest, Skriptbefehle und lineare Graphen.
- 2D-Renderer, orthografische Kamera und zugehörige Demos entfernt. Die frühere Implementierung bleibt unter v0.1.0 verfügbar.
- GLFW fordert passend zu GLSL 330 jetzt OpenGL 3.3 statt 4.3 an.
- Layer und ECS-Pools werden direkt aus ihren Containern gelesen. Skript- und Preset-Import umgehen eine GCC-13-Warnung zu Stream-Iteratoren.
- VERSION steuert CMake. Der Build deaktiviert standardmäßig das fehlende Benchmark-Verzeichnis. GitHub Actions prüft Builds und erstellt Release-Entwürfe.

## 0.1.0 – Archiv

Der ursprüngliche 2D-/3D-Quellstand entspricht Commit c945586. Der Tag wurde rückwirkend anhand der CMake-Version gesetzt.
