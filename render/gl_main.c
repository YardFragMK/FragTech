#include "r_public.h"
#include "gl_main.h"
#include <Windows.h>
#include <gl/GL.h>

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

void gl_draw_test_triangle(void) {
	glBegin(GL_TRIANGLES);
	glColor3f(1.0f, 0.2f, 0.2f);
	glVertex2f(0.0f, 0.5f);

	glColor3f(0.2f, 1.0f, 0.2f);
	glVertex2f(-0.5f, -0.5f);

	glColor3f(0.2f, 0.4f, 1.0f);
	glVertex2f(0.5f, -0.5f);
	glEnd();
}

bool gl_ctx_init(gl_ctx_t* ctx, void* native_win, int width, int height) {
	if (!ctx || !native_win) {
		return false;
	}

	HWND hwnd = (HWND)native_win;
	HDC hdc = GetDC(hwnd);
	if (!hdc) {
		return false;
	}

	PIXELFORMATDESCRIPTOR pfd = { 0 };
	pfd.nSize = sizeof(pfd);
	pfd.nVersion = 1;
	pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.cColorBits = 32;
	pfd.cDepthBits = 24;
	pfd.iLayerType = PFD_MAIN_PLANE;

	int pixel_format = ChoosePixelFormat(hdc, &pfd);
	if (pixel_format == 0 || !SetPixelFormat(hdc, pixel_format, &pfd)) {
		ReleaseDC(hwnd, hdc);
		return false;
	}

	HGLRC hglrc = wglCreateContext(hdc);
	if (!hglrc || !wglMakeCurrent(hdc, hglrc)) {
		if (hglrc) {
			wglDeleteContext(hglrc);
		}
		ReleaseDC(hwnd, hdc);
		return false;
	}

	ctx->hwnd = (void*)hwnd;
	ctx->hdc = (void*)hdc;
	ctx->hglrc = (void*)hglrc;
	ctx->width = width;
	ctx->height = height;
	ctx->ready = true;

	glViewport(0, 0, width, height);
	return true;

}


void gl_ctx_resize(gl_ctx_t* ctx, int width, int height) {
	if (!ctx || !ctx->ready || width <= 0 || height <= 0) {
		return;
	}
	ctx->width = width;
	ctx->height = height;
	glViewport(0, 0, width, height);
}

void gl_ctx_render_frame(gl_ctx_t* ctx, float r, float g, float b) {
	if (!ctx || !ctx->ready) {
		return;
	}

	glClearColor(r, g, b, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//
	gl_draw_test_triangle();
	//

	SwapBuffers((HDC)ctx->hdc);
}

void gl_ctx_shutdown(gl_ctx_t* ctx) {
	if (!ctx) {
		return;
	}

	wglMakeCurrent(NULL, NULL);

	if (ctx->hglrc) {
		wglDeleteContext((HGLRC)ctx->hglrc);
		ctx->hglrc = NULL;
	}

	if (ctx->hwnd && ctx->hdc) {
		ReleaseDC((HWND)ctx->hwnd, (HDC)ctx->hdc);
		ctx->hdc = NULL;
	}

	ctx->hwnd = NULL;
	ctx->ready = false;
}





