# Catmull-Rom ribbon (C++ / OpenGL)

This is my submission for the spline extrusion assignment. It reads a list of
points, runs a Catmull-Rom spline through them and builds a flat strip (ribbon)
of the given width along the curve. The strip gets whatever texture you pass in
and is drawn with OpenGL 3.3.

![Reference-style wireframe](screenshots/reference_wireframe.png)
![Road texture on the reference curve](screenshots/reference_road.png)

## Running it

Build it first (see [Building](#building)). On Windows you can then just
double-click `run_example.bat`, which opens the window with the assignment's
points file and the road texture.

For other inputs, run the exe from a terminal in this folder, for example:

```
build\Release\spline_ribbon.exe data\points.txt data\uv_grid.jpg 1.0
```

On Windows the C++ runtime is linked in statically, so the built exe runs on
another PC without installing anything, it just needs a graphics driver that
supports OpenGL 3.3.

## Usage

```
spline_ribbon <points.txt> <texture.png|jpg> <width> [options]
```

- points.txt: one point per line as `x,y`. `x y`, `x;y` and tabs work too. A
  third value (z) is allowed but ignored. Blank lines and `#` comments are skipped.
- texture: PNG or JPEG, repeated along the strip.
- width: width of the strip, in the same units as the points.

With the points file that came with the assignment:

```
spline_ribbon data/points.txt data/road.png 0.6
```

![Assignment points with road texture](screenshots/points_road.png)

Options (all optional):

```
--subdiv N              slices per span between two points (default 8)
--uniform               uniform Catmull-Rom (alpha 0)
--centripetal           centripetal Catmull-Rom (alpha 0.5), the default
--chordal               chordal Catmull-Rom (alpha 1)
--alpha A               any alpha between 0 and 1
--no-trim               don't trim folds in tight bends (more on this below)
--size WxH              window / screenshot size, default 1280x720
--no-texture  --no-wireframe  --no-spline  --no-points    hide that layer
--screenshot out.png    render one frame offscreen, save it as PNG and quit
--export-obj out.obj    also save the mesh as a Wavefront OBJ (opens in Blender)
```

Controls once the window is open:

```
mouse drag / wheel    pan / zoom (zooms towards the cursor)
+ / -                 width up / down
] / [                 more / fewer slices per span
1 2 3                 uniform / centripetal / chordal
T W S P               toggle texture / wireframe / spline / points
G                     toggle fold trimming
F                     fit view
F12                   save a screenshot
E                     export ribbon.obj
Esc                   quit
```

The window title shows the current width, slice count, spline type and
triangle count.

## Building

You need CMake 3.24 or newer and a C++17 compiler. GLFW is the only dependency.
If CMake finds it installed it uses that, otherwise it downloads GLFW 3.4 during
configure, so the first build needs internet. stb_image and stb_image_write are
already in `third_party/`.

Windows (Visual Studio 2022):

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
build\Release\spline_ribbon.exe data\points.txt data\road.png 0.6
```

You can also open `build/SplineRibbon.sln` and hit F5, the debugger is already
set up to run it with the sample inputs.

Linux / macOS:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/spline_ribbon data/points.txt data/road.png 0.6
```

On Linux GLFW also needs the usual X11/Wayland dev packages.

## How it works

### The spline

Catmull-Rom passes through every control point, which is why it fits this
problem. For a span from P1 to P2, the neighbours P0 and P3 decide which
direction the curve leaves and arrives in. A few details:

Centripetal instead of uniform. I used centripetal (alpha = 0.5), where the
knot spacing between two points is `|Pi+1 - Pi|^alpha`. Plain uniform
Catmull-Rom (alpha = 0) can overshoot and even loop when the points are
unevenly spaced, and the assignment's points are pretty uneven. Centripetal is
proven not to form cusps or loops inside a span. Press 1 and 2 in the viewer to
compare them.

End points. The first and last spans have no outer neighbour, so I make a
"ghost" point by reflecting the second point through the first (and the
second-to-last through the last). Without it the curve would skip the first and
last span.

Evaluation uses the Barry-Goldman form (three rounds of linear blending). The
tangent is the exact derivative, computed in the same pass, rather than a finite
difference approximation.

### Building the strip

Every sample on the curve becomes a slice of three vertices: left edge, centre
and right edge. The edges are pushed out by width/2 along the normal (the
tangent rotated 90 degrees). Neighbouring slices are joined by two quads, split
into two triangles each. That's where the wireframe pattern from the reference
image comes from.

For texture coordinates, u goes across the strip (0 on the left, 0.5 in the
middle, 1 on the right) and v is the distance travelled along the curve divided
by the width. So one copy of the texture always covers a width x width square
and doesn't get stretched where the samples are closer together or further
apart. `screenshots/points_uvgrid.png` shows this with a checker texture.

### Tight bends

If the curve bends more sharply than half the width, the inner edge ends up
going backwards and the strip folds over itself. The given points have two
bends like that, at (2,3) and (5,1). My fix: when an edge vertex would move
against the direction of travel, keep it where it was until the edge starts
moving forward again. The inside corner then closes to a point instead of
overlapping.

You can compare with `--no-trim` or the G key. These two are at width 1.2, look
at the inside of the bend at (2,3):

| Without trimming | With trimming |
| --- | --- |
| ![](screenshots/points_uvgrid_notrim.png) | ![](screenshots/points_uvgrid.png) |

### Rendering

Nothing fancy: OpenGL 3.3 core and one small shader that either samples the
texture or outputs a flat colour. The textured strip is drawn first, then the
same mesh as a wireframe (`glPolygonMode(GL_LINE)`), then the centre line and
the control points. The first point is yellow like in the reference. The camera
is a top-down orthographic one since the input is 2D. Screenshots are rendered
into a 4x multisampled framebuffer, so they also work without a visible window.

## Files

```
run_example.bat         runs the built exe on the sample inputs
src/
  main.cpp              command line parsing
  App.*                 window, input, render loop, screenshots
  CatmullRomSpline.*    spline evaluation and sampling
  RibbonMesh.*          strip mesh, UVs, fold trimming, OBJ export
  PointLoader.*         reads the points file, errors include the line number
  GpuResources.*        RAII wrappers for the shader program, texture, mesh buffers
  Camera2D.h            orthographic pan / zoom camera
  VecMath.h             Vec2 and the orthographic matrix
  GLApi.*               loader for the ~55 OpenGL functions used
third_party/stb/        stb_image, stb_image_write (public domain)
data/                   sample points and textures
tools/make_textures.py  regenerates the sample textures (needs Pillow)
```

## Limitations

- It's all 2D: the strip sits in the XY plane and z is read but ignored. A real
  3D curve would need a twist-free frame (parallel transport) instead of just
  rotating the tangent 90 degrees.
- Fold trimming fixes the shape on the inside of a bend, but the texture gets
  squashed there. For very wide strips on very sharp turns, more slices (`]`)
  make the corner cleaner.
- The ends are cut straight across, perpendicular to the curve, same as in the
  reference.
