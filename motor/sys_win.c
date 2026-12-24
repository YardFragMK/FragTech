#include "f_types.h"
#include "r_public.h"
#include "windows.h"

typedef struct {
	void*	hwnd;
	int		window_width;
	int		window_height;
	bool	should_close;

} win_state_t;

typedef struct {
	void*		 module;
	ref_export_t api;
	bool		 loaded;
}ref_loader_t;

bool sys_load_renderer(ref_loader_t* rl, const char* dllname, ref_import_t imp) {
	if (!rl || !dllname) {
		return false;
	}

	rl->loaded = false;
	rl->module = (void*)LoadLibraryA(dllname);
	if (!rl->module) {

		imp.log_msg("HATA: render.dll yuklenemedi");
		return false;
	}

	get_ref_api_fn get_api = (get_ref_api_fn)GetProcAddress((HMODULE)rl->module, "GetRefAPI");
	if (!get_api) {
		imp.log_msg("HATA: GetRefAPI bulunamadi");
		FreeLibrary((HMODULE)rl->module);
		rl->module = NULL;
		return false;
	}

	rl->api = get_api(imp);

	// surum ve zorunlu fonksiyon kontrolu
	if(rl->api.api_version != REF_API_VERSION || !rl->api.r_init || !rl->api.r_frame) {
		imp.log_msg("HATA: render.dll API surumu ve fonksiyonlari gecersiz");
		FreeLibrary((HMODULE)rl->module);
		rl->module = NULL;
		return false;
	} 

	rl->loaded = true;
	return true;
}

void sys_unload_renderer(ref_loader_t* rl) {
	if (!rl) {
		return;
	}

	if (rl->loaded && rl->api.r_shutdown) {
		rl->api.r_shutdown();
	}

	if (rl->module) {
		FreeLibrary((HMODULE)rl->module);
		rl->module = NULL;
	}

	rl->loaded = false;
}


bool win_open(win_state_t *win, const char* title, int w, int h) {
	win->should_close = false;
	win->window_width =	900;
	win->window_height = 450;


	return win->hwnd != NULL;
}

bool win_pump(win_state_t* win) {

}

void engine_run(win_state_t* win, ref_export_t* ref) {
	int last_w = win->window_width;
	int last_h = win->window_height;

	while (!win->should_close) {
		win_pump(win);

		// kapatma emri varsa kapat
		if (win->should_close) {
			break;
		}
		// pencere boyutunda bir uyusmazlik varsa duzelt
		if (win->window_width != last_w || win->window_height != last_h) {
			last_w = win->window_width;
			last_h = win->window_height;
			ref->r_resize(last_w, last_h);
		}

		ref->r_frame(0.8f, 0.8f, 0.8f); // ekrani temizle
	}
}