/*  termaker.c
	COPYRIGHT (C) 2026 Endy (endy.justatwink@gmail.com)
    Licensed under GNU GPL v3

    Github - https://github.com/endytw/Termaker
    
    Description:
    Main Termaker's logic file.
*/

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "termaker.h"

#if defined(_WIN32) || defined(_WIN64)
	#include <windows.h>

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
#else
    #include <unistd.h>
    #include <sys/ioctl.h>
	#include <termios.h>
	#include <fcntl.h>
	#include <errno.h>

    static struct winsize window;
	
	static char* foreg_color[10] = {
		"\033[31m", /* Red */
		"\033[33m", /* Orange (Used yellow because orange is only 256bit color) */
		"\033[33m", /* Yellow */
		"\033[32m", /* Green */
		"\033[36m", /* Cyan */
		"\033[34m", /* Blue */
		"\033[35m", /* Magenta (Purple) */
		"\033[30m", /* Black */
		"\033[37m", /* White */
		"\033[37m", /* Reset to default (mean white) */
	};
	
	static char* backg_color[10] = {
		"\033[41m",
		"\033[43m",
		"\033[43m",
		"\033[42m",
		"\033[46m",
		"\033[44m",
		"\033[45m",
		"\033[40m",
		"\033[47m",
		"\033[40m",
	};
	
	static struct termios old_termios;
	static int old_fcntl_flags;
	
	static void printw(const char *seq);


#endif

int rows = 0;
int cols = 0;

unsigned char *map = NULL;
attr *attr_map = NULL;
static attr current_print_attr;

position pos = {0, 0};

static const attr empty = {0};

/*  Initilization and end of program.

    What is initialization doing?

		* (ONLY FOR UNIX-LIKE) Checks stdout
        * Clears screen
        * Gets screen's size
		* Saves and sets console mode
		* Generates screen map

    What is end of program doing?

        * Clears screen
*/

DLL int init(void) {
	size_t scr_size;
	
    #if defined(_WIN32) || defined(_WIN64)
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
    #else
		struct termios new_termios;
	
		if (!isatty(STDOUT_FILENO)) fprintf(stderr, "WARNING: stdout isn't working in tty now. You will not see your output");
        printw("\033[2J\033[H");
		
		if (tcgetattr(STDIN_FILENO, &old_termios) != 0) return GET_CONSOLE_MODE_ERROR; /* Error while Getting console mode */
    
		new_termios = old_termios;
		new_termios.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    
		if (tcsetattr(STDIN_FILENO, TCSANOW, &new_termios) != 0) return SET_CONSOLE_MODE_ERROR; /* Error while Setting console mode */
    
		old_fcntl_flags = fcntl(STDIN_FILENO, F_GETFL, 0);
		fcntl(STDIN_FILENO, F_SETFL, old_fcntl_flags | O_NONBLOCK);
        
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &window);
        rows = window.ws_row;
        cols = window.ws_col;
		
		printw("\033[0m");
    #endif
	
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
    #if defined(_WIN32) || defined(_WIN64)
		COORD start_point = {0, 0};
		DWORD written;
		
		SetConsoleTextAttribute(hOut, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
	
        SetConsoleCursorPosition(hOut, start_point);
        FillConsoleOutputCharacterA(hOut, ' ', (DWORD)(rows * cols), start_point, &written);
        FillConsoleOutputAttribute(hOut, word, (DWORD)(rows * cols), start_point, &written);
        
        SetConsoleMode(hIn, oldMode);
    #else
        printw("\033[0m\033[2J\033[H");
	
		tcsetattr(STDIN_FILENO, TCSANOW, &old_termios);
		
		fcntl(STDIN_FILENO, F_SETFL, old_fcntl_flags);
    #endif
	
	free(map);
	map = NULL;
	free(attr_map);
	attr_map = NULL;
    return 0;
}

/*	Basic functions.

	reload_frame() updates screen's size
	set_color() sets color through WindowsAPI (SetConsoleTextAttribute) or through escape sequences
	move() moves cursor position to selected coordinates
	print() prints text with formating
	flush() reloads output
	getkey() gets pressed key
*/

