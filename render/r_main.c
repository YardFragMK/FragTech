#include "r_public.h"
#include "gl_main.c"

__declspec(dllexport) ref_export_t GetRefAPI(ref_import_t imp) {
	ref_export_t api = { 0 };
	api.r_init		= gl_init;
	api.r_resize	= gl_resize;
	api.r_frame		= gl_render_frame;
	api.r_shutdown	= gl_shutdown;
	return api;
}