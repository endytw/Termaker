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
#else
    #include <unistd.h>
    #include <sys/ioctl.h>
	#include <termios.h>
	#include <fcntl.h>
	#include <errno.h>

    static struct winsize window;
	
	static struct termios old_termios;
	static int old_fcntl_flags;
#endif

static void printw(const char *seq);

int rows = 0;
int cols = 0;

unsigned char *map = NULL;
unsigned char *attr_map = NULL;

position pos = {0, 0};

/*  Initilization and end of program.

    What initialization doing?

		* (ONLY FOR UNIX-LIKE) Checks stdout
        * Clears screen
        * Gets screen's size
		* Saves and sets console mode
		* Generates screen map

    What end of program doing?

        * Clears screen
*/

DLL int init(void) {
	size_t scr_size;
    #if defined(_WIN32) || defined(_WIN64)
		CONSOLE_SCREEN_BUFFER_INFO i;
		DWORD newMode;
		COORD start_point = {0, 0};
		DWORD written;
	
        hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        hIn  = GetStdHandle(STD_INPUT_HANDLE);
    
        GetConsoleScreenBufferInfo(hOut, &i);
        word = i.wAttributes;
        GetConsoleScreenBufferInfo(hOut, &scr_buffer);
        rows = scr_buffer.srWindow.Bottom - scr_buffer.srWindow.Top + 1;
        cols = scr_buffer.srWindow.Right - scr_buffer.srWindow.Left + 1;
    
        if (!GetConsoleMode(hIn, &oldMode)) return GET_CONSOLE_MODE_ERROR; /* Error while Getting console mode */
    
        newMode = (ENABLE_VIRTUAL_TERMINAL_INPUT | ENABLE_EXTENDED_FLAGS) & ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT);
        if (!SetConsoleMode(hIn, newMode)) return SET_CONSOLE_MODE_ERROR; /* Error while Setting console mode */
		
        SetConsoleCursorPosition(hOut, start_point);
        FillConsoleOutputCharacterA(hOut, ' ', rows * cols, start_point, &written);
        FillConsoleOutputAttribute(hOut, word, rows * cols, start_point, &written);
    #else
		struct termios new_termios;
	
		if (!isatty(STDOUT_FILENO)) fprintf(stderr, "WARNING: stdout isn't working in tty now. You will not see your output");
        printw("\033[2J\033[H");
		
		if (tcgetattr(STDIN_FILENO, &old_termios) != 0) return GET_CONSOLE_MODE_ERROR; /* Error while Getting console mode */
    
		new_termios = old_termios;
		new_termios.c_lflag &= ~(ICANON | ECHO);
    
		if (tcsetattr(STDIN_FILENO, TCSANOW, &new_termios) != 0) return SET_CONSOLE_MODE_ERROR; /* Error while Setting console mode */
    
		old_fcntl_flags = fcntl(STDIN_FILENO, F_GETFL, 0);
		fcntl(STDIN_FILENO, F_SETFL, old_fcntl_flags | O_NONBLOCK);
        
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &window);
        rows = window.ws_row;
        cols = window.ws_col;
    #endif
	
	scr_size = rows*cols;
	
	map = malloc(scr_size);
	if (!map) {
		perror("malloc(map)");
		return ALLOCATION_ERROR; /* Error while getting dynamic memory address */
	}
	memset(map, ' ', scr_size);
	
	attr_map = malloc(scr_size);
	if (!attr_map) {
		perror("malloc(attr_map)");
		return ALLOCATION_ERROR; /* Error while getting dynamic memory address */
	}
	memset(attr_map, ' ', scr_size);
	
	fflush(stdout);
    return 0;
}

DLL int end(void) {
    #if defined(_WIN32) || defined(_WIN64)
		COORD start_point = {0, 0};
		DWORD written;
		
		SetConsoleTextAttribute(hOut, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
	
        SetConsoleCursorPosition(hOut, start_point);
        FillConsoleOutputCharacterA(hOut, ' ', rows * cols, start_point, &written);
        FillConsoleOutputAttribute(hOut, word, rows * cols, start_point, &written);
        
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
	int scr_size;
	unsigned char *old_map;
	unsigned char *old_attr_map;
	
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
		scr_size = rows*cols;
		
		old_map = malloc(scr_size);
		if (!old_map) return ALLOCATION_ERROR;
		memcpy(old_map, map, scr_size);
		
		old_attr_map = malloc(scr_size);
		if (!old_attr_map) return ALLOCATION_ERROR;
		memcpy(old_attr_map, attr_map, scr_size);
		
		free(map);
		free(attr_map);
		
		map = malloc(scr_size);
		if (!map) {free(map); map = NULL; return ALLOCATION_ERROR;}
		
		attr_map = malloc(scr_size);
		if (!map) {free(attr_map); attr_map = NULL; return ALLOCATION_ERROR;}
		
		memcpy(map, old_map, scr_size);
		memcpy(attr_map, old_attr_map, scr_size);
		
		free(old_map);
	}
	return 0;
}

