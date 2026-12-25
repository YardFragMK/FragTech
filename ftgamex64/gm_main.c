#include "f_types.h"
#include "gm_public.h"

static gm_import_t g_imp = { 0 };


bool gm_init(void) {
	return true;
}

void gm_shutdown(void) {

}

__declspec(dllexport) gm_export_t GetGameAPI(gm_import_t gm_imp) {
	g_imp = gm_imp;
	gm_export_t api = { 0 };
	api.api_version = GM_API_VERSION;
	api.gm_init = gm_init;
	api.gm_shutdown = gm_shutdown;
	return api;
}


