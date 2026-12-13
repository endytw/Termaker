/*  termaker.h
	COPYRIGHT (С) 2026 Endy (endy.justatwink@gmail.com)
    Licensed under GNU GPL v3

    Github - https://github.com/endytw/Termaker
    
    Description:
    Main Termaker's logic file's header file.
*/

#ifndef TERMAKER_H
    #define TERMAKER_H
	
	#define MAX_SPRITE_HEIGHT 16

    // COLORS AND OTHER TEXT ATTRIBUTES
    #if defined(_WIN32) || defined(_WIN64)
	typedef enum {
        red = 4,
        orange = 6,
        yellow = 14,
        green = 2,
        cyan = 3,
        blue = 1,
        purple = 5,
        black = 0,
        white = 15,
		reset = 16
    } color;
	
    #else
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
    } color;
    #endif

    typedef struct {
        int x;
        int y;
    } position;

    extern int cols;
    extern int rows;
	
	extern position pos;
	extern unsigned char *map;
	extern unsigned char *attr_map;
	
	#define ATTR_MAP(y, x) map[(y) * cols + (x)]
	#define MAP(y, x) map[(y) * cols + (x)]

    int init(void);
    int end(void);

    void move(int, int);
    void set_color(int, int);
    void reload_frame(void);
	void flush(void);
	int print(const char *format, ...);
	int attribute(const char *seq);
	int getkey(void);
	
	/*	Abstraction API
	
		TO ENABLE ABSTRACTION API, DEFINE "_TERM_ABS_API"
	*/
	
	#if defined(_TERM_ABS_API)
	
	//	Objects
	typedef struct {
		position obj_pos; // POSITION OF TOP-LEFT CELL
		position obj_size;
		
		unsigned char *sprite[MAX_SPRITE_HEIGHT];
		
		// Metadata
		signed char is_visible;
	} object;
	
	object *object_init(object *obj);
	int object_draw(object *obj);
	void object_move(object *obj, position obj_pos);
	void object_teleport(object *obj, position obj_pos);
	void object_erase(object *obj);
	void object_free(object *obj);
	#endif
#endif