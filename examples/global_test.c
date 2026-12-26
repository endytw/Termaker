#include "src/termaker.h"
#include <stdio.h>
#if defined(_WIN32) || defined(_WIN64)
	#include <windows.h>
#else
	#include <unistd.h>
#endif

int main(void) {
	position test_pos = {0, 0};
	position test_size = {5, 5};
	position sec_pos;
	int i;
	unsigned char *test_sprite[] = {
		(unsigned char*)"#?#?#",
		(unsigned char*)"?#?#?",
		(unsigned char*)"#?#?#",
		(unsigned char*)"?#?#?",
		(unsigned char*)"#?#?#",
		NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	};
	object *test_obj;
	object test;
	
	if (init() != 0) {
		perror("ERROR: init() returned non-zero number");
		#if defined(_WIN32) || defined(_WIN64)
		Sleep(3000);
		#else
		sleep(3);
		#endif
		return -1;
	}
	
	print("Init was successful!");
	flush();
	
	#if defined(_WIN32) || defined(_WIN64)
	Sleep(3000);
	#else
	sleep(3);
	#endif
	clean();
	
	test.obj_pos = test_pos;
	test.obj_size = test_size;
	for (i = 0; i < MAX_SPRITE_HEIGHT; i++) {
		test.sprite[i] = test_sprite[i];
	}
	test.is_visible = 1;
	
	print("Hello, World!");
	flush();
	
	#if defined(_WIN32) || defined(_WIN64)
	Sleep(3000);
	#else
	sleep(3);
	#endif
	clean();
	
	move(rows/2, cols/2);
	print("Hello, World!");
	flush();
	
	#if defined(_WIN32) || defined(_WIN64)
	Sleep(3000);
	#else
	sleep(3);
	#endif
	clean();
	
	reload_frame();
	
	test_obj = object_init(&test);
	
	set_color(green, blue);
	print("Init of object was successful");
	flush();
	
	#if defined(_WIN32) || defined(_WIN64)
	Sleep(3000);
	#else
	sleep(3);
	#endif
	clean();
	set_color(reset, reset);
	
	object_draw(test_obj);
	flush();
	
	#if defined(_WIN32) || defined(_WIN64)
	Sleep(3000);
	#else
	sleep(3);
	#endif
	clean();
	
	sec_pos.x = cols/2;
	sec_pos.y = rows/2;
	object_teleport(test_obj, sec_pos);
	flush();
	
	#if defined(_WIN32) || defined(_WIN64)
	Sleep(3000);
	#else
	sleep(3);
	#endif
	clean();
	
	object_erase(test_obj);
	flush();
	object_free(test_obj);
	
	end();
	return 0;
}