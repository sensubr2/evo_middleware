/** XMLWriter
 *  This implementation of EwDecoderPayloadListener() creates 
 *  an XML file from the decoder's events.
 *  @file EwTextualWrapper.h
 */
#ifndef _EWTEXTUALWRAPPERH
#define _EWTEXTUALWRAPPERH

#include "EwDecoder/EwDecoderInterface.h"
#include <stdio.h>

#define EW_MAX_XML_DEPTH 4096

#ifdef __cplusplus
extern "C" {
#endif

/* Initializes EwDecoderPayloadListener implementation(XMLWriter). */
void XMLWriterInit(FILE *f, EwBool bPrettyPrint);
/* Releases the resources allocated by the XMLWriter. */
void XMLWriterRelease();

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


#endif
 
#endif
