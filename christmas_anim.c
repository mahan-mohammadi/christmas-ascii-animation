#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#include <ctype.h>
#include <math.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(USE_SDL2) && USE_SDL2
#define SDL_MAIN_HANDLED
#include <SDL.h>
#endif

#if defined(_WIN32)
#include <io.h>
#include <windows.h>
#include <mmsystem.h>


#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#endif

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define WIDTH 80
#define HEIGHT 24
#define SAMPLE_RATE 22050
#define ANSI_RESET "\033[0m"
#define HIDE_CURSOR "\033[?25l"
#define SHOW_CURSOR "\033[?25h"
#define CLEAR_SCREEN "\033[2J\033[H"
#define CURSOR_HOME "\033[H"

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} RGBColor;

typedef struct {
    const char *name;
    RGBColor rgb;
} ColorPreset;

static const ColorPreset COLOR_PRESETS[] = {
    {"blue",    {30, 144, 255}},
    {"ice",     {125, 211, 252}},
    {"crimson", {239, 68, 68}},
    {"pine",    {34, 197, 94}},
    {"gold",    {250, 204, 21}},
    {"cyan",    {6, 182, 212}},
    {"magenta", {217, 70, 239}},
    {"frost",   {241, 245, 249}}
};

#define PRESET_COUNT (sizeof(COLOR_PRESETS) / sizeof(COLOR_PRESETS[0]))

typedef struct {
    double freq;
    double beats;
} NoteEvent;

static const NoteEvent JINGLE_BELLS[] = {
    {659.25, 1.0}, {659.25, 1.0}, {659.25, 2.0},
    {659.25, 1.0}, {659.25, 1.0}, {659.25, 2.0},
    {659.25, 1.0}, {783.99, 1.0}, {523.25, 1.5}, {587.33, 0.5}, {659.25, 4.0},
    {698.46, 1.0}, {698.46, 1.0}, {698.46, 1.5}, {698.46, 0.5},
    {698.46, 1.0}, {659.25, 1.0}, {659.25, 1.0}, {659.25, 0.5}, {659.25, 0.5},
    {659.25, 1.0}, {587.33, 1.0}, {587.33, 1.0}, {659.25, 1.0}, {587.33, 2.0}, {783.99, 2.0},
    {659.25, 1.0}, {659.25, 1.0}, {659.25, 2.0},
    {659.25, 1.0}, {659.25, 1.0}, {659.25, 2.0},
    {659.25, 1.0}, {783.99, 1.0}, {523.25, 1.5}, {587.33, 0.5}, {659.25, 4.0},
    {698.46, 1.0}, {698.46, 1.0}, {698.46, 1.5}, {698.46, 0.5},
    {698.46, 1.0}, {659.25, 1.0}, {659.25, 1.0}, {659.25, 0.5}, {659.25, 0.5},
    {783.99, 1.0}, {783.99, 1.0}, {698.46, 1.0}, {587.33, 1.0}, {523.25, 4.0}
};

#define MELODY_LEN (sizeof(JINGLE_BELLS) / sizeof(JINGLE_BELLS[0]))

static const char *BELL_FRAMES[5][4] = {
    {
        "(((  .--.   ",
        " (( /    \\  ",
        "  (/______\\ ",
        "       (o)  "
    },
    {
        " ((  .--.   ",
        "  ( /    \\  ",
        "   /______\\ ",
        "      (o)   "
    },
    {
        "    .--.    ",
        "   /    \\   ",
        "  /______\\  ",
        "     ()     "
    },
    {
        "   .--.  )) ",
        "  /    \\ )  ",
        " /______\\   ",
        "   (o)      "
    },
    {
        "   .--.  )))",
        "  /    \\ )) ",
        " /______\\)  ",
        "  (o)       "
    }
};

static const char *DIGIT_1[6] = {
    "     __     ",
    "   /'_ `\\   ",
    "  /\\ \\ \\ \\  ",
    "  \\ \\_\\ \\ \\ ",
    "   `/_/\\ \\_\\",
    "       \\/_/ "
};

static const char *DIGIT_2[6] = {
    "   _____    ",
    "  / ___ `.  ",
    " |_/___) |  ",
    "  .'____.'  ",
    " / /____    ",
    " |_______|  "
};

static const char *DIGIT_3[6] = {
    "   _____    ",
    "  / ___ `.  ",
    " |_/___) |  ",
    "   |___ `.  ",
    "  _____) |  ",
    " |______.'  "
};

static const char *GIFT_CLOSED[8] = {
    "       _   _       ",
    "      ( \\_/ )      ",
    "  .-----+-----.    ",
    "  |     |     |    ",
    "  +-----+-----+    ",
    "  |     |     |    ",
    "  |     |     |    ",
    "  '-----+-----'    "
};

static const char *GIFT_OPEN_BASE[6] = {
    "  .           .    ",
    "  +-----+-----+    ",
    "  |     |     |    ",
    "  |     |     |    ",
    "  |     |     |    ",
    "  '-----+-----'    "
};

static const char *LID_SPIN[4] = {
    ".-----+-----.",
    "  /---/---/  ",
    "    |===|    ",
    "  \\---\\---\\  "
};

static const char *BOW_FRAMES[2][2] = {
    {" _   _ ", "( \\_/ )"},
    {"  _ _  ", " (\\_/) "}
};

static const char *REINDEER_LEGS[4] = {
    "   /  \\  /  \\    /  \\  /  \\ ",
    "   \\  /  \\  /    \\  /  \\  / ",
    "   /|  \\ /|  \\   /|  \\ /|  \\",
    "   \\  |\\ \\  |\\   \\  |\\ \\  |\\"
};

static const char *SANTA_WAVE[3] = {
    "       \\o/ ",
    "       _o/ ",
    "       \\o_ "
};

static const char *SCARF_FRAMES[3] = {
    "~~~",
    "~^~",
    "^~^"
};

static volatile sig_atomic_t g_stop = 0;

static void handle_sigint(int sig) {
    (void)sig;
    g_stop = 1;
}

static double monotonic_seconds(void) {
#if defined(_WIN32)
    static LARGE_INTEGER freq;
    static int init = 0;
    LARGE_INTEGER now;
    if (!init) {
        QueryPerformanceFrequency(&freq);
        init = 1;
    }
    QueryPerformanceCounter(&now);
    return (double)now.QuadPart / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
#endif
}

static void sleep_seconds(double seconds) {
    if (seconds <= 0.0) {
        return;
    }
#if defined(_WIN32)
    Sleep((DWORD)(seconds * 1000.0));
#else
    struct timespec req;
    req.tv_sec = (time_t)seconds;
    req.tv_nsec = (long)((seconds - (double)req.tv_sec) * 1e9);
    nanosleep(&req, NULL);
#endif
}

static int stdout_is_tty(void) {
#if defined(_WIN32)
    return _isatty(_fileno(stdout));
#else
    return isatty(STDOUT_FILENO);
#endif
}

