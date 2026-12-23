# Changelog

## 0.2.0 – in Entwicklung

- Der Editor unterstützt 3D-Projekte, Terrain, Materialien, lokale Assets, Playtest, Skriptbefehle und lineare Graphen.
- 2D-Renderer, orthografische Kamera und zugehörige Demos entfernt. Die frühere Implementierung bleibt unter v0.1.0 verfügbar.
- GLFW fordert passend zu GLSL 330 jetzt OpenGL 3.3 statt 4.3 an.
- Layer und ECS-Pools werden direkt aus ihren Containern gelesen. Skript- und Preset-Import umgehen eine GCC-13-Warnung zu Stream-Iteratoren.
- VERSION steuert CMake. Der Build deaktiviert standardmäßig das fehlende Benchmark-Verzeichnis. GitHub Actions prüft Builds und erstellt Release-Entwürfe.

## 0.1.0 – Archiv

Der ursprüngliche 2D-/3D-Quellstand entspricht Commit c945586. Der Tag wurde rückwirkend anhand der CMake-Version gesetzt.
