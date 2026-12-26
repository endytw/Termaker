/* termaker-posix.c
	COPYRIGHT (C) 2026 Endy (endy.justatwink@gmail.com)
	Licensed under GNU GPL v3
	
	Github - https://github.com/endytw/Termaker
	
	Description:
	Logic file for a POSIX-compliant platform.
*/

#if !defined(__unix__) && !defined(__unix) && !(defined(__APPLE__) && defined(__MACH__)) && !defined(__hpux) && !defined(_AIX)
	#error Incompatible operating system
#endif

/* Standard library */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

/* API for terminal control */
#include <unistd.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <fcntl.h>
#include <errno.h>

/* Termaker header */
#include "../termaker.h"

static struct winsize window;
	
/* Colours */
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
	
/* Terminal flags (termios and fcntl flags) */
static struct termios old_termios;
static int old_fcntl_flags;

static void printw(const char *seq);


DLL int init(void) {
	size_t scr_size;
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
	printw("\033[0m\033[2J\033[H");
	
	tcsetattr(STDIN_FILENO, TCSANOW, &old_termios);
		
	fcntl(STDIN_FILENO, F_SETFL, old_fcntl_flags);
	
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
	
	
	ioctl(STDOUT_FILENO, TIOCGWINSZ, &window);
    rows = window.ws_row;
    cols = window.ws_col;
	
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
	char *attrs;
	size_t offset = 0;
	size_t sent = 0;
	ssize_t n;
	int row;
	size_t j;
	
	
	if (scr_size == 0) return BAD_VALUE;
	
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
	move(0, 0);
	return 0;
}

DLL int getkey(void) {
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
}

DLL void clean(void) {
	size_t scr_size = (size_t)(rows * cols);
	
	
	printw("\033[0m\033[2J\033[H");
	memset(map, ' ', scr_size);
    memset(attr_map, 0, scr_size * sizeof(attr));
    
    pos.x = 0;
    pos.y = 0;
    
    memset(&current_print_attr, 0, sizeof(attr));
    
    return;
}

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
    
    len += (size_t)sprintf(buffer + len, "%s%s", foreg_color[fg], backg_color[bg]);
    
    return len;
}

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