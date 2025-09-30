// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once


#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE 1

#include <stdio.h>
#include <io.h>
#include <WinSock2.h>
#include <stdlib.h>


#include <extern.h>

#define VERSION	"0.42"

#define SIGALRM	 0
#define alarm(X) do {} while(0)

inline void herror(char* msg) {
	fprintf(stderr, "DNS lookup error\n");
}
