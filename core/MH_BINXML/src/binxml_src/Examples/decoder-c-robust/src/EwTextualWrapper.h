/*
 *					NOTICE
 *
 * This source code is protected by copyright laws,
 * international copyright, patents, trade secrets and other
 * intellectual property rights.
 *
 * Except otherwise specified in the relevant written license
 * agreement duly executed between you and EXPWAY S.A., EXPWAY
 * S.A. shall retain all right, title, interest, ownership and
 * intellectual property rights in and to this source code.
 *
 * Whatever the rights granted to you in the license agreement,
 * you shall not, in any case, modify or create derivative
 * works of this source code in whole or part.
 *
 * You shall be responsible to take any appropriate security
 * measures to avoid such unauthorized actions.
 *
 * The present notice shall not be removed from the present
 * file nor altered.
 *
 * (c) EXPWAY S.A. - 2005
 */



/** XMLWriter
 *  This implementation of EwDecoderPayloadListener() creates 
 *  an XML file from the decoder's events.
 *  @file EwTextualWrapper.h
 */
#ifndef _EWTEXTUALWRAPPERH
#define _EWTEXTUALWRAPPERH

#include "EwDecoderInterface.h"
#include <stdio.h>

#define EW_MAX_XML_DEPTH 4096

#ifdef __cplusplus
extern "C" {
#endif

/* Initializes EwDecoderPayloadListener implementation(XMLWriter). */
void XMLWriterInit(FILE *f, EwBool bPrettyPrint);
/* Releases the resources allocated by the XMLWriter. */
void XMLWriterRelease(void);

#ifdef __cplusplus
}
#endif



#ifdef cppwce
extern "C" EwDecoderPayloadListener XMLWriter;
#else

extern 
#ifdef _cplusplus
"C"
#endif

/* EwDecoderpayloadListener implementation, that reconstructs the original XML file
 from the decoder's events.*/
EwDecoderPayloadListener XMLWriter;
void ctnr_startFU(EwInt FUIndex, EwDecoderHandler handler, char *szOutputFile);
void ctnr_endFU(EwInt FUIndex, EwDecoderHandler handler);


#endif
 
#endif
