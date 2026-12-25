#pragma once
#include "f_types.h"

#define GM_API_VERSION 1

typedef struct {
	void(*log_msg)(const char* text);
}gm_import_t;

typedef struct {
	int api_version;
	bool(*gm_init)(void* native_win, int width, int height);
	void(*gm_shutdown)(void);
}gm_export_t;

typedef gm_export_t(*get_game_api_fn)(gm_import_t imp);