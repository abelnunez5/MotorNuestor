# MotorNuestor

A custom 3D game engine and editor built in **C++** and **OpenGL** for the Game Engines course (CITM/UPC). **MotorNuestor** keeps the core engine logic separated from the editor interface. Since version 0.2 the engine no longer depends on FBX files at runtime: every asset is imported once into our own binary formats inside `Library/`, resources are shared and reference counted, and the renderer uses AABBs, frustum culling and an octree.

* **GitHub Repository:** [abelnunez5/MotorNuestor](https://github.com/abelnunez5/MotorNuestor)

## Team Members & GitHub Profiles

* **Abel Núñez:** [abelnunez5](https://github.com/abelnunez5)
* **Pol Cuenca:** [Lexmaoo](https://github.com/Lexmaoo)
* **Andrea Vélez:** [veawenn](https://github.com/veawenn)

## How to Use

### Camera & Navigation Controls

* **WASD Movement:** Hold **Right Click + W A S D** to move the camera like a first person shooter. **Q / E** move down / up.
* **Speed Boost:** While moving, hold **Shift** to move faster.
* **Orbit:** Hold **Alt + Left Click** and drag to orbit around the selected object.
* **Camera Rotation:** Hold **Right Click** and drag to look around.
* **Zoom:** Use the **Mouse Scroll Wheel** to zoom in and out.
* **Focus:** Press **F** to center the camera on the selected object.
* **Mouse Picking:** **Left Click** on an object in the Scene window to select it. The selected object is highlighted.

### Simulation (Toolbar)

* **Play:** Saves a snapshot of the scene and starts the game clock.
* **Pause / Resume:** Freezes and resumes the game clock.
* **Step:** Advances a single frame.
* **Stop:** Stops the simulation and restores the scene to the state it had when Play was pressed.
* **Scale slider / 1x:** Changes the speed of the game clock (0x to 4x).

### Scenes (File Menu)

* **New Scene:** Starts an empty scene (asks before discarding changes).
* **Save Scene / Save Scene As...:** Serializes the scene to a `.scene` file (JSON) inside `Assets/`. Only available while the simulation is stopped.
* **Load Scene...:** Loads a `.scene` file. Scenes can also be opened by double clicking them in the Assets window or by dropping them on the engine.

### GameObjects

* **Hierarchy:**
  * Right click a GameObject to **Create Empty Child**, **Move Up / Down**, **Move to Root** or **Delete** it.
  * Drag a GameObject onto another one to **reparent** it, or onto the empty area to move it to the root.
  * Right click the empty area, or use the **GameObject** menu, to **Create Empty** objects and primitives (Cube, Sphere, Plane, Cylinder).
* **Inspector:**
  * **Transform:** Drag or type the Position, Rotation and Scale values.
  * **Active / Static:** Enable or disable an object. Static objects are stored in the octree.
  * **Mesh:** Pick any imported mesh from the list, or drag a mesh from the Assets window onto it. Vertex and face normals can be shown.
  * **Texture:** Pick any imported texture (or None) from the list, or drag a texture from the Assets window onto it. A checker texture can be shown for debugging.
  * **Camera:** Added with **Add Component**. Field of view, near and far planes can be edited, and it can be marked as the **culling camera** used by frustum culling.

### Resources & Assets Window

* **Assets window:** Shows the `Assets/` folder as a tree. Navigate the folders, see each file with its type, how many references it has and if it is loaded in memory. Selecting a model lists its meshes.
* **Open:** Double click (or right click → Open) a file: an `.fbx` is added to the scene, a texture is applied to the selected object and its children, a `.scene` is loaded.
* **Import:** Drag and drop `.fbx`, `.png`, `.dds` or `.scene` files on the engine. Files from outside are copied into the current Assets folder and imported.
* **Delete:** Right click → Delete, or press **Delete**, to remove an asset. Its `.meta` file and every related file in `Library/` are removed too.
* **Import options:** Select an asset in the Assets window to see its options in the Inspector, then press **Apply and reimport**.
  * Textures: filtering, wrapping, flip X / flip Y.
  * Models: global scale, up axis, ignore cameras, ignore lights (applied the next time the model is added to the scene).
* **Reference counting:** **Configuration → Resources** lists every resource with its reference count and how many are in memory. A mesh or texture is loaded once, no matter how many GameObjects use it, and is freed when nothing uses it.

### Editor Windows (View Menu)

* **Scene:** Renders the 3D scene.
* **Hierarchy:** GameObject tree.
* **Inspector:** Components of the selected GameObject, or import options of the selected asset.
* **Assets:** Asset browser.
* **Console:** Log of imports, loading times and errors.
* **Configuration:** FPS graphs, window, renderer, camera, input, resources, hardware and software versions.
  * **Renderer:** Wireframe, depth test, face culling, lighting, textures, grid, **Show AABBs**, **Frustum culling**, **Show picking ray** and **Show Octree**.
* **Help menu:** Links to the documentation, bug reports and latest release, and an **About** window with the team, libraries and license.

## Extra Features

* **Live reimport:** The `Assets/` folder is checked every second. Changed files are reimported and the objects using them are updated without reloading the scene. Files deleted from outside the engine also remove their `.meta` and `Library/` files.
* **Loading time comparison:** The console shows how long a model takes to load from the original FBX and from our own format.

## Additional Comments

* **Code Architecture:** Backend modules live in `Engine/` and the ImGui interface in `Editor/`.
* **Startup:** The engine loads `Assets/Resources/Street/Street environment_V01.fbx` on launch.
* **Library:** `Library/` is not included in the build. It is created on the first launch from `Assets/` and the `.meta` files, so the first launch takes a bit longer.
* **Own formats:** `.mesh` (binary: header, vertices, indices and AABB), `.tex` (binary: header and RGBA pixels) and `.model` (JSON node tree with transforms and the UIDs of its meshes and textures). Files in `Library/` are named after the UID stored in each `.meta`.

## License

This project is licensed under the terms of the **MIT License**. See the [LICENCE](LICENCE.md) file for details. The licenses of the external libraries are in the `Licencias` folder of the release.
