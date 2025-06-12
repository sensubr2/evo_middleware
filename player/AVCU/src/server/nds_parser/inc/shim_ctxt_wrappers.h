/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EVO/FU
*  Task/Module Name    :  SHIM PARSER  FRAMEWORK
*  File Name           :  context_wrapper.h
*  Author              :  
*  Originated          :  16, May, 2011
*
*  Description         :   Wrappers for creating context in ffmpeg framework.
*                          This is relevant for duplicating input byteIO 
*                          Context in ffmpeg wrapper over Shim Parser.
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef __FF_CONTEXT_WRAPPERS_H__
#define __FF_CONTEXT_WRAPPERS_H__

#include "libavformat/avio.h"

/*typedef unsigned long SHIM_PARSER_CTXT_HANDLE;*/

typedef int (*fnCreateContext)(char *url, void *p_handle, ByteIOContext **p_byte_io_context);
typedef int (*fnDestroyContext)(void *handle); 
typedef int (*fnRead)(void *handle, uint8_t *buf, int buf_size);
typedef int (*fnSeek)(void *handle, int64_t offset, int whence);

void shim_parser_register_context_funcs(fnCreateContext p_fnCreateContext,
                fnDestroyContext  p_fnDestroyContext,
                fnRead            p_fnRead, 
                fnSeek            p_fnSeek);


#endif /*__FF_CONTEXT_WRAPPERS_H__ */
