#pragma once
#include "r_public.h"

// ref_import_t ri;
typedef struct {
	void* hwnd;		//win32 HWND
	void* hdc;		//win32 HDC
	void* hglrc;	//opengl HGLRC
	int width;
	int height;
	bool ready;
} gl_ctx_t;


bool gl_ctx_init(gl_ctx_t* ctx, void* native_win, int width, int height);
void gl_ctx_resize(gl_ctx_t* ctx, int width, int height);
void gl_ctx_render_frame(gl_ctx_t* ctx, float clear_r, float clear_g, float clear_b);
void gl_ctx_shutdown(gl_ctx_t* ctxvoid);

