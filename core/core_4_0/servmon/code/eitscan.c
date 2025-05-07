/*****************************************************************************
*  Copyright (c) 2000 - 2002 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :        CORE
*  Task/Module Name    :        Service Monitor
*  File Name           :        eitscan.c
*  Author              :        Ramesh Arsam
*  Creation Date       :        01/09/2009
*
*  Description         :        EITSC Actual Scan Class and function definitions
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   $$Date: $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apicontext.h"

/* Intermodule includes*/
#include "coretask.h"
#include "xt_t048.h"
#include "svmevent.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "dvb.h"
#include "core_cfg.h"
#include "appevent.h"
#include "coredbg.h"
#include "eitscan.h"
#include "eitsc.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "null_cons_desc.h"
#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
#include "svmipcdld.h"
#endif

#ifdef EITSC_SCAN_SUPPORT

typedef struct eitsc_scan_state_semaphore
{
    OS_EVENT *semaphore;
    BOOLEAN initialised;    /* ensures semaphore created only once */
    UBYTE locked;            /* to know if semaphore is already locked */
    UBYTE task_id;            /* to allow the same task calling lock several times */
}EITSC_SCAN_STATE_SEMAPHORE;

typedef struct eitsc_scan
{
    XCONNECTION xconnection;
    EITSC_SCAN_TABLE_ENTRY* eitScanTable;
    USHORT numEitScanEntries;
    USHORT currentEitScanTableIndex;
    EITSC_SCAN_STATE state;
    BOOLEAN homeTsMonitoringStatus;
    EITSC_SCAN_STATE_SEMAPHORE eitscan_sync;

} EITSC_SCAN;

/*static global variables*/
static EITSC_SCAN_TABLE_ENTRY eitscan_table[EITSCAN_NUM_OF_SLOTS];
static EITSC_SCAN f_eitsc_scan_obj;

/*static function prototypes*/
static void EitscScan_Init(void);
static STATUS EitscScan_NotifyApp(EITSC_SCAN_ERROR_CODE err_code, EITSC_SCAN_STATUS state);
static STATUS EitscScan_GetDeliveryDescriptor(TRANSPORT_REF *ts_ref, DELIVERY_DESC *delivery);
static BOOLEAN EitscScan_CheckComplete(void);
static void EitscScan_SetState(EITSC_SCAN_STATE eitscScanState);
static STATUS EitscScan_StateFreeLock(void);
static STATUS EitscScan_StateGetLock(void);
#ifdef THIRD_PARTY
void RestoreNullConsumer(void);
#endif

/*******************************************************************************
 *
 *  Function Name : EitscScan_Init
 *  Description   : Initialises the eitsc scan object
 *
 *  Parameters    : none
 *  Changes       : f_eitsc_scan_obj
 *  Returns       : none
 ******************************************************************************/
static void EitscScan_Init(void)
{
    f_eitsc_scan_obj.eitScanTable = NULL;
    f_eitsc_scan_obj.numEitScanEntries = 0;
    f_eitsc_scan_obj.currentEitScanTableIndex = 0;
    f_eitsc_scan_obj.homeTsMonitoringStatus = FALSE;
    EitscScan_SetState(CORE_EITSC_SCAN_IDLE);
}

