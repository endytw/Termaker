/*  termaker.c
	COPYRIGHT (C) 2026 Endy (endy.justatwink@gmail.com)
    Licensed under GNU GPL v3

    Github - https://github.com/endytw/Termaker
    
    Description:
    Main Termaker file
*/

#include "termaker.h"

int rows = 0;
int cols = 0;

unsigned char *map = NULL;
attr *attr_map = NULL;
static attr current_print_attr;
position pos = {0, 0};
static const attr empty = {0};


#if defined(_WIN32) || defined(_WIN64)
	#include "platforms/termaker-windows.c"
#elif defined(__unix__) || defined(__unix) || (defined(__APPLE__) && defined(__MACH__)) || defined(__hpux) || defined(_AIX)
	#include "platforms/termaker-posix.c"
#else
	#error Incompatible operating system
#endif


/* Some functions are not platform-dependent. So, they are here. */
DLL int print(const char *format, ...) {
	size_t size = (size_t)(cols*rows);
    va_list args;
	int len;
	unsigned char *tmp;
	int x;
	int y;
	int i;
	int index = 0;
	
	tmp = malloc(size);
	if (!tmp) return ALLOCATION_ERROR;
    
    va_start(args, format);
    len = vsnprintf((char*)tmp, size, format, args);
    va_end(args);
    
    if (len < 0) {
		free(tmp);
		return BAD_VALUE;
	}
    if (len >= (int)size && size > 0) len = (int)size - 1;
    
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

DLL void attribute(attr attributes, position attr_pos) {
	int x = attr_pos.x;
	int y = attr_pos.y;
	
	attr *cursor = &ATTR_MAP(y, x);
	memset(cursor, 0, sizeof(attr));
	cursor->is_visible = attributes.is_visible;
	cursor->is_underlined = attributes.is_underlined;
	cursor->is_straightlined = attributes.is_straightlined;
	cursor->is_bold = attributes.is_bold;
	cursor->fg_color = attributes.fg_color;
	cursor->bg_color = attributes.bg_color;
	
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