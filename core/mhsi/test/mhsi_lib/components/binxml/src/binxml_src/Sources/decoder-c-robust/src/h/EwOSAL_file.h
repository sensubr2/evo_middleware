/* Copyright(c) 2006 EXPWAY
  author : Alexey Egiazarov
*/

#ifndef __EWOSAL_FILE_H__
#define __EWOSAL_FILE_H__

#include "EwOSAbstractionLayer.h"

typedef enum {
  EW_FILE_SEEK_SET,
  EW_FILE_SEEK_CURRENT,
  EW_FILE_SEEK_EOF
} Ewfile_seek_type;

#ifdef __cplusplus
extern "C"
{
#endif

EwFile* Ewfopen(const char *, const char *);
unsigned long	Ewfread(void *, unsigned long, unsigned long, EwFile*);
unsigned long  Ewfwrite(const void *, unsigned long, unsigned long, EwFile*);
int		Ewfclose(EwFile *);
int		Ewmkdir(const char *);
unsigned long Ewftell(EwFile *);
int Ewfseek (EwFile *, long, int);
int		Ewfprintf(EwFile*, const char *, ...);

#ifdef __cplusplus
}
#endif

#endif