/*******************************************************************************
 *
 *  Function Name : EitscScan_Start
 *  Description   : posts event SVM_EV_EITSC_SCAN_START to SVM
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 ******************************************************************************/
STATUS EitscScan_Start(void)
{
    STATUS status = NOT_OK;

    status = OSQEasyPost(NULL,
                        0,
                        SVM_EV_QUEUE,
                        APP_TASK,
                        SVM_TASK,
                        SVM_EV_EITSC_SCAN_START);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscScan_Stop
 *  Description   : posts event SVM_EV_EITSC_SCAN_STOP to SVM
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 ******************************************************************************/
STATUS EitscScan_Stop(void)
{
    STATUS status = NOT_OK;
    SVM_PL_EITSC_SCANCODE payload;

    payload.eitsc_scan_code = EITSC_SCAN_ERR_STOPPED_BY_APP;
    status = OSQEasyPost(&payload,
                        sizeof(SVM_PL_EITSC_SCANCODE),
                        SVM_EV_QUEUE,
                        APP_TASK,
                        SVM_TASK,
                        SVM_EV_EITSC_SCAN_STOP);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscScan_ActionStartScan
 *  Description   : event handler for EV_EITSC_SCAN_START event
 *
 *  Parameters    : pld
 *  Changes       : f_eitsc_scan_obj
 *  Returns       : STATUS
 ******************************************************************************/
STATUS EitscScan_ActionStartScan(void *pld)
{
    STATUS status = NOT_OK;
    XCONNECTION xconnection;
    USHORT indx;
#ifdef THIRD_PARTY
    UBYTE i = 0;
	TRANSPORT_REF ref = {0};
	SERVICE_REF service_ref = {0};
#endif
    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionStartScan","Entry"));

    EitscScan_Init();
    /*start eit scan only if null consumer xconnection exists and no other active xconnections*/
    status = XCGetXconnByType(&xconnection, XCONNTYPE_NULL_CONSUMER);
    if((status == OK) && (XCCheckAnyXconnectionActive() == FALSE) && (EitscScan_IsRunning() == FALSE))
    {
        /*If IP Client software image download in progress, notify to stop download as NULL consumer will be used for step scan*/
#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
        SVM_IpcSwDld_ConnectionUpdate((XCONNECTION)STARTUP_XCONNECTION, NULL_UPDATED, UPDATE_REASON_EITSCAN_STARTED);
#endif
        /*Disabling CAT during eitscan, CAT will be enabled once eitscan is finished and
        NULL consumer xconnection is freed and recreated*/
        CA_Disable_CAT(xconnection);
        /*update xconnection in the eitscan object*/
        f_eitsc_scan_obj.xconnection = xconnection;

        /*polpulate TS list from the scheduled eitsc subtables*/
        status = GetEitscTSRefs(&eitscan_table[0], &f_eitsc_scan_obj.numEitScanEntries);
        EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionStartScan",
                                                        "numEitScanEntries=%d",
                                                        f_eitsc_scan_obj.numEitScanEntries));


        if(status == OK)
        {
		/*Scanning is only for 3rd party services. So remove scan entries of TS es that belong 
		  to the home network ids and scan only for 3rd party*/        
#ifdef THIRD_PARTY
            for(i = 0; i < f_eitsc_scan_obj.numEitScanEntries; i++ )
            {
              	if (IsService3rdParty(eitscan_table[i].ts_ref.original_network_id)== FALSE)
                {
                    f_eitsc_scan_obj.numEitScanEntries--;
                    if (i != f_eitsc_scan_obj.numEitScanEntries)
                    {
                        memcpy(&eitscan_table[i],&eitscan_table[f_eitsc_scan_obj.numEitScanEntries],sizeof(EITSC_SCAN_TABLE_ENTRY));
                        i--;
                    }                    
                }
            }

			EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionStartScan",
                                                        "filtered numEitScanEntries=%d",
                                                        f_eitsc_scan_obj.numEitScanEntries));			
            /*Find the delivery descriptors for the first index of the scan table*/
			ref = eitscan_table[0].ts_ref;
            status = GetDeliverySystemDescriptorTag(&(eitscan_table[0].ts_ref),&(eitscan_table[0].descriptor.tag));
            service_ref.service_id = 0xFF;
            service_ref.original_network_id = eitscan_table[0].ts_ref.original_network_id;
            service_ref.transport_stream_id = eitscan_table[0].ts_ref.transport_stream_id;

            status = GetDeliveryDescriptor(&service_ref,&(eitscan_table[0].descriptor));
            f_eitsc_scan_obj.eitScanTable = &eitscan_table[0];
            /*  Check if the null Consumer is on 3rdParty.
                If not, destroy null consumer and create */
            if (GetNULLConsumerDescriptorTag() != eitscan_table[0].descriptor.tag)
            {
                UpdateNULLConsumerDescriptor(&eitscan_table[0].descriptor);
                XCDestroyNullConsumer();
                XCCheckNullConsumer(&(f_eitsc_scan_obj.xconnection));
            } 

#endif
			/*Populate Delivery descriptors for the TS list*/
            for(indx=0 ; indx < f_eitsc_scan_obj.numEitScanEntries ; indx++)
            {
                (void)EitscScan_GetDeliveryDescriptor(&eitscan_table[indx].ts_ref,
                                                    &eitscan_table[indx].descriptor);

				EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionStartScan",
                            "eitscan_table[%d] descriptor.tag is %d descriptor.freq is %d",
                            indx,eitscan_table[indx].descriptor.tag,eitscan_table[indx].descriptor.network.isdb_tb_delivery.frequency));
            }
            f_eitsc_scan_obj.eitScanTable = &eitscan_table[0];
        }

        EitscScan_SetState(CORE_EITSC_SCAN_STARTED);
        status = EitscScan_NotifyApp(EITSC_SCAN_ERR_NO_ERROR, EITSC_SCAN_STATUS_STARTED);

        /*remember homeTSMonitoringstate in eitscan object*/
        f_eitsc_scan_obj.homeTsMonitoringStatus = GetHomeTSMonitoringStatus( );

        /*turn off hometsmonitoring*/
        (void)SetHomeTSMonitoringStatus(FALSE);

        EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionStartScan",
                            "xconn=%d, homeTsMonitoringStatus=%d",
                            f_eitsc_scan_obj.xconnection,
                            f_eitsc_scan_obj.homeTsMonitoringStatus ));

        status = OSQEasyPost(NULL,
                            0,
                            SVM_EV_QUEUE,
                            SVM_TASK,
                            SVM_TASK,
                            SVM_EV_EITSC_SCAN_TUNE_TS);
    }
    else
    {
        EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionStartScan",
            "null consumer xconn doesnot exists or any active xconn present"));

        status = EitscScan_NotifyApp(EITSC_SCAN_ERR_STOPPED_BY_CORE, EITSC_SCAN_STATUS_STOPPED);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscScan_ActionTuneToTS
 *  Description   : event handler for SVM_EV_EITSC_SCAN_TUNE_TS event
 *                  process the next table entry
 *
 *  Parameters    : pld
 *  Changes       : f_eitsc_scan_obj
 *  Returns       : STATUS
 ******************************************************************************/