static void enable_vt_mode(void) {
#if defined(_WIN32)
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode)) {
        SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

static int hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int parse_int_channel(const char *s, int *out) {
    char *end = NULL;
    long v = strtol(s, &end, 10);
    if (!s[0] || (end && *end != '\0') || v < 0 || v > 255) {
        return 0;
    }
    *out = (int)v;
    return 1;
}

static int parse_color_rgb(
    const char *spec,
    int r_override,
    int g_override,
    int b_override,
    RGBColor *out
) {
    char key[64];
    size_t len = strlen(spec);
    if (len == 0 || len >= sizeof(key)) {
        return 0;
    }
    for (size_t i = 0; i < len; ++i) {
        key[i] = (char)tolower((unsigned char)spec[i]);
    }
    key[len] = '\0';

    const char *resolved = key;
    if (strcmp(key, "bright-blue") == 0) resolved = "ice";
    else if (strcmp(key, "red") == 0) resolved = "crimson";
    else if (strcmp(key, "green") == 0) resolved = "pine";
    else if (strcmp(key, "yellow") == 0) resolved = "gold";
    else if (strcmp(key, "white") == 0) resolved = "frost";

    int found = 0;
    for (size_t i = 0; i < PRESET_COUNT; ++i) {
        if (strcmp(resolved, COLOR_PRESETS[i].name) == 0) {
            *out = COLOR_PRESETS[i].rgb;
            found = 1;
            break;
        }
    }

    if (!found && len == 7 && key[0] == '#') {
        int v[6];
        int ok = 1;
        for (int i = 0; i < 6; ++i) {
            v[i] = hex_val(key[i + 1]);
            if (v[i] < 0) ok = 0;
        }
        if (ok) {
            out->r = (uint8_t)(v[0] * 16 + v[1]);
            out->g = (uint8_t)(v[2] * 16 + v[3]);
            out->b = (uint8_t)(v[4] * 16 + v[5]);
            found = 1;
        }
    }

    if (!found && strchr(key, ',') != NULL) {
        int r = -1, g = -1, b = -1;
        char extra = 0;
        if (sscanf(key, "%d,%d,%d%c", &r, &g, &b, &extra) == 3 &&
            r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255) {
            out->r = (uint8_t)r;
            out->g = (uint8_t)g;
            out->b = (uint8_t)b;
            found = 1;
        }
    }

    if (!found) {
        return 0;
    }

    if (r_override >= 0) {
        if (r_override > 255) return 0;
        out->r = (uint8_t)r_override;
    }
    if (g_override >= 0) {
        if (g_override > 255) return 0;
        out->g = (uint8_t)g_override;
    }
    if (b_override >= 0) {
        if (b_override > 255) return 0;
        out->b = (uint8_t)b_override;
    }
    return 1;
}

static void rgb_to_ansi(RGBColor rgb, char *out, size_t out_size) {
    snprintf(out, out_size, "\033[38;2;%u;%u;%um", (unsigned)rgb.r, (unsigned)rgb.g, (unsigned)rgb.b);
}

static double compute_note_onsets(double bpm, double *onsets, size_t *count) {
    double sec_per_beat = 60.0 / bpm;
    double cursor = 0.0;
    size_t idx = 0;
    for (size_t i = 0; i < MELODY_LEN; ++i) {
        if (JINGLE_BELLS[i].freq > 0.0) {
            onsets[idx++] = cursor;
        }
        cursor += JINGLE_BELLS[i].beats * sec_per_beat;
    }
    *count = idx;
    return cursor;
}

static void write_u16_le(FILE *fp, uint16_t v) {
    unsigned char b[2];
    b[0] = (unsigned char)(v & 0xFFu);
    b[1] = (unsigned char)((v >> 8) & 0xFFu);
    fwrite(b, 1, 2, fp);
}

static void write_u32_le(FILE *fp, uint32_t v) {
    unsigned char b[4];
    b[0] = (unsigned char)(v & 0xFFu);
    b[1] = (unsigned char)((v >> 8) & 0xFFu);
    b[2] = (unsigned char)((v >> 16) & 0xFFu);
    b[3] = (unsigned char)((v >> 24) & 0xFFu);
    fwrite(b, 1, 4, fp);
}

static int synthesize_jingle_bells_wav(
    const char *path,
    double bpm,
    double *onsets,
    size_t *onset_count,
    double *total_duration
) {
    static const double ratios[5] = {1.00, 2.00, 2.76, 4.07, 5.43};
    static const double amps[5]   = {0.55, 0.25, 0.14, 0.08, 0.04};
    static const double decays[5] = {4.2,  6.0,  8.5,  11.5, 15.0};

    double sec_per_beat = 60.0 / bpm;
    double song_dur = compute_note_onsets(bpm, onsets, onset_count);
    *total_duration = song_dur;

    size_t total_samples = (size_t)((song_dur + 0.6) * (double)SAMPLE_RATE);
    double *mix = (double *)calloc(total_samples, sizeof(double));
    if (!mix) {
        return 0;
    }

    uint32_t rng = 2512u;
    double cursor_sec = 0.0;
    double two_pi = 2.0 * M_PI;

    for (size_t n = 0; n < MELODY_LEN; ++n) {
        double freq = JINGLE_BELLS[n].freq;
        double note_dur = JINGLE_BELLS[n].beats * sec_per_beat;
        if (freq > 0.0) {
            size_t start_idx = (size_t)(cursor_sec * (double)SAMPLE_RATE);
            size_t render_len = (size_t)((note_dur + 0.45) * (double)SAMPLE_RATE);
            size_t end_idx = start_idx + render_len;
            if (end_idx > total_samples) {
                end_idx = total_samples;
            }
            for (size_t i = start_idx; i < end_idx; ++i) {
                double t = (double)(i - start_idx) / (double)SAMPLE_RATE;
                double attack = t < 0.004 ? (t / 0.004) : 1.0;
                double sample = 0.0;
                for (int p = 0; p < 5; ++p) {
                    sample += amps[p] * sin(two_pi * (freq * ratios[p]) * t) * exp(-decays[p] * t);
                }
                if (t < 0.06) {
                    rng = rng * 1664525u + 1013904223u;
                    double r = ((double)(rng >> 8) / 16777216.0) * 2.0 - 1.0;
                    sample += r * 0.06 * exp(-55.0 * t);
                }
                mix[i] += sample * attack;
            }
        }
        cursor_sec += note_dur;
    }

    double peak = 0.0;
    for (size_t i = 0; i < total_samples; ++i) {
        double a = fabs(mix[i]);
        if (a > peak) peak = a;
    }
    double scale = peak > 0.0 ? (28000.0 / peak) : 1.0;

    FILE *fp = fopen(path, "wb");
    if (!fp) {
        free(mix);
        return 0;
    }

    uint32_t data_bytes = (uint32_t)(total_samples * 2u);
    fwrite("RIFF", 1, 4, fp);
    write_u32_le(fp, 36u + data_bytes);
    fwrite("WAVE", 1, 4, fp);
    fwrite("fmt ", 1, 4, fp);
    write_u32_le(fp, 16u);
    write_u16_le(fp, 1u);
    write_u16_le(fp, 1u);
    write_u32_le(fp, (uint32_t)SAMPLE_RATE);
    write_u32_le(fp, (uint32_t)(SAMPLE_RATE * 2u));
    write_u16_le(fp, 2u);
    write_u16_le(fp, 16u);
    fwrite("data", 1, 4, fp);
    write_u32_le(fp, data_bytes);

    for (size_t i = 0; i < total_samples; ++i) {
        long v = (long)(mix[i] * scale);
        if (v < -32767) v = -32767;
        if (v > 32767) v = 32767;
        write_u16_le(fp, (uint16_t)(int16_t)v);
    }

    fclose(fp);
    free(mix);
    return 1;
}

typedef struct {
    int active;
#if !defined(_WIN32)
    pid_t pid;
#endif
} AudioHandle;

#if !defined(_WIN32)
static int find_in_path(const char *cmd, char *out, size_t out_size) {
    const char *env = getenv("PATH");
    if (!env) return 0;
    const char *p = env;
    while (*p) {
        const char *colon = strchr(p, ':');
        size_t dir_len = colon ? (size_t)(colon - p) : strlen(p);
        if (dir_len > 0 && dir_len + 1 + strlen(cmd) + 1 < out_size) {
            memcpy(out, p, dir_len);
            out[dir_len] = '/';
            strcpy(out + dir_len + 1, cmd);
            if (access(out, X_OK) == 0) {
                return 1;
            }
        }
        if (!colon) break;
        p = colon + 1;
    }
    return 0;
}

static pid_t spawn_player(const char *bin, char *const argv[]) {
    pid_t pid = fork();
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }
        execv(bin, argv);
        _exit(127);
    }
    return pid;
}
#endif

