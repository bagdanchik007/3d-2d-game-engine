# Editor und Content Browser

## Oberfläche

- **File / View / Tools** enthalten Projektaktionen, Ansichtsoptionen und Werkzeuge.
- Die Hauptleiste bietet Projektaktionen, Demo-Modi, **Add Cube** und **Run Scripts**.
- Über der **Level Viewport** stehen **Select**, **Move**, **Rotate** und **Scale**. Ein Objekt im Outliner auswählen, Werkzeug und Achse wählen und mit der linken Maustaste im Viewport ziehen. Die Kamera lässt sich mit rechter Maustaste und WASD bewegen.
- **Outliner** zeigt die Szenenhierarchie. **Details** bearbeitet das ausgewählte Objekt.
- Die Inhalts-Schublade enthält Content Browser, Script Editor, Blueprints, Console und Profiler. **Expand** vergrößert sie. Ein aktiver Reiter klappt sie ein.

## Assets

Ein Projekt mit **New Project** erstellen. Im **Content Browser** lassen sich Projektordner öffnen und Dateien auswählen. **Import File** kopiert eine Datei anhand ihres vollständigen Pfads in den Projektordner `Assets`. Vorhandene Dateien werden nicht überschrieben.

OBJ-Dateien können mit **Add Mesh to Level** als Objekt eingesetzt werden. Der Szenenpfad wird beim Speichern relativ zum Projekt gespeichert. OBJ-Materialien und Texturen werden für die Darstellung noch nicht automatisch zugewiesen. Bei PNG/JPEG zeigt die Auswahl die Bildabmessungen. Textdateien lassen sich im Detailbereich ansehen.

## Blueprints

Ein Objekt auswählen, in Details **Attach Script** und anschließend **Blueprint** wählen. Über **+ Move**, **+ Rotate** und **+ Pulse** Knoten ergänzen. Ein Knoten lässt sich auswählen und seine Werte lassen sich darunter bearbeiten. **Earlier** und **Later** ändern die Ausführungsreihenfolge. **Apply Graph** übernimmt den Graphen. **Save Project** speichert ihn mit der Szene.

Der Graph unterstützt eine lineare Ausführung der drei Transformationsknoten. Er ist ein eigener Editor der Engine und lädt keine Unreal-Blueprint-Dateien.

## Verse-Skripting

Im **Script Editor** lädt **Verse Example** ein Beispiel für den unterstützten Syntaxumfang. Text bearbeiten, **Apply** drücken und anschließend **Save Project** wählen. **Run Scripts** startet die übernommenen Skripte. **Stop Scripts** stellt die ursprünglichen Transformationen wieder her.

Der Compiler unterstützt die gezeigte `OnBegin`-Schleife mit `Sleep(0.0)` und den Engine-Funktionen `Move`, `Rotate` und `Pulse`. Die Funktionen verwenden Bewegung pro Sekunde, Drehung in Grad pro Sekunde und relative Skalierung mit Frequenz in Hz. Der Compiler unterstützt keine vollständigen Verse-Programme oder UEFN-Laufzeit. Blueprints und Script Editor bearbeiten dieselben gespeicherten Befehle.
