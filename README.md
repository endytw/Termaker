<div align="center">


<img src="https://github.com/endytw/Termaker/blob/95a0e511f3f21ff17b87b1e4c82e1b7376151edf/Termaker.svg" width="128px" height="128px">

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

### Instruction
1. Download [GNU make](https://www.gnu.org/software/make/#download)
2. Clone repository:
```sh
git clone https://github.com/endytw/Termaker.git
```
3. Start building:
```sh
make <your args> <your command>
```

### Arguments

**IS_DLL=**
>  0 - static linking (.exe/.out)
> 
>  1 - dynamic linking (.so/.dll)

**WINDOWS=**
>  0 - compiling for Unix-like
> 
>  1 - compiling for Windows (Temporarily unavailable. The error will be fixed later.)

## License

Project licensed under GNU General Public License v3 ONLY