static void audio_start(AudioHandle *handle, const char *wav_path, int enabled) {
    handle->active = 0;
#if !defined(_WIN32)
    handle->pid = -1;
#endif
    if (!enabled || !wav_path) {
        return;
    }
#if defined(_WIN32)
    if (PlaySoundA(wav_path, NULL, SND_FILENAME | SND_ASYNC)) {
        handle->active = 1;
    }
#elif defined(__APPLE__)
    char bin[512];
    if (find_in_path("afplay", bin, sizeof(bin))) {
        char *argv[] = {"afplay", (char *)wav_path, NULL};
        handle->pid = spawn_player(bin, argv);
        handle->active = handle->pid > 0;
    }
#else
    char bin[512];
    if (find_in_path("aplay", bin, sizeof(bin))) {
        char *argv[] = {"aplay", "-q", (char *)wav_path, NULL};
        handle->pid = spawn_player(bin, argv);
        handle->active = handle->pid > 0;
    } else if (find_in_path("paplay", bin, sizeof(bin))) {
        char *argv[] = {"paplay", (char *)wav_path, NULL};
        handle->pid = spawn_player(bin, argv);
        handle->active = handle->pid > 0;
    } else if (find_in_path("ffplay", bin, sizeof(bin))) {
        char *argv[] = {"ffplay", "-nodisp", "-autoexit", "-loglevel", "quiet", (char *)wav_path, NULL};
        handle->pid = spawn_player(bin, argv);
        handle->active = handle->pid > 0;
    }
#endif
}

static void audio_stop(AudioHandle *handle) {
    if (!handle->active) {
        return;
    }
#if defined(_WIN32)
    PlaySoundA(NULL, NULL, 0);
#else
    if (handle->pid > 0) {
        kill(handle->pid, SIGTERM);
        waitpid(handle->pid, NULL, 0);
        handle->pid = -1;
    }
#endif
    handle->active = 0;
}

static void clear_canvas(char canvas[HEIGHT][WIDTH]) {
    for (int y = 0; y < HEIGHT; ++y) {
        memset(canvas[y], ' ', WIDTH);
    }
}

static void put_ch(char canvas[HEIGHT][WIDTH], int x, int y, char ch) {
    if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT && ch != ' ') {
        canvas[y][x] = ch;
    }
}

static void blit(char canvas[HEIGHT][WIDTH], const char *const *sprite, int rows, int top, int left) {
    for (int r = 0; r < rows; ++r) {
        int y = top + r;
        if (y < 0 || y >= HEIGHT) continue;
        const char *line = sprite[r];
        int len = (int)strlen(line);
        for (int c = 0; c < len; ++c) {
            int x = left + c;
            if (x >= 0 && x < WIDTH && line[c] != ' ') {
                canvas[y][x] = line[c];
            }
        }
    }
}

static void blit_line(char canvas[HEIGHT][WIDTH], const char *line, int top, int left) {
    const char *arr[1] = {line};
    blit(canvas, arr, 1, top, left);
}

static void get_bell_dynamics(
    double elapsed,
    const double *onsets,
    size_t count,
    int *state_out,
    double *energy_out,
    int *last_idx_out
) {
    int last_idx = -1;
    for (size_t i = 0; i < count; ++i) {
        if (onsets[i] <= elapsed) {
            last_idx = (int)i;
        } else {
            break;
        }
    }
    if (last_idx < 0) {
        *state_out = 2;
        *energy_out = 0.0;
        *last_idx_out = 0;
        return;
    }
    double dt = elapsed - onsets[last_idx];
    if (dt > 0.38) {
        *state_out = 2;
        *energy_out = 0.0;
        *last_idx_out = last_idx;
        return;
    }
    double direction = (last_idx % 2 == 0) ? -1.0 : 1.0;
    double angle = direction * cos(dt * 18.0) * exp(-4.5 * dt);
    double energy = exp(-5.5 * dt);
    int state = 2;
    if (angle < -0.52) state = 0;
    else if (angle < -0.16) state = 1;
    else if (angle <= 0.16) state = 2;
    else if (angle <= 0.52) state = 3;
    else state = 4;

    *state_out = state;
    *energy_out = energy;
    *last_idx_out = last_idx;
}

static void draw_starfield_and_snow(char canvas[HEIGHT][WIDTH], double elapsed, int frame_idx, int dense) {
    static const char star_chars[4] = {'.', '+', '*', '\''};
    for (int i = 0; i < 18; ++i) {
        int sx = (i * 29 + 7) % WIDTH;
        int sy = (i * 5 + 4) % 13;
        int phase = (frame_idx / 4 + i) % 4;
        if (canvas[sy][sx] == ' ' && phase != 3) {
            canvas[sy][sx] = star_chars[phase];
        }
    }

    static const double sx_speed[3] = {1.0, 2.0, 3.0};
    static const double sy_speed[3] = {0.45, 0.85, 1.35};
    static const char glyphs[3] = {'.', '+', '*'};
    int count = dense ? 42 : 16;

    for (int i = 0; i < count; ++i) {
        int layer = i % 3;
        int sway = (int)llround(sin(elapsed * 2.2 + (double)i * 0.7) * 2.0);
        int x = (i * 17 + (int)((double)frame_idx * sx_speed[layer] * 0.45) + sway) % WIDTH;
        if (x < 0) x += WIDTH;
        int y = (i * 11 + (int)((double)frame_idx * sy_speed[layer] * 0.55)) % (HEIGHT - 1);
        if (canvas[y][x] == ' ') {
            canvas[y][x] = glyphs[layer];
        }
    }
}

static void draw_bells_and_notes(char canvas[HEIGHT][WIDTH], double elapsed, const double *onsets, size_t count) {
    int state = 2;
    double energy = 0.0;
    int last_idx = 0;
    get_bell_dynamics(elapsed, onsets, count, &state, &energy, &last_idx);

    blit(canvas, BELL_FRAMES[state], 4, 0, 1);
    blit(canvas, BELL_FRAMES[state], 4, 0, WIDTH - 13);

    static const char note_glyphs[5] = {'d', 'b', '~', '*', 'o'};
    for (size_t i = 0; i < count; ++i) {
        double age = elapsed - onsets[i];
        if (age >= 0.0 && age < 0.85) {
            char g = note_glyphs[i % 5];
            int lx = 13 + (int)(age * 16.0);
            int ly = 3 - (int)llround(sin(age * M_PI / 0.85) * 2.4);
            int rx = (WIDTH - 14) - (int)(age * 16.0);
            int ry = 3 - (int)llround(sin(age * M_PI / 0.85) * 2.4);
            put_ch(canvas, lx, ly, g);
            put_ch(canvas, rx, ry, g);
        }
    }

    char eq_line[32];
    int eq_w = 24;
    eq_line[0] = '[';
    for (int i = 0; i < eq_w; ++i) {
        double dist = fabs((double)i - (double)eq_w / 2.0) / ((double)eq_w / 2.0);
        double amp = energy * (1.0 - dist * 0.75) * (0.65 + 0.35 * sin(elapsed * 22.0 + (double)i * 0.8));
        if (amp > 0.55) eq_line[i + 1] = '#';
        else if (amp > 0.32) eq_line[i + 1] = '=';
        else if (amp > 0.14) eq_line[i + 1] = '-';
        else eq_line[i + 1] = '.';
    }
    eq_line[eq_w + 1] = ']';
    eq_line[eq_w + 2] = '\0';
    blit_line(canvas, eq_line, 0, (WIDTH - eq_w) / 2 - 1);

    if (energy > 0.25) {
        const char *banner = (last_idx % 2 == 0) ? "~ JINGLE! ~" : "* BELLS! *";
        blit_line(canvas, banner, 1, (WIDTH - (int)strlen(banner)) / 2);
    }
}

