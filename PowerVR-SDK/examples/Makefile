SDK ?= $(abspath ..)
CC := $(SDK)/bin/rg35xx-cc
CXX := $(SDK)/bin/rg35xx-cxx
.PHONY: all clean
all: sdl-check gl4es-check lcd-check cxx-check
sdl-check: sdl-check.c
	"$(CC)" -I"$(SDK)/include/SDL2" $< -lSDL2 -lrg-device -lGLESv2 -lm -o $@
gl4es-check: gl4es-check.c
	"$(CC)" -I"$(SDK)/include/SDL2" $< -lSDL2 -lGL -ldl -o $@
lcd-check: lcd-check.c
	"$(CC)" $< -lrg-lcd -lGLESv2 -o $@
cxx-check: cxx-check.cpp
	"$(CXX)" -std=c++17 $< -o $@
clean:
	rm -f sdl-check gl4es-check lcd-check cxx-check
