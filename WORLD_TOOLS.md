# 3D-Editor

Starte `Sandbox.exe` im Projektordner. Der 2D-Modus und der 2D-Renderer wurden aus dem Projekt entfernt.

Die Hauptleiste enthält **Start**, **Modell**, **Avatar**, **UI**, **Skript** und **Plugins**. Über **+** öffnest du die Verwaltung für eigene Tabs.

## Welten bauen

1. **New Project** erstellt ein Projekt. Im **Toolbox**-Reiter lassen sich Würfel, Terrain, Licht, Avatar und UI-Labels in den Viewport ziehen oder per Klick hinzufügen.
2. Im Outliner auswählen. In **Details** Position, Rotation, Größe, Farbe und Parent bearbeiten. **Snap Position** richtet Positionen am Raster aus. **Locked** sperrt die Transformation im Editor. **Anchored** überspringt Transformationsskripte im Playtest.
3. Für Terrain den Reiter **Terrain** öffnen. Lokale X/Z-Position, Radius und Stärke wählen und **Raise**, **Lower** oder **Flatten** drücken.
4. Über **Content Browser → Import File** einen Dateipfad oder Ordnerpfad eingeben. Ein Ordner importiert unterstützte Dateien seiner obersten Ebene. Vorhandene Dateien werden übersprungen.
5. OBJ-Dateien in den Viewport ziehen, um ein Mesh zu platzieren. PNG/JPEG auf ein ausgewähltes Objekt ziehen oder **Assign to Selection** wählen, um dessen Materialtextur zu setzen. WAV-Dateien können einem Objekt zugewiesen und in Details abgespielt werden.
6. **Save Project** speichert Szene, Terrain und Komponenten. **Playtest** startet eine Kopie der Szene. **Stop Playtest** stellt die Bearbeitungsszene wieder her. Die Viewport-Leiste bietet freie Ansicht, Desktop, Tablet und Telefon.

## Skripte und Erweiterungen

**Script Editor** bietet mit **Code Help** eine farbige Vorschau und Beispiele mit Kurzreferenz. Tab vervollständigt eindeutige Befehlsnamen. **Debug → Load Debug → Step** wertet die Befehle einzeln mit einer Testsekunde aus. **Apply** übernimmt den Text, **Save Project** speichert ihn.

Im Reiter **Extensions** legt **+ Custom Tab** projektbezogene Befehle an. Danach erscheinen sie in der Hauptleiste und in Extensions. `EditorTabs.json` speichert die Einträge. Unter `Plugins` können JSON-Presets mit derselben Struktur abgelegt und über **Reload presets** geladen werden.

```json
[
  {"name":"My Terrain","action":"terrain"},
  {"name":"My Avatar","action":"avatar"}
]
```

Unterstützte Aktionen sind `cube`, `terrain`, `light`, `avatar` und `label`. Erweiterungen sind lokale Befehlspresets.

## Grenzen

- Terrain ist ein 17×17-Höhenfeld. Ein Punktlicht wird für die Szene ausgewertet.
- Avatare sind gruppierte Körperteile mit einer Drehanimation. Zubehör kann über **Parent** an einen Avatar gehängt werden.
- Audio-Vorschau und Playtest unterstützen WAV unter Windows. MP4-Dateien lassen sich importieren, werden noch nicht abgespielt.
- Der Content Browser arbeitet mit lokalen Dateien. Ein Online-Creator-Store und Echtzeit-Teams mit Zugriffsverwaltung sind noch nicht angebunden.
- Blueprints und Verse verwenden den vorhandenen begrenzten Engine-Befehlsumfang. Vollständige Unreal-/UEFN-Kompatibilität ist nicht vorhanden.
