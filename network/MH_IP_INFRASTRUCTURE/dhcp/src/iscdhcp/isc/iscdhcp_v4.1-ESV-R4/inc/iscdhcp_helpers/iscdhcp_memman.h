/*
Copyright (c) NDS Limited 2012

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */
/*
 * iscdhcp_memman.h contains the declaration of memory functions that overrides the opensource memory functions.
 */

#ifndef _ISCDHCP_MEMMAN_H_
#define _ISCDHCP_MEMMAN_H_

#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <iscdhcp_diag.h>

void * iscdhcp_malloc(size_t size);
void * iscdhcp_calloc(size_t nbelement, size_t size);
void * iscdhcp_realloc(void * ptr, size_t size);
void iscdhcp_free(void * ptr);

void *iscdhcp_malloc_ext(size_t size, const char * file, int line);
void iscdhcp_free_ext(void * ptr, const char * file, int line);

void * iscdhcp_xmalloc(size_t size,const char *file, int32_t line);
void * iscdhcp_xcalloc(size_t nbelement, size_t size,const char *file, int32_t line);
void * iscdhcp_xrealloc(void * ptr, size_t size,const char *file, int32_t line);
void iscdhcp_xfree(void * ptr,const char *file, int32_t line);
void *iscdhcp_xmalloc_ext(size_t size, char * file, int line);
void iscdhcp_xfree_ext(void * ptr, char * file, int line);

#define iscdhcp_malloc(x) iscdhcp_xmalloc(x,__FILE__, __LINE__)
#define iscdhcp_calloc(x,y) iscdhcp_xcalloc(x,y,__FILE__, __LINE__)
#define iscdhcp_realloc(x,y) iscdhcp_xrealloc(x,y,__FILE__, __LINE__)
#define iscdhcp_free(x) iscdhcp_xfree(x,__FILE__, __LINE__)
#define iscdhcp_malloc_ext(x,y,z) iscdhcp_xmalloc_ext(x,y,z)
#define iscdhcp_free_ext(x,y,z) iscdhcp_xfree_ext(x,y,z)

#endif