STATUS EitscScan_ActionTuneToTS(void *pld)
{
    STATUS status = NOT_OK;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    /*check if more entries are present to process*/
    if((EitscScan_CheckComplete( ) == FALSE) && (EitscScan_IsRunning( ) == TRUE))
    {
        /*eitscan is in progress*/
        EitscScan_SetState(CORE_EITSC_SCAN_INPROGRESS);

        /*notify application about eitscan state(in progress)*/
        status = EitscScan_NotifyApp(EITSC_SCAN_ERR_NO_ERROR, EITSC_SCAN_STATUS_INPROGRESS);

        EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionTuneToTS",
                                                "current scan_index=%d",
                                                f_eitsc_scan_obj.currentEitScanTableIndex));

        if(TuneToTransportStream(&f_eitsc_scan_obj.eitScanTable[f_eitsc_scan_obj.currentEitScanTableIndex].descriptor,
                              f_eitsc_scan_obj.xconnection,
                              &f_eitsc_scan_obj.eitScanTable[f_eitsc_scan_obj.currentEitScanTableIndex].ts_ref) != OK)
        {
            /* invalid delivery desc so try next entry in the table, should never reach here*/
            status = EitscScan_TuneToNextTS();
        }

    }
    else
    {
         /*eitscan completed successfully*/
        (void)SetHomeTSMonitoringStatus(f_eitsc_scan_obj.homeTsMonitoringStatus);
#ifdef THIRD_PARTY
		EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionTuneToTS","Resetting null consumer descriptor"));
        /* Recreate the null consumer for home network , using the delivery descriptor set in API Manual Tune*/
		RestoreNullConsumer();
#endif 
         /* CAT is disable during eitscan, CAT will be enabled in the flow of
         NULL consumer xconnection freed and recreated. If CORE_CONN_Free is removed
         from here then CA_Enable_CAT() has to be called explicitly */

        if(XCGetXconnByType(&xconnection, XCONNTYPE_NULL_CONSUMER) == OK)
        {
            status = CORE_CONN_Free(xconnection);
        }
        status = EitscScan_NotifyApp(EITSC_SCAN_ERR_NO_ERROR, EITSC_SCAN_STATUS_COMPLETED);
        EitscScan_SetState(CORE_EITSC_SCAN_IDLE);

        EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionTuneToTS","scan completed"));
    }
    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionTuneToTS","status=%d",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitScan_NotifyApp
 *  Description   : notify App about eitscan status
 *
 *  Parameters    : err_code, state
 *  Changes       : none
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS EitscScan_NotifyApp(EITSC_SCAN_ERROR_CODE err_code, EITSC_SCAN_STATUS state)
{
    STATUS status = NOT_OK;
    PL_EITSC_SCAN_STATUS payload;

    payload.eitsc_scan_error = err_code;
    payload.eitsc_scan_status = state;
    if((f_eitsc_scan_obj.currentEitScanTableIndex < EITSCAN_NUM_OF_SLOTS) && (EitscScan_IsRunning() == TRUE))
    {
        payload.transport_stream_id = f_eitsc_scan_obj.eitScanTable[f_eitsc_scan_obj.currentEitScanTableIndex].ts_ref.transport_stream_id;
        payload.original_network_id = f_eitsc_scan_obj.eitScanTable[f_eitsc_scan_obj.currentEitScanTableIndex].ts_ref.original_network_id;
    }
    else
    {
        payload.transport_stream_id = 0;
        payload.original_network_id = 0;
    }

    status = OSQEasyPost(&payload,
                        sizeof(PL_EITSC_SCAN_STATUS),
                        APP_EV_QUEUE,
                        SVM_TASK,
                        APP_TASK,
                        EV_EITSC_SCAN_STATUS);

    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_NotifyApp",
                        "error_code=%d,state=%d,ts_id=0x%X, nw_id=0x%X, status=%d",
                        payload.eitsc_scan_error,
                        payload.eitsc_scan_status,
                        payload.transport_stream_id,
                        payload.original_network_id ,
                        status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitScan_CheckComplete
 *  Description   : checks if eitscan is completed
 *
 *  Parameters    : void
 *  Changes       : f_eitsc_scan_obj
 *  Returns       : BOOLEAN state(TRUE/FALSE)
 ******************************************************************************/
static BOOLEAN EitscScan_CheckComplete(void)
{
    BOOLEAN status = FALSE;

    if(f_eitsc_scan_obj.currentEitScanTableIndex >= f_eitsc_scan_obj.numEitScanEntries)
    {
        EitscScan_SetState(CORE_EITSC_SCAN_COMPLETED);
        status = TRUE;
    }
    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitScan_CheckComplete",
        "status=%s",(status)?"complete":"not complete"));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitScan_GetDeliveryDescriptor
 *  Description   : gets the delivery descriptor from the NIT for ts_ref
 *
 *  Parameters    : ts_ref, *delivery
 *  Changes       : delivery
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS EitscScan_GetDeliveryDescriptor(TRANSPORT_REF *ts_ref, DELIVERY_DESC *delivery)
{
    STATUS status = NOT_OK;
    SERVICE_REF service_ref;

    service_ref.service_id = 0xFFFF;
    service_ref.transport_stream_id = ts_ref->transport_stream_id;
    service_ref.original_network_id = ts_ref->original_network_id;


    /* Update the tag,here XCGetDeliveryDesc is called,
       only to update the proper tag value . The xconn is taken from the global
       variable updated in EitscScan_ActionStartScan() */

    status = XCGetDeliveryDesc(f_eitsc_scan_obj.xconnection, delivery);

    if(OK == status)
    {
        status = GetDeliveryDescriptor(&service_ref, delivery);

        EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_GetDeliveryDescriptor",
                                        "fre=%x,Sym_rate:%x,QAM:%d,FEC_I:%d,FEC_O:%d",
                                        delivery->network.cable.frequency,
                                        delivery->network.cable.symbol_rate,
                                        delivery->network.cable.modulation,
                                        delivery->network.cable.FEC_inner,
                                        delivery->network.cable.FEC_outer));
    }

    if(NOT_OK == status)
    {
        memset(delivery , 0 ,sizeof(DELIVERY_DESC));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscScan_SetState
 *  Description   : sets current status of eitscan in scan object
 *
 *  Parameters    : eitscScanState
 *  Changes       : f_eitsc_scan_obj
 *  Returns       : none
 ******************************************************************************/
static void EitscScan_SetState(EITSC_SCAN_STATE eitscScanState)
{
    (void)EitscScan_StateGetLock();
    f_eitsc_scan_obj.state = eitscScanState;
    (void)EitscScan_StateFreeLock();
}

/*******************************************************************************
 *
 *  Function Name : EitscScan_StateGetLock
 *  Description   : Controls the semaphore that protects access to the
 *                  f_eitsc_scan_obj.state variable.
 *
 *  Parameters    : none
 *  Changes       : f_eitsc_scan_obj.eitscan_sync.
 *  Returns       : OK: always.
 *
 ******************************************************************************/
static STATUS EitscScan_StateGetLock(void)
{
    UBYTE task_id;
    UBYTE err;

    /* create and initialise the semaphore only once */
    if (f_eitsc_scan_obj.eitscan_sync.initialised == FALSE)
    {
        f_eitsc_scan_obj.eitscan_sync.semaphore = OSSemCreate(1);
        f_eitsc_scan_obj.eitscan_sync.initialised = TRUE;
    }

    task_id = OSGetTaskID();

    if(f_eitsc_scan_obj.eitscan_sync.locked)
    {
        if(task_id == f_eitsc_scan_obj.eitscan_sync.task_id)
        {
            f_eitsc_scan_obj.eitscan_sync.locked++;
            return(OK);    /* semaphore already locked by this task */
        }
    }

    /* semaphore locked by other task, we have to wait */
    OSSemPend(f_eitsc_scan_obj.eitscan_sync.semaphore, 0, &err);
    f_eitsc_scan_obj.eitscan_sync.locked++;
    f_eitsc_scan_obj.eitscan_sync.task_id = task_id;

    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : EitscScan_StateFreeLock
 *  Description   : releases the semaphore which protects access to the
 *                  f_eitsc_scan_obj.state
 *
 *  Parameters    : none
 *  Changes       : f_eitsc_scan_obj.eitscan_sync
 *  Returns       : OK: always.
 *
 ******************************************************************************/
static STATUS EitscScan_StateFreeLock(void)
{
    UBYTE task_id;

    task_id = OSGetTaskID();

    if(f_eitsc_scan_obj.eitscan_sync.locked)
    {
        if(f_eitsc_scan_obj.eitscan_sync.task_id == task_id)
        {
            f_eitsc_scan_obj.eitscan_sync.locked--;
            if(f_eitsc_scan_obj.eitscan_sync.locked == 0)
            {
                f_eitsc_scan_obj.eitscan_sync.task_id = 0; /* used as an invalid task_id */
                OSSemPost (f_eitsc_scan_obj.eitscan_sync.semaphore);
            }
        }
    }

    return(OK);
}

#endif /*EITSC_SCAN_SUPPORT*/

/*******************************************************************************
**********Internal functions exposed to other core modules*********************/
/*******************************************************************************
 *
 *  Function Name : EitScan_ActionStopScan
 *  Description   : event handler for SVM_EV_EITSC_SCAN_STOP event
 *                  this event is posted when App stops eitscan and also when
 *                  new (Live/Rec)xconnection is configured
 *  Parameters    : payload
 *  Changes       : f_eitsc_scan_obj
 *  Returns       : STATUS
 ******************************************************************************/
STATUS EitscScan_ActionStopScan(void *payload)
{
    STATUS status = NOT_OK;
#ifdef EITSC_SCAN_SUPPORT
    XCONNECTION xconnection = XCONNECTION_INVALID;
    SVM_PL_EITSC_SCANCODE *pld = payload;
    if(EitscScan_IsRunning() == TRUE)
    {
        EitscScan_SetState(CORE_EITSC_SCAN_STOPPED);
        (void)SetHomeTSMonitoringStatus(f_eitsc_scan_obj.homeTsMonitoringStatus);

#ifdef THIRD_PARTY
        /* Recreate the null consumer for home network , using the delivery descriptor used in API Manual Tune*/
		EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionTuneToTS","Resetting null consumer descriptor"));
        RestoreNullConsumer();
#endif 

        /*CAT is disable during eitscan, CAT will be enabled in the flow of
        NULL consumer xconnection freed and recreated. If CORE_CONN_Free is removed
        from here then CA_Enable_CAT() has to be called explicitly*/
        if(XCGetXconnByType(&xconnection, XCONNTYPE_NULL_CONSUMER) == OK)
        {
            status = CORE_CONN_Free(xconnection);
        }
        status = EitscScan_NotifyApp(pld->eitsc_scan_code, EITSC_SCAN_STATUS_STOPPED);

            /*NULL consumer will be used for IP Client software download, so notify once step scan completed*/
#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
            SVM_IpcSwDld_ConnectionUpdate((XCONNECTION)STARTUP_XCONNECTION, NULL_UPDATED, UPDATE_REASON_EITSCAN_STOPPED);
#endif
        /*reset the scan table*/
        f_eitsc_scan_obj.eitScanTable = NULL;

        /*initialise the scan state to idle*/
        EitscScan_SetState(CORE_EITSC_SCAN_IDLE);
    }
    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_ActionStopScan",
                                                    "status=%d",status));
#endif /*EITSC_SCAN_SUPPORT*/
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitscScan_TuneToNextTS
 *  Description   : Tunes to next TS in the list
 *
 *  Parameters    : none
 *  Changes       : f_eitsc_scan_obj
 *  Returns       : STATUS
 ******************************************************************************/
STATUS EitscScan_TuneToNextTS(void)
{
    STATUS status = NOT_OK;

#ifdef EITSC_SCAN_SUPPORT
    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_TuneToNextTS",
                                    "process eitscan next table entry"));
    f_eitsc_scan_obj.currentEitScanTableIndex++;
    status = OSQEasyPost(NULL,
                        0,
                        SVM_EV_QUEUE,
                        SVM_TASK,
                        SVM_TASK,
                        SVM_EV_EITSC_SCAN_TUNE_TS);
