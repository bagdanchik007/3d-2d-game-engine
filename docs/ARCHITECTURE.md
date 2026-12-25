# Architektur

**Implementiert** sind drei CMake-Ziele. Engine ist eine statische Bibliothek. Sandbox enthält den Editor und weitere Demos. EngineTests verknüpft Engine mit Catch2 und verwendet für Anwendungstests ein NullWindow.

## Ablauf

- Sandbox/src/main.cpp bestimmt das Asset-Verzeichnis und registriert EditorLayer und das ImGui-Overlay. Die Anwendung verwaltet die Layer über unique_ptr. Die Rückgabewerte der Push-Methoden sind nicht besitzende Zeiger und gelten nur, solange der Layer existiert.
- Scene hält die ECS-Registry. Eine View prüft alle angeforderten Pools und durchläuft den kleinsten. Fehlt ein Pool, bleibt die Ergebnismenge leer.
- ProjectWorkspace verarbeitet die Editor-Eingaben. Engine::ProjectStore verwaltet eine Projektsitzung ohne ImGui-Abhängigkeit. Es lädt in eine temporäre Szene und ersetzt die aktive Szene erst nach erfolgreichem Lesen der Skripte. Beim Speichern veröffentlicht eine Umbenennung das neue Manifest, sobald die Dateien der Revision geschlossen sind. Eine Prüfung der zuletzt geöffneten Revision erkennt veraltete Sitzungen. Eine exklusive Betriebssystemsperre auf .save.lock umfasst diese Prüfung und die Veröffentlichung. Neue Projekte entstehen zuerst in einem temporären Nachbarverzeichnis. Erst nach dem ersten erfolgreichen Speichern wird der Zielordner sichtbar. SceneSerializer schreibt Komponenten als YAML. Beim Playtest arbeitet der Editor auf einer Szenenkopie.
- Engine/src/Platform kapselt GLFW und OpenGL. Der Editor präsentiert das gerenderte Bild im Viewport.

**Getestet** sind die Kernlogik und ausgewählte Datenpfade in GameEngine/Tests. GPU-Ausgabe, Eingaben und Audiowiedergabe benötigen zusätzliche manuelle Tests.
