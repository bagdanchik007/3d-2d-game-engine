# Mitwirken

1. Vor dem Bearbeiten `git status -sb`, `git fetch origin --tags` und `git log -5 --oneline` prüfen. Änderungen auf develop oder einem feature/*- bzw. fix/*-Branch vorbereiten. master nur über einen freigegebenen Pull Request ändern.
2. Pro Arbeitspaket die betroffenen Tests und die [Build-Anleitung](docs/BUILD.md) ausführen. Neue Tests in GameEngine/Tests/CMakeLists.txt registrieren. Quelltext mit vier Leerzeichen einrücken. Vendor-Code getrennt halten.
3. Dokumentation und CHANGELOG.md aktualisieren. Nur geprüfte Dateien stagen. `git diff --cached --check` und `git diff --cached` prüfen. Keine Zugangsdaten, privaten Projekte, Builds oder lokalen Benutzerpfade veröffentlichen. Große Binärassets vor dem Hinzufügen auf Lizenzen und LFS-Bedarf prüfen.
4. Conventional Commits verwenden, etwa `fix(editor): preserve empty scripts when loading projects`. Zulässige Typen sind feat, fix, refactor, perf, test, docs, build, chore und ci. Nach dem Push die Remote-SHA und GitHub Actions prüfen.
5. Für Meilensteine einen Pull Request von develop nach master öffnen. Die drei Checks quality, build (ubuntu-24.04) und build (windows-2022) müssen erfolgreich sein. Keine Force-Pushes oder Änderungen bestehender Tags.

## Release

Mit tools/version.py die Zielversion auf dem Entwicklungsbranch vorbereiten und docs/notes/vX.Y.Z.md anlegen. Erst nach Freigabe und Integration den geprüften Merge-Commit anhand seiner SHA auswählen. VERSION am Zielcommit prüfen und den annotierten Tag mit `git tag -a vX.Y.Z MERGE_SHA -m "Release vX.Y.Z"` erstellen. Nur diesen Tag mit `git push origin refs/tags/vX.Y.Z` übertragen.

Im erzeugten Entwurf die Pakete entpacken, Prüfsummen vergleichen, Editor starten, das Cube-Beispiel öffnen, eine Kopie speichern und erneut laden. Playtest starten und stoppen. Ergebnisse und bekannte Einschränkungen in den Release-Text übernehmen. Nur geprüfte Pakete freigeben. Bei Fehlern den Entwurf zurückhalten und Korrekturen unter neuer Version vorbereiten.
