/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <limits.h>
#include "xtvtypes.h"
#include "xdebug_ng.h" 
#include "bdlmgr_version.h"
#include "bdlmgr.h"
#include "apimhc.h"
#include "bdlmgr_common.h"
#include "ce_loader.h"
#include "xporting.h"
#include "xinfo.h"
#include "x37_ctlg.h"
#include "ctlg.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_VAR(BDLM)
XDEBUG_DEFINE_FILE(__FILE__, BDLM)

#define BDLM_ILLEGAL_CE_INDEX   INT_MAX
#define BDLM_CHUNKFLUSH 10

typedef struct _FLUSH_OBJ
{
  BDLMTASK *bdlmtask;
  BDLMTASK_CLIENT_HANDLE client_handle;
}FLUSH_OBJ;
static FLUSH_OBJ chunkFlush;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define BDLMGR_NAME "BDLM" /* component string for pmon prints */
static const char *BDLM_VersionString = XTVSER_VERSION_STRING("BDLM", BDLMGR_VERSION);

static BDLMGR *this; /*it is a singleton component*/

#ifdef XTVSER_DAI_BDL_DELIVERY
DIAG_LOG_uiSegmentId_t BDLM_diag_segment_id  = DIAG_LOG_INVALID_SEGMENTID;
#endif
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
PRVFUNC XBOOL BDLM_ProcessMessage( _in_ BDLM_XMSG  *msg, _in_ void* prv_data);
PRVFUNC XSTATUS BDLM_CreateCE(_in_ XPROGRAM_ID prog_id,_out_ int *index);
PRVFUNC void BDLM_CreateLockCESlot(_in_ int index);/*should be called from the BDM task only*/
PRVFUNC XSTATUS BDLM_LockCESlot(_in_ int index);
PRVFUNC void BDLM_FreeCESlot(_in_ int index);
PRVFUNC XSTATUS BDLM_AllocateNewCe(_out_ int *index);
PRVFUNC CELOADER* BDLM_GetCe(_in_ XPROGRAM_ID prog_id);
PRVFUNC XSTATUS BDLM_GetCeIndex(_in_ XPROGRAM_ID prog_id, _out_ int* index);
PRVFUNC XSTATUS BDLM_DeallocateCe(_in_ int index);
PRVFUNC XSTATUS BDLM_HandleNewXconn( _in_ XCONNECTION xconn);
PRVFUNC XSTATUS BDLM_HandleLostXconn(_in_ XCONNECTION xconn);
/*PRVFUNC void BDLM_TeNfy(_in_ XPROGRAM_ID prog_id);*/
/*For debug*/
PRVFUNC void BDLM_Dump(void);
PRVFUNC void BDLM_RunTest (XULONG test_id);

/*callback functions:*/
/*internal:*/
PRVFUNC void BDLM_CeStatusNfy(_in_ CELOADER_EVENT_NFY ce_event_nfy, _in_ void* prv_data);
/*external:*/
/* callback function for notifying BDLMan about change in A/V content aquisition status */
PRVFUNC void BDLM_ContentStatusNfy(_in_ XPVR_BDLMGR_CE_CONTENT_PARAMS *params);				   
/* callback function for managing sessions to BDLM */
PRVFUNC void BDLM_SessionNfy(_in_ XPVR_BDLMGR_SESSION_PARAMS *params);
/* callback function to request BDLM about A/V content status in catalog */
PRVFUNC void BDLM_IsAVContentCompleted(_in_ XPROGRAM_ID prog_id, _out_ XBOOL *is_completed);
/* callback function to request BDLM about final CE content status */
PRVFUNC void BDLM_GetCERecordingStatus(_in_ XPROGRAM_ID prog_id, _out_ XPVR_BDLMGR_CE_RECORDING_STATUS *ce_rec_status);

PRVFUNC void BDLM_MHCNfy (  uint32_t user_data,
							MHC_API_HANDLE_TYPE handle_type,
                            MHC_API_HANDLE      handle,
                            MHC_API_EVENT       event,
                            MHC_API_TAG         payload );
PRVFUNC void BDLM_MHCNfyClient ( uint32_t user_data,
					MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload);

/*/PRVFUNC XSTATUS BDLMGR_Timer (ALARM_REL* data);*/
XSTATUS BDLMGR_FlushMsg(XULONG chunk_info);
PRVFUNC XBOOL BDLM_FlushProcess( _in_ BDLM_XMSG  *msg, _in_ void* prv_data);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS BDLM_Init(void)
{
    XDEBUG_DEFINE_FUNC(BDLM_Init)
    XSTATUS status = XSTATUS_OK;
    static BDLMGR bdlmgr;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_OK;
    MHC_API_CLIENT_INFO mhc_api_client_info;
    int i;
    int os_status = X_NDS_OS_STATUS_OK;

#ifdef XTVSER_DAI_BDL_DELIVERY
    SYSTEM_STATUS diag_log_status;
#endif

    this = &bdlmgr;
    status = XDEBUG_REGISTER(BDLM, XTRUE, NORMAL_DEBUG, BDLM_VersionString, (XDEBUG_UNIT_TEST)BDLM_RunTest);
	if (status != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "XDEBUG_REGISTER failed (status = %d)", status);
		status = XSTATUS_OK;
	}
	
	/*Initialize the CE list*/
	memset((void*)(&this->ce_list),0,sizeof(this->ce_list));
	for(i=0;i<BDLMGR_MAX_OPEN_CES;i++)
    {
        this->ce_list[i].state = BDLMGR_CE_STATUS_FREE;
        this->ce_list[i].is_started = XFALSE;
        this->ce_list[i].xpvr_bdl_te_handle = XPVR_BDL_HANDLE_INVALID;
    }
    
    /*start task*/
    status = BDLMTASK_Init(&this->bdlmtask);
    XERR_GO(status == XSTATUS_OK);
    XDEBUG_LOW_REPORT_1(0u,"BDLM task initialization status: %d!",status);
    
    /*Add client to the task*/
    this->task_handle = BDLMTASK_AddClient( &(this->bdlmtask),
                                          BDLM_ProcessMessage,
                                          (void*)this);
    XERR_GO( this->task_handle != BDLMTASK_ILLEGAL_CLIENT_HANDLE );

	chunkFlush.bdlmtask =  &(this->bdlmtask);
	chunkFlush.client_handle = BDLMTASK_AddClient( chunkFlush.bdlmtask,
                                          BDLM_FlushProcess,
                                          (void*)(&chunkFlush));
	XERR_GO( chunkFlush.client_handle != BDLMTASK_ILLEGAL_CLIENT_HANDLE );

	
    status = BDLMTASK_WaitUntilTaskIsReady( &(this->bdlmtask) );
    XERR_GO( status == XTRUE );
    XDEBUG_LOW_REPORT_0(0u ,"BDLM task is ready!");
 
    /* Initialized the catalog handle*/
	status = XCATALOG_Open (&(this->ctlg_handle),(XUCHAR *)"BDLM");
	XERR_GO(status == XSTATUS_OK);
	XDEBUG_LOW_REPORT_2(0u ,"Catalog handle ready:0x%x, status:%d\n",this->ctlg_handle,status);
	
	/*Do we need that*/
	status = XCATALOG_FilterSortType (this->ctlg_handle,E_XFILTER_SCHEDULE_EVENTS,E_XSORT_TIME);
	XERR_GO(status == XSTATUS_OK);
	
    /*Initialized the MHC*/
    strcpy((char *)(mhc_api_client_info.app_name),"BDL");
    mhc_api_client_info.listener = BDLM_MHCNfy;
    mhc_status = MHC_API_CLIENT_CreateClient(&mhc_api_client_info,&this->mhc_client_handle);
    XDEBUG_LOW_REPORT_3(0u ,"MHC_API_CLIENT_CreateClient status:0x%x ok:0x%x app:%s\n",mhc_status,MHC_API_STATUS_OK,mhc_api_client_info.app_name);
    XERR_GO(mhc_status == MHC_API_STATUS_OK);
    
    /*Create the semaphore was added for supporting multiple CEs*/
