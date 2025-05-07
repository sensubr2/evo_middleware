/*****************************************************************************
*  Copyright (c) 1996 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : TV Portal
*  Task/Module Name    : GFX
*  File Name           : jdfileparser.h
*  Author              : Balaguru R
*  Originated          :
*  Description         : This file contains helper functions declarations used
*                      : for parsing header data from a compressed JPEG file
******************************************************************************/
#ifndef _JDFILEPARSER_H
#define _JDFILEPARSER_H

#ifdef JPEGDECODE_USED

/* Internal structures used */
/* Structure for holding the input image buffer pointer */
typedef struct _in
{
	BYTE *input_buffer;
	ULONG current_byte_in_buffer;
	ULONG total_byte_in_buffer;

}BUFFER;

typedef struct _JBUFFER{

	BYTE *data;
	ULONG size; 
	ULONG CurrentLocation; 
}JBUFFER;

/* Macro definitions */
#define GET_1_BYTE(in_buffer,c) \
    if((in_buffer->current_byte_in_buffer + 1) > in_buffer->total_byte_in_buffer) { \
       return STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT; \
    } \
    c = (UBYTE)in_buffer->input_buffer[in_buffer->current_byte_in_buffer++]


#define GET_2_BYTES(in_buffer,length) \
    if((in_buffer->current_byte_in_buffer + 2 ) > in_buffer->total_byte_in_buffer) { \
	       return STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT; \
    } \
    length  = (unsigned short int)(in_buffer->input_buffer[in_buffer->current_byte_in_buffer++]<<8);\
    length |= ((UBYTE)in_buffer->input_buffer[in_buffer->current_byte_in_buffer++])

#define	SKIP_BYTES(buffer,length)\
	if((buffer->current_byte_in_buffer + length) > buffer->total_byte_in_buffer)\
		return STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT;\
	buffer->current_byte_in_buffer += length

/* Function declarations */
size_t jread(JBUFFER * file,char *buf,size_t sizeofbuf);

#endif
#endif