#endif /*EITSC_SCAN_SUPPORT*/
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitScan_FrontEndLocked
 *  Description   : This function is called when there is Front End Lock
 *                  notification
 *
 *  Parameters    : none
 *  Changes       : f_eitsc_scan_obj
 *  Returns       : STATUS
 ******************************************************************************/
STATUS EitscScan_FrontEndLocked(void)
{
    STATUS status = NOT_OK;
#ifdef EITSC_SCAN_SUPPORT
    DBM_PL_NEW_TS_STATUS new_ts_status;

    /* store the descriptor for use later in StepScan_UpdateTuningTable()*/
    new_ts_status.ts_status = TRANSPORT_STREAM_ACTIVE;
    new_ts_status.xconnection = f_eitsc_scan_obj.xconnection;
    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_FrontEndLocked",
                                                    "front end locked"));

    if( OSQEasyPost(&new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
        DBM_EV_QUEUE, SVM_TASK, DBM_TASK, DBM_EV_NEW_TS_STATUS) != OK )
    {
        /*If OSQEasyPost fails tune to next table entry*/
        status = EitscScan_TuneToNextTS();
    }
    /* now wait for EITSC to be collected */
#endif /*EITSC_SCAN_SUPPORT*/
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitScan_FrontEndNotLocked
 *  Description   : This function is called when there is Front End not Locked
 *                  notification
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 ******************************************************************************/
STATUS EitscScan_FrontEndNotLocked(void)
{
    STATUS status = NOT_OK;

#ifdef EITSC_SCAN_SUPPORT
    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EitscScan_FrontEndNotLocked",
                                                    "process next table entry"));
    status = EitscScan_TuneToNextTS();
