/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Data structure dumping utilities
	Created		: 20/01/2010
******************************************************************************/
#ifdef DIAG_DEBUG

#include <stdio.h>
#include <ctype.h>
#include "util_dump.h"

/**
 *
 */
void show_hex_dump(const void *buffer, unsigned long nbytes, void *offset)
{
	unsigned long t, end;
	int   i;
	end = (nbytes + 15) & -16;
	if(offset == 0) printf("Hex Dump: 0 1  2 3  4 5  6 7  8 9  A B  C D  E F  0123456789abcdef \n");
	for(t=0; t<end; t++)
	{
		   if((t&15) == 0) printf("%08lx:", (long)offset+t);
		   if((t& 1) == 0) printf(" ");
		   if(t < nbytes) {
			printf("%02x", ((unsigned char *)buffer)[t]);
		   } else {
			  printf("  ");
		 }
		 if((t&15) == 15) {
			   printf(" ");
			   for(i=15; i>=0; i--)
			   {
					if(isprint(((unsigned char *)buffer)[t-i])) {
						printf("%c", ((unsigned char *)buffer)[t-i]);
					}
					else {
					  printf(".");
					}
			 }
			 printf("\n");
		  }
	}
	printf("\n");
}

/**
 *
 */
void show_hex_bytes(char *dest, char *src, unsigned long len)
{
	unsigned int i,pos=0;

	for(i=0; i<len; i++) {
		pos += sprintf(dest+pos, "%2.2x", (unsigned char)*(src+i));
	}
}

/**
 *
 */
void show_dec_bytes(char *dest, char *src, unsigned long len)
{
	unsigned int i,pos=0;

	for(i=0; i<len; i++) {
		pos += sprintf(dest+pos, "%d", (unsigned char)*(src+i));
	}
}

/**
 *
 */
void show_hex_string(char *dest, char *src, unsigned long len)
{
	unsigned int i,pos=0;

	for(i=0; i<len; i++) {
		pos += sprintf(dest+pos, "%c", (unsigned char)*(src+i));
	}
}

#endif // _DEBUG_
