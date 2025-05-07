#include <stdafx.h>
#include "testcases.h"

OS_EVENT *task_sync_sem;
OS_EVENT *APP_EV_QUEUE;

void *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    void * msg = NULL;
    return(msg);
}

OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
{
    return 0;
}

OS_STATUS OSQEasyPostSync(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz)
{
	STATUS status = 0;

      switch (msg_ev)
      {
        case OFS_EV_OPEN_OBJECT:
          OfsActionOpenObject((OFS_PL_OPEN_OBJECT *)payload);
          break;

        case OFS_EV_CLOSE_OBJECT:
          OfsActionCloseObject((OFS_PL_CLOSE_OBJECT *)payload);
          break;
    
        default:
          OfsError(OFS_UNHANDLED_OS_MSG_RECEIVED);
          break;
      }
      return 0;
}


OS_STATUS OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                       UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                       ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout)
{
	STATUS status = 0;
      switch (msg_ev)
      {
        case OFS_EV_OPEN_OBJECT:
          OfsActionOpenObject((OFS_PL_OPEN_OBJECT *)payload);
          break;

        case OFS_EV_CLOSE_OBJECT:
          OfsActionCloseObject((OFS_PL_CLOSE_OBJECT *)payload);
          break;
    
        default:
          OfsError(OFS_UNHANDLED_OS_MSG_RECEIVED);
          break;
      }
      return 0;
}


UBYTE OSGetTaskID (void)
{
    int i = 0;
    return ((UBYTE)i);
}

void OSFreeMsgBuffer (OSMsg *msg)
{
}

OS_STATUS OSSemPost(OS_EVENT *pevent)
{
    int sem_status = 0;
    return((OS_STATUS)sem_status);
}

void FMInitFile (void)
{
    /*Do nothing*/
}

void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    int sem_status = 0;
    *err = (UBYTE)sem_status;
}

OS_STATUS OSSyncResponse(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                         UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                         USHORT mb_count)
{
    return 0;
}

DSM_STATUS DSMRequestDsmccObject(OBJ_TAG object_tag, UBYTE *object_name, UBYTE object_name_len)
{
    return (DSM_STATUS)0;
}

DSM_STATUS DSMCancelDsmccObjectAcquisition(OBJ_TAG object_tag)
{
    return (DSM_STATUS)0;
}

DSM_STATUS DSMReadDsmccObject(OBJ_TAG object_tag, UBYTE *buffer, ULONG buffer_size)
{
    return (DSM_STATUS)0;
}

DSM_STATUS DSMEnquireDsmccObjectVersion(UBYTE *object_name, UBYTE object_name_len, UBYTE *p_version)
{
    return (DSM_STATUS)0;
}

DSM_STATUS DSMReadDsmccAtvefTriggerPayload(TAG tag, UBYTE *pld, UBYTE ptr_len)
{
    return (DSM_STATUS)0;
}

DSM_STATUS DSMReadDsmccStartUrl(ULONG carousel_id, UBYTE *ptr, UBYTE ptr_len)
{
    return (DSM_STATUS)0;
}

DSM_STATUS DSMGetObjectNameList(UBYTE *carousel_id_tag,
                                USHORT *no_of_objects,
                                OBJECT_REQUEST *object_request,
                                OBJ_NAME_LIST *obj_name_list,
                                BOOLEAN count_only_flag)
{
    return (DSM_STATUS)0;
}     


void OSEnterCritical(void)
{
}

void *APIPseudoMalloc(size_t size)
{
    return(malloc(size));
}
void APIPseudoFree(void *ptr)
{
    free(ptr);
}

void *PseudoMalloc (size_t size)
{
    return(malloc(size));
}

void PseudoFree(void *ptr)
{
    free(ptr);
}

STATUS CMIMemoryRequest(MEMORY_TAG *p_tag, UBYTE discard, size_t size)
{
    return 0;
}    

STATUS CMIMemoryUnlock( MEMORY_TAG tag_in )
{
    return 0;
}

STATUS CMIMemoryLock( MEMORY_TAG tag_in, void **point)
{
    return 0;
}

STATUS CMIMemoryRelease(MEMORY_TAG *tag)
{
    return 0;
}

STATUS DvbStrCpy(UBYTE *dest, const UBYTE *src)
{
    USHORT i = 0;
	
	memset((void *)dest, NULL, strlen((const char *)dest));
	
    i = strlen((const char *)src);

    memcpy(dest, src, i);

    return(OK);
}

STATUS DvbStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same)
{
	USHORT str1Len=0;
	USHORT str2Len=0;
	USHORT i=0;
	STATUS result = OK;

	str1Len = strlen((const char *)string1);
	str2Len = strlen((const char *)string2);

	if (str1Len == str2Len)
	{
		*same = TRUE;
		for (; i<str1Len; ++i)
		{
			if (string1[i] != string2[i])
			{
				*same = FALSE;
				break;
			}
		}
	} 
	else 
	{
		*same = FALSE;
	}

	return(result);
}


STATUS FMClose (FM_FILE *file_handle)
{
    file_handle = NULL;
    return (OK);
}

STATUS FMRemove (const UBYTE *file_name)
{
    return 0;
}

STATUS FMWrite (const void *buffer, ULONG size, FM_FILE *file_handle, ULONG *length)
{
    return 0;
}

STATUS FMOpen (const UBYTE *file_name, const UBYTE *file_open_mode, ULONG *file_size, FM_FILE *file_handle, UBYTE **p_p_obj_data)
{
    return 0;
}

ULONG crc32(ULONG crc, const UBYTE *buf, ULONG len)
{
    return 0;
}

void OSExitCritical(void)
{
}

ULONG GetModuleMemoryUsage(MEMORY_MODULE module)
{
    return 0;
}

STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    return (OK);
}

TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
    return (OK);
}

OS_EVENT * OSSemCreate(USHORT cnt)
{
	OS_EVENT *retval = NULL;
	//printf("Inside the function %s\n", __FUNCTION__);
	retval = (OS_EVENT *)malloc(sizeof(OS_EVENT));
	return retval;
}

OS_STATUS OSQPendPayload(OS_EVENT *pevent, ULONG *event, OS_PAYLOAD *payload, USHORT *payload_size, USHORT timeout)
{
	return OK; 
}

OS_STATUS OSQPostPayload(OS_EVENT *pevent, ULONG event, void *payload,
                                USHORT payload_size)
{
	return OK; 
}

void OSTimeDly(USHORT ticks)
{
    
}

/*********************************************************************************************/
/************************************* HDI Stubs ***********************************************/
/*********************************************************************************************/

STATUS HDIGetFlashFilingDescp( void **flash_descp_p)
{
	return OK; 
}

STATUS HDIEraseSector(UBYTE *flash_data_p, ULONG authorisation)
{
	return OK; 
}

STATUS HDIGetFlashAuthorisation(ULONG *authorisation_p)
{
	return OK; 
}

STATUS HDIProgramFlash(UBYTE *flash_data_p, UBYTE *source_data_p, ULONG length, ULONG authorisation)
{
	return OK; 
}

ULONG OSTimeGet(void)
{
	return 12345;
}

