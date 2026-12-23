# 3D-Engine starten

Im Projektordner **Sandbox.exe** starten. Mit **New Project** einen neuen Projektordner anlegen und mit **Save Project** speichern.

Der Editor benötigt OpenGL 3.3. Falls der Grafiktreiber dies nicht bereitstellt, startet die Windows-Software-Vorschau. Sie zeigt die 3D- und Physik-Demo. Die vollständigen Editorwerkzeuge stehen im OpenGL-Editor zur Verfügung.

## Vorführung

1. **Toolbox** öffnen und ein Terrain oder einen Würfel in den Viewport ziehen.
2. Im Outliner auswählen und in **Details** Transform, Farbe oder Material bearbeiten.
3. Ein Skript anhängen. Im **Script Editor** ein Beispiel anwenden oder im **Blueprints**-Reiter Knoten bearbeiten.
4. **Playtest** starten und stoppen. Über die Viewport-Leiste lassen sich Desktop-, Tablet- und Telefonformate wählen.
5. Unter **Physics** in der Demo die Simulation mit Play und Pause zeigen.

Weitere Schritte stehen in [WORLD_TOOLS.md](WORLD_TOOLS.md).

## Build

In PowerShell `./build.ps1` ausführen. Benötigt werden CMake, Git und ein C++20-Compiler. Der Build führt die Tests aus und aktualisiert die EXE im Projektordner.