static void draw_countdown_phase(char canvas[HEIGHT][WIDTH], double elapsed, double p_count_end) {
    double step = p_count_end / 3.0;
    if (step < 0.001) step = 0.001;
    int idx = (int)(elapsed / step);
    if (idx < 0) idx = 0;
    if (idx > 2) idx = 2;
    int digit = idx + 1;
    double local_t = (elapsed - (double)idx * step) / step;
    if (local_t < 0.0) local_t = 0.0;
    if (local_t > 1.0) local_t = 1.0;

    int cx = WIDTH / 2;
    int cy = 11;

    double ring_rx = 4.0 + local_t * 30.0;
    double ring_ry = 2.0 + local_t * 8.5;
    char ring_glyph = (local_t < 0.35) ? '*' : (local_t < 0.7 ? '+' : '.');
    for (int k = 0; k < 28; ++k) {
        double ang = (2.0 * M_PI * (double)k) / 28.0;
        int px = (int)llround((double)cx + cos(ang) * ring_rx);
        int py = (int)llround((double)cy + sin(ang) * ring_ry);
        if (py >= 4 && py < HEIGHT - 2) {
            put_ch(canvas, px, py, ring_glyph);
        }
    }

    for (int k = 0; k < 6; ++k) {
        double ang = elapsed * 5.2 + (double)k * (M_PI / 3.0);
        int ox = (int)llround((double)cx + cos(ang) * 14.0);
        int oy = (int)llround((double)cy + sin(ang) * 4.5);
        put_ch(canvas, ox, oy, (k % 2 == 0) ? '*' : '+');
    }

    int bounce = 0;
    if (local_t < 0.42) {
        double u = local_t / 0.42;
        bounce = -(int)llround(fabs(cos(u * M_PI * 1.5)) * (1.0 - u) * 7.0);
    }

    const char *const *art = (digit == 1) ? DIGIT_1 : (digit == 2 ? DIGIT_2 : DIGIT_3);
    blit(canvas, art, 6, 8 + bounce, cx - (int)strlen(art[0]) / 2);

    char bar[32];
    int bar_len = 26;
    int filled = (int)llround(local_t * (double)bar_len);
    if (filled > bar_len) filled = bar_len;
    bar[0] = '[';
    for (int i = 0; i < bar_len; ++i) {
        if (i < filled) bar[i + 1] = '=';
        else if (i == filled) bar[i + 1] = '>';
        else bar[i + 1] = ' ';
    }
    bar[bar_len + 1] = ']';
    bar[bar_len + 2] = '\0';

    char label[64];
    snprintf(label, sizeof(label), "GET READY: %d  %s", digit, bar);
    blit_line(canvas, label, 19, (WIDTH - (int)strlen(label)) / 2);
}

static void draw_gift_phase(
    char canvas[HEIGHT][WIDTH],
    double elapsed,
    double p_count_end,
    double p_gift_end,
    int frame_idx
) {
    double denom = p_gift_end - p_count_end;
    if (denom < 0.001) denom = 0.001;
    double t = (elapsed - p_count_end) / denom;
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;

    int cx = WIDTH / 2;
    char ground[WIDTH + 1];
    for (int i = 0; i < WIDTH; ++i) {
        static const char pat[3] = {'~', '^', '~'};
        ground[i] = pat[i % 3];
    }
    ground[WIDTH] = '\0';
    blit_line(canvas, ground, 21, 0);

    const char *caption = "A magical gift drops in!";

    if (t < 0.24) {
        double u = t / 0.24;
        double h = 0.0;
        if (u < 0.50) {
            double v = u / 0.50;
            h = (1.0 - v * v) * 9.0;
        } else if (u < 0.78) {
            double v = (u - 0.50) / 0.28;
            h = sin(v * M_PI) * 3.5;
        } else {
            double v = (u - 0.78) / 0.22;
            h = sin(v * M_PI) * 1.2;
        }
        int top_y = 13 - (int)llround(h);
        blit(canvas, GIFT_CLOSED, 8, top_y, cx - 9);
        if (h < 0.6) {
            blit_line(canvas, "* .   . *", 20, cx - 14);
            blit_line(canvas, "* .   . *", 20, cx + 6);
        }
    } else if (t < 0.56) {
        double u = (t - 0.24) / 0.32;
        double freq = 18.0 + u * 34.0;
        int dx = (int)llround(sin(u * freq) * (1.0 + u * 2.8));
        int dy = (u > 0.55 && fabs(cos(u * freq)) > 0.65) ? -1 : 0;
        blit(canvas, GIFT_CLOSED, 8, 13 + dy, cx - 9 + dx);
        if (frame_idx % 2 == 0) {
            blit_line(canvas, "((  !", 14 + dy, cx - 15 + dx);
            blit_line(canvas, "!  ))", 14 + dy, cx + 10 + dx);
        } else {
            blit_line(canvas, "* (( ", 16 + dy, cx - 15 + dx);
            blit_line(canvas, " )) *", 16 + dy, cx + 10 + dx);
        }
        caption = "It is shaking wildly!";
    } else {
        double u = (t - 0.56) / 0.44;
        for (int row = 6; row < 15; ++row) {
            int spread = (int)((double)(15 - row) * (0.4 + u * 0.9));
            put_ch(canvas, cx - spread, row, '\\');
            put_ch(canvas, cx + spread, row, '/');
            if ((row + frame_idx) % 2 == 0) {
                put_ch(canvas, cx, row, '|');
            }
        }

        blit(canvas, GIFT_OPEN_BASE, 6, 15, cx - 9);

        int lid_x = cx - 6 + (int)llround(u * 18.0);
        int lid_y = 13 - (int)llround(u * 20.0 - 15.0 * u * u);
        blit_line(canvas, LID_SPIN[(frame_idx / 2) % 4], lid_y, lid_x);

        int bow_x = cx - 4 - (int)llround(u * 22.0);
        int bow_y = 11 - (int)llround(sin(u * M_PI) * 6.0 + sin(u * 16.0));
        blit(canvas, BOW_FRAMES[(frame_idx / 3) % 2], 2, bow_y, bow_x);

        static const char glyphs[6] = {'*', '+', 'o', '^', '.', '~'};
        for (int k = 0; k < 36; ++k) {
            double ang = -M_PI * 0.12 - ((double)k / 35.0) * M_PI * 0.76;
            double spd = 13.0 + (double)((k * 13) % 19);
            int px = cx + (int)llround(cos(ang) * spd * u * 1.65);
            int py = 14 + (int)llround(sin(ang) * spd * u * 0.8 + 15.0 * u * u);
            put_ch(canvas, px, py, glyphs[(k + frame_idx) % 6]);
        }

        caption = "POP! HERE COMES SANTA!";
    }

    blit_line(canvas, caption, 22, (WIDTH - (int)strlen(caption)) / 2);
}

static void draw_village_parallax(char canvas[HEIGHT][WIDTH], int frame_idx) {
    int hill_scroll = frame_idx / 3;
    for (int x = 0; x < WIDTH; ++x) {
        int hx = (x + hill_scroll) % 40;
        int h = (int)llround(sin((double)hx / 40.0 * M_PI * 2.0) * 1.4 + 1.6);
        int y = 19 - h;
        if (y >= 0 && y < HEIGHT && canvas[y][x] == ' ') {
            canvas[y][x] = '~';
        }
    }

    const int tile_w = 26;
    int scroll = frame_idx % tile_w;
    static const char smoke_chars[3] = {'o', '.', '~'};
    static const char *tree_big[4] = {"  ^  ", " / \\ ", "/___\\", "  |  "};
    static const char *tree_sm[3] = {" ^ ", "/_\\", " | "};

    for (int start = -tile_w; start < WIDTH + tile_w; start += tile_w) {
        int base_x = start - scroll;
        blit(canvas, tree_big, 4, 19, base_x + 1);

        char win = (((frame_idx / 6 + start) % 2) == 0) ? '#' : '+';
        char house_mid[16];
        snprintf(house_mid, sizeof(house_mid), "  |%c %c|  ", win, win);
        const char *house[4] = {"   ___   ", "  /   \\  ", house_mid, "  |___|  "};
        blit(canvas, house, 4, 19, base_x + 9);
        blit(canvas, tree_sm, 3, 20, base_x + 20);

        for (int s = 0; s < 3; ++s) {
            int sx = base_x + 15 + ((frame_idx / 3 + s) % 4);
            int sy = 18 - s - ((frame_idx / 4) % 2);
            put_ch(canvas, sx, sy, smoke_chars[(s + frame_idx / 3) % 3]);
        }
    }

    char ground[WIDTH + 1];
    memset(ground, '=', WIDTH);
    ground[WIDTH] = '\0';
    blit_line(canvas, ground, 23, 0);
}

