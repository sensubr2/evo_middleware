/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef NON_POSIX_SUBSET_FUNCTIONS_H_
#define NON_POSIX_SUBSET_FUNCTIONS_H_


extern int no_posix_strncasecmp(const char *s1, const char *s2, size_t n);

extern char * no_posix_strrchr(const char *p, int ch);

extern char * no_posix_strcasestr(const char *s, const char *find);

extern void *no_posix_memchr(const void *s, unsigned char c, size_t n);

extern size_t no_posix_strnlen(const char *s, size_t n);

extern char *no_posix_strndup(const char *__string, size_t __n);

#endif /* NON_POSIX_SUBSET_FUNCTIONS_H_ */
