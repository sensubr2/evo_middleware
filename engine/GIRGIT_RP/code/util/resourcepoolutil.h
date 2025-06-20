/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Resource Pool                                       *
*  Task/Module Name    :  util                                                *
*  File Name           :  resourcepoolutil.h                                              *
*  Author              :  Pranay J                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. Clearcase for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:           $$Author:                   $$Date:                 $ *
*                                                                             *
*******************************************************************************/

#ifndef _RP_UTIL_H_
#define _RP_UTIL_H_

#include "api_cmm.h"

#define RESOURCEPOOL_MALLOC_STRUCT( type )      (type *)APIMalloc( sizeof(type) )
#define RESOURCEPOOL_MALLOC( size )             APIMalloc( size )

#define RESOURCEPOOL_FREE( ptr )                if ( ptr!=NULL )\
                                                {   memset(ptr, 0x00, APIMemsize((void*)ptr));\
                                                    APIFree(ptr);\
                                                    ptr = NULL;\
                                                }
/************************************************************************
                Function Prototypes
*************************************************************************/
void ResourcePoolUtil_GetLongFromByteArray(_in_ UBYTE *data, _out_ uint32_t *value);

void ResourcePoolUtil_GetShortFromByteArray(_in_ UBYTE *data, _out_ USHORT *value);

#endif //_GIM_UTIL_H_