static void draw_santa_phase(
    char canvas[HEIGHT][WIDTH],
    double elapsed,
    double p_gift_end,
    double total_duration,
    int frame_idx
) {
    double denom = total_duration - p_gift_end;
    if (denom < 0.001) denom = 0.001;
    double t = (elapsed - p_gift_end) / denom;
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;

    draw_village_parallax(canvas, frame_idx);

    int start_x = -54;
    int end_x = WIDTH + 4;
    int sx = (int)llround((double)start_x + (double)(end_x - start_x) * t);
    int sy = 7 + (int)llround(sin(t * M_PI * 5.0) * 2.0);

    static const char trail_glyphs[4] = {'*', '+', '.', '~'};
    for (int k = 0; k < 24; ++k) {
        int tx = sx - 2 - k * 2;
        int ty = sy + 4 + (int)llround(sin(elapsed * 9.0 - (double)k * 0.55) * 1.3 + (double)((k % 3) - 1) * 0.5);
        put_ch(canvas, tx, ty, trail_glyphs[(k + frame_idx) % 4]);
    }

    int stride = (frame_idx / 2) % 4;
    int wave = (frame_idx / 3) % 3;
    const char *scarf = SCARF_FRAMES[(frame_idx / 2) % 3];
    char antler_bob = ((frame_idx / 2) % 2 == 0) ? 'Y' : 'v';
    char nose = ((frame_idx / 3) % 2 == 0) ? '@' : '*';

    char row0[64], row1[64], row2[64], row4[64];
    snprintf(row0, sizeof(row0), "     %s                %c             %c     ", SANTA_WAVE[wave], antler_bob, antler_bob);
    snprintf(row1, sizeof(row1), "  %s__|_o_|__    ___   /\\    ___   /\\    ", scarf);
    snprintf(row2, sizeof(row2), " /   SANTA    \\==/   \\=(  )==/   \\=(  )%c  ", nose);
    snprintf(row4, sizeof(row4), "  `----------' %s", REINDEER_LEGS[stride]);

    const char *sleigh[5] = {
        row0,
        row1,
        row2,
        " \\____________/  \\___/       \\___/        ",
        row4
    };
    blit(canvas, sleigh, 5, sy, sx);

    if ((frame_idx / 8) % 2 == 0) {
        int ho_y = sy - 1 - ((frame_idx / 4) % 2);
        blit_line(canvas, "HO! HO! HO!", ho_y, sx + 2);
    }

    if (t > 0.22) {
        const char *msg = "* * *  M E R R Y   C H R I S T M A S !  * * *";
        int msg_len = (int)strlen(msg);
        int base_x = (WIDTH - msg_len) / 2;
        for (int i = 0; i < msg_len; ++i) {
            if (msg[i] != ' ') {
                int wy = 15 + (int)llround(sin((double)i * 0.35 + elapsed * 9.0) * 0.9);
                put_ch(canvas, base_x + i, wy, msg[i]);
            }
        }
    }
}

static void build_canvas(
    char canvas[HEIGHT][WIDTH],
    double elapsed,
    double total_duration,
    const double *onsets,
    size_t onset_count,
    int frame_idx
) {
    clear_canvas(canvas);
    double p_count_end = total_duration * 0.24;
    double p_gift_end = total_duration * 0.52;

    draw_starfield_and_snow(canvas, elapsed, frame_idx, elapsed >= p_gift_end);

    if (elapsed < p_count_end) {
        draw_countdown_phase(canvas, elapsed, p_count_end);
    } else if (elapsed < p_gift_end) {
        draw_gift_phase(canvas, elapsed, p_count_end, p_gift_end, frame_idx);
    } else {
        draw_santa_phase(canvas, elapsed, p_gift_end, total_duration, frame_idx);
    }

    draw_bells_and_notes(canvas, elapsed, onsets, onset_count);
}

static void canvas_to_string(char canvas[HEIGHT][WIDTH], char *out_buf) {
    char *p = out_buf;
    for (int y = 0; y < HEIGHT; ++y) {
        memcpy(p, canvas[y], WIDTH);
        p += WIDTH;
        if (y + 1 < HEIGHT) {
            *p++ = '\n';
        }
    }
    *p = '\0';
}

static void make_temp_wav_path(char *buf, size_t size) {
#if defined(_WIN32)
    char dir[MAX_PATH];
    DWORD n = GetTempPathA((DWORD)sizeof(dir), dir);
    if (n > 0 && n < sizeof(dir)) {
        snprintf(buf, size, "%sjingle_bells_%lu.wav", dir, (unsigned long)GetCurrentProcessId());
    } else {
        snprintf(buf, size, "jingle_bells_%lu.wav", (unsigned long)GetCurrentProcessId());
    }
#else
    snprintf(buf, size, "/tmp/jingle_bells_%ld.wav", (long)getpid());
#endif
}

#if defined(USE_SDL2) && USE_SDL2
static void get_glyph_5x7(char ch, uint8_t rows[7]) {
    memset(rows, 0, 7);
    if (ch >= 'a' && ch <= 'z') {
        ch = (char)(ch - 'a' + 'A');
    }
    switch (ch) {
        case '!': { uint8_t d[7] = {0x04,0x04,0x04,0x04,0x04,0x00,0x04}; memcpy(rows, d, 7); break; }
        case '#': { uint8_t d[7] = {0x0A,0x0A,0x1F,0x0A,0x1F,0x0A,0x0A}; memcpy(rows, d, 7); break; }
        case '\'': { uint8_t d[7] = {0x04,0x04,0x08,0x00,0x00,0x00,0x00}; memcpy(rows, d, 7); break; }
        case '(': { uint8_t d[7] = {0x02,0x04,0x08,0x08,0x08,0x04,0x02}; memcpy(rows, d, 7); break; }
        case ')': { uint8_t d[7] = {0x08,0x04,0x02,0x02,0x02,0x04,0x08}; memcpy(rows, d, 7); break; }
        case '*': { uint8_t d[7] = {0x00,0x15,0x0E,0x1F,0x0E,0x15,0x00}; memcpy(rows, d, 7); break; }
        case '+': { uint8_t d[7] = {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}; memcpy(rows, d, 7); break; }
        case ',': { uint8_t d[7] = {0x00,0x00,0x00,0x00,0x04,0x04,0x08}; memcpy(rows, d, 7); break; }
        case '-': { uint8_t d[7] = {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}; memcpy(rows, d, 7); break; }
        case '.': { uint8_t d[7] = {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}; memcpy(rows, d, 7); break; }
        case '/': { uint8_t d[7] = {0x01,0x02,0x04,0x04,0x08,0x10,0x00}; memcpy(rows, d, 7); break; }
        case ':': { uint8_t d[7] = {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00}; memcpy(rows, d, 7); break; }
        case '=': { uint8_t d[7] = {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}; memcpy(rows, d, 7); break; }
        case '>': { uint8_t d[7] = {0x10,0x08,0x04,0x02,0x04,0x08,0x10}; memcpy(rows, d, 7); break; }
        case '@': { uint8_t d[7] = {0x0E,0x11,0x17,0x15,0x17,0x10,0x0E}; memcpy(rows, d, 7); break; }
        case '[': { uint8_t d[7] = {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}; memcpy(rows, d, 7); break; }
        case '\\': { uint8_t d[7] = {0x10,0x08,0x04,0x04,0x02,0x01,0x00}; memcpy(rows, d, 7); break; }
        case ']': { uint8_t d[7] = {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}; memcpy(rows, d, 7); break; }
        case '^': { uint8_t d[7] = {0x04,0x0A,0x11,0x00,0x00,0x00,0x00}; memcpy(rows, d, 7); break; }
        case '_': { uint8_t d[7] = {0x00,0x00,0x00,0x00,0x00,0x00,0x1F}; memcpy(rows, d, 7); break; }
        case '`': { uint8_t d[7] = {0x08,0x04,0x02,0x00,0x00,0x00,0x00}; memcpy(rows, d, 7); break; }
        case '|': { uint8_t d[7] = {0x04,0x04,0x04,0x04,0x04,0x04,0x04}; memcpy(rows, d, 7); break; }
        case '~': { uint8_t d[7] = {0x00,0x00,0x08,0x15,0x02,0x00,0x00}; memcpy(rows, d, 7); break; }
        case '0': { uint8_t d[7] = {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}; memcpy(rows, d, 7); break; }
        case '1': { uint8_t d[7] = {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}; memcpy(rows, d, 7); break; }
        case '2': { uint8_t d[7] = {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}; memcpy(rows, d, 7); break; }
        case '3': { uint8_t d[7] = {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}; memcpy(rows, d, 7); break; }
        case '4': { uint8_t d[7] = {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}; memcpy(rows, d, 7); break; }
        case '5': { uint8_t d[7] = {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}; memcpy(rows, d, 7); break; }
        case '6': { uint8_t d[7] = {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}; memcpy(rows, d, 7); break; }
        case '7': { uint8_t d[7] = {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}; memcpy(rows, d, 7); break; }
        case '8': { uint8_t d[7] = {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}; memcpy(rows, d, 7); break; }
        case '9': { uint8_t d[7] = {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}; memcpy(rows, d, 7); break; }
        case 'A': { uint8_t d[7] = {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}; memcpy(rows, d, 7); break; }
        case 'B': { uint8_t d[7] = {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}; memcpy(rows, d, 7); break; }
        case 'C': { uint8_t d[7] = {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}; memcpy(rows, d, 7); break; }
        case 'D': { uint8_t d[7] = {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}; memcpy(rows, d, 7); break; }
        case 'E': { uint8_t d[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}; memcpy(rows, d, 7); break; }
        case 'F': { uint8_t d[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}; memcpy(rows, d, 7); break; }
        case 'G': { uint8_t d[7] = {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}; memcpy(rows, d, 7); break; }
        case 'H': { uint8_t d[7] = {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}; memcpy(rows, d, 7); break; }
        case 'I': { uint8_t d[7] = {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}; memcpy(rows, d, 7); break; }
        case 'J': { uint8_t d[7] = {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}; memcpy(rows, d, 7); break; }
        case 'K': { uint8_t d[7] = {0x11,0x12,0x14,0x18,0x14,0x12,0x11}; memcpy(rows, d, 7); break; }
        case 'L': { uint8_t d[7] = {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}; memcpy(rows, d, 7); break; }
        case 'M': { uint8_t d[7] = {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}; memcpy(rows, d, 7); break; }
        case 'N': { uint8_t d[7] = {0x11,0x19,0x15,0x13,0x11,0x11,0x11}; memcpy(rows, d, 7); break; }
        case 'O': { uint8_t d[7] = {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}; memcpy(rows, d, 7); break; }
        case 'P': { uint8_t d[7] = {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}; memcpy(rows, d, 7); break; }
        case 'Q': { uint8_t d[7] = {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}; memcpy(rows, d, 7); break; }
        case 'R': { uint8_t d[7] = {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}; memcpy(rows, d, 7); break; }
        case 'S': { uint8_t d[7] = {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}; memcpy(rows, d, 7); break; }
        case 'T': { uint8_t d[7] = {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}; memcpy(rows, d, 7); break; }
        case 'U': { uint8_t d[7] = {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}; memcpy(rows, d, 7); break; }
        case 'V': { uint8_t d[7] = {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}; memcpy(rows, d, 7); break; }
        case 'W': { uint8_t d[7] = {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}; memcpy(rows, d, 7); break; }
        case 'X': { uint8_t d[7] = {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}; memcpy(rows, d, 7); break; }
        case 'Y': { uint8_t d[7] = {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}; memcpy(rows, d, 7); break; }
        case 'Z': { uint8_t d[7] = {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}; memcpy(rows, d, 7); break; }
        default: break;
    }
}