#ifndef SEM_DEBUG
	os_status = X_NDS_OS_CreateSemaphore ( &this->ce_list_sem, 1 );
#else
	os_status = X_NDS_OS_CreateSemaphore ( &this->ce_list_sem, 1, "BDM_sem" );
#endif
    XDEBUG_ASSERT(os_status == X_NDS_OS_STATUS_OK);
    
    /* called in init time by BDLM */
    status = XPVR_BDLMGR_RegisterNfy(BDLM_ContentStatusNfy , BDLM_SessionNfy);
    XERR_GO(status == XSTATUS_OK);
    status = XPVR_BDLMGR_RegisterStatusClbk(BDLM_IsAVContentCompleted, BDLM_GetCERecordingStatus);
    XERR_GO(status == XSTATUS_OK);
    /*Register for job status information*/
    /*status = XPVR_BDLMGR_Register(BDLM_JobStatusNfy ,BDLM_TeNfy );
    XERR_GO_P(status , XSTATUS_OK);*/

#ifdef XTVSER_DAI_BDL_DELIVERY
    diag_log_status = DIAG_LOG_RegisterTraceSegment( (const char*)BDLMGR_NAME, (uint32_t)strlen((const char*)BDLMGR_NAME), NULL, &BDLM_diag_segment_id);

    if (!SYSTEM_STATUS_IS_OK(diag_log_status))
        XDEBUG_LOW_REPORT_0(0u, "DIAG_LOG_RegisterTraceSegment  failed ");
#endif

    
XDEBUG_EXIT_POINT;
    
    return status;
}


PRVFUNC XSTATUS BDLM_CreateCE(_in_ XPROGRAM_ID prog_id,_out_ int *index)
{
    XDEBUG_DEFINE_FUNC(BDLM_CreateCE)
    XSTATUS status = XSTATUS_OK;
    
    *index = 0;
    /*For the first phase we are doing this automatically*/
    BDLM_Dump();
    status = BDLM_AllocateNewCe(index);
    XDEBUG_LOW_REPORT_3(0u ," The new CE index:%d for prog_id:%d, status:%d\n",*index,prog_id,status);
    BDLM_Dump();
    if (status == XSTATUS_OK)
    {
        status = CELOADER_Construct(&(this->ce_list[*index].ce),&this->bdlmtask,this->ctlg_handle,&this->mhc_client_handle,prog_id,BDLM_CeStatusNfy,(void*)(*index));
        XERR_GO(status == XSTATUS_OK);
        BDLM_CreateLockCESlot(*index); /*this will keep the slot until ce destroyed*/
    }
    else
    {
        XDEBUG_ERROR_1(0u ,"No more CE slots! maximum of slots:%d",BDLMGR_MAX_OPEN_CES);
        XDEBUG_ASSERT_ZERO("Out of CE slots!!!");
        status = XSTATUS_ERROR;
    }
    
    XDEBUG_EXIT_POINT;
    
    return status;
}

PRVFUNC void BDLM_CreateLockCESlot(_in_ int index)
{
    XDEBUG_DEFINE_FUNC(BDLM_CreateLockCESlot)
    
    this->ce_list[index].state++;
    XDEBUG_LOW_REPORT_2(0u ," The state:%d of the CE index:%d was changed\n",this->ce_list[index].state,index);
}

PRVFUNC XSTATUS BDLM_LockCESlot(_in_ int index)
{
    XDEBUG_DEFINE_FUNC(BDLM_LockCESlot)
    XSTATUS status = XSTATUS_ERROR;
    int os_status = X_NDS_OS_STATUS_OK;
    
    os_status = X_NDS_OS_RequestSemaphore(this->ce_list_sem);
    XDEBUG_ASSERT(os_status == X_NDS_OS_STATUS_OK);
    if(this->ce_list[index].state > BDLMGR_CE_STATUS_FREE)
    {
        this->ce_list[index].state++;
        status = XSTATUS_OK;
        XDEBUG_LOW_REPORT_2(0u ," The state:%d of the CE index:%d was changed\n",this->ce_list[index].state,index);
    }
    os_status = X_NDS_OS_ReleaseSemaphore(this->ce_list_sem);
    XDEBUG_ASSERT(os_status == X_NDS_OS_STATUS_OK);
    
    return status;
}

PRVFUNC void BDLM_FreeCESlot(_in_ int index)
{
    XDEBUG_DEFINE_FUNC(BDLM_FreeCESlot)
    XSTATUS status = XSTATUS_OK;
    int os_status = X_NDS_OS_STATUS_OK;
    
    os_status = X_NDS_OS_RequestSemaphore(this->ce_list_sem);
    XDEBUG_ASSERT(os_status == X_NDS_OS_STATUS_OK);
    this->ce_list[index].state--;
    os_status = X_NDS_OS_ReleaseSemaphore(this->ce_list_sem);
    XDEBUG_ASSERT(os_status == X_NDS_OS_STATUS_OK);
    
    if(this->ce_list[index].state == BDLMGR_CE_STATUS_FREE)
    {
        BDLM_Dump();
        XDEBUG_LOW_REPORT_1(0u ,"free the slot! index:%d",index);
        status = CELOADER_Destruct(&(this->ce_list[index].ce));
        if(!XDEBUG_CHECK_P( status,XSTATUS_OK ))
            status = XSTATUS_OK;/*nothing we can do if an error occur*/
        XDEBUG_LOW_REPORT_1(0u ,"CE :0x%x was destroyed!",&(this->ce_list[index].ce));
        status = BDLM_DeallocateCe(index);
        BDLM_Dump();
        XERR_GO( status == XSTATUS_OK );
    }
    else
    {
        XDEBUG_LOW_REPORT_2(0u ," The state:%d of the CE index:%d was changed\n",this->ce_list[index].state,index);
    }
    
    XDEBUG_EXIT_POINT;
}

PRVFUNC XSTATUS BDLM_AllocateNewCe(_out_ int *index)
{
    int i;
    
    *index = BDLM_ILLEGAL_CE_INDEX;
    
    for(i=0;i<BDLMGR_MAX_OPEN_CES;i++)
    {
        if(this->ce_list[i].state == BDLMGR_CE_STATUS_FREE)
        {
            if(this->ce_list[i].is_started == XFALSE)
            {
                *index = i;
                this->ce_list[i].is_started = XTRUE;/*flag the slot as used*/
                this->ce_list[i].xpvr_bdl_te_handle = XPVR_BDL_HANDLE_INVALID;
                return XSTATUS_OK;
            }
        }
    }
    
    return XSTATUS_ERROR;
}

PRVFUNC CELOADER* BDLM_GetCe(_in_ XPROGRAM_ID prog_id)
{
    XSTATUS status = XSTATUS_OK;
    int index;
    
    status = BDLM_GetCeIndex(prog_id,&index);
    if(status == XSTATUS_OK)
        return &(this->ce_list[index].ce);
    
    return XNULL;
}