#endif /*EITSC_SCAN_SUPPORT*/
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EitScan_IsRunning
 *  Description   : returns current status of eitscan
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : eitsc scan status
 ******************************************************************************/
BOOLEAN EitscScan_IsRunning(void)
{
    BOOLEAN state = FALSE;
#ifdef EITSC_SCAN_SUPPORT

    (void)EitscScan_StateGetLock();
    if( (f_eitsc_scan_obj.state == CORE_EITSC_SCAN_INPROGRESS)||
        (f_eitsc_scan_obj.state == CORE_EITSC_SCAN_STARTED))
    {
        state = TRUE;
    }
    (void)EitscScan_StateFreeLock();
#endif /*EITSC_SCAN_SUPPORT*/
    return ( state );
}

/*******************************************************************************
 *
 *  Function Name : EitscScan_GetXConnection
 *  Description   : returns xconnection of eitscan
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : xconnection of eitscan
 ******************************************************************************/
XCONNECTION EitscScan_GetXConnection(void)
{
    XCONNECTION xconn = XCONNECTION_INVALID;    
#ifdef EITSC_SCAN_SUPPORT

    xconn = f_eitsc_scan_obj.xconnection;
    
#endif /*EITSC_SCAN_SUPPORT*/

    return ( xconn );
}

/*******************************************************************************
 *
 *  Function Name : RestoreNullConsumer
 *  Description   : restores the null consumer with the previous value 
 *					that is, before scanning
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : xconnection of eitscan
 ******************************************************************************/
#ifdef THIRD_PARTY
void RestoreNullConsumer(void)
{
	DELIVERY_DESC home_dd;
	SvmGetManualTuneDeliveryDesc(&home_dd);
    home_dd.tag = MapAPIToDVBDescriptorTag(home_dd.tag);
    UpdateNULLConsumerDescriptor(&home_dd);
}
#endif 
