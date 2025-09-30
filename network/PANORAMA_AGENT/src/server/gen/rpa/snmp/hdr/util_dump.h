/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Data structure dumping utilities
	Created		: 20/01/2010
******************************************************************************/
#ifndef _UTIL_DUMP_H
#define _UTIL_DUMP_H

void 	show_hex_bytes	(char *dest, char *src, unsigned long len);
void 	show_dec_bytes	(char *dest, char *src, unsigned long len);
void 	show_hex_string	(char *dest, char *src, unsigned long len);
void 	show_hex_dump	(const void *buffer, unsigned long nbytes, void *offset);

#endif	//_UTIL_DUMP_H
