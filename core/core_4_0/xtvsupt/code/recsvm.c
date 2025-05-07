/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core4
*  Task/Module Name    :  XTV. Record
*  File Name           :  recsvm.c
*  Author              :  Lee Edwards
*  Originated          :  15/10/03
*
*  Description         :  Record interface for Service Monitor
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:09:20  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes*/
#include "coretask.h"
#include "recsvm.h"
#include "tv_core.h"
#include "coredbg.h"

/* Intramodule includes*/
#include "recevent.h"
#include "recmain.h"

/*******************************************************************************
 *
 *  Function Name : RecOpenRecord
 *  Description   : Stores xconnection and file_name and posts an event to open
 *                  the file using the Record task.
 *  Parameters    : xconnection, *file_name, drm_protected
 *  Changes       : record_files
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS RecOpenRecord(XCONNECTION xconnection, UBYTE *file_name, BOOLEAN drm_protected)
{
    STATUS status = NOT_OK;
    REC_PL_OPEN_RECORD pld_open_record;
    REC_PL_SYNC_RETURN return_payload;
    ULONG return_event;
	OS_STATUS os_stat;

    if(RecGetRecordFile(xconnection, file_name,drm_protected) == OK)
    {
        pld_open_record.xconnection = xconnection;

        if ((os_stat=OSQEasyPostSyncTimeout(&pld_open_record,
                                   sizeof(pld_open_record),
                                   REC_EV_QUEUE,
                                   SVM_TASK,
                                   REC_TASK,
                                   REC_EV_OPEN_RECORD,
                                   &return_event,
                                   &return_payload,
                                   sizeof(return_payload),
                                   OS_NO_TIMEOUT)) == OK)
        {
            status = return_payload.status;
        }
		else
		{
			XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecOpenRecord", "EasyPost Failed status = %d",os_stat));
		}
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecOpenRecord", "Failed"));
    }
	XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecOpenRecord", "Returns %d for xconn %d",status,xconnection));
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : RecStartRecord
 *  Description   : Posts an event to start playback of the given xconnection
 *                  using the Record task.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS RecStartRecord(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    REC_PL_START_RECORD pld_start_record;
    REC_PL_SYNC_RETURN return_payload;
    ULONG return_event;
	OS_STATUS os_stat;

    pld_start_record.xconnection = xconnection;

    if ((os_stat=OSQEasyPostSyncTimeout(&pld_start_record,
                               sizeof(pld_start_record),
                               REC_EV_QUEUE,
                               SVM_TASK,
                               REC_TASK,
                               REC_EV_START_RECORD,
                               &return_event,
                               &return_payload,
                               sizeof(return_payload),
                               OS_NO_TIMEOUT)) == OK)
    {
        status = return_payload.status;
    }
	else
	{
		XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecStartRecord", "EasyPost Failed status = %d",os_stat));
	}
	XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecStartRecord", "Returns %d for xconn %d",status,xconnection));
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : RecStopRecord
 *  Description   : Posts an event to stop recording of the given xconnection
 *                  using the Record task.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS RecStopRecord(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    REC_PL_STOP_RECORD pld_stop_record;
    REC_PL_SYNC_RETURN return_payload;
    ULONG return_event;
	OS_STATUS os_stat;

    pld_stop_record.xconnection = xconnection;

    if ((os_stat=OSQEasyPostSyncTimeout(&pld_stop_record,
                               sizeof(pld_stop_record),
                               REC_EV_QUEUE,
                               SVM_TASK,
                               REC_TASK,
                               REC_EV_STOP_RECORD,
                               &return_event,
                               &return_payload,
                               sizeof(return_payload),
                               OS_NO_TIMEOUT)) == OK)
    {
        status = return_payload.status;
    }
	else
	{
		XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecStopRecord", "EasyPost Failed status = %d",os_stat));
	}
	XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecStopRecord", "Returns %d for xconn %d",status,xconnection));
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RecCloseFile
 *  Description   : Posts an event to  recording of the given xconnection
 *                  using the Record task.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS RecCloseFile(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    REC_PL_CLOSE_FILE pld_close_file;
    REC_PL_SYNC_RETURN return_payload;
    ULONG return_event;
	OS_STATUS os_stat;

    pld_close_file.xconnection = xconnection;

    if ((os_stat=OSQEasyPostSyncTimeout(&pld_close_file,
                               sizeof(pld_close_file),
                               REC_EV_QUEUE,
                               SVM_TASK,
                               REC_TASK,
                               REC_EV_CLOSE_FILE,
                               &return_event,
                               &return_payload,
                               sizeof(return_payload),
                               OS_NO_TIMEOUT)) == OK)
    {
        status = return_payload.status;
    }
	else
	{
		XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecCloseFile", "EasyPost Failed status = %d",os_stat));
	}
	XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecCloseFile", "Returns %d for xconn %d",status,xconnection));
    return(status);
}