DLL int reload_frame(void) {
	int old_cols = cols;
	int old_rows = rows;
	size_t scr_size;
	size_t old_scr_size;
	unsigned char *old_map;
	attr *old_attr_map;
	
    #if defined(_WIN32) || defined(_WIN64)
        GetConsoleScreenBufferInfo(hOut, &scr_buffer);
        rows = scr_buffer.srWindow.Bottom - scr_buffer.srWindow.Top + 1;
        cols = scr_buffer.srWindow.Right - scr_buffer.srWindow.Left + 1;
    #else
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &window);
        rows = window.ws_row;
        cols = window.ws_col;
    #endif
	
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
	#if defined(_WIN32) || defined(_WIN64)
		DWORD written;
		COORD start_point = {0, 0};
		WORD *attrs;
		size_t i;
	#else
		char *attrs;
		size_t offset = 0;
		size_t sent = 0;
		ssize_t n;
		int row;
		size_t j;
	#endif

	if (scr_size == 0) return BAD_VALUE;

	#if defined(_WIN32) || defined(_WIN64)
		attrs = malloc(scr_size*sizeof(WORD));
		if (!attrs) return ALLOCATION_ERROR;

		for (i = 0; i < scr_size; i++) attrs[i] = attr_convert(attr_map[i]);

		SetConsoleCursorPosition(hOut, start_point);
		WriteConsoleOutputCharacterA(hOut, (char*)map, (DWORD)(rows * cols), start_point, &written);
		WriteConsoleOutputAttribute(hOut, attrs, (DWORD)(rows * cols), start_point, &written);

		free(attrs);
	#else
		attrs = malloc(scr_size * 32 + (size_t)rows * 16);
		if (!attrs) return ALLOCATION_ERROR;

		for (row = 0; row < rows; row++) {
			offset += (size_t)sprintf(attrs + offset, "\033[%d;1H", row + 1);

			for (j = 0; j < (size_t)cols; j++) {
				size_t idx = (size_t)row * (size_t)cols + j;
				offset += attr_convert(attr_map[idx], attrs + offset);
				attrs[offset++] = (char)map[idx];
			}
		}

		memcpy(attrs + offset, "\033[0m", 4);
		offset += 4;

		while (sent < offset) {
			n = write(STDOUT_FILENO, attrs + sent, offset - sent);

			if (n < 0) {
				if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) continue;
				free(attrs);
				return BAD_VALUE;
			}
			if (n == 0) {
				free(attrs);
				return BAD_VALUE;
			}

			sent += (size_t)n;
		}

		free(attrs);
	#endif
	move(0, 0);
	return 0;
}

DLL void set_color(int color_number, int bg_color_number) {
    current_print_attr.fg_color = (unsigned int)color_number & 0x0F;
    current_print_attr.bg_color = (unsigned int)bg_color_number & 0x0F;
    current_print_attr.is_active = 1;
}

DLL void move(int height, int width) {
    pos.x = width;
    pos.y = height;
	return;
}

DLL int getkey(void) {
    #if defined(_WIN32) || defined(_WIN64)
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
    #else
		unsigned char buf[4];
        ssize_t numRead = read(STDIN_FILENO, buf, 4);
        
        if (numRead > 0) {
            return buf[0];
        } 
        
        if (numRead == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return CANT_GET_KEY;
            } else {
                perror("getkey()"); 
                return CANT_GET_KEY;
            }
        }
        return CANT_GET_KEY;
    #endif
}

DLL int print(const char *format, ...) {
	size_t size = (size_t)(cols*rows);
    va_list args;
	int len;
	unsigned char *tmp;
	int x;
	int y;
	int i;
	int index = 0;
	
	tmp = malloc(4096);
	if (!tmp) return ALLOCATION_ERROR;
    
    va_start(args, format);
    len = vsnprintf((char*)tmp, 4096, format, args);
    va_end(args);
    
    if (len < 0) {
		free(tmp);
		return BAD_VALUE;
	}
    if (len >= 4096 && size > 0) len = 4096 - 1;
    
    x = pos.x;
    y = pos.y;
    
    for (i = 0; i < len; i++) {
        if (tmp[i] == '\n') {
            y++;
            x = 0;
            continue;
        }
        if (x >= cols) { x = 0; y++; }
        if (y >= rows) break;
		
		index = y * cols + x;
		if (current_print_attr.is_active) attr_map[index] = current_print_attr;
        
        MAP(y, x) = tmp[i];
        x++;
    }
    
    pos.x = x;
    pos.y = y;
	free(tmp);
    return len;
}

DLL void attribute(attr attributes, position attr_pos) {
	int x = attr_pos.x;
	int y = attr_pos.y;
	
	attr *cursor = &ATTR_MAP(y, x);
	memset(cursor, 0, sizeof(attr));
	cursor->status = 1;
	cursor->is_visible = attributes.is_visible;
	cursor->is_underlined = attributes.is_underlined;
	cursor->is_straightlined = attributes.is_straightlined;
	cursor->is_bold = attributes.is_bold;
	cursor->fg_color = attributes.fg_color;
	cursor->bg_color = attributes.bg_color;
	
	return;
}

