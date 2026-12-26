#	Makefile
#	COPYRIGHT (C) 2026 Endy (endy.justatwink@gmail.com)
#	Licensed under GNU GPL v3

#	Description:
#	GNU Make file for building the project


# HOW TO COMPILE THE PROJECT?
#
# You need to install GNU make on you computer.
# After that, compile the project: 
#	make <your args> <command>
#
# Arguments:
#  	IS_DLL=<number>
#  	  0 - static linking (.exe/.out or other)
#  	  1 - dynamic linking (.so/.dll)
#  	WINDOWS=<number>
#     0 - compiling for Unix-like systems
#     1 - compiling for Windows

# Build variables
IS_DLL	?= 0 # 0 - Static linking (.exe/.out), 1 - dynamic linking (.so/.dll)
WINDOWS	?= 0 # 0 - Linux/Unix-like, 1 - Windows

CC		:= gcc
INPUT	:= src/termaker.c
OUTPUT	:= termaker
FLAGS	:=

# Checking build variables
ifeq ($(IS_DLL), 0)
	ifeq ($(WINDOWS), 1)
		OUTPUT := $(OUTPUT).exe
	else
		OUTPUT := $(OUTPUT).out
	endif
else
	FLAGS += -fPIC -shared
	ifeq ($(WINDOWS), 1)
		FLAGS += -DBDLL
		OUTPUT := $(OUTPUT).dll
	else
		OUTPUT := $(OUTPUT).so
	endif
endif

# Defining commands
.PHONY: all clean run test-agrsv

# Build
all: $(OUTPUT)

$(OUTPUT): $(INPUT)
	$(CC) $(FLAGS) $(INPUT) -o $(OUTPUT)

clean:
ifeq ($(WINDOWS), 1)
	del *.exe *.o *.dll *.so *.obj *.a *.bin *.out 
else
	rm -f *.exe *.o *.dll *.so *.obj *.a *.bin *.out
endif

run: 
ifeq ($(IS_DLL), 1)
	$(error ERROR: You can't launch a dynamic linking library directly!)
else
ifeq ($(WINDOWS), 1)
	./$(OUTPUT)
else
	./$(OUTPUT)
endif
endif

ifeq ($(WINDOWS), 1)
test-agrsv:
	gcc src/termaker.c examples/global_test.c \
		 -I ./ \
		 -std=c89 \
         -pedantic \
         -Wall \
         -Wextra \
         -Werror \
         -Wshadow \
         -Wconversion \
         -Wdouble-promotion \
         -Wformat=2 \
         -Winit-self \
         -Wno-logical-op \
         -Wmissing-declarations \
         -Wmissing-include-dirs \
         -Wredundant-decls \
         -Wswitch-default \
         -Wundef \
		 -O3 \
         -Wunused \
         -fno-omit-frame-pointer \
		 -D_TERM_ABS_API \
		 -o test
	./test.exe
else
test-agrsv:
	gcc src/termaker.c examples/global_test.c \
		 -I ./ \
	   	 -std=c89 \
         -pedantic \
         -Wall \
         -Wextra \
         -Werror \
         -Wshadow \
         -Wconversion \
         -Wdouble-promotion \
         -Wformat=2 \
         -Winit-self \
         -Wno-logical-op \
         -Wmissing-declarations \
         -Wmissing-include-dirs \
         -Wredundant-decls \
         -Wswitch-default \
         -Wundef \
         -Wunused \
         -fsanitize=address,undefined \
		 -D_TERM_ABS_API \
         -fno-omit-frame-pointer \
		 -o test.out
	./test.out
endif
	