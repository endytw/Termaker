<div align="center">


# Termaker
![GitHub License](https://img.shields.io/github/license/endytw/Termaker)
![GitHub Issues](https://img.shields.io/github/issues/endytw/Termaker)
![GitHub Release Date](https://img.shields.io/github/release-date/endytw/Termaker)


**Termaker - crossplatform library for creating applications and games in terminal**

</div>

## Description
*Termaker (sounds like "term-ey-ker") is an engine for TUI apps with support for Windows and Unix-like systems.* 

*Termaker is very minimalist and useful: 5 functions (+ 6 functions in Abstraction API), 2 source files, written in C, can be optimized with -O3, easier development. Termaker doesn't require you to use it: you can do anything yourself.*

## Build

**Static linking**
1. Download a source code and move files in your project's directory
2. Add '#include "termaker.h"' to top of the file and compile with a program.

**Dynamic linking**
1. Download a source code
2. Compile a library:



```sh
# ONLY FOR UNIX (LIKE) SYSTEMS
gcc -shared -fPIC termaker.c -o libtermaker.so
```

*Windows isn't available for dynamic linking*

3. For compilation, use:
```sh
gcc <your args and files> -Ilibtermaker
```

## License

Project licensed under GNU General Public License v3 ONLY
