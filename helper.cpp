// ROLLNO:BSCS26120
#include "helper.h"
#include "raylib.h"
#include <vector>

static bool g_window_open = false;   // window currently open
static bool g_window_closed = false; // window was closed: display() must not reopen it
static int g_fps = 60;
static int g_win_w = 0;
static int g_win_h = 0;
static Texture2D g_texture = {};
static int g_tex_w = 0;
static int g_tex_h = 0;
static std::vector<Color> g_pixels;

static int clamp_int(int val, int lo, int hi) {
    if (val < lo) return lo;
    if (val > hi) return hi;
    return val;
}

static void sync_texture(const Picture& img) {
    int w = clamp_int(img.W, 1, 1000);
    int h = clamp_int(img.H, 1, 1000);

    g_pixels.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
    int y = 0;
    while (y < h) {
        int x = 0;
        while (x < w) {
            unsigned char r = img.pic[y][x][0];
            unsigned char g = img.pic[y][x][1];
            unsigned char b = img.pic[y][x][2];
            g_pixels[y * w + x] = Color{ r, g, b, 255 };
            x++;
        }
        y++;
    }

    // Same size as last frame: just upload the new pixels.
    if (g_texture.id != 0 && w == g_tex_w && h == g_tex_h) {
        UpdateTexture(g_texture, g_pixels.data());
        return;
    }

    // Size changed (or first frame): create a new texture.
    if (g_texture.id != 0) {
        UnloadTexture(g_texture);
        g_texture.id = 0;
    }

    Image ray_img = {};
    ray_img.data = g_pixels.data();
    ray_img.width = w;
    ray_img.height = h;
    ray_img.mipmaps = 1;
    ray_img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

    g_texture = LoadTextureFromImage(ray_img);
    g_tex_w = w;
    g_tex_h = h;
}

bool display(Picture& img, int fps) {
    if (g_window_closed) return false;

    int w = clamp_int(img.W, 100, 1000);
    int h = clamp_int(img.H, 100, 1000);

    if (!g_window_open) {
        SetTraceLogLevel(LOG_NONE);   // hide raylib messages (use LOG_WARNING to see warnings)
        InitWindow(w, h, "Canvas");
        SetExitKey(KEY_NULL);            // Esc does not close the window
        g_win_w = w;
        g_win_h = h;
        if (fps > 0) {
            g_fps = fps;
        }
        else {
            g_fps = 60;
        }
        SetTargetFPS(g_fps);
        g_window_open = true;
    }
    else {
        if (fps > 0 && fps != g_fps) {
            g_fps = fps;
            SetTargetFPS(g_fps);
        }
        if (w != g_win_w || h != g_win_h) {   // picture size changed: resize window
            SetWindowSize(w, h);
            g_win_w = w;
            g_win_h = h;
        }
    }

    if (WindowShouldClose()) {
        close_display();
        return false;
    }

    sync_texture(img);

    BeginDrawing();
    ClearBackground(RAYWHITE);
    if (g_texture.id != 0) {
        DrawTexture(g_texture, 0, 0, WHITE);
    }
    EndDrawing();   // also reads new mouse/keyboard input

    if (WindowShouldClose()) {
        close_display();
        return false;
    }
    return true;
}

void close_display() {
    g_window_closed = true;
    if (!g_window_open) return;
    if (g_texture.id != 0) {
        UnloadTexture(g_texture);
        g_texture.id = 0;
    }
    CloseWindow();
    g_window_open = false;
}

Position get_mouse_pos() {
    Position pos = { 0, 0 };
    if (g_window_open) {
        pos.x = GetMouseX();
        pos.y = GetMouseY();
    }
    return pos;
}

char get_char_pressed() {
    if (!g_window_open) return '\0';
    int character = GetCharPressed();
    if (character >= 32 && character <= 126) return static_cast<char>(character);
    return '\0';
}

bool is_mouse_left_down() {
    return g_window_open && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
}

bool is_mouse_right_down() {
    return g_window_open && IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
}

bool is_mouse_left_pressed() {
    return g_window_open && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool is_mouse_right_pressed() {
    return g_window_open && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
}

bool is_key_down(int key_code) {
    return g_window_open && IsKeyDown(key_code);
}

bool is_key_pressed(int key_code) {
    return g_window_open && IsKeyPressed(key_code);
}

double get_time() {
    if (!g_window_open) return 0.0;
    return GetTime();
}