static void draw_glyph(SDL_Renderer *ren, char ch, int x, int y, int scale) {
    uint8_t rows[7];
    get_glyph_5x7(ch, rows);
    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (rows[r] & (1u << (4 - c))) {
                SDL_Rect px = {x + c * scale, y + r * scale, scale, scale};
                SDL_RenderFillRect(ren, &px);
            }
        }
    }
}

static void draw_text(SDL_Renderer *ren, const char *s, int x, int y, int scale) {
    int adv = 6 * scale;
    for (size_t i = 0; s[i] != '\0'; ++i) {
        if (s[i] != ' ') {
            draw_glyph(ren, s[i], x + (int)i * adv, y, scale);
        }
    }
}

static int point_in_rect(int px, int py, SDL_Rect r) {
    return px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h;
}

static int run_sdl_gui(
    RGBColor initial_rgb,
    int sound,
    double bpm,
    double fps,
    const char *export_wav
) {
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "Error: SDL_Init failed: %s\n", SDL_GetError());
        return -1;
    }

    const int scale = 2;
    const int cell_w = 6 * scale;
    const int cell_h = 9 * scale;
    const int pad = 14;
    const int anim_w = WIDTH * cell_w;
    const int anim_h = HEIGHT * cell_h;
    const int ui_h = 178;
    const int win_w = anim_w + pad * 2;
    const int win_h = anim_h + pad * 2 + ui_h;

    SDL_Window *win = SDL_CreateWindow(
        "Christmas ASCII Animator (C + SDL2)",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        win_w,
        win_h,
        SDL_WINDOW_SHOWN
    );
    if (!win) {
        fprintf(stderr, "Error: SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return -1;
    }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) {
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!ren) {
        fprintf(stderr, "Error: SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return -1;
    }

    double onsets[MELODY_LEN];
    size_t onset_count = 0;
    double total_duration = 0.0;
    char tmp_wav[512];
    int use_tmp = 0;
    const char *wav_path = export_wav;
    if (!wav_path) {
        make_temp_wav_path(tmp_wav, sizeof(tmp_wav));
        wav_path = tmp_wav;
        use_tmp = 1;
    }
    if (!synthesize_jingle_bells_wav(wav_path, bpm, onsets, &onset_count, &total_duration)) {
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return -1;
    }

    AudioHandle audio;
    int sound_enabled = sound;
    audio_start(&audio, wav_path, sound_enabled);

    RGBColor color = initial_rgb;
    int dragging = -1;
    int running = 1;
    int frames = 0;
    double start_time = monotonic_seconds();
    double frame_interval = 1.0 / fps;

    int panel_y = anim_h + pad * 2;
    int bar_x = pad + 36;
    int bar_w = win_w - pad * 2 - 110;
    SDL_Rect sliders[3];
    for (int i = 0; i < 3; ++i) {
        sliders[i].x = bar_x;
        sliders[i].y = panel_y + 42 + i * 28;
        sliders[i].w = bar_w;
        sliders[i].h = 18;
    }

    SDL_Rect restart_btn = {win_w - pad - 110, panel_y + 8, 110, 24};
    SDL_Rect mute_btn = {win_w - pad - 230, panel_y + 8, 110, 24};

    SDL_Rect preset_btns[PRESET_COUNT];
    int btn_gap = 6;
    int btn_w = (win_w - pad * 2 - btn_gap * ((int)PRESET_COUNT - 1)) / (int)PRESET_COUNT;
    for (size_t i = 0; i < PRESET_COUNT; ++i) {
        preset_btns[i].x = pad + (int)i * (btn_w + btn_gap);
        preset_btns[i].y = panel_y + 132;
        preset_btns[i].w = btn_w;
        preset_btns[i].h = 30;
    }

    char canvas[HEIGHT][WIDTH];

    while (running && !g_stop) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = 0;
            } else if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_ESCAPE || k == SDLK_q) {
                    running = 0;
                } else if (k == SDLK_r) {
                    start_time = monotonic_seconds();
                    frames = 0;
                    audio_stop(&audio);
                    audio_start(&audio, wav_path, sound_enabled);
                } else if (k >= SDLK_1 && k < SDLK_1 + (SDL_Keycode)PRESET_COUNT) {
                    color = COLOR_PRESETS[k - SDLK_1].rgb;
                }
            } else if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
                int mx = ev.button.x;
                int my = ev.button.y;
                for (int i = 0; i < 3; ++i) {
                    if (point_in_rect(mx, my, sliders[i])) {
                        dragging = i;
                        int val = (int)llround(((double)(mx - sliders[i].x) / (double)sliders[i].w) * 255.0);
                        if (val < 0) val = 0;
                        if (val > 255) val = 255;
                        if (i == 0) color.r = (uint8_t)val;
                        else if (i == 1) color.g = (uint8_t)val;
                        else color.b = (uint8_t)val;
                    }
                }
                for (size_t i = 0; i < PRESET_COUNT; ++i) {
                    if (point_in_rect(mx, my, preset_btns[i])) {
                        color = COLOR_PRESETS[i].rgb;
                    }
                }
                if (point_in_rect(mx, my, restart_btn)) {
                    start_time = monotonic_seconds();
                    frames = 0;
                    audio_stop(&audio);
                    audio_start(&audio, wav_path, sound_enabled);
                } else if (point_in_rect(mx, my, mute_btn)) {
                    sound_enabled = !sound_enabled;
                    if (!sound_enabled) {
                        audio_stop(&audio);
                    }
                }
            } else if (ev.type == SDL_MOUSEMOTION && dragging >= 0) {
                int mx = ev.motion.x;
                int val = (int)llround(((double)(mx - sliders[dragging].x) / (double)sliders[dragging].w) * 255.0);
                if (val < 0) val = 0;
                if (val > 255) val = 255;
                if (dragging == 0) color.r = (uint8_t)val;
                else if (dragging == 1) color.g = (uint8_t)val;
                else color.b = (uint8_t)val;
            } else if (ev.type == SDL_MOUSEBUTTONUP && ev.button.button == SDL_BUTTON_LEFT) {
                dragging = -1;
            }
        }

        double elapsed = monotonic_seconds() - start_time;
        if (elapsed > total_duration) {
            start_time = monotonic_seconds();
            frames = 0;
            elapsed = 0.0;
            audio_stop(&audio);
            audio_start(&audio, wav_path, sound_enabled);
        }

        build_canvas(canvas, elapsed, total_duration, onsets, onset_count, frames);

        SDL_SetRenderDrawColor(ren, 11, 16, 32, 255);
        SDL_RenderClear(ren);

        SDL_SetRenderDrawColor(ren, color.r, color.g, color.b, 255);
        for (int y = 0; y < HEIGHT; ++y) {
            for (int x = 0; x < WIDTH; ++x) {
                if (canvas[y][x] != ' ') {
                    draw_glyph(ren, canvas[y][x], pad + x * cell_w, pad + y * cell_h, scale);
                }
            }
        }

        SDL_Rect panel = {0, panel_y, win_w, ui_h};
        SDL_SetRenderDrawColor(ren, 17, 24, 39, 255);
        SDL_RenderFillRect(ren, &panel);

        SDL_Rect swatch = {pad, panel_y + 8, 28, 24};
        SDL_SetRenderDrawColor(ren, color.r, color.g, color.b, 255);
        SDL_RenderFillRect(ren, &swatch);
        SDL_SetRenderDrawColor(ren, 229, 231, 235, 255);
        SDL_RenderDrawRect(ren, &swatch);

        char header[64];
        snprintf(
            header,
            sizeof(header),
            "RGB(%3u,%3u,%3u) #%02X%02X%02X",
            (unsigned)color.r,
            (unsigned)color.g,
            (unsigned)color.b,
            (unsigned)color.r,
            (unsigned)color.g,
            (unsigned)color.b
        );
        SDL_SetRenderDrawColor(ren, 229, 231, 235, 255);
        draw_text(ren, header, pad + 40, panel_y + 13, 2);

        SDL_SetRenderDrawColor(ren, 31, 41, 55, 255);
        SDL_RenderFillRect(ren, &restart_btn);
        SDL_RenderFillRect(ren, &mute_btn);
        SDL_SetRenderDrawColor(ren, 249, 250, 251, 255);
        draw_text(ren, "RESTART", restart_btn.x + 14, restart_btn.y + 5, 2);
        draw_text(ren, sound_enabled ? "SOUND ON" : "MUTED", mute_btn.x + 10, mute_btn.y + 5, 2);

        const uint8_t ch_vals[3] = {color.r, color.g, color.b};
        const char *ch_lbl[3] = {"R", "G", "B"};
        const RGBColor ch_col[3] = {{239, 68, 68}, {34, 197, 94}, {59, 130, 246}};

        for (int i = 0; i < 3; ++i) {
            SDL_SetRenderDrawColor(ren, ch_col[i].r, ch_col[i].g, ch_col[i].b, 255);
            draw_text(ren, ch_lbl[i], pad + 8, sliders[i].y + 2, 2);

            SDL_SetRenderDrawColor(ren, 31, 41, 55, 255);
            SDL_RenderFillRect(ren, &sliders[i]);

            int fill_w = (int)llround(((double)ch_vals[i] / 255.0) * (double)sliders[i].w);
            SDL_Rect fill = {sliders[i].x, sliders[i].y, fill_w, sliders[i].h};
            SDL_SetRenderDrawColor(ren, ch_col[i].r, ch_col[i].g, ch_col[i].b, 255);
            SDL_RenderFillRect(ren, &fill);

            SDL_Rect knob = {sliders[i].x + fill_w - 4, sliders[i].y - 2, 8, sliders[i].h + 4};
            SDL_SetRenderDrawColor(ren, 249, 250, 251, 255);
            SDL_RenderFillRect(ren, &knob);

            char val_str[8];
            snprintf(val_str, sizeof(val_str), "%3u", (unsigned)ch_vals[i]);
            draw_text(ren, val_str, sliders[i].x + sliders[i].w + 14, sliders[i].y + 2, 2);
        }

        for (size_t i = 0; i < PRESET_COUNT; ++i) {
            RGBColor p = COLOR_PRESETS[i].rgb;
            SDL_SetRenderDrawColor(ren, p.r, p.g, p.b, 255);
            SDL_RenderFillRect(ren, &preset_btns[i]);
            double lum = p.r * 0.299 + p.g * 0.587 + p.b * 0.114;
            if (lum > 150.0) {
                SDL_SetRenderDrawColor(ren, 11, 16, 32, 255);
            } else {
                SDL_SetRenderDrawColor(ren, 249, 250, 251, 255);
            }
            int txt_w = (int)strlen(COLOR_PRESETS[i].name) * 12;
            int tx = preset_btns[i].x + (preset_btns[i].w - txt_w) / 2;
            if (tx < preset_btns[i].x + 2) tx = preset_btns[i].x + 2;
            draw_text(ren, COLOR_PRESETS[i].name, tx, preset_btns[i].y + 8, 2);
        }

        SDL_RenderPresent(ren);
        frames++;
        sleep_seconds(frame_interval);
    }

    audio_stop(&audio);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    if (use_tmp) {
        remove(tmp_wav);
    }
    return frames;
}
#endif