PRVFUNC XSTATUS BDLM_GetCeIndex(_in_ XPROGRAM_ID prog_id, _out_ int* index)
{
    XDEBUG_DEFINE_FUNC(BDLM_GetCeIndex)
    int i;
    
    XDEBUG_LOW_REPORT_1(0u ,"prog_id:%d\n", prog_id);
    for(i=0;i<BDLMGR_MAX_OPEN_CES;i++)
    {
        if(this->ce_list[i].state > BDLMGR_CE_STATUS_FREE)
        {
            if( CELOADER_IsRelated(&(this->ce_list[i].ce),prog_id) == XTRUE )
            {
                *index = i;
                return XSTATUS_OK;
            }
        }
    }
    
    return XSTATUS_ERROR;
}

/*Free the CE slot.
  The CE must be released*/
PRVFUNC XSTATUS BDLM_DeallocateCe(_in_ int index)
{
    if(this->ce_list[index].state == BDLMGR_CE_STATUS_FREE)
    {
        this->ce_list[index].xpvr_bdl_te_handle = XPVR_BDL_HANDLE_INVALID;
        this->ce_list[index].is_started = XFALSE;
        return XSTATUS_OK;
    }
    
    return XSTATUS_ERROR;
}

PRVFUNC XSTATUS BDLM_HandleNewXconn(_in_ XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC(BDLM_HandleNewXconn)
    int i;
    XSTATUS status = XSTATUS_OK;
    
    for(i=0;i<BDLMGR_MAX_OPEN_CES;i++)
    {
        if(this->ce_list[i].state > BDLMGR_CE_STATUS_FREE)
        {
            if( CELOADER_GetXconn(&(this->ce_list[i].ce)) == xconn )
            {
                /*Notify the CE*/
                status = CELOADER_ApplicationFound(&(this->ce_list[i].ce));
                if(!XDEBUG_CHECK_P( status,XSTATUS_OK ))
                    status = XSTATUS_OK;/*nothing we can do if an error occur*/
                
            }
        }
    }
    
    return XSTATUS_OK;
}

PRVFUNC XSTATUS BDLM_HandleLostXconn(_in_ XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC(BDLM_HandleLostXconn)
    int i;
    XSTATUS status = XSTATUS_OK;
    
    for(i=0;i<BDLMGR_MAX_OPEN_CES;i++)
    {
        if(this->ce_list[i].state > BDLMGR_CE_STATUS_FREE)
        {
            if( CELOADER_GetXconn(&(this->ce_list[i].ce)) == xconn )
            {
                status = CELOADER_Suspend(&(this->ce_list[i].ce));
                if(!XDEBUG_CHECK_P( status,XSTATUS_OK ))
                    status = XSTATUS_OK;/*nothing we can do if an error occur*/
            }
        }
    }
    
    return XSTATUS_OK;
}

