/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
/* project include files */
#include "n3t008.h" 
#include "Xdebug_ng.h"
#include "xtvser_common.h"
#include "PcdbTestCommon.h"
#include "memman_api.h"
#include "systemutil_thread.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define PDM_VERSION "1.0.1.5"
#define PDM_DISABLE_VERSION "1.0.0.1"

#ifdef XTVSER_VERSION_STRING
#undef XTVSER_VERSION_STRING
#define XTVSER_VERSION_STRING(component_str, version_str) ""
#endif

#ifdef XTVSER_CONFIG_PDM_ON
  const char *PDM_VersionString = XTVSER_VERSION_STRING("PDM", PDM_VERSION);
#else
  const char *PDM_VersionString = XTVSER_VERSION_STRING("PDM", PDM_DISABLE_VERSION);
#endif /* XTVSER_CONFIG_PDM_ON */

FILE* hSQLITE_QUERY_File;

#ifdef __PCDB_HIGH_DBG_ON_
    FILE *hpcdbLogFile;
    #define pcdb_print(x,y) fprintf(hpcdbLogFile,x,y)
    #define pcdb_putc(x) fputc(x,hpcdbLogFile)
#else
    #define pcdb_print(x,y) printf(x,y);
    #define pcdb_putc(x) putc(x,stdout);
#endif

#include "systemlang.h"
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_english   = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_hebrew        = SYSTEMLANG_TO_NUMBER('h', 'e', 'b');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_korean        = SYSTEMLANG_TO_NUMBER('k', 'o', 'r');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_portuguese    = SYSTEMLANG_TO_NUMBER('p', 'o', 'r');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_russian       = SYSTEMLANG_TO_NUMBER('r', 'u', 's');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_spanish       = SYSTEMLANG_TO_NUMBER('s', 'p', 'a');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_none          = SYSTEMLANG_NONE;
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_any           = SYSTEMLANG_ANY;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
# define MAX_SIGNUPS 5

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_VAR(XUTL)

#ifdef XTVSER_CONFIG_MW_NDS_CORE
	void*    	task_sync_sem;
#endif

int			playStart = 1;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/* added to allow link. Should be removed when xtv_stubs component 
will take care of the link error*/
/*===========================================================================*/
char *XTV_VER_VersionName(void)
{
	char *Kaeshu = "XTV_VER_001";
	return Kaeshu;
}


struct signup_ids
{
	XSIGNUP_ID id;
	XBOOL		is_del;
};
typedef struct signup_ids SIGNUP_ID_STRUCT;

static SIGNUP_ID_STRUCT signup_id_struct[MAX_SIGNUPS]= {
	{100,0},
	{200,1},
	{300,0},
	{400,0},
	{500,0}
};

PUBFUNC void XQUOTA_ReceiveMessage(XMSG* msg)
{

}
                 
/*===========================================================================*/
NDS_STATUS X_GetIrdSerialNumber (NDS_ULONG *ird_serial_number)
{
	*ird_serial_number = 1010101;
	return (0);
}

SYSTEM_STATUS  APIRegisterCompXDebug ( char *pSegmentName, UBYTE *SegmentId, bool xcoreDBG,
                           uint32_t dummytag,void *dummyptr1,void *dummyptr2)	
{
	return OK;
}
SYSTEM_STATUS  APIPseudoFree (void* freePtr)	
{
	free(freePtr);
	return OK;
}
STATUS APIPartitionRequest(PARTITION_TAG *p_tag, size_t  size, void *base_addr)
{
	return OK;
}
void *APIPseudoMalloc(size_t size)
{
	return malloc(size);
}
STATUS APIPartitionRelease(PARTITION_TAG p_tag)
{
	return OK;
}
SYSTEM_STATUS APIMemoryLockInPartition(PARTITION_TAG p_tag, MEMORY_TAG tag_in, void **point)
{
	return OK;
}
SYSTEM_STATUS APIMemoryRequestInPartition(PARTITION_TAG p_tag,  MEMORY_TAG *m_tag, 
													UBYTE   discard,  size_t  size)
{
	return OK;
}
STATUS APIMemoryReleaseInPartition(PARTITION_TAG p_tag,  MEMORY_TAG m_tag)
{
	return OK;
}

void* MEMMAN_API_AllocStaticP(MEMMAN_API_MemoryPoolHandle* gMyOwnMemoryPool, uint32_t size)
{
	return malloc(size);
}

