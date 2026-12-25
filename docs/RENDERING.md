# Rendering

**Implementiert** ist der OpenGL-3.3-Pfad mit GLFW, perspektivischer Kamera und GLSL-Shadern in GameEngine/Sandbox/assets/shaders. Der Viewport verwendet ein Framebuffer-Farbziel. Lit.vert und Lit.frag verarbeiten Meshes, Materialfarbe, Texturen und ein Punktlicht. Der Content Browser übernimmt OBJ, PNG und JPEG.

Für die Auswahl behält jedes Mesh Positionen und Indizes zusätzlich im Arbeitsspeicher. Ein Klick erzeugt ein Segment zwischen den Clipping-Ebenen der Kamera und prüft Dreiecke in Weltkoordinaten. Das berücksichtigt Parent-Transformationen und Skalierung. Bei sehr großen Szenen steigt die Auswahlzeit mit der Dreieckszahl.

**Getestet** sind CPU-seitiges Mesh-Laden und die Geometrie des 17 × 17 großen Terrain-Höhenfelds. Für einen visuellen Test eine Textur zuweisen und das Licht verschieben. Danach das Terrain anheben und auf sichtbare Geometrieänderungen prüfen.

**Experimentell** ist die separate Windows-GDI-Demo über --software. Sie bietet weniger Funktionen als der OpenGL-Editor. PBR und mehrere gleichzeitig ausgewertete Punktlichter sind geplant.