PRVFUNC XBOOL BDLM_ProcessMessage( _in_ BDLM_XMSG  *msg, _in_ void* prv_data)
{
    XDEBUG_DEFINE_FUNC(BDLM_ProcessMessage)
    /*BDLMGR *this=(BDLMGR*)prv_data;*/
    XSTATUS status = XSTATUS_OK;
    int index;
    CELOADER *ce = XNULL;
    XCONNECTION xconn = XCONNECTION_INVALID;

    switch(msg->XTYPE)
    {
        case E_BDLMGR_EVENT_NFY_JOB_SESSION_PREPARE:
            status = BDLM_CreateCE((XPROGRAM_ID)(msg->info.l[0]),&index);
            XERR_GO(status == XSTATUS_OK); 
            break;
            
        case E_BDLMGR_EVENT_NFY_JOB_SESSION_OPEN:
            /*Get the relevant CE*/
            status = BDLM_GetCeIndex((XPROGRAM_ID)(msg->info.l[0]),&index);
            /*Set the te handle*/
            this->ce_list[index].xpvr_bdl_te_handle = (XPVR_BDL_HANDLE)(msg->info.l[1]);
            XDEBUG_LOW_REPORT_2(0u ,"prog_id:%d, te handle:%d\n",(XPROGRAM_ID)(msg->info.l[0]),(XPVR_BDL_HANDLE)(msg->info.l[1]));
            XERR_AB(status == XSTATUS_OK);
            /*Take out the XCONNECTION*/
            memcpy((void*)(&(xconn)),(void*)(msg->ext_info),sizeof(xconn));
            /*Update the CE XCONNECTION*/
            status = CELOADER_SetXconn(&(this->ce_list[index].ce),xconn);
            XERR_AB(status == XSTATUS_OK);
            /*Start the loading*/
            status = CELOADER_Start(&(this->ce_list[index].ce));
            if(!XDEBUG_CHECK_P( status,XSTATUS_OK ))
                status = XSTATUS_OK;/*nothing we can do if an error occur*/
                    break;
            
        case E_BDLMGR_EVENT_NFY_JOB_SESSION_CLOSE:
            ce = BDLM_GetCe((XPROGRAM_ID)(msg->info.l[0]));
            XERR_GO(ce != XNULL); /*we are not doing an assert as the CE can be release earlier*/
            status = CELOADER_Abort(ce);
            XERR_GO(status==XSTATUS_OK);
            break;
            
        case E_BDLMGR_EVENT_NFY_JOB_SESSION_SUSPEND:
            ce = BDLM_GetCe((XPROGRAM_ID)(msg->info.l[0]));
            XERR_GO(ce != XNULL); /*we are not doing an assert as the CE can be release earlier*/
            status = CELOADER_Suspend(ce);
            XERR_GO(status==XSTATUS_OK);
            break;

        case E_BDLMGR_EVENT_NFY_JOB_SESSION_RESUME:
            ce = BDLM_GetCe((XPROGRAM_ID)(msg->info.l[0]));
            XERR_GO(ce != XNULL); /*we are not doing an assert as the CE can be release earlier*/
            status = CELOADER_Resume(ce);
            XERR_GO(status==XSTATUS_OK);
            break;

        case E_BDLMGR_EVENT_NFY_CONTENT_STARTING:
            ce = BDLM_GetCe((XPROGRAM_ID)(msg->info.l[0]));
            XERR_AB(ce != XNULL);
            status = CELOADER_StatusUpdate(ce,BDLMGR_CE_STATUS_CONTENT_REQUESTED,XTRUE);
            XERR_GO(status==XSTATUS_OK);
            break;
            
        case E_BDLMGR_EVENT_NFY_CONTENT_STOPPED:
            ce = BDLM_GetCe((XPROGRAM_ID)(msg->info.l[0]));
            XERR_AB(ce != XNULL);
            switch( (CHUNKSTAT_CHUNK_STATE)(msg->info.l[1]))
            {
                case E_CHUNKSTAT_STATE_RECORDED_COMPLETE:
                    status = CELOADER_StatusUpdate(ce,BDLMGR_CE_STATUS_CONTENT_ACQUIRED,XTRUE);
                    XERR_GO(status==XSTATUS_OK);
                    status = CELOADER_UpdateContentStatus(ce,LDR_STATUS_LOADED);
                    XERR_GO(status==XSTATUS_OK);
                    break;
                case E_CHUNKSTAT_STATE_NOT_RECORDED:
                    status = CELOADER_StatusUpdate(ce,BDLMGR_CE_STATUS_CONTENT_SUSPENDED,XTRUE);
                    XERR_GO(status==XSTATUS_OK);
                    status = CELOADER_UpdateContentStatus(ce,LDR_STATUS_LOADING_ABORTED);
                    XERR_GO(status==XSTATUS_OK);
                    break;
                case E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE:
                    status = CELOADER_StatusUpdate(ce,BDLMGR_CE_STATUS_CONTENT_PARTIAL,XTRUE);
                    XERR_GO(status==XSTATUS_OK);
                    status = CELOADER_UpdateContentStatus(ce,LDR_STATUS_LOADING_ABORTED);
                    XERR_GO(status==XSTATUS_OK);
                    break;
                case E_CHUNKSTAT_STATE_FAILED:
                    status = CELOADER_StatusUpdate(ce,BDLMGR_CE_STATUS_CONTENT_FAILED,XTRUE);
                    XERR_GO(status==XSTATUS_OK);
                    status = CELOADER_UpdateContentStatus(ce,LDR_STATUS_LOADING_ABORTED);
                    XERR_GO(status==XSTATUS_OK);
                    break;
                default:
                    XDEBUG_ERROR_2(0u ,"UNKNOWN CHUNKSTAT prog_id:%d, chunk_state:%d\n",msg->info.l[0],msg->info.l[1]);
                    /*XDEBUG_ASSERT_ZERO("UNKNOWN CHUNKSTAT !!!");*//*TODO: remove the comment when XPVR will fix this*/
            }
            break;
            
        case E_BDLMGR_EVENT_NFY_CONTENT_COMPLETED:
            ce = BDLM_GetCe((XPROGRAM_ID)(msg->info.l[0]));
            XERR_AB(ce != XNULL);
            switch( (CHUNKSTAT_CHUNK_STATE)(msg->info.l[1]))
            {
                case E_CHUNKSTAT_STATE_RECORDED_COMPLETE:
                    status = CELOADER_StatusUpdate(ce,BDLMGR_CE_STATUS_CONTENT_ACQUIRED,XTRUE);
                    XERR_GO(status==XSTATUS_OK);
                    status = CELOADER_UpdateContentStatus(ce,LDR_STATUS_LOADED);
                    XERR_GO(status==XSTATUS_OK);
                    break;
                case E_CHUNKSTAT_STATE_NOT_RECORDED:
                    status = CELOADER_StatusUpdate(ce,BDLMGR_CE_STATUS_CONTENT_SUSPENDED,XTRUE);
                    XERR_GO(status==XSTATUS_OK);
                    status = CELOADER_UpdateContentStatus(ce,LDR_STATUS_LOADING_ABORTED);
                    XERR_GO(status==XSTATUS_OK);
                    break;
                case E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE:
                    status = CELOADER_StatusUpdate(ce,BDLMGR_CE_STATUS_CONTENT_PARTIAL,XTRUE);
                    XERR_GO(status==XSTATUS_OK);
                    status = CELOADER_UpdateContentStatus(ce,LDR_STATUS_LOADING_ABORTED);
                    XERR_GO(status==XSTATUS_OK);
                    break;
                case E_CHUNKSTAT_STATE_FAILED:
                    status = CELOADER_StatusUpdate(ce,BDLMGR_CE_STATUS_CONTENT_FAILED,XTRUE);
                    XERR_GO(status==XSTATUS_OK);
                    status = CELOADER_UpdateContentStatus(ce,LDR_STATUS_LOADING_ABORTED);
                    XERR_GO(status==XSTATUS_OK);
                    break;
                default:
                    XDEBUG_ERROR_2(0u ,"UNKNOWN CHUNKSTAT prog_id:%d, chunk_state:%d\n",msg->info.l[0],msg->info.l[1]);
                    XDEBUG_ASSERT_ZERO("UNKNOWN CHUNKSTAT !!!");
            }
            break;
            
        case E_BDLMGR_EVENT_NFY_MHC_APPLICATION_FOUND:
            /*Notify the CE that the application has found in the root container*/
            status = BDLM_HandleNewXconn((XCONNECTION)msg->info.l[0]);
                XERR_GO(status==XSTATUS_OK);
            BDLM_Dump();
            break;
                
        case E_BDLMGR_EVENT_NFY_MHC_APPLICATION_NOT_FOUND:
            status = BDLM_HandleLostXconn((XCONNECTION)msg->info.l[0]);
                XERR_GO(status==XSTATUS_OK);
            break;
#if 0    
         case E_BDLM_EVENT_CONNECTION_IS_CLOSED:
            if(this->is_ce_initialized == XTRUE)
            {
                if( CELOADER_IsRelated(&(this->celoader),(XPROGRAM_ID)(msg->info.l[0])) )
                {
                    /*The CE should be closed here*/
                    CELOADER_ConnectionIsClosed(&(this->celoader));
                    
                    CELOADER_Destruct(&this->celoader);
                    this->is_ce_initialized = XFALSE; /*TODO:remove in multiple CEs*/
                    XDEBUG_LOW_REPORT_1(0u ,"Connection is closed for prog_id:%u\n",(XPROGRAM_ID)(msg->info.l[0]));
                }
                else
                {
                    XDEBUG_WARNING_2(0u ,"Connection is closed for prog_id:%u, not for current CE = prog_id:%u\n",(XPROGRAM_ID)(msg->info.l[0]),this->celoader.ce_info.programID);
                }
            }
            else
            {
                XDEBUG_WARNING_0(0u, "End of TE message without start recording!");
            }
            break;
#endif/*0*/
        default:
            XDEBUG_ASSERT_ZERO("UNKNOWN MESSAGE !!!");
            break;
    }
    
XDEBUG_EXIT_POINT;

    return XTRUE;
}

PRVFUNC XBOOL BDLM_FlushProcess( _in_ BDLM_XMSG  *msg, _in_ void* prv_data)
{
  XDEBUG_DEFINE_FUNC(BDLM_FlushProcess)
  XUSHORT chunk_id=0;
  XUSHORT chunk_handle=0;
  CHUNKSTAT_STATUS status = CHUNKSTAT_STATUS_OK;

  XDEBUG_LOW_REPORT_0(0u ,"Chunk Flsuh Called\n");
  switch(msg->type)
  	{
  		case BDLM_CHUNKFLUSH :
		  	 chunk_id = (msg->info.l[0]& 0xffff);
			 chunk_handle = (msg->info.l[0]>>16)& 0xffff;
		  	 XDEBUG_LOW_REPORT_2(0u ," BDLM_CHUNKFLUSH Chunkid: %d Handle:%d\n",chunk_id,chunk_handle);
		     status = CHUNKSTAT_FlushChunk(chunk_handle,chunk_id);
			 if(status != CHUNKSTAT_STATUS_OK)
			 {
			  XDEBUG_LOW_REPORT_0(0u ,"Chunk flush error if last chunk then flushed on context close \n");	
			 }
		break;	
		default:
		  XDEBUG_LOW_REPORT_0(0u ," Invalid Msg Type \n");	
		break;	
  	}
		

  return(XTRUE);
  
}

PRVFUNC void BDLM_MHCNfyClient (uint32_t user_data,
					MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload)
{
    XDEBUG_DEFINE_FUNC(BDLM_MHCNfyClient)
    
    BDLM_XMSG msg;
    MHC_API_APPLICATION_INFO mhc_application_info;
    
    if(handle == this->mhc_client_handle)
    {
        switch(event)
        {
            case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
                XDEBUG_LOW_REPORT_0(0u ,"Application was found in carousel\n");
                /*copy the application payload*/
                memcpy(&mhc_application_info,payload,sizeof(MHC_API_APPLICATION_INFO));
                /*send the message*/
                msg.XTYPE = E_BDLMGR_EVENT_NFY_MHC_APPLICATION_FOUND;
                msg.info.l[0] = (XLONG) mhc_application_info.media_connection;
                BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);
                break;
                
            case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
                XDEBUG_LOW_REPORT_0(0u ,"Application was not found in carousel\n");
                /*copy the application payload*/
                memcpy(&mhc_application_info,payload,sizeof(MHC_API_APPLICATION_INFO));
                /*send the message*/
                msg.XTYPE = E_BDLMGR_EVENT_NFY_MHC_APPLICATION_NOT_FOUND;
                msg.info.l[0] = (XLONG) mhc_application_info.media_connection;
                BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);
                break;
                
            default:
                break;        
        }
    }
}


