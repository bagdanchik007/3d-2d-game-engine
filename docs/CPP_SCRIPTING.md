# C++ und Objektverhalten

**Geplant** ist eine native C++-Schnittstelle für Projektcode mit Lebenszyklus und definierten Besitzregeln. Der Editor kompiliert und lädt derzeit keine fremden C++-Module.

**Implementiert und getestet** ist ein Befehlsinterpreter in Engine/src/Scene/BehaviorScript.cpp. CompileBehavior prüft die Argumente vor der Übernahme. UpdateBehavior verwendet die Zeitdifferenz für Bewegung und Drehung sowie die Anfangsskalierung für Pulse.

```text
move 1 0 0
rotate 0 1 0 45
pulse 0.15 1
```

Der Block verschiebt das Objekt pro Sekunde um eine Einheit entlang X, dreht es um 45 Grad um Y und verändert die Größe einmal pro Sekunde. Im Editor mit Apply übernehmen und das Projekt speichern. Bei Anchored entfällt die skriptgesteuerte Transformation.
