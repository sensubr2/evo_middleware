/*****************************************************************************\
  Copyright (C) 2019  : Synamedia

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

\*****************************************************************************/
/*
 * bytes_to_start_code.h
 *
 * Ian Bastable 2019/01/11
 */

#ifndef _BYTES_TO_START_CODE_H
#define _BYTES_TO_START_CODE_H

typedef struct _BYTES_TO_START_CODE_BUFFER
{
    struct _BYTES_TO_START_CODE_BUFFER* next;
    unsigned char* start;                       /* first byte of data block     */
    unsigned int length;                        /* length of data block in bytes */
} BYTES_TO_START_CODE_BUFFER;

/*
 * bytes_to_start_code( start, end )
 *
 * start: pointer to a scatter list structure pointing to a block of data and the next scatter list buffer
 * end: pointer value for scatter list buffer denoting the end of the scatter list. The scatter list descriptor at this address
 * is not inpected, it is the end of the list, hence a value of NULL is acceptable if the scatter list is actually a NULL
 * terminated list. Other values allow the scatter list to be circilar.
 *
 * Returns the number of bytes to consume from the input scatter buffers.
 * If the number of bytes is within two bytes of the number of bytes provided then no start code was found.
 * Otherwise the start code was found immediatly following the number of bytes returned.
 * Hence returning zero means that the buffers start with a start code.
 * No errors are possible.
 *
 */
int bytes_to_start_code(BYTES_TO_START_CODE_BUFFER* start, BYTES_TO_START_CODE_BUFFER* end );

#endif /* _BYTES_TO_START_CODE_H */
