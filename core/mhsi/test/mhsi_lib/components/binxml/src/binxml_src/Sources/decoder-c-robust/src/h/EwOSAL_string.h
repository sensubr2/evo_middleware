/* Copyright(c) 2006 EXPWAY
  author : Alexey Egiazarov
*/

#ifndef __EWOSAL_STRING_H__
#define __EWOSAL_STRING_H__

#include "EwOSAbstractionLayer.h"

#ifdef __cplusplus
extern "C"
{
#endif

char *  Ewstrcpy(char *, const char *);
int     Ewstrcmp(const char *, const char *);
unsigned long  Ewstrlen(const char *);
int		Ewsprintf(char *, const char *, ...);
char *  Ewstrcat(char *, const char *);
char *  Ewstrncpy(char *, const char *, unsigned long);
char *  Ewstrstr(const char *, const char *);
char *  Ewstrchr(const char *, int);
char *  Ewstrrchr(const char *, int);
int		Ewatoi(const char *);
char *	Ewstrtok(char *, const char *);
double	Ewstrtod (const char *, char **);
unsigned long int Ewstrtoul(const char *, char **, int);

#ifdef __cplusplus
}
#endif

#endif
