/*  termaker.h
	COPYRIGHT (С) 2026 Endy (endy.justatwink@gmail.com)
    Licensed under GNU GPL v3

    Github - https://github.com/endytw/Termaker
    
    Description:
    Main Termaker's logic file's header file.
*/

#ifndef TERMAKER_H
    #define TERMAKER_H
	#include <stddef.h>
	
	#ifdef BDLL
		#define DLL __declspec(dllexport)
	#elif defined(UDLL)
		#define DLL __declspec(dllimport)
	#else
		#define DLL
	#endif
	
	#define GET_CONSOLE_MODE_ERROR -1
	#define SET_CONSOLE_MODE_ERROR -2
	#define ALLOCATION_ERROR -3
	#define CANT_GET_KEY -4
	#define BAD_VALUE -5
	
	#ifdef __cplusplus
	extern "C" {
	#endif
	
	#define MAX_SPRITE_HEIGHT 16

    /* COLORS AND OTHER TEXT ATTRIBUTES */
	typedef enum {
        red = 0,
        orange = 1, 
        yellow = 2, 
        green = 3, 
        cyan = 4,
        blue = 5, 
        purple = 6, 
        black = 7,
        white = 8, 
        reset = 9
    } color_id;
	
	/*
		Attribute structure
		Total size: 16 bits (but 4 bytes because of int type :( )
	*/
	
	typedef struct {
		unsigned int is_active:1; /* Is structure active? () */
		unsigned int is_visible:1;
		unsigned int is_underlined:1;
		unsigned int is_straightlined:1;
		unsigned int is_bold:1;
		unsigned int fg_color:4;
		unsigned int bg_color:4;
	} attr; 

    typedef struct {
        int x;
        int y;
    } position;

    extern int cols;
    extern int rows;
	
	extern position pos;
	extern unsigned char *map;
	extern attr *attr_map;
	
	#define ATTR_MAP(y, x) attr_map[(y) * cols + (x)]
	#define MAP(y, x) map[(y) * cols + (x)]

    DLL int init(void);
    DLL int end(void);

    DLL void move(int, int);
    DLL void set_color(int, int);
    DLL int reload_frame(void);
	DLL int flush(void);
	DLL int print(const char *, ...);
	DLL void attribute(attr, position);
	DLL void clean(void);
	DLL int getkey(void);
	
	#if defined(_WIN32) || defined(_WIN64)
	DLL short unsigned int attr_convert(attr);
	#else
	DLL size_t attr_convert(attr, char*);
	#endif
	
	/*	Abstraction API
	
		TO ENABLE ABSTRACTION API, DEFINE "_TERM_ABS_API"
	*/
	
	#if defined(_TERM_ABS_API)
	
	/*	Objects */
	typedef struct {
		position obj_pos; /* POSITION OF TOP-LEFT CELL */
		position obj_size;
		
		unsigned char *sprite[MAX_SPRITE_HEIGHT];
		
		/* Metadata */
		signed char is_visible;
	} object;
	
	DLL object *object_init(object *);
	DLL int object_draw(object *);
	DLL void object_move(object *, position);
	DLL void object_teleport(object *, position);
	DLL void object_erase(object *);
	DLL void object_free(object *);
	#endif
	
	#ifdef __cplusplus
	}
	#endif
#endif