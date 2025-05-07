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
*  File Name           : jpegSharedAdaptor.c
*  Author              : Vasul Vatsyayan Priyadarshi
*  Originated          :
*  Description         : This file contains the API's which are used to parsing 
                       : header data from a compressed JPEG file in Shared Library.	
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>

#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "hdiosd.h"

#include "davinciapi.h"
#include "davinciheap.h"

#include "jdfileparser.h"
#include "jpeglib.h"
#include "jerror.h"
#include "jdinternals.h"
#include "jmemsys.h"
#include "jpegSharedAdaptor.h"


/***************************************************************/
/*The following code has been added for the Shared library.
  *This code is already available in JPEG files but
  *it is added here because we need to fill data 
  *before passing it to header parser.*/
#ifdef JPEG_SHARED_LIB

/*This function calls all the local functions required to populate data.*/
void initialiseSource(j_decompress_ptr cinfo, JBUFFER *inbuffer)
{
    my_decoder_source_mgr_ptr src;

    if (cinfo->src == NULL)
    {
        cinfo->src = (struct jpeg_source_mgr *)(*cinfo->mem->alloc_small) ((j_common_ptr) cinfo, JPOOL_PERMANENT,
        sizeof(decoder_source_mgr));
        src = (my_decoder_source_mgr_ptr) cinfo->src;
        src->buffer = (JOCTET *)(*cinfo->mem->alloc_small) ((j_common_ptr) cinfo, JPOOL_PERMANENT, INPUT_BUF_SIZE * sizeof(JOCTET));
    }

    src = (my_decoder_source_mgr_ptr) cinfo->src;
    src->pub.init_source = initSource;
    src->pub.fill_input_buffer = fillInputBuffer;
    src->pub.skip_input_data = skipInputData;
    src->pub.resync_to_restart = jpeg_resync_to_restart; /* use default method */
    src->pub.term_source = termSource;
    src->infile = (JBUFFER *)inbuffer;
    src->pub.bytes_in_buffer = 0; /* forces fillInputBuffer on first read */
    src->pub.next_input_byte = NULL; /* until buffer loaded */
}

void initSource(j_decompress_ptr cinfo)
{
    my_decoder_source_mgr_ptr src = (my_decoder_source_mgr_ptr) cinfo->src;
    src->start_of_file = TRUE;
}

size_t jREAD(JBUFFER *file,char *buf,size_t sizeofbuf)
{
    if( file->CurrentLocation >= file->size )
    {
        /*WINSIM_ErrorPrint("ERRORRRRRRRRR \n");
        file->CurrentLocation=0; */ /* balaguru - commented */
        return 0;
    }
    if( file->CurrentLocation + sizeofbuf > file->size )
    {
        sizeofbuf = file->size - file->CurrentLocation;
    }

    memcpy(buf,(char*)(file->data + (file->CurrentLocation)), sizeofbuf); 
    file->CurrentLocation+=sizeofbuf;

    /*if( file->CurrentLocation > file->size )
    file->CurrentLocation=0;*/

    return sizeofbuf;
}

void skipInputData(j_decompress_ptr jd, long numOfbytes)
{
    my_decoder_source_mgr_ptr source = (my_decoder_source_mgr_ptr) jd->src;

    /* Just a dumb implementation for now.  Could use fseek() except
    * it doesn't work on pipes.  Not clear that being smart is worth
    * any trouble anyway --- large skips are infrequent.
    */
    if (numOfbytes > 0) 
    {
        while (numOfbytes > (long) source->pub.bytes_in_buffer) 
        {
            /* note we assume that fill_input_buffer will never return FALSE,
            * so suspension need not be handled.
            */

            numOfbytes = numOfbytes - (long) source->pub.bytes_in_buffer;
            (void) source->pub.fill_input_buffer(jd);
        }
        source->pub.next_input_byte += (size_t) numOfbytes;
        source->pub.bytes_in_buffer -= (size_t) numOfbytes;
    }
}

boolean fillInputBuffer(j_decompress_ptr jd)
{
    my_decoder_source_mgr_ptr source = (my_decoder_source_mgr_ptr) jd->src;
    size_t nbytes;

    nbytes = jREAD(source->infile, source->buffer, INPUT_BUF_SIZE);

    if (nbytes <= 0) 
    {
        if (source->start_of_file)
        {
		    /* Treat empty input file as fatal error */
            ERREXIT(jd, JERR_INPUT_EMPTY);
        }
        WARNMS(jd, JWRN_JPEG_EOF);
        /* Insert a fake EOI marker */
        source->buffer[0] = (JOCTET) 0xFF;
        source->buffer[1] = (JOCTET) JPEG_EOI;
        nbytes = 2;
    }

    source->pub.next_input_byte = source->buffer;
    source->pub.bytes_in_buffer = nbytes;
    source->start_of_file = FALSE;

    return TRUE;   
}

void termSource (j_decompress_ptr jd)
{
    // Do Nothing
}

void *jGetSmallMem(j_common_ptr cinfo, size_t sizeofobject)
{
    return daVinciHEAP_allocate(sizeofobject,DAVINCI_HEAP_USER_IMAGE_DECODE);
}

void jFreeSmallMem (j_common_ptr cinfo, void * object, size_t sizeofobject)
{
    daVinciHEAP_free(object);
}

#endif /*SHARED_LIBRARY_ENABLED*/