static int run_animation(
    const char *color_spec,
    int r_override,
    int g_override,
    int b_override,
    int sound,
    double bpm,
    double fps,
    int fast,
    const char *export_wav,
    int gui
) {
    RGBColor rgb;
    if (!parse_color_rgb(color_spec, r_override, g_override, b_override, &rgb)) {
        fprintf(stderr, "Error: Invalid color specification '%s' or RGB override.\n", color_spec);
        return -1;
    }

    signal(SIGINT, handle_sigint);

    if (gui) {
#if defined(USE_SDL2) && USE_SDL2
        return run_sdl_gui(rgb, sound, bpm, fps, export_wav);
#else
        fprintf(stderr, "Error: Built without SDL2 GUI support. Recompile with -DUSE_SDL2=1.\n");
        return -1;
#endif
    }

    enable_vt_mode();

    char color_code[32];
    rgb_to_ansi(rgb, color_code, sizeof(color_code));

    double effective_bpm = fast ? bpm * 4.0 : bpm;
    double onsets[MELODY_LEN];
    size_t onset_count = 0;
    double total_duration = 0.0;

    char tmp_wav[512];
    int use_tmp = 0;
    const char *wav_path = export_wav;
    if (!wav_path && sound && !fast) {
        make_temp_wav_path(tmp_wav, sizeof(tmp_wav));
        wav_path = tmp_wav;
        use_tmp = 1;
    }

    if (wav_path) {
        if (!synthesize_jingle_bells_wav(wav_path, effective_bpm, onsets, &onset_count, &total_duration)) {
            fprintf(stderr, "Error: Failed to synthesize WAV file '%s'.\n", wav_path);
            return -1;
        }
    } else {
        total_duration = compute_note_onsets(effective_bpm, onsets, &onset_count);
    }

    AudioHandle audio;
    audio_start(&audio, wav_path, sound && !fast);

    int is_tty = stdout_is_tty();
    if (is_tty) {
        fputs(HIDE_CURSOR CLEAR_SCREEN, stdout);
        fflush(stdout);
    }

    char canvas[HEIGHT][WIDTH];
    char frame_buf[(WIDTH + 1) * HEIGHT + 1];
    double frame_interval = 1.0 / fps;
    double start_time = monotonic_seconds();
    int frames = 0;

    while (!g_stop) {
        double elapsed = monotonic_seconds() - start_time;
        if (elapsed > total_duration) {
            break;
        }
        build_canvas(canvas, elapsed, total_duration, onsets, onset_count, frames);
        canvas_to_string(canvas, frame_buf);
        if (is_tty) {
            printf("%s%s%s%s\n", CURSOR_HOME, color_code, frame_buf, ANSI_RESET);
            fflush(stdout);
        } else if (frames == 0) {
            printf("%s%s%s\n", color_code, frame_buf, ANSI_RESET);
            fflush(stdout);
        }
        frames++;
        double next_tick = start_time + (double)frames * frame_interval;
        sleep_seconds(next_tick - monotonic_seconds());
    }

    audio_stop(&audio);
    if (is_tty) {
        fputs(ANSI_RESET SHOW_CURSOR "\n", stdout);
        fflush(stdout);
    }
    if (use_tmp) {
        remove(tmp_wav);
    }
    return frames;
}

