# CS26B Paint Project

**Name:**

**Roll Number:**

**Deadline:** 16 December 2026

---

## About

Build your own paint application in C++. The helper files open a window, show your
`Picture`, and read the mouse and keyboard. Everything else is up to you.
Read `manual/manual.pdf` for the full project description.

## Files

| File | What it is |
|------|------------|
| `picture.h` | The `Picture` struct and the list of functions you must implement. You may change and extend it. |
| `helper.h`, `helper.cpp` | Helper functions for the window, mouse, keyboard and time. **Do not change these.** |
| `paint.cpp` | A small example `main()` that shows how the helpers work. Start your project here. |

## 1. Install raylib (once)

**Windows**
1. Download the raylib installer from https://www.raylib.com (click *Download*; if a donation box appears you can skip it).
2. Run it and keep the default folder `C:\raylib`. It also installs a `g++` compiler (w64devkit).

**macOS**
1. Install Homebrew from https://brew.sh if you do not have it.
2. Run: `brew install raylib`

**Linux**
- Fedora: `sudo dnf install raylib-devel`
- Arch: `sudo pacman -S raylib`
- Ubuntu / Debian / WSL (build from source):
  ```
  sudo apt install build-essential git libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
  git clone --depth 1 https://github.com/raysan5/raylib.git
  cd raylib/src
  make PLATFORM=PLATFORM_DESKTOP
  sudo make install
  ```

## 2. Compile and run

**Windows**: open `C:\raylib\w64devkit\w64devkit.exe`, `cd` into your project folder, then:
```
g++ paint.cpp picture.cpp helper.cpp -o paint_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
./paint_app.exe
```

**macOS**: open Terminal, `cd` into your project folder, then:
```
g++ -std=c++17 paint.cpp picture.cpp helper.cpp -o paint_app -I$(brew --prefix)/include -L$(brew --prefix)/lib -lraylib
./paint_app
```

**Linux**: open a terminal, `cd` into your project folder, then:
```
g++ -std=c++17 paint.cpp picture.cpp helper.cpp -o paint_app -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./paint_app
```

If you add your own `.cpp` files, add them to the command, e.g. `g++ paint.cpp helper.cpp shapes.cpp ...`

## Helper functions at a glance

```cpp
bool display(Picture& img, int fps);   // show img; returns false when the window is closed
void close_display();                  // close the window yourself

Position get_mouse_pos();              // mouse .x and .y
bool is_mouse_left_down();             // held   (every frame)
bool is_mouse_left_pressed();          // clicked (once)
bool is_mouse_right_down();
bool is_mouse_right_pressed();

bool is_key_down(int key);             // held   (every frame), e.g. is_key_down('A')
bool is_key_pressed(int key);          // pressed (once),      e.g. is_key_pressed(257) for Enter

double get_time();                     // seconds since the window opened
```
The key code table is at the bottom of `helper.h` and at the end of the manual.

## Tips

- `img.pic[y][x][c]`: **row first, then column**. `(0,0)` is the **top-left** corner. `c` is 0 = red, 1 = green, 2 = blue (0–255).
- Keep your `Picture` variables **global** and pass them to functions **by reference** (`Picture& img`). A picture is about 3 MB.
- Always check that `x` and `y` are inside `0..W-1` and `0..H-1` before writing a pixel. The mouse can be outside the picture.
- Use `is_key_pressed` / `is_mouse_left_pressed` when something should happen **once** per press, and `..._down` when it should keep happening while held.
- Do not use `std::cin` inside the `display` loop. The window freezes while it waits.
- Esc does **not** close the window, so you can use it in your program.
- Test images must be **24-bit `.bmp`** files. To convert an image, use MS Paint *Save as > BMP picture > 24-bit Bitmap*, or GIMP *Export As > .bmp > 24 bits*.

## Common problems

| Problem | Fix |
|---------|-----|
| `raylib.h: No such file or directory` | raylib is not installed, or the `-I`/`-L` paths in the command are wrong. |
| `undefined reference to display(...)` | You forgot `helper.cpp` (or one of your files) in the `g++` command. |
| Program crashes at start | A `Picture` declared inside a function, or passed without `&`. Make it global. |
| Program crashes when clicking near the edge | You are writing outside the picture. Check bounds. |
| One key press does the action many times | Use `is_key_pressed` instead of `is_key_down`. |
| Image is upside-down / slanted / wrong colours | BMP rows are stored bottom-up, rows are padded to a multiple of 4 bytes, and pixels are stored as B, G, R. |

## Submission

Put your roll number in a comment at the very top of **every** file you write (e.g. `// Roll number: 26XXXXX`).
Leave the helper files unchanged; they do not need it. Keep all your source files (`.cpp`/`.h`, including the helper files) and any `.bmp` images you use
in a Git repository and push it to GitHub. **Submit the link to your repository** before the deadline.
Make sure the repository is accessible to the course staff. Do not commit `.exe` or other compiled files.

**Commit frequently.** Your commit history is used to see how your project progressed, and
**regular, meaningful commits carry marks**. A project pushed in one or two commits at the end
will lose these marks.

---

## My Project (fill this in)

**How to use my program (controls):**
- Hold the left mouse button to paint.
- `R`, `1`, `S`, `3`, `L`, `A`: choose blue, red, white, or random in the terminal, then drag to draw a rectangle, circle, diamond, triangle, line, or arc.
- `C`: drag to crop; cropping does not use a color.
- `T`: stretch the picture to 800 x 600.
- `X`: enter the color (`1` blue, `2` red, `3` white, `4` random), text, and size in the terminal. Then drag on the image; the text is placed where you release the mouse.
- `[` or `]`: scale the picture down or up.
- `I`: import a BMP by entering its file name or full path in the terminal.
- The program loads `input2.bmp` at startup when it is available; otherwise it creates a blank canvas.
- `B`: choose the brush tool.
- `V`: save the current picture as `output.bmp`.
- `Q`: quit.

**Features that work:**

- Load `input2.bmp` at startup, or create a blank canvas if the file is unavailable; import other BMP files with `I`.
- Draw rectangles, circles, diamonds, triangles, lines, and arcs with terminal-selected colors.
- Crop the image by dragging over the area to keep.
- Add text with terminal prompts for color, content, and size, then choose its position by mouse drag.
- Apply grayscale, red, tint, border, frame, and mirror effects.
- Stretch or scale the image and save as `output.bmp`.

**Extra features (bonus):**

- Terminal text and drawing color selection, including a random-color option.
- Image tint, grayscale, red-only, mirror, border, and frame effects.
- Creates a blank canvas automatically when `input2.bmp` cannot be loaded.

**Known problems / things that do not work:**

- Text supports letters and digits only; lowercase letters display as uppercase, and punctuation is not rendered.
- Text input supports up to 99 characters.
- Console input for text, tint, border thickness, resizing, and scaling pauses window interaction while waiting for input.