DLL void clean(void) {
    size_t scr_size = (size_t)(rows * cols);
    
    #if defined(_WIN32) || defined(_WIN64)
        COORD start_point = {0, 0};
        DWORD written;
        SetConsoleTextAttribute(hOut, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        SetConsoleCursorPosition(hOut, start_point);
        FillConsoleOutputCharacterA(hOut, ' ', (DWORD)(rows * cols), start_point, &written);
        FillConsoleOutputAttribute(hOut, word, (DWORD)(rows * cols), start_point, &written);
    #else
        printw("\033[0m\033[2J\033[H");
    #endif
    
    memset(map, ' ', scr_size);
    memset(attr_map, 0, scr_size * sizeof(attr));
    
    pos.x = 0;
    pos.y = 0;
    
    memset(&current_print_attr, 0, sizeof(attr));
    
    return;
}

/*
	Convertation functions
	
	Converting Termaker's attributes to WindowsAPI Console Text Attributes
	or ANSI-sequences on Unix-like systems
*/

#if defined(_WIN32) || defined(_WIN64)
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
#else
DLL size_t attr_convert(attr attributes, char *buffer) {
    size_t len = 0;
	int bg, fg;
    
    len += (size_t)sprintf(buffer + len, "\033[0m");
    
    if (!attributes.is_active) {
        len += (size_t)sprintf(buffer + len, "%s%s", foreg_color[8], backg_color[7]);
        return len;
    }
    
    fg = (attributes.fg_color >= 0 && attributes.fg_color <= 9) ? attributes.fg_color : 8;
    bg = (attributes.bg_color >= 0 && attributes.bg_color <= 9) ? attributes.bg_color : 7;
    
    if (attributes.is_bold) len += (size_t)sprintf(buffer + len, "\033[1m");
    if (attributes.is_underlined) len += (size_t)sprintf(buffer + len, "\033[4m");
    if (attributes.status) len += (size_t)sprintf(buffer + len, "\033[7m");
    
    len += (size_t)sprintf(buffer + len, "%s%s", foreg_color[fg], backg_color[bg]);
    
    return len;
}
#endif

#if !defined(_WIN32) && !defined(_WIN64)
static void printw(const char *seq) {
	size_t len = strlen(seq);
	size_t sent = 0;
	ssize_t n;

	while (sent < len) {
		n = write(STDOUT_FILENO, seq + sent, len - sent);

		if (n < 0) {
			if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) continue;
			return;
		}
		if (n == 0) return;

		sent += (size_t)n;
	}
	return;
}
#endif

/*	Abstraction API
	
	TO ENABLE ABSTRACTION API, DEFINE "_TERM_ABS_API"
*/


#if defined(_TERM_ABS_API)


DLL object *object_init(object *obj) {
	object *objmem = malloc(sizeof(object));
	if (!objmem) return NULL; /* Cannot get a memory for object */
	
	objmem->obj_pos = obj->obj_pos;
	objmem->obj_size = obj->obj_size;
	memcpy(objmem->sprite, obj->sprite, MAX_SPRITE_HEIGHT * sizeof(const char *));
	objmem->is_visible = obj->is_visible;
	
	return objmem;
}

DLL int object_draw(object *obj) {
	int i;
	
	if (obj->is_visible == 0) return BAD_VALUE; /* Object is invisible, so... */
	
	for (i = 0; i < obj->obj_size.y; i++) {
		if (obj->obj_pos.y + i >= rows) break; 
        if (obj->sprite[i] == NULL) continue;
		
		move(obj->obj_pos.y + i, obj->obj_pos.x);
		print("%s", obj->sprite[i]);
	}
	return 0;
}

DLL void object_move(object *obj, position obj_pos) {
	if (obj_pos.x < 0 || obj_pos.x > cols || obj_pos.y < 0 || obj_pos.y > rows) {
		if (obj_pos.x > cols - obj->obj_size.x) obj->obj_pos.x = cols - obj->obj_size.x;
		else if (obj_pos.x < 0) obj->obj_pos.x = 0;
		else obj->obj_pos.x = obj_pos.x;
	
		if (obj_pos.y > rows - obj->obj_size.y) obj->obj_pos.y = rows - obj->obj_size.y;
		else if (obj_pos.y < 0) obj->obj_pos.y = 0;
		else obj->obj_pos.y = obj_pos.y;
		return;
	}
	
	obj->obj_pos = obj_pos;
	return;
}

DLL void object_teleport(object *obj, position obj_pos) {
	object_erase(obj);
	object_move(obj, obj_pos);
	object_draw(obj);
	return;
}

DLL void object_erase(object *obj) {
	int x, y;
    for (y = 0; y < obj->obj_size.y; y++) {
        for (x = 0; x < obj->obj_size.x; x++) {
            map[(obj->obj_pos.y + y) * cols + (obj->obj_pos.x + x)] = ' ';
			attr_map[(obj->obj_pos.y + y) * cols + (obj->obj_pos.x + x)] = empty;
        }
    }
	return;
}

DLL void object_free(object *obj) {
    if (obj) {
        free(obj);
    }
	return;
}

#endif