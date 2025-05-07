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
*  Project Name        : Evolution
*  Task/Module Name    : GFX
*  File Name           : jpegSharedAdaptor.h
*  Author              : Vasul Vatsyayan Priyadarshi
*  Originated          :
*  Description         : This file contains helper functions declarations used
*                      : for parsing header data from a compressed JPEG file
					   : in Shared Library
******************************************************************************/

#ifndef _JPEGSHAREDADAPTOR_H
#define _JPEGSHAREDADAPTOR_H

typedef struct  decoder_source_mgr
{
  /* public fields; must be first in this struct! */
  graphics_jpeg_source_mgr pub;
  /* FILE * infile;*/		/* balaguru - commented - source stream */
  JBUFFER *infile;

  JOCTET * buffer;		/* start of buffer */
  boolean start_of_file;	/* have we gotten any data yet? */
}decoder_source_mgr;

#define INPUT_BUF_SIZE  4096	/* choose an efficiently fread'able size */

typedef decoder_source_mgr* my_decoder_source_mgr_ptr;




void initSource(j_decompress_ptr jd);
boolean fillInputBuffer(j_decompress_ptr jd);
void skipInputData(j_decompress_ptr jd, long numOfbytes);
void termSource(j_decompress_ptr jd);
void initialiseSource(j_decompress_ptr cinfo, JBUFFER *inbuffer);
size_t jREAD(JBUFFER *file,char *buf,size_t sizeofbuf);

void *jGetSmallMem(j_common_ptr cinfo, size_t sizeofobject);
void jFreeSmallMem (j_common_ptr cinfo, void * object, size_t sizeofobject);

#endif	/*_JPEGSHAREDADAPTOR_H*/
