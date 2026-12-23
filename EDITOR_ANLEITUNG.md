# Editor bedienen

## Projekt erstellen

1. Im Ordner `C:\Bewerbungsprojekte\3d-2d-game-engine` die `Sandbox.exe` starten.
2. **New Project** wählen und den vollständigen Pfad zu einem neuen Ordner eingeben, etwa `C:\Bewerbungsprojekte\MeinSpiel`.
3. **Create** erstellt den Projektordner mit einer Szene und einem Würfel.
4. Mit **Add Cube** weitere Objekte hinzufügen. Ein Objekt links auswählen und im **Inspector** Name, Position, Rotation, Größe und Farbe ändern.
5. **Save Project** speichert die Szene. **Open Project** öffnet später den Ordner wieder. Strg+N, Strg+O und Strg+S öffnen die entsprechenden Aktionen.

## Objektskripte

1. Ein Objekt auswählen und im Inspector **Attach Script** drücken.
2. Im Tab **Scripts** den Text bearbeiten. **Expand** vergrößert den Bereich. **Example** lädt ein Beispiel.
3. **Apply** prüft und übernimmt den Text. **Save Project** speichert ihn auf der Festplatte.
4. **Run Scripts** startet alle übernommenen Skripte. **Stop Scripts** stellt die vorherigen Transformationen wieder her.

Die einfache Skriptsprache unterstützt eine Anweisung pro Zeile.

```text
# Bewegung pro Sekunde
move 0.5 0 0
# Achse und Grad pro Sekunde
rotate 0 1 0 45
# Relative Größenänderung und Frequenz in Hz
pulse 0.15 1
```

Kommentare beginnen mit `#`. Die Sprache steuert Transformationen. Physikkörper aus der Physics-Demo können keine Transformationsskripte ausführen.

## Dateien

Ein Projekt enthält `Project.engineproj`, `Scenes/Main.scene.yaml`, den Ordner `Assets` und je angehängtem Skript eine Datei in `Scripts` mit der Objekt-ID als Namen. Beim Öffnen werden vorhandene Skriptdateien eingelesen. Beim Speichern überschreibt der Editor diese Dateien mit dem übernommenen Text. Nach externen Änderungen das Projekt erneut öffnen, bevor gespeichert wird.

Beim Wechsel oder Schließen eines Projekts gehen nicht gespeicherte Änderungen verloren. Die Projektfunktionen stehen im OpenGL-Editor zur Verfügung. Die Windows-Software-Vorschau dient weiterhin der Demo auf Rechnern ohne ausreichende OpenGL-Unterstützung.
