# Visuelle Skripte

**Experimentell** ist der lineare Blueprint Graph in Sandbox/src/BlueprintEditor.h. Objekt auswählen, + Rotate hinzufügen, die Y-Achse und 45 Grad pro Sekunde einstellen. Earlier und Later ändern die Reihenfolge. Apply Graph übernimmt die Befehle. Mit Save Project speichern und im Playtest prüfen.

**Getestet** ist die Übersetzung der unterstützten Verse-Teilmenge für Move, Rotate und Pulse in Verhaltensbefehle und zurück. Die Tests stehen in GameEngine/Tests/src/BehaviorScriptTests.cpp. Die Oberfläche selbst ist nicht Bestandteil der Catch2-Tests.

Freie Verbindungen, verzweigte Abläufe und eine vollständige Verse-Laufzeit sind nicht implementiert. Unreal-Blueprint-Dateien lassen sich nicht importieren.