/*Notification handling*/
/*===========================================================================*/
PRVFUNC void BDLM_MHCNfy (uint32_t user_data,
                    MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload )
{
    XDEBUG_DEFINE_FUNC(BDLM_MHCNfy)
    int i;
    
    XDEBUG_LOW_REPORT_2(0u ,"MHC notification type:%d, event:%d\n",handle_type,event);
    if(handle_type == MHC_API_HANDLE_TYPE_CLIENT)
        BDLM_MHCNfyClient(user_data, handle_type,handle,event,payload);
        /*TODO: add here array for CEs in the future in order to support multiple CEs*/
    else 
    {
        for(i=0;i<BDLMGR_MAX_OPEN_CES;i++)
        {
            if( BDLM_LockCESlot(i) == XSTATUS_OK ) 
            {
                CELOADER_MHCNotifyHandle(&(this->ce_list[i].ce),handle_type,handle,event,payload );
                BDLM_FreeCESlot(i);
            }
        }
    }
}

#if 0
PRVFUNC void BDLM_TeNfy(_in_ XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC(BDLM_TeNfy)
    BDLM_XMSG msg;
    
    XDEBUG_LOW_REPORT_0(0u ,"Connection for the current CE is closed.\n");
    msg.XTYPE = E_BDLM_EVENT_CONNECTION_IS_CLOSED;
    msg.info.l[0] = (XLONG) prog_id; /*we assume that the program id is always positive and <0x7fffffff*/
    BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);
}
#endif /*0*/


/*Internal callback from the CE object*/
PRVFUNC void BDLM_CeStatusNfy(_in_ CELOADER_EVENT_NFY ce_event_nfy, void* prv_data)
{
    XDEBUG_DEFINE_FUNC(BDLM_CeStatusNfy)
    
    XSTATUS status = XSTATUS_OK;
    XPROGRAM_ID program_id = XPROGRAM_ID_ILLEGAL;
    CHUNKSTAT_CHUNK_STATE chunk_status = E_CHUNKSTAT_STATE_UNDEFINED;
    int index =(int)prv_data;
    BDLM_XMSG msg;
    XUSHORT system_id = 0;
    
    switch(ce_event_nfy)
    {
        case E_CELOADER_EVENT_NFY_LOADING_ENDED:
            XDEBUG_LOW_REPORT_0(0u ,"E_CELOADER_EVENT_NFY_LOADING_ENDED\n");
            status = CELOADER_GetProgramId(&(this->ce_list[index].ce),&program_id);
            XERR_GO( status == XSTATUS_OK );
			            /*Check if session was opened if not no need to send anything*/
            if(this->ce_list[index].xpvr_bdl_te_handle != XPVR_BDL_HANDLE_INVALID)
            {
            XDEBUG_LOW_REPORT_3(0u ,"Call XPVR XPVR_BDLMGR_SESSION_STATUS_CLOSED CE:0x%x, xpvr_handle:0x%x, prog_id:%d",&(this->ce_list[index].ce),this->ce_list[index].xpvr_bdl_te_handle,program_id);
            status = XPVR_BDLMGR_ChangeSessionStatus(this->ce_list[index].xpvr_bdl_te_handle,program_id,XPVR_BDLMGR_SESSION_STATUS_CLOSED);
            XERR_GO( status == XSTATUS_OK );
            /*Delete all left instances for this asset*/
            status = CELOADER_ClearAssetCopies(&(this->ce_list[index].ce));
            XDEBUG_LOW_REPORT_1(0u ,"Start importing CE:0x%x!",&(this->ce_list[index].ce));
            status = CELOADER_Import(&(this->ce_list[index].ce));
            XERR_GO( status == XSTATUS_OK );
            CELOADER_SetFECM(&(this->ce_list[index].ce));   
            	}
			else
			{
				CELOADER_Close(&(this->ce_list[index].ce));
			}
            break;
            
        case E_CELOADER_EVENT_NFY_LOADING_STOPPED:
            XDEBUG_LOW_REPORT_0(0u ,"E_CELOADER_EVENT_NFY_LOADING_STOPPED\n");
            status = CELOADER_GetProgramId(&(this->ce_list[index].ce),&program_id);
            XERR_GO( status == XSTATUS_OK );
            /*Check if session was opened if not no need to send anything*/
            if(this->ce_list[index].xpvr_bdl_te_handle != XPVR_BDL_HANDLE_INVALID)
            {
                XDEBUG_LOW_REPORT_3(0u ,"Call XPVR XPVR_BDLMGR_SESSION_STATUS_CLOSED CE:0x%x, xpvr_handle:0x%x, prog_id:%d",&(this->ce_list[index].ce),this->ce_list[index].xpvr_bdl_te_handle,program_id);
                status = XPVR_BDLMGR_ChangeSessionStatus(this->ce_list[index].xpvr_bdl_te_handle,program_id,XPVR_BDLMGR_SESSION_STATUS_CLOSED);
                XERR_GO( status == XSTATUS_OK );
                XDEBUG_LOW_REPORT_3(0u ,"Call XPVR XPVR_BDLMGR_SESSION_STATUS_ENDED CE:0x%x, xpvr_handle:0x%x, prog_id:%d",&(this->ce_list[index].ce),this->ce_list[index].xpvr_bdl_te_handle,program_id);
                status = XPVR_BDLMGR_ChangeSessionStatus(this->ce_list[index].xpvr_bdl_te_handle,program_id,XPVR_BDLMGR_SESSION_STATUS_ENDED);
                XERR_GO( status == XSTATUS_OK );
            }
            CELOADER_Close(&(this->ce_list[index].ce));
            break;
            
        case E_CELOADER_EVENT_NFY_LOADING_SUSPENDED:
            XDEBUG_LOW_REPORT_0(0u ,"E_CELOADER_EVENT_NFY_LOADING_SUSPENDED\n");
            status = CELOADER_GetProgramId(&(this->ce_list[index].ce),&program_id);
            XERR_GO( status == XSTATUS_OK );
            XDEBUG_LOW_REPORT_3(0u ,"Call XPVR XPVR_BDLMGR_SESSION_STATUS_CLOSED CE:0x%x, xpvr_handle:0x%x, prog_id:%d",&(this->ce_list[index].ce),this->ce_list[index].xpvr_bdl_te_handle,program_id);
            status = XPVR_BDLMGR_ChangeSessionStatus(this->ce_list[index].xpvr_bdl_te_handle,program_id,XPVR_BDLMGR_SESSION_STATUS_CLOSED);
            XERR_GO( status == XSTATUS_OK );
            status = CELOADER_StartPP(&(this->ce_list[index].ce));
            XERR_GO( status == XSTATUS_OK );
            break;

        case E_CELOADER_EVENT_NFY_PP_SUCCEED:
            XDEBUG_LOW_REPORT_0(0u ,"E_CELOADER_EVENT_NFY_PP_SUCCEED\n");
            XDEBUG_LOW_REPORT_1(0u ,"Start importing CE:0x%x!",&(this->ce_list[index].ce));
            status = CELOADER_Import(&(this->ce_list[index].ce));
            XERR_GO( status == XSTATUS_OK );
	        CELOADER_SetFECM(&(this->ce_list[index].ce));
            break;

        case E_CELOADER_EVENT_NFY_PP_FAILED:
            XDEBUG_LOW_REPORT_0(0u ,"E_CELOADER_EVENT_NFY_PP_FAILED\n");
            status = CELOADER_GetProgramId(&(this->ce_list[index].ce),&program_id);
            XERR_GO( status == XSTATUS_OK );
            XDEBUG_LOW_REPORT_3(0u ,"Call XPVR XPVR_BDLMGR_SESSION_STATUS_ENDED CE:0x%x, xpvr_handle:0x%x, prog_id:%d",&(this->ce_list[index].ce),this->ce_list[index].xpvr_bdl_te_handle,program_id);
            status = XPVR_BDLMGR_ChangeSessionStatus(this->ce_list[index].xpvr_bdl_te_handle,program_id,XPVR_BDLMGR_SESSION_STATUS_ENDED);
            XERR_GO( status == XSTATUS_OK );
            CELOADER_Close(&(this->ce_list[index].ce));
            break;
            
        case E_CELOADER_EVENT_NFY_CONTENT_STATUS_UPDATED:
            status = CELOADER_GetProgramId(&(this->ce_list[index].ce),&program_id);
            XERR_GO( status == XSTATUS_OK );
            status = CELOADER_GetChunkStatus(&(this->ce_list[index].ce),&chunk_status);
            XERR_GO( status == XSTATUS_OK );
            msg.XTYPE = E_BDLMGR_EVENT_NFY_CONTENT_COMPLETED;
            msg.info.l[0] = (XLONG) program_id; /*we assume that the program id is always positive and <0x7fffffff*/
            msg.info.l[1] = (XLONG) chunk_status;
            BDLM_ProcessMessage( &msg, (void*)this);
            break;
            
        case E_CELOADER_EVENT_NFY_IMPORT_FAIL:
            XDEBUG_LOW_REPORT_0(0u ,"E_CELOADER_EVENT_NFY_IMPORT_FAIL\n");
            status = CELOADER_GetProgramId(&(this->ce_list[index].ce),&program_id);
            XERR_GO( status == XSTATUS_OK );
            XDEBUG_LOW_REPORT_3(0u ,"Call XPVR XPVR_BDLMGR_SESSION_STATUS_ENDED CE:0x%x, xpvr_handle:0x%x, prog_id:%d",&(this->ce_list[index].ce),this->ce_list[index].xpvr_bdl_te_handle,program_id);
            status = XPVR_BDLMGR_ChangeSessionStatus(this->ce_list[index].xpvr_bdl_te_handle,program_id,XPVR_BDLMGR_SESSION_STATUS_ENDED);
            XERR_GO( status == XSTATUS_OK );
            CELOADER_Close(&(this->ce_list[index].ce));
            break;
        
        case E_CELOADER_EVENT_NFY_IMPORT_DONE:
            XDEBUG_LOW_REPORT_0(0u ,"E_CELOADER_EVENT_NFY_IMPORT_DONE\n");
            status = CELOADER_GetProgramId(&(this->ce_list[index].ce),&program_id);
            XERR_GO( status == XSTATUS_OK );
            XDEBUG_LOW_REPORT_3(0u ,"Call XPVR XPVR_BDLMGR_SESSION_STATUS_ENDED CE:0x%x, xpvr_handle:0x%x, prog_id:%d",&(this->ce_list[index].ce),this->ce_list[index].xpvr_bdl_te_handle,program_id);
            status = XPVR_BDLMGR_ChangeSessionStatus(this->ce_list[index].xpvr_bdl_te_handle,program_id,XPVR_BDLMGR_SESSION_STATUS_ENDED);
            XERR_GO( status == XSTATUS_OK );
            CELOADER_Close(&(this->ce_list[index].ce));
            break;
            
        case E_CELOADER_EVENT_NFY_CLOSED:
            XDEBUG_LOW_REPORT_0(0u ,"E_CELOADER_EVENT_NFY_CLOSED\n");
            BDLM_FreeCESlot(index);
            break;
            
        default:
            XDEBUG_ASSERT_ZERO("UNKNOWN XPVR NOTIFICATION!!!");
    }
    
    XDEBUG_EXIT_POINT;
   
}