uint32_t MEMMAN_API_FreeStaticP(MEMMAN_API_MemoryPoolHandle *gMyOwnMemoryPool, void* ptr)
{
	free(ptr);
	return OK;
}
SYSTEM_STATUS SYSTEMUTIL_THR_MutexUnlock (SYSTEMUTIL_THR_Mutex_t *pmutex )
{
	return OK;
}
SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock (SYSTEMUTIL_THR_Mutex_t *pmutex )
{
	return OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_MutexInit (
                        SYSTEMUTIL_THR_Mutex_t * pmutex,
                        SYSTEMUTIL_THR_MutexAttr_t * attr,
                        SYSTEMUTIL_CTX_Context ctx )
{
	return OK;
}
/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_MakeFromLocator(_in_  const XLOCATOR *event,
									              _out_ XLOCATOR_EVENT *pEvent_ref)
{
	XSTATUS	status = XSTATUS_OK;

	pEvent_ref->tag						= event->type.event.tag;
	pEvent_ref->event_id[0]				= event->type.event.event_id[0];				
	pEvent_ref->event_id[1]				= event->type.event.event_id[1];				
	pEvent_ref->service_id[0]			= event->type.event.service_id[0];
	pEvent_ref->service_id[1]			= event->type.event.service_id[1];			
	pEvent_ref->transport_stream_id[0]  = event->type.event.transport_stream_id[0];
	pEvent_ref->transport_stream_id[1]  = event->type.event.transport_stream_id[1];
	pEvent_ref->original_network_id[0]  = event->type.event.original_network_id[0];
	pEvent_ref->original_network_id[1]  = event->type.event.original_network_id[1];

	return (status);
}

PUBFUNC XSTATUS XMW_LOCATOR_MakeDecoder(_in_	const XULONG	decoder_id,
										_out_	XLOCATOR		*pDecoder_locator)

{
    XSTATUS status = XSTATUS_OK;

	pDecoder_locator->type.decoder.tag			= XLOCATOR_TYPE_DECODER;
	pDecoder_locator->type.decoder.decoder_id	= decoder_id;

	return (status);
}

PUBFUNC XSTATUS XSIGNUP_Open ( _out_ XSIGNUP_LIST_HANDLE *signup_list_handle                          /* \XRPC OUT */ ,
                               _in_ XSTRING app_name)
{
    XSTATUS status = XSTATUS_OK;
    return (status);
}
PUBFUNC XSTATUS XSIGNUP_Close ( _in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
    XSTATUS status = XSTATUS_OK;
    return (status);
}
PUBFUNC XSTATUS XSIGNUP_FindById ( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
                                   _out_ XSIGNUP_HANDLE *pSignup_handle                        /* \XRPC OUT */ ,
                                   _in_  XSIGNUP_ID    id)
{
	int i = 0;
    XSTATUS status = XSTATUS_OK;
	for(i=0;i<MAX_SIGNUPS;i++)
	{
		if(id == signup_id_struct[i].id)
			break;
	}
	pSignup_handle->id = id;
    return (status);
}
PUBFUNC XSTATUS XSIGNUP_GetPropBool(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XBOOL         *pVal)
{
	int i = 0;
    XSTATUS status = XSTATUS_OK;
	if( E_XSIGNUP_PACK_PROP_DELETED == prop_num)
	{
		for(i=0;i<MAX_SIGNUPS;i++)
		{
		if(signup_handle.id == signup_id_struct[i].id)
			{
				*pVal= signup_id_struct[i].is_del;
				break;
			}
		}	
	}
    return (status);
}

PUBFUNC XSTATUS XSIGNUP_GetPropNumber(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XULONG         *pVal)
{
    XSTATUS status = XSTATUS_OK;
    return (status);
}

PUBFUNC XSTATUS XSIGNUP_GetPropString(
            _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_ XSIGNUP_HANDLE			signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _out_ XSTRING str                                                                /* \XRPC OUT SIZENULL SIZECONST(256) */  )
{
    XSTATUS status = XSTATUS_OK;
    return (status);
}

XSTATUS XINIT_GetCurrentMode(XINIT_MODE_BITMASK *pMode)
{
	*pMode = XINIT_MODE_LIVE_ONLY;
	return X_OK;
}
#if 0
XTVFSSTATUS XTVFS_stat(
				char*			filename,
				XTVFSFileStatus* info)

{
	return 0;
}
#endif
/*implemented for logging the pritns to file*/
PUBFUNC int PCDB_printf(const char* fmt, ...)
{
    int printed_count = 0;
    va_list         list;
    char            *p, *r;
    int             e;
    double          flval;
    long            longval;

    /* prepare list for va_arg */
    va_start( list, fmt );

    for ( p = fmt ; *p ; ++p )
    {
        /* check if we should later look for *
        * i (integer) or s (string) */
        if ( *p != '\n' )
        {
            /* do nothing*/
        } 

        if ( *p != '%' )
        {
            /* not a string or integer print *
            * the character to stdout */
            pcdb_putc(*p);
            printed_count++;
        } 
        else 
        {
            /* character was % so check the *
            * letter after it and see if it's *
            * one of s or i */
            switch ( *++p )
            {
                /* string */
                case 's':
                    {
                        /* set r as the next char *
                        * in list (string) */
                        r = va_arg( list, char * );
                        /* print results to stdout */
                        printed_count += pcdb_print("%s", r);
                        continue;
                    }
                case 'c':
                    {
                        /* set r as the next char *
                        * in list (string) */
                        *r = va_arg( list, char);
                        /* print results to stdout */
                        pcdb_putc(*r);
                        printed_count++;
                        continue;
                    }
                               
                /* integer */
                case 'i':
                case 'd':
                    {
                        /* set e as the next char *
                        * in list (integer) */
                        e = va_arg( list, int );

                        /* print results to stdout */
                        printed_count += pcdb_print("%d", e);
                        continue;
                    }
                case 'l':
                    {
                        /* set e as the next char *
                        * in list (integer) */
                        longval = va_arg( list, long );
                        /* print results to stdout */
                        printed_count += pcdb_print("%l", longval);
                        continue;
                    }
                    
                /* float*/
                case 'f':
                    {
                        /* set e as the next char *
                        * in list (integer) */
                        flval = va_arg( list, double );

                        /* print results to stdout */
                        printed_count += pcdb_print("%f", flval);
                        continue;
                    }
                default: 
                    pcdb_putc(*p);
                    printed_count++;
                    break;
            }
        }
    }
    va_end( list );
#ifndef __PCDB_HIGH_DBG_ON_    
    fflush(stdout);
#endif

	return printed_count;
}