DLL void flush(void) {
	#if defined(_WIN32) || defined(_WIN64)
        DWORD written;
        WriteConsoleA(hOut, map, rows * cols, &written, NULL);
    #else
        write(STDOUT_FILENO, map, rows * cols);
    #endif
	return;
}

DLL void set_color(int color_number, int bg_color_number) {
    #if defined(_WIN32) || defined(_WIN64)
		WORD attribute;
		int color;
		
        switch (color_number) {
            case 0: color = 0x04;	break;
            case 1:	color = 0x06;	break;
            case 2: color = 0x06;	break;
            case 3: color = 0x0A;	break;
            case 4: color = 0x0B;	break;
            case 5: color = 0x09;	break;
            case 6: color = 0x0D;	break;
            case 7: color = 0x00;	break;
            case 8: color = 0x0F;	break;
        }
        
        switch (bg_color_number) {
            case 0: attribute = (WORD)((0x04 << 4) | (color & 0x0F));	break;
            case 1: attribute = (WORD)((0x06 << 4) | (color & 0x0F));	break;
            case 2: attribute = (WORD)((0x06 << 4) | (color & 0x0F));	break;
            case 3: attribute = (WORD)((0x0A << 4) | (color & 0x0F));	break;
            case 4: attribute = (WORD)((0x0B << 4) | (color & 0x0F));	break;
            case 5: attribute = (WORD)((0x09 << 4) | (color & 0x0F));	break;
            case 6: attribute = (WORD)((0x0D << 4) | (color & 0x0F));	break;
            case 7: attribute = (WORD)((0x00 << 4) | (color & 0x0F));	break;
            case 8: attribute = (WORD)((0x0F << 4) | (color & 0x0F));	break;
        }
		
		SetConsoleTextAttribute(hOut, attribute);
    #else
		char seq1[8];
		char seq2[8];
		size_t seq1_len;
		size_t seq2_len;
        switch (color_number) {
            case 0: strcpy(seq1, "\033[31m"); break;
            case 1: strcpy(seq1, "\033[33m"); break;
            case 2: strcpy(seq1, "\033[33m"); break;
            case 3: strcpy(seq1, "\033[32m"); break;
            case 4: strcpy(seq1, "\033[36m"); break;
            case 5: strcpy(seq1, "\033[34m"); break;
            case 6: strcpy(seq1, "\033[35m"); break;
            case 7: strcpy(seq1, "\033[30m"); break;
            case 8: strcpy(seq1, "\033[37m"); break;
        }
		
        switch (bg_color_number) {
            case 0: strcpy(seq2, "\033[41m"); break;
            case 1: strcpy(seq2, "\033[43m"); break;
            case 2: strcpy(seq2, "\033[43m"); break;
            case 3: strcpy(seq2, "\033[42m"); break;
            case 4: strcpy(seq2, "\033[46m"); break;
            case 5: strcpy(seq2, "\033[44m"); break;
            case 6: strcpy(seq2, "\033[45m"); break;
            case 7: strcpy(seq2, "\033[40m"); break;
            case 8: strcpy(seq2, "\033[47m"); break;
        }
		
		seq1_len = strlen(seq1);
		seq2_len = strlen(seq2);
		
		char seq[seq1_len+seq2_len+1];
		memcpy(seq, seq1, seq1_len);
		memcpy(seq + seq1_len, seq2, seq2_len + 1);
		
		printw(seq);
    #endif
	return;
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
			
        for (; i < localNumRead; i++) {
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
        int numRead = read(STDIN_FILENO, buf, 4);
        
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
	size_t size = cols*rows;
    va_list args;
	int len;
	unsigned char *tmp;
	int x;
	int y;
	int i;
	
	tmp = malloc(size);
	if (!size) return ALLOCATION_ERROR;
    
    va_start(args, format);
    len = vsnprintf((char*)tmp, size, format, args);
    va_end(args);
    
    if (len < 0) return BAD_VALUE;
    if (len > (int)size - 1) len = size - 1;
    
    x = pos.x;
    y = pos.y;
    
    for (; i < len; i++) {
        if (tmp[i] == '\n') {
            y++;
            x = 0;
            continue;
        }
        if (x >= cols) { x = 0; y++; }
        if (y >= rows) break;
        
        MAP(y, x) = tmp[i];
        x++;
    }
    
    pos.x = x;
    pos.y = y;
    return len;
}

DLL int attribute(const char *seq);

static void __attribute__((used)) printw(const char *seq) {
    #if defined(_WIN32) || defined(_WIN64)
        DWORD written;
        WriteConsoleA(hOut, seq, strlen(seq), &written, NULL);
    #else
        write(STDOUT_FILENO, seq, strlen(seq));
    #endif
	return;
}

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
	
	for (; i < obj->obj_size.y; i++) {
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
            attr_map[(obj->obj_pos.y + y) * cols + (obj->obj_pos.x + x)] = 0;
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