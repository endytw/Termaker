/*	termaker-windows.c
	COPYRIGHT (C) 2026 Endy (endy.justatwink@gmail.com)
	Licensed under GNU GPL v3
	
	Github - https://github.com/endytw/Termaker
	
	Description:
	Logic file for Windows platform.
*/


#if !defined(_WIN32) && !defined(_WIN64)
	#error Incompatible operating system
#endif

/* Standard library */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

/* API for terminal control */
#include <windows.h>

/* Termaker's header */
#include "../termaker.h"

static HANDLE hOut;
static HANDLE hIn;
static WORD word;
static DWORD oldMode;
	
static CONSOLE_SCREEN_BUFFER_INFO scr_buffer;
static INPUT_RECORD input[128];
	
static const WORD foreg_color[10] = {
	FOREGROUND_RED,											/* Red */
	FOREGROUND_RED | FOREGROUND_GREEN,						/* Orange (Used yellow because orange is only 256bit color) */
	FOREGROUND_RED | FOREGROUND_GREEN,						/* Yellow */
	FOREGROUND_GREEN,										/* Green */
	FOREGROUND_GREEN | FOREGROUND_BLUE,						/* Cyan */
	FOREGROUND_BLUE,										/* Blue */
	FOREGROUND_BLUE | FOREGROUND_RED,						/* Magenta (Purple) */
	0,														/* Black */
	FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_RED,	/* White */
	FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_RED,	/* Reset to default (mean white) */
};
	
static const WORD backg_color[10] = {
	BACKGROUND_RED,
	BACKGROUND_RED | BACKGROUND_GREEN,
	BACKGROUND_RED | BACKGROUND_GREEN,
	BACKGROUND_GREEN,
	BACKGROUND_GREEN | BACKGROUND_BLUE,
	BACKGROUND_BLUE,
	BACKGROUND_BLUE | BACKGROUND_RED,
	0,
	BACKGROUND_BLUE | BACKGROUND_GREEN | BACKGROUND_RED,
	0,
};


DLL int init(void) {
	size_t scr_size;
	DWORD newMode;
	COORD start_point = {0, 0};
	DWORD written;
	
	
    hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    hIn  = GetStdHandle(STD_INPUT_HANDLE);
    
    GetConsoleScreenBufferInfo(hOut, &scr_buffer);
	word = scr_buffer.wAttributes;
    rows = scr_buffer.srWindow.Bottom - scr_buffer.srWindow.Top + 1;
    cols = scr_buffer.srWindow.Right - scr_buffer.srWindow.Left + 1;
    
    if (!GetConsoleMode(hIn, &oldMode)) return GET_CONSOLE_MODE_ERROR; /* Error while Getting console mode */
    
    newMode = (ENABLE_VIRTUAL_TERMINAL_INPUT | ENABLE_EXTENDED_FLAGS) & ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT);
    if (!SetConsoleMode(hIn, newMode)) return SET_CONSOLE_MODE_ERROR; /* Error while Setting console mode */
		
    SetConsoleCursorPosition(hOut, start_point);
    FillConsoleOutputCharacterA(hOut, ' ', (DWORD)(rows * cols), start_point, &written);
    FillConsoleOutputAttribute(hOut, word, (DWORD)(rows * cols), start_point, &written);
	
	scr_size = (size_t)(rows*cols);
	
	map = malloc(scr_size);
	if (!map) {
		perror("malloc(map)");
		return ALLOCATION_ERROR; /* Error while getting dynamic memory address */
	}
	memset(map, ' ', scr_size);
	
	attr_map = malloc(scr_size * sizeof(attr));
	if (!attr_map) {
		free(map);
		map = NULL;
		perror("malloc(attr_map)");
		return ALLOCATION_ERROR; /* Error while getting dynamic memory address */
	}
	memset(attr_map, 0, scr_size * sizeof(attr));
	
	fflush(stdout);
    return 0;
}

