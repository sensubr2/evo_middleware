#include "system_common.h"
#include "ssm_upnp.h"
#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "ucos.h"

#define GET_USHORT(p_byte)  (USHORT)((USHORT)*(p_byte) << 8 | *(p_byte+1))

typedef struct _RCS_PL_RCS_COMMAND
{
	UBYTE					*desc;
} RCS_PL_RCS_COMMAND;



OS_EVENT *APP_EV_QUEUE;

UBYTE lastSetCommand[50] = {0};
SYSTEM_STATUS UMR_AVT_Initialise(SSM_UPNP_ServiceHdl avt_handle)
{
	return SSM_STATUS_OK;
}

SYSTEM_STATUS UMR_CM_Initialise(SSM_UPNP_ServiceHdl cm_handle)
{
	return SYSTEM_STATUS_OK;
}


void UMR_AVT_COMM_ACCP_UpdateTimerExpiryHandler(void *payload)
{
    
}

void UMR_AVT_RESP_STATUS_UpdateTimerExpiryHandler(void *payload)
{

}

SYSTEM_STATUS UMR_AVT_Terminate(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
	return l_status;
}

SYSTEM_STATUS UMR_CM_Terminate(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
	return l_status;
}

SYSTEM_STATUS AVT_StartService(void)
{
   SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
   return l_status;
}

SYSTEM_STATUS CM_StartService(void)
{
   SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
   return l_status;
}

SYSTEM_STATUS AVT_StopService(void)
{
   SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
   return l_status;
}

SYSTEM_STATUS CM_StopService(void)
{
   SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
   return l_status;
}

STATUS APIMemoryRequest(MEMORY_TAG *p_tag, UBYTE discard, size_t size)
{
	*p_tag = (void *)malloc(size);
	return 0;
	
}

//temp
OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev) /* added 17.1.96 FRANKSA */
{
	/*Instead of posting , for test sake we will store the value recieved in a global variable, and that can be called back for setresponse*/
	RCS_PL_RCS_COMMAND	 *pl_rcs_command;
	int rcs_desc_len = 0;
	pl_rcs_command = (RCS_PL_RCS_COMMAND *)payload;
	rcs_desc_len = GET_USHORT(&(pl_rcs_command->desc)[1]);
	memset(lastSetCommand,0,50);
	memcpy(lastSetCommand,pl_rcs_command->desc,rcs_desc_len+3); /*command + command length = 3 bytes*/
	return 0;
}

ULONG GetMemBlockHdrSize(void)
{ /* CQ983184 */   
    return ((ULONG)(0));
}



void *UPNP_MGR_MemoryAllocate(ULONG size)
{
    void *ptr = NULL;
    ptr = malloc(size);
    return ptr;
}
/******************************************************************************
 * Function: UPNP_MGR_MemoryFree
 ******************************************************************************/
 /*!
 *
 * \brief      Frees the memory allocated from the upnp_mgr memory pool
 *
 * \param[in]  ptr - Pointer to the buffer
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS UPNP_MGR_MemoryFree(void *ptr)
{
	free(ptr);
	return 0;
}