/* callback function for notifying BDLM about change in A/V content aquisition status */
PRVFUNC void BDLM_ContentStatusNfy(_in_ XPVR_BDLMGR_CE_CONTENT_PARAMS *params)
{
    XDEBUG_DEFINE_FUNC(BDLM_ContentStatusNfy)
#ifdef XTVSER_DAI_BDL_DELIVERY
    DIAG_DECLARE_FUNCTION("BDLM_ContentStatusNfy");
#endif

    BDLM_XMSG msg;
    
    switch(params->type)
    {
        case XPVR_BDL_CE_AV_CONTENT_STATUS_STARTING:
            msg.XTYPE = E_BDLMGR_EVENT_NFY_CONTENT_STARTING;
            msg.info.l[0] = (XLONG) params->programID; /*we assume that the program id is always positive and <0x7fffffff*/
            XDEBUG_LOW_REPORT_1(0u ,"XPVR_BDLMGR_AV_CONTENT_CE_STARTING prog_id:%d\n",msg.info.l[0]);

#ifdef XTVSER_DAI_BDL_DELIVERY
            DIAG_PMON_RECORD_STATE(BDLM_diag_segment_id, params->programID,"ce-avstatus-starting");
#endif
            BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);
            break;
            
        case XPVR_BDL_CE_AV_CONTENT_STATUS_STARTED:
            XDEBUG_LOW_REPORT_1(0u ,"XPVR_BDLMGR_AV_CONTENT_CE_STARTED prog_id:%d\n",(XLONG) params->programID);
#ifdef XTVSER_DAI_BDL_DELIVERY
            DIAG_PMON_RECORD_STATE(BDLM_diag_segment_id, params->programID,"ce-avstatus-started") ;
#endif
            /*msg.XTYPE = E_BDLMGR_EVENT_NFY_JOB_SESSION_OPEN;
            msg.info.l[0] = (XLONG) params->programID; *//*we assume that the program id is always positive and <0x7fffffff*/
            /*BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);*/
            break;
        
        case XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPING:
            XDEBUG_LOW_REPORT_1(0u ,"XPVR_BDLMGR_AV_CONTENT_CE_STOPPING prog_id:%d\n",(XLONG) params->programID);
#ifdef XTVSER_DAI_BDL_DELIVERY
            DIAG_PMON_RECORD_STATE(BDLM_diag_segment_id, params->programID,"ce-avstatus-stopping") ;
#endif
            /*msg.XTYPE = E_BDLMGR_EVENT_NFY_JOB_SESSION_CLOSE;
            msg.info.l[0] = (XLONG) params->programID; *//*we assume that the program id is always positive and <0x7fffffff*/
            /*BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);*/
            break;
            
        case XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED:
        case XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR:
            msg.XTYPE = E_BDLMGR_EVENT_NFY_CONTENT_STOPPED;
            msg.info.l[0] = (XLONG) params->programID; /*we assume that the program id is always positive and <0x7fffffff*/
            msg.info.l[1] = (XLONG) params->chunk_state;/*we assume that the chunk_state is always positive and <0x7fffffff*/
            XDEBUG_LOW_REPORT_2(0u ,"XPVR_BDLMGR_AV_CONTENT_CE_STOPPED prog_id:%d, chunk_state:%d\n",msg.info.l[0],msg.info.l[1]);
#ifdef XTVSER_DAI_BDL_DELIVERY
            DIAG_PMON_RECORD_STATE(BDLM_diag_segment_id, params->programID,"ce-avstatus-stopped-or-error") ;
#endif
            BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);
            break;
            
        case XPVR_BDL_CE_AV_CONTENT_STATUS_COMPLETED:
            msg.XTYPE = E_BDLMGR_EVENT_NFY_CONTENT_COMPLETED;
            msg.info.l[0] = (XLONG) params->programID; /*we assume that the program id is always positive and <0x7fffffff*/
            msg.info.l[1] = (XLONG) params->chunk_state;/*we assume that the chunk_state is always positive and <0x7fffffff*/
            XDEBUG_LOW_REPORT_2(0u ,"XPVR_BDLMGR_AV_CONTENT_CE_COMPLETED prog_id:%d, chunk_state:%d\n",msg.info.l[0],msg.info.l[1]);
