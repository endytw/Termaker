<div align="center">


# Termaker
![GitHub License](https://img.shields.io/github/license/endytw/Termaker)
![GitHub Issues](https://img.shields.io/github/issues/endytw/Termaker)
![GitHub Release Date](https://img.shields.io/github/release-date/endytw/Termaker)


**Termaker - library for creating terminal applications and games**

</div>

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

## License

Project licensed under GNU General Public License v3 ONLY
