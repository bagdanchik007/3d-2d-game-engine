# Build und Tests

Im Repository-Stamm mit CMake ab 3.24, Ninja, Git und einem C++20-Compiler arbeiten. Der erste Build lädt spdlog, GLFW, Catch2, yaml-cpp und ImGui per FetchContent. VERSION im Stamm liefert die CMake-Version. Die nicht mitgelieferten Benchmarks bleiben deaktiviert.

Unter Windows mit MSYS2 UCRT64 die Pakete mingw-w64-ucrt-x86_64-{gcc,cmake,ninja} installieren. In PowerShell führt `./build.ps1` die folgenden Schritte aus und kopiert Sandbox.exe in den Stamm. Dafür vorher den Editor schließen. Unter Ubuntu 24.04 zusätzlich build-essential, ninja-build, xorg-dev und libgl1-mesa-dev installieren.

```sh
cmake -S GameEngine -B build/portfolio -G Ninja -DCMAKE_BUILD_TYPE=Release -DENGINE_BUILD_BENCHMARKS=OFF -DENGINE_WARNINGS_AS_ERRORS=ON
cmake --build build/portfolio --parallel 3
ctest --test-dir build/portfolio --output-on-failure --no-tests=error
```

Der Editor liegt in build/portfolio/bin neben assets. Unter Linux mit einer grafischen Sitzung und OpenGL 3.3 über `./build/portfolio/bin/Sandbox` starten. Ein bestandener Headless-Test bestätigt keine GPU-Kompatibilität.

## Grafischer Starttest

Mit `Sandbox.exe --smoke-test` oder `./Sandbox --smoke-test` startet der echte Editor. Nach fünf Frames prüft ein Overlay die ImGui-Geometrie und den OpenGL-Fehlerstatus und schließt die Anwendung. Auf Ubuntu testet die CI das entpackte ZIP mit Xvfb und Mesa. Das prüft den Programmstart, die Bildqualität muss visuell beurteilt werden.

## Versionsverwaltung

Nach `git fetch origin --tags` bereitet `python tools/version.py minor` die nächste Minor-Version vor. Auch major und patch stehen zur Wahl. Das Skript setzt nachgeordnete Felder zurück und lehnt bereits erreichte Versionen ab. Die Prüfung `python tools/version.py --tag v0.2.0` vergleicht den vorgesehenen Tag mit VERSION.

GitHub Actions kompiliert Release-Builds auf Windows und Linux, führt Catch2, cppcheck und git diff --check aus und archiviert Editor, Assets, Beispiel, Dokumentation und JUnit-Ergebnisse. Ein Tag auf einem in master enthaltenen Commit erzeugt nach erfolgreichen Checks einen Entwurf mit Prüfsummen. Dafür muss docs/notes/vX.Y.Z.md existieren. Erst nach manueller Startprüfung beider Pakete veröffentlichen.

Die drei Regressionstests in `python tools/test_version.py` verwenden ausschließlich temporäre Testdaten. Die CI prüft die Einrückung geänderter Zeilen auf Tabulatoren, überflüssige Leerzeichen am Zeilenende und leere Abschlusszeilen.
Die offiziellen Checkout- und Artefakt-Actions sind auf konkrete Commits festgelegt. SHA256SUMS im Verzeichnis der heruntergeladenen ZIPs mit sha256sum --check SHA256SUMS prüfen.
