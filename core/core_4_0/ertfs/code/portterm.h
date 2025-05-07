//
// portterm.h
//
//   EBS - ERTFS
//
//   Copyright EBS Inc , 1993,1994,1995
//   All rights reserved.
//   This code may not be redistributed in source or linkable object form
//   without the consent of its author.
//
//
//    Module description:
//        This file contains terminal IO routines used by the sample programs
//        and by routines that print diagnostics.
//
//        Two sets of macros are exported from this module.. tm_gets() and
//        tm_printf() and tm_printf_x(X,Y,Z).
//        tm_gets() reads a line from the console, tm_printf() implements
//        a printf algorithm to the console.
//
// Printf and gets are not essential for the operation of rtfs but are handy
// please search the code for where they are used and replace them with
// os specific code.

#ifdef FAT_SUPPORT

#include <stdio.h>

#define tm_gets(X) gets(X);
#define tm_printf(X) printf(X)
#define tm_printf_2(X,Y) printf(X,Y)
#define tm_printf_3(X,Y,Z) printf(X,Y,Z)

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