#ifdef XTVSER_DAI_BDL_DELIVERY
            DIAG_PMON_RECORD_STATE(BDLM_diag_segment_id, params->programID,"ce-avstatus-completed") ;
#endif
            BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);
            break;
        
        default:
            XDEBUG_ASSERT_ZERO("UNKNOWN XPVR NOTIFICATION!!!");
    }
    
    /*XDEBUG_EXIT_POINT;*/
}		
	   
/* callback function for managing sessions to BDLM */
PRVFUNC void BDLM_SessionNfy(_in_ XPVR_BDLMGR_SESSION_PARAMS *params)
{
    XDEBUG_DEFINE_FUNC(BDLM_SessionNfy)
    
    BDLM_XMSG msg;
    
    switch(params->session_action)
    {
        case XPVR_BDLMGR_SESSION_ACTION_PREPARE:
            msg.XTYPE = E_BDLMGR_EVENT_NFY_JOB_SESSION_PREPARE;
            msg.info.l[0] = (XLONG) params->program_id; /*we assume that the program id is always positive and <0x7fffffff*/
            XDEBUG_LOW_REPORT_1(0u ,"XPVR_BDLMGR_SESSION_ACTION_PREPARE prog_id:%d\n",params->program_id);
            BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);
            break;
            
        case XPVR_BDLMGR_SESSION_ACTION_OPEN:
            msg.XTYPE = E_BDLMGR_EVENT_NFY_JOB_SESSION_OPEN;
            msg.info.l[0] = (XLONG) params->program_id; /*we assume that the program id is always positive and <0x7fffffff*/
            msg.info.l[1] = (XLONG)params->xpvr_bdl_te_handle;/*we assume that the xpvr_bdl_te_handle is always positive and <0x7fffffff*/
            memcpy((void*)(msg.ext_info),(void*)(&(params->xconn)),sizeof(params->xconn));
            XDEBUG_LOW_REPORT_3(0u ,"XPVR_BDLMGR_SESSION_ACTION_OPEN prog_id:%d, te_handle:%d, xconnection:0x%x\n",params->program_id,params->xpvr_bdl_te_handle,params->xconn);
            BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);
            break;
        
        case XPVR_BDLMGR_SESSION_ACTION_CLOSE:
        case XPVR_BDLMGR_SESSION_ACTION_FAIL:
            msg.XTYPE = E_BDLMGR_EVENT_NFY_JOB_SESSION_CLOSE;
            msg.info.l[0] = (XLONG) params->program_id; /*we assume that the program id is always positive and <0x7fffffff*/
            XDEBUG_LOW_REPORT_1(0u ,"XPVR_BDLMGR_SESSION_ACTION_CLOSE prog_id:%d\n",params->program_id);
            BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);
            break;

        case XPVR_BDLMGR_SESSION_ACTION_SUSPEND:
            msg.XTYPE = E_BDLMGR_EVENT_NFY_JOB_SESSION_SUSPEND;
            msg.info.l[0] = (XLONG) params->program_id; /*we assume that the program id is always positive and <0x7fffffff*/
            XDEBUG_LOW_REPORT_1(0u ,"XPVR_BDLMGR_SESSION_ACTION_SUSPEND prog_id:%d\n",params->program_id);
            /*BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);*/
            break;

        case XPVR_BDLMGR_SESSION_ACTION_RESUME:
            msg.XTYPE = E_BDLMGR_EVENT_NFY_JOB_SESSION_RESUME;
            msg.info.l[0] = (XLONG) params->program_id; /*we assume that the program id is always positive and <0x7fffffff*/
            XDEBUG_LOW_REPORT_1(0u ,"XPVR_BDLMGR_SESSION_ACTION_RESUME prog_id:%d\n",params->program_id);
            /*BDLMTASK_SendMessage(&this->bdlmtask,this->task_handle,&msg);*/
            break;
            
        default:
            XDEBUG_ASSERT_ZERO("UNKNOWN XPVR NOTIFICATION!!!");
     }
}	

/* callback function to request BDLM about A/V content status in catalog */
PRVFUNC void BDLM_IsAVContentCompleted(_in_ XPROGRAM_ID prog_id, _out_ XBOOL *is_completed)
{
    XDEBUG_DEFINE_FUNC(BDLM_IsAVContentCompleted)
    BDLMGR_CE_STATUS current_status;
    XSTATUS status = XSTATUS_OK;
    
    *is_completed = XFALSE;
    status = BDM_GetStatus(this->ctlg_handle,prog_id,&current_status);
    XERR_AB(status == XSTATUS_OK);
    if(current_status & BDLMGR_CE_STATUS_CONTENT_ACQUIRED)
       *is_completed = XTRUE;
    XDEBUG_LOW_REPORT_1(0u ,"AV is_completed:%d\n",*is_completed);

    XDEBUG_EXIT_POINT;
}	

/* callback function to request BDLM about final CE content status */
PRVFUNC void BDLM_GetCERecordingStatus(_in_ XPROGRAM_ID prog_id, _out_ XPVR_BDLMGR_CE_RECORDING_STATUS *ce_rec_status)
{
    XDEBUG_DEFINE_FUNC(BDLM_GetCERecordingStatus)
    BDLMGR_CE_STATUS current_status;
    XSTATUS status = XSTATUS_OK;
    
    status = BDM_GetStatus(this->ctlg_handle,prog_id,&current_status);
    XERR_AB(status == XSTATUS_OK);
    
    if(current_status & BDLMGR_CE_STATUS_CONTENT_ACQUIRED)
    {
        if( (~current_status & BDLMGR_CE_STATUS_INDEX_ACQUIRED) ||
            ( (current_status & BDLMGR_CE_STATUS_CA_REQUESTED)&&(~current_status & BDLMGR_CE_STATUS_CA_ACQUIRED) ) )
        {
                *ce_rec_status = XPVR_BDLMGR_CE_RECORDING_STATUS_SUSPENDED;
        }
        else if(current_status & BDLMGR_CE_STATUS_IMPORT_SUCCEED)
        {
            *ce_rec_status = XPVR_BDLMGR_CE_RECORDING_STATUS_SUCCESSFUL;
        }
        else
        {
            *ce_rec_status = XPVR_BDLMGR_CE_RECORDING_STATUS_FAILED;
        }
    }
    else /*if content not acquired*/
    {
        if/*( (current_status & BDLMGR_CE_STATUS_CONTENT_PARTIAL)||
            */(current_status & BDLMGR_CE_STATUS_CONTENT_SUSPENDED)/* )*/
            *ce_rec_status = XPVR_BDLMGR_CE_RECORDING_STATUS_SUSPENDED;
        else   
            *ce_rec_status = XPVR_BDLMGR_CE_RECORDING_STATUS_FAILED;
    }
    XDEBUG_LOW_REPORT_2(0u ,"Current CE status:0x%x, -> recording status:0x%x",current_status,*ce_rec_status);
    
    XDEBUG_EXIT_POINT;
}	

