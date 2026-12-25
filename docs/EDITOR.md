# Editor

## Projektformat 2 ab Version 0.3.0

- Strg+N erstellt ein Projekt in einem neuen Ordner. Strg+O akzeptiert den Ordner oder Project.engineproj. Unter Projects bleiben eigene Projekte lokal.
- Strg+S schreibt Szene und Skripte unter Saves/<ID>/Scenes/Main.scene.yaml und Saves/<ID>/Scripts. In Project.engineproj steht die aktive ID in Zeile zwei und die vorherige in Zeile drei. Externe Skriptänderungen vor dem Speichern durch erneutes Öffnen laden.
- Ein Projekt aus 0.2.0 bleibt beim Öffnen unverändert. Erst Speichern stellt das Manifest auf Format 2 um. Eine Kopie anlegen, falls das Projekt weiterhin in 0.2.0 geöffnet werden soll. Die bisherigen Scenes- und Scripts-Ordner bleiben erhalten.
- Zum Wiederherstellen Strg+O drücken, **Open previous save** aktivieren und das Projekt öffnen. Nach Prüfung mit Strg+S einen neuen Stand anlegen. Das funktioniert auch bei defekter aktueller Szene, solange das Manifest lesbar ist.
- Assets und Editor-Einstellungen werden gemeinsam genutzt. Alte und unvollständige Speicherordner werden nicht automatisch gelöscht. Für ein vollständiges Backup den gesamten Projektordner kopieren. Eine exklusive Dateisperre schützt den Speichervorgang. Bei einem Konflikt bleibt die Szene im Editor erhalten. Vor dem erneuten Öffnen eigene Änderungen sichern. Die Datei .save.lock darf bestehen bleiben. Skripte dürfen bis zu 8191 Bytes enthalten.

## Projektkopien

**File → Save Project As** oder Strg+Umschalt+S speichert die aktuelle Szene in einem neuen Ordner außerhalb des Projekts. Danach arbeitest du direkt in der Kopie. Sie enthält angewendete Skripte, Assets, Plugins und EditorTabs.json. Nicht angewendete Skriptentwürfe und frühere Speicherstände gehören nicht zur Kopie. Verknüpfungen in den Asset-Ordnern werden abgelehnt. Bei einem Konflikt mit einer anderen Sitzung so die eigene Arbeit sichern.

Strg+O zeigt unter **Recent projects** bis zu acht Pfade. Der lokale Verlauf liegt in .engine-lab/recent.txt unter LOCALAPPDATA auf Windows beziehungsweise HOME auf Linux.

## Objekte auswählen

Im Modus **Select** direkt auf den Würfel, das Terrain oder ein importiertes OBJ klicken. Die Auswahl folgt dem ersten getroffenen Dreieck vor der Kamera und wird im Outliner und im Details-Panel angezeigt. Ein Klick auf freien Hintergrund hebt die Auswahl auf. Für Objekte ohne sichtbare Geometrie den Outliner verwenden.

## Achsengriffe und Kamera

Nach der Auswahl den Mauszeiger über die Szene bewegen und F drücken. Die Kamera blickt auf den Ursprung des ausgewählten Objekts. Für Move, Rotate oder Scale den roten X-, grünen Y- oder blauen Z-Griff ziehen. Bei einer zur Kamera ausgerichteten Achse kann der Griff verdeckt sein. Dann die Achse oben auswählen und im Viewport ziehen.

## Transformationen rückgängig machen

Im 3D-Editor nimmt Strg+Z eine Transformation zurück. Strg+Y und Strg+Umschalt+Z wiederholen sie. Das Menü Edit bietet dieselben Aktionen. Position, Drehung und Skalierung aus Details, Snap und dem Viewport teilen sich 128 Schritte. Ein Ziehen zählt als ein Schritt. Vor dem Rückgängigmachen gesperrte Objekte wieder entsperren.

Projektwechsel und Szenenwechsel leeren den Verlauf. Er enthält keine Änderungen an Skripten, Materialien, Terrain oder der Objekthierarchie. In der Physikdemo sind die Transformationswerkzeuge deaktiviert. Während der Simulation und bei Texteingabe bleiben die globalen Tastenkürzel aus.

## Kurzer Funktionstest

1. Examples/Cube in einen eigenen Ordner unter Projects kopieren und diese Kopie öffnen.
2. Im Outliner den Würfel auswählen, in Details die Farbe ändern und speichern.
3. Über Toolbox ein Terrain hinzufügen. Im Terrain-Tab mit Raise eine Erhebung erzeugen. Speichern und erneut öffnen.
4. Im Playtest die Seitenverhältnisse für Tablet und Telefon prüfen. Stop stellt die Bearbeitungsszene wieder her.

Die Vorschau ändert das Seitenverhältnis. Hardware, Sensoren und Leistung eines Mobilgeräts werden nicht simuliert. Weitere Bedienelemente erklärt der [Werkzeugführer](../WORLD_TOOLS.md).
