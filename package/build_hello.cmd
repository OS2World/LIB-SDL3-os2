@echo off
rem Build hello.exe against the headers and library of this package.
gcc -mstackrealign -Zomf -Zhigh-mem -O2 -std=gnu99 -I..\include -o hello.exe hello.c ..\lib\sdl3.a
