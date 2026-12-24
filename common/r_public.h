#pragma once
#include "f_types.h"

#define REF_API_VERSION 001
typedef struct {
	void(*log_msg)(const char* text);
}ref_import_t;

typedef struct {
	int api_version;
	bool(*r_init)(void* native_win, int width, int height);
	void(*r_resize)(int width, int height);
	void(*r_frame)(float clear_r, float clear_g, float clear_b);
	void(*r_shutdown)(void);
}ref_export_t;

typedef ref_export_t(*get_ref_api_fn)(ref_import_t imp);