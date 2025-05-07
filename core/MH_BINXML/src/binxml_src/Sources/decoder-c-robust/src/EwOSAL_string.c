/* Copyright(c) 2006 EXPWAY
  author : Alexey Egiazarov
*/

#include <stdarg.h> 
#include "EwOSAL_string.h"

#if defined(WIN32)
	#include <string.h>
	#include <stdio.h>
	#include <stdlib.h>
#else
	#include <string.h>
	#include <stdio.h>
	#include <stdlib.h>
#endif
//-------------------------------------------------------------------------------------

void* Ewmemset(void *buffer, int c, unsigned long size)
{
	return memset(buffer, c, size);
}

//-------------------------------------------------------------------------------------

void* Ewmemcpy(void *dest, const void *src, unsigned long size)
{
	return memcpy(dest, src, size);
}

//-------------------------------------------------------------------------------------

void* Ewmemmove(void *dest, const void *src, unsigned long size)
{
	return memmove(dest, src, size);
}

//-------------------------------------------------------------------------------------

char* Ewstrcpy(char *dest, const char *src)
{
	return strcpy(dest, src);
}

//-------------------------------------------------------------------------------------

int Ewstrcmp(const char *string1, const char *string2)
{
	return strcmp(string1, string2);
}

//-------------------------------------------------------------------------------------

unsigned long Ewstrlen(const char *string)
{
	return strlen(string);
}

//-------------------------------------------------------------------------------------

int Ewsscanf(char * buffer, const char * format, ...)
{
	int nRes;

	va_list ptr;
	va_start(ptr, format);
	
	nRes = sscanf(buffer, format, ptr);

	va_end(ptr);

	return nRes;
}

//-------------------------------------------------------------------------------------
int Ewvsprintf(char *str, const char *format, va_list ap){

	return vsprintf(str, format, ap);
}


//-------------------------------------------------------------------------------------
int	Ewsprintf(char *buffer, const char * format, ...)
{
	int nRes;

	va_list ptr;
	va_start(ptr, format);
	
	nRes = Ewvsprintf(buffer, format, ptr);

	va_end(ptr);

	return nRes;
}

//-------------------------------------------------------------------------------------

char* Ewstrcat(char *dest, const char *src)
{
	return strcat(dest, src);
}

//-------------------------------------------------------------------------------------

char* Ewstrncpy(char *dest, const char *src, unsigned long size)
{
	return strncpy(dest, src, size);
}

//-------------------------------------------------------------------------------------

char* Ewstrstr(const char *string1, const char *string2)
{
	return (char*)strstr(string1, string2);
}

//-------------------------------------------------------------------------------------

char* Ewstrchr(const char *string, int c)
{
	return (char*)strchr(string, c);
}

//-------------------------------------------------------------------------------------

char* Ewstrrchr(const char *string, int c)
{
	return (char*)strrchr(string, c);
}

//-------------------------------------------------------------------------------------
int	Ewatoi(const char *string){
	return atoi(string);
}

//-------------------------------------------------------------------------------------
char *	Ewstrtok(char *str, const char *sep){
	return strtok(str, sep);
}

//-------------------------------------------------------------------------------------
double Ewstrtod (const char *nptr, char **endptr){
	return strtod(nptr, endptr);
}

//-------------------------------------------------------------------------------------
unsigned long int Ewstrtoul(const char *nptr, char **endptr, int base){
	return strtoul(nptr, endptr, base);
}
