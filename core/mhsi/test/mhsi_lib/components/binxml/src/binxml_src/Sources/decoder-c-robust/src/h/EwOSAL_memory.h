/* Copyright(c) 2006 EXPWAY
  author : Alexey Egiazarov
*/

#ifndef __EWOSAL_MEMORY_H__
#define __EWOSAL_MEMORY_H__

#include "EwOSAbstractionLayer.h"

#ifdef __cplusplus
extern "C"
{
#endif

void* Ewmalloc(unsigned long);
void  Ewfree(void *);
void* Ewrealloc(void *, unsigned long);
void* Ewcalloc(unsigned long , unsigned long);
void *  Ewmemset(void *, int, unsigned long);
void *  Ewmemcpy(void *, const void *, unsigned long);
void *  Ewmemmove(void *, const void *, unsigned long);

#ifdef __cplusplus
}
#endif

#endif
