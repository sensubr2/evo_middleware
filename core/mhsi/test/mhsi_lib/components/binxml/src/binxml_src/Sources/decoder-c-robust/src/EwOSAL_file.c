/* Copyright(c) 2006 EXPWAY
  author : Alexey Egiazarov
*/

#include "EwOSAL_file.h"

#include <stdarg.h> 

#if defined(WIN32)
	#include <stdio.h>
	#include <direct.h>
#else
	#include <stdio.h>
#endif
#include "EwOSAL_string.h"
//-------------------------------------------------------------------------------------
extern int Ewvsprintf(char *, const char *, va_list);

EwFile* Ewfopen(const char * filename, const char * mode)
{
	return (EwFile*)fopen(filename, mode);
}

//-------------------------------------------------------------------------------------

unsigned long Ewfread(void * buffer, unsigned long size, unsigned long count, EwFile * stream)
{
	return fread(buffer, size, count, (FILE*)stream);
}

//-------------------------------------------------------------------------------------

unsigned long Ewfwrite(const void * buffer, unsigned long size, unsigned long count, EwFile * stream)
{
	return fwrite(buffer, size, count, (FILE*)stream);
}

//-------------------------------------------------------------------------------------

int Ewfclose(EwFile * stream)
{
	return fclose((FILE*)stream);
}

//-------------------------------------------------------------------------------------

int Ewmkdir(const char * dirname)
{
#if defined(WIN32)
	return mkdir(dirname);
#else
	return 0;
#endif
}

//-------------------------------------------------------------------------------------
unsigned long Ewftell(EwFile *file){
	return ftell((FILE*)file);
}

//-------------------------------------------------------------------------------------

int Ewfseek (EwFile *stream, long offset, int whence){
	long seek_type;

	if(whence==EW_FILE_SEEK_SET)
		seek_type = SEEK_SET;
	else if(whence==EW_FILE_SEEK_CURRENT)
		seek_type = SEEK_CUR;
	else if(whence==EW_FILE_SEEK_EOF)
		seek_type = SEEK_END;
	else
		return -1;

	return fseek((FILE*)stream, offset, whence);
}


int	Ewfprintf(EwFile *stream, const char *format, ...)
{
	va_list ptr;

	va_start(ptr, format);

	va_end(ptr);
	return vfprintf((FILE*)stream, format, ptr);
}
