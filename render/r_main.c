#include "r_public.h"
#include "gl_main.h"

static ref_import_t g_imp = { 0 };
static gl_ctx_t g_ctx = { 0 };

bool r_init(void* native_win, int width, int height) {
	return gl_ctx_init(&g_ctx, native_win, width, height);
}

void r_resize(int width, int height) {
	gl_ctx_resize(&g_ctx, width, height);
}

void r_frame(float clear_r, float clear_g, float clear_b) {
	gl_ctx_render_frame(&g_ctx, clear_r, clear_g, clear_b);
}

void r_shutdown(void) {
	gl_ctx_shutdown(&g_ctx);
}

__declspec(dllexport) ref_export_t GetRefAPI(ref_import_t imp) {
	g_imp = imp;
	ref_export_t api = { 0 };
	api.api_version = REF_API_VERSION;
	api.r_init		= r_init;
	api.r_resize	= r_resize;
	api.r_frame		= r_frame;
	api.r_shutdown	= r_shutdown;
	return api;
}