/*=================================================================================*/
/*                                  Utilities                                      */
/*=================================================================================*/
/**/
PKGFUNC XSTATUS BDM_RetrieveCEInfo(_in_ XCATHANDLE ctlg_handle,_in_ XPROGRAM_ID prog_id,_out_ CE_INFO *ce_info)
{
    XDEBUG_DEFINE_FUNC(BDM_RetrieveCEInfo)
    XSTATUS status = XSTATUS_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XUSHORT expected_size_low = 0;
    #ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    XUCHAR temp_filepath[XFILE_NAME_MAX_LEN] = {0};
    XUCHAR driveletter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH + 1] = "";
    XUCHAR full_directory_name[XFILE_FULL_PATH_NAME_MAX_LEN] = "";
    XDEVMAN_LOGICAL_DEVICE_HANDLE   hLDevice = XDEVMAN_ILLEGAL_HANDLE;
    XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
    #endif
    
    memset((void*)ce_info->filepath,0,sizeof(ce_info->filepath));
	ce_info->expected_size_kb = 0;
	ce_info->expected_size_low = 0;
	
    /*lock catalog*/
    cat_lock_stat = XCATALOG_Lock (ctlg_handle);
    status = cat_lock_stat;
    XERR_GO(status == XSTATUS_OK);
    
    status = XCATALOG_FindById (ctlg_handle,&prog_handle,prog_id);
	XERR_GO(status == XSTATUS_OK);
    
    /*Current actual size*/
    status = XCATALOG_GetPropLong (ctlg_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB,&(ce_info->actual_size));
    XERR_GO_P(status, XSTATUS_OK);
	
    status = XCATALOG_GetPropLong(ctlg_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, 
									&ce_info->expected_size_kb);
	XERR_GO_P(status, XSTATUS_OK);

	status = XCATALOG_GetPropShort(ctlg_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE, 
									&expected_size_low);	
	XERR_GO_P(status, XSTATUS_OK);
	ce_info->expected_size_low = (XULONG)expected_size_low;

	XDEBUG_LOW_REPORT_3(0u ,"The file size:%uKB, low bytes:%u, actual size:%uKB",ce_info->expected_size_kb,ce_info->expected_size_low,ce_info->actual_size);	
	
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK 

	status = XINIT_GetPVRLogicalDeviceHandle(&hLDevice);

	if(hLDevice == XDEVMAN_ILLEGAL_HANDLE){
       	XDEBUG_ASSERT_ZERO("hLDevice == XDEVMAN_ILLEGAL_HANDLE");
        	status = X_ERROR;
    	}

	if(status == X_OK)
       	status = XDEVMAN_GetDeviceInfo(hLDevice,&devInfo);

	if(status == X_OK)
       {
        	strncpy((char*)driveletter,(char*)devInfo.deviceSpec.diskInfo.driveLetter,XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
        	strcat((char*)driveletter,(const char*)"\\");
    	}

       status = CATALOG_GetProgramFileName(ctlg_handle,prog_handle,&temp_filepath);

	status = XPVR_AddDriveLetterFromFullFileName(temp_filepath,driveletter,full_directory_name);
	   
	sprintf((char *)(ce_info->filepath),"%s", full_directory_name );

#else
    status = CATALOG_GetProgramFileName(ctlg_handle,prog_handle,ce_info->filepath);
#endif
	   


	
    XERR_GO(status == XSTATUS_OK);
    XDEBUG_LOW_REPORT_1(0u ,"The file path:%s",ce_info->filepath);
    
XDEBUG_EXIT_POINT;    
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Unlock (ctlg_handle);
        if ((cat_lock_stat != XSTATUS_OK) && (status == XSTATUS_OK))
            status = cat_lock_stat;
    }
			
    return status;
}


/*===========================================================================*/
PKGFUNC XSTATUS BDM_GetStatus(_in_ XCATHANDLE ctlg_handle,_in_ XPROGRAM_ID prog_id,_out_ BDLMGR_CE_STATUS *status_flag)
{
    XDEBUG_DEFINE_FUNC(BDM_GetStatus)
    XSTATUS status = XSTATUS_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XPROGHANDLE prog_handle=XPROGHANDLE_ILLEGAL;
    
    /*lock catalog*/
    cat_lock_stat = XCATALOG_Lock (ctlg_handle);
    status = cat_lock_stat;
    XERR_GO(status == XSTATUS_OK);
    
    status = XCATALOG_FindById (ctlg_handle,&prog_handle,prog_id);
	XERR_GO(status == XSTATUS_OK);
    
    status = XCATALOG_GetPropLong(ctlg_handle, prog_handle, E_XCATALOG_PROP_BDL_MGR_STATUS, (XULONG*)status_flag);
	XERR_GO_P(status, XSTATUS_OK);
    
    XDEBUG_LOW_REPORT_1(0u ,"The E_XCATALOG_PROP_BDL_MGR_STATUS is:0x%x",*status_flag);
XDEBUG_EXIT_POINT;    
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Unlock (ctlg_handle);
        if ((cat_lock_stat != XSTATUS_OK) && (status == XSTATUS_OK))
            status = cat_lock_stat;
    }
			
    return status;
}

/*=================================================================================*/
PRVFUNC void BDLM_Dump(void)
{
    XDEBUG_DEFINE_FUNC(BDLM_Dump)
    XPROGRAM_ID program_id = XPROGRAM_ID_ILLEGAL;
    int i;
    
    XDEBUG_LOW_REPORT_0(0u ,"BDLM Dump:\n");
    XDEBUG_LOW_REPORT_0(0u ,"=======================================\n");
    
    XDEBUG_LOW_REPORT_0(0u ,"CE lists:\n");
    XDEBUG_LOW_REPORT_0(0u ,"-----------------------------------------------------------\n");
    XDEBUG_LOW_REPORT_0(0u ,"Slot   |state    |is_started|te_handle |program_id|ce_handle\n");
    XDEBUG_LOW_REPORT_0(0u ,"-----------------------------------------------------------\n");
    for(i=0;i<BDLMGR_MAX_OPEN_CES;i++)
    {
        CELOADER_GetProgramId(&(this->ce_list[i].ce),&program_id);
        XDEBUG_LOW_REPORT_6(0u ,"%d      |%d        |%d         |%d         |%d        |0x%x\n",
            i,this->ce_list[i].state,this->ce_list[i].is_started,this->ce_list[i].xpvr_bdl_te_handle,program_id,&(this->ce_list[i].ce));
    }
}
/*For unit test*/
PRVFUNC void BDLM_RunTest (XULONG test_id)
{
    XDEBUG_DEFINE_FUNC(BDLM_RunTest)
    
    switch(test_id)
    {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            break;
    }
}



XSTATUS BDLMGR_FlushMsg(XULONG chunk_info)
{
	XDEBUG_DEFINE_FUNC(BDLMGR_FlushMsg)
	BDLM_XMSG msg;	

	msg.type = BDLM_CHUNKFLUSH ;
	msg.info.l[0] = chunk_info;
	XDEBUG_LOW_REPORT_0(0u,"BDLMGR_FlushMsg");
		 BDLMTASK_SendMessage(chunkFlush.bdlmtask,chunkFlush.client_handle,&msg);
	  	
}