static int run_self_tests(void) {
    RGBColor rgb;
    char ansi[32];

    if (!parse_color_rgb("blue", -1, -1, -1, &rgb)) return 1;
    if (rgb.r != 30 || rgb.g != 144 || rgb.b != 255) return 2;

    if (!parse_color_rgb("blue", 12, 34, 56, &rgb)) return 3;
    if (rgb.r != 12 || rgb.g != 34 || rgb.b != 56) return 4;

    if (!parse_color_rgb("200,100,50", -1, -1, -1, &rgb)) return 5;
    if (rgb.r != 200 || rgb.g != 100 || rgb.b != 50) return 6;

    if (!parse_color_rgb("#0A1B2C", -1, -1, -1, &rgb)) return 7;
    if (rgb.r != 10 || rgb.g != 27 || rgb.b != 44) return 8;

    rgb_to_ansi(rgb, ansi, sizeof(ansi));
    if (strcmp(ansi, "\033[38;2;10;27;44m") != 0) return 9;

    if (parse_color_rgb("invalid", -1, -1, -1, &rgb)) return 10;
    if (parse_color_rgb("300,0,0", -1, -1, -1, &rgb)) return 11;

    double onsets[MELODY_LEN];
    size_t count = 0;
    double dur = compute_note_onsets(185.0, onsets, &count);
    if (count < 40 || dur < 10.0) return 12;

    int bell_state = 2;
    double bell_energy = 0.0;
    int bell_idx = 0;
    get_bell_dynamics(onsets[0] + 0.01, onsets, count, &bell_state, &bell_energy, &bell_idx);
    if (bell_state == 2 || bell_energy <= 0.5) return 13;

    char canvas[HEIGHT][WIDTH];
    char f1[(WIDTH + 1) * HEIGHT + 1];
    char f2[(WIDTH + 1) * HEIGHT + 1];
    build_canvas(canvas, dur * 0.10, dur, onsets, count, 1);
    canvas_to_string(canvas, f1);
    build_canvas(canvas, dur * 0.14, dur, onsets, count, 5);
    canvas_to_string(canvas, f2);
    if (strcmp(f1, f2) == 0) return 14;

    build_canvas(canvas, dur * 0.45, dur, onsets, count, 12);
    canvas_to_string(canvas, f1);
    if (strstr(f1, "\033[") != NULL) return 15;

    build_canvas(canvas, dur * 0.72, dur, onsets, count, 20);
    canvas_to_string(canvas, f2);
    if (strcmp(f1, f2) == 0) return 16;

    char wav_path[512];
    make_temp_wav_path(wav_path, sizeof(wav_path));
    if (!synthesize_jingle_bells_wav(wav_path, 185.0, onsets, &count, &dur)) return 17;
    FILE *fp = fopen(wav_path, "rb");
    if (!fp) return 18;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fclose(fp);
    remove(wav_path);
    if (sz < 50000) return 19;

    int frames = run_animation("blue", -1, -1, -1, 0, 185.0, 8.0, 1, NULL, 0);
    if (frames < 5) return 20;

    printf("All C self-tests passed (%d smoke frames rendered).\n", frames);
    return 0;
}

static void print_presets(void) {
    for (size_t i = 0; i < PRESET_COUNT; ++i) {
        RGBColor c = COLOR_PRESETS[i].rgb;
        printf(
            "%-10s RGB(%3u, %3u, %3u)  #%02X%02X%02X\n",
            COLOR_PRESETS[i].name,
            (unsigned)c.r,
            (unsigned)c.g,
            (unsigned)c.b,
            (unsigned)c.r,
            (unsigned)c.g,
            (unsigned)c.b
        );
    }
}

static void print_usage(const char *prog) {
    printf(
        "Usage: %s [--color PRESET|#RRGGBB|R,G,B] [--r 0-255] [--g 0-255] [--b 0-255] "
        "[--list-presets] [--gui] [--no-sound] [--bpm FLOAT] [--fps FLOAT] [--fast] [--export-wav PATH] [--test]\n",
        prog
    );
}

int main(int argc, char **argv) {
    const char *color = "blue";
    int r_override = -1;
    int g_override = -1;
    int b_override = -1;
    int sound = 1;
    double bpm = 185.0;
    double fps = 24.0;
    int fast = 0;
    int gui = 0;
    const char *export_wav = NULL;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--color") == 0 && i + 1 < argc) {
            color = argv[++i];
        } else if (strcmp(argv[i], "--r") == 0 && i + 1 < argc) {
            if (!parse_int_channel(argv[++i], &r_override)) {
                fprintf(stderr, "Error: --r must be 0-255.\n");
                return 2;
            }
        } else if (strcmp(argv[i], "--g") == 0 && i + 1 < argc) {
            if (!parse_int_channel(argv[++i], &g_override)) {
                fprintf(stderr, "Error: --g must be 0-255.\n");
                return 2;
            }
        } else if (strcmp(argv[i], "--b") == 0 && i + 1 < argc) {
            if (!parse_int_channel(argv[++i], &b_override)) {
                fprintf(stderr, "Error: --b must be 0-255.\n");
                return 2;
            }
        } else if (strcmp(argv[i], "--list-presets") == 0) {
            print_presets();
            return 0;
        } else if (strcmp(argv[i], "--gui") == 0) {
            gui = 1;
        } else if (strcmp(argv[i], "--no-sound") == 0) {
            sound = 0;
        } else if (strcmp(argv[i], "--bpm") == 0 && i + 1 < argc) {
            bpm = atof(argv[++i]);
        } else if (strcmp(argv[i], "--fps") == 0 && i + 1 < argc) {
            fps = atof(argv[++i]);
        } else if (strcmp(argv[i], "--fast") == 0) {
            fast = 1;
        } else if (strcmp(argv[i], "--export-wav") == 0 && i + 1 < argc) {
            export_wav = argv[++i];
        } else if (strcmp(argv[i], "--test") == 0) {
            return run_self_tests();
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Unknown argument: %s\n", argv[i]);
            print_usage(argv[0]);
            return 2;
        }
    }

    if (bpm <= 0.0 || fps <= 0.0) {
        fprintf(stderr, "Error: --bpm and --fps must be positive numbers.\n");
        return 2;
    }

    int frames = run_animation(
        color,
        r_override,
        g_override,
        b_override,
        sound,
        bpm,
        fps,
        fast,
        export_wav,
        gui
    );
    return frames < 0 ? 2 : 0;
}
