#include "r_public.h"

static ref_import_t ri;

static bool gl_init(void* native_win, int width, int height) {
    (void)native_win; (void)width; (void)height;
    return true;
}

static void gl_resize(int width, int height) {
    (void)width; (void)height;
}

static void gl_render_frame(float clear_r, float clear_g, float clear_b) {
    (void)clear_r; (void)clear_g; (void)clear_b;
}

static void gl_shutdown(void) {}