DLL int end(void) {
	COORD start_point = {0, 0};
	DWORD written;
	
		
	SetConsoleTextAttribute(hOut, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
	
    SetConsoleCursorPosition(hOut, start_point);
    FillConsoleOutputCharacterA(hOut, ' ', (DWORD)(rows * cols), start_point, &written);
    FillConsoleOutputAttribute(hOut, word, (DWORD)(rows * cols), start_point, &written);
        
    SetConsoleMode(hIn, oldMode);
	
	free(map);
	map = NULL;
	free(attr_map);
	attr_map = NULL;
    return 0;
}

DLL int reload_frame(void) {
	int old_cols = cols;
	int old_rows = rows;
	size_t scr_size;
	size_t old_scr_size;
	unsigned char *old_map;
	attr *old_attr_map;
	
	
	GetConsoleScreenBufferInfo(hOut, &scr_buffer);
    rows = scr_buffer.srWindow.Bottom - scr_buffer.srWindow.Top + 1;
    cols = scr_buffer.srWindow.Right - scr_buffer.srWindow.Left + 1;
	
	if (old_rows != rows || old_cols != cols) {
		scr_size = (size_t)(rows*cols);
		old_scr_size = (size_t)(old_rows*old_cols);
		
		old_map = malloc(old_scr_size);
		if (!old_map) return ALLOCATION_ERROR;
		memcpy(old_map, map, old_scr_size);
		
		old_attr_map = malloc(old_scr_size*sizeof(attr));
		if (!old_attr_map) {
			free(old_map);
			return ALLOCATION_ERROR;
		}
		memcpy(old_attr_map, attr_map, old_scr_size*sizeof(attr));
		
		free(map);
		free(attr_map);
		
		map = malloc(scr_size);
		if (!map) {
			free(old_map);
			free(old_attr_map);
			return ALLOCATION_ERROR;
		}
		memset(map, ' ', scr_size);
		
		attr_map = malloc(scr_size*sizeof(attr));
		if (!attr_map) {
			free(old_map);
			free(old_attr_map);
			free(map);
			map = NULL;
			return ALLOCATION_ERROR;
		}
		memset(attr_map, 0, scr_size*sizeof(attr));
		
		if (old_scr_size >= scr_size) {
			memcpy(map, old_map, scr_size);
			memcpy(attr_map, old_attr_map, scr_size * sizeof(attr));
		} else {
			memcpy(map, old_map, old_scr_size);
			memcpy(attr_map, old_attr_map, old_scr_size * sizeof(attr));
		}
		
		free(old_map);
		free(old_attr_map);
	}
	return 0;
}

DLL int flush(void) {
	size_t scr_size = (size_t)(rows*cols);
	DWORD written;
	COORD start_point = {0, 0};
	WORD *attrs;
	size_t i;
	
	
	if (scr_size == 0) return BAD_VALUE;
	
	attrs = malloc(scr_size*sizeof(WORD));
	if (!attrs) return ALLOCATION_ERROR;

	for (i = 0; i < scr_size; i++) attrs[i] = attr_convert(attr_map[i]);

	SetConsoleCursorPosition(hOut, start_point);
	WriteConsoleOutputCharacterA(hOut, (char*)map, (DWORD)(rows * cols), start_point, &written);
	WriteConsoleOutputAttribute(hOut, attrs, (DWORD)(rows * cols), start_point, &written);

	free(attrs);
	move(0, 0);
	return 0;
}

DLL int getkey(void) {
	DWORD i;
    DWORD localNumRead = 0;
	
	
    if (!ReadConsoleInputW(hIn, input, 128, &localNumRead)) return CANT_GET_KEY;
			
    for (i = 0; i < localNumRead; i++) {
        if (input[i].EventType == KEY_EVENT && input[i].Event.KeyEvent.bKeyDown) {
            WORD vkey = input[i].Event.KeyEvent.wVirtualKeyCode;
            WCHAR ch = input[i].Event.KeyEvent.uChar.UnicodeChar;

            if (vkey == VK_SHIFT || vkey == VK_CONTROL || vkey == VK_MENU) continue;
            if (vkey == 0 && ch == 0) continue;

            if (vkey != 0) return (int)vkey;

            return (int)ch;
        }
    }
	
    return CANT_GET_KEY;
}

DLL void clean(void) {
	size_t scr_size = (size_t)(rows * cols);
	COORD start_point = {0, 0};
    DWORD written;
	
	
    SetConsoleTextAttribute(hOut, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    SetConsoleCursorPosition(hOut, start_point);
    FillConsoleOutputCharacterA(hOut, ' ', (DWORD)(rows * cols), start_point, &written);
    FillConsoleOutputAttribute(hOut, word, (DWORD)(rows * cols), start_point, &written);
	
	memset(map, ' ', scr_size);
    memset(attr_map, 0, scr_size * sizeof(attr));
    
    pos.x = 0;
    pos.y = 0;
    
    memset(&current_print_attr, 0, sizeof(attr));
    
    return;
}

DLL WORD attr_convert(attr attributes) {
	WORD convert = 0;
	int fg;
	int bg;
	
    if (!attributes.is_active) {
        convert |= foreg_color[8];
        convert |= backg_color[7];
        return convert;
    }
    
    fg = (attributes.fg_color >= 0 && attributes.fg_color <= 9) ? attributes.fg_color : 8;
    bg = (attributes.bg_color >= 0 && attributes.bg_color <= 9) ? attributes.bg_color : 7;
	
	convert |= foreg_color[fg];
	convert |= backg_color[bg];

	if (attributes.is_bold) convert |= FOREGROUND_INTENSITY;
	if (attributes.is_underlined) convert |= COMMON_LVB_UNDERSCORE;
	
	return convert;
}