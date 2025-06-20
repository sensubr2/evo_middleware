/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  EIT sch scan/store module                           *
*  File Name           :  eitscscanstore.c									  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EIT sch scanning & storing   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
******************************************************************************/
#include "type.h"

#include <string.h>
#include "hditype.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apievent.h"
#include "device.h"
#include "apidld.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apisvm.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apicdb.h"
#include "apirtc.h"
#include "apiinit.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "applog.h"
#include "eitschscanstore.h"
#include "swdownload.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_EITSCANSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static EITscScanStatusClBk f_eit_scan_status_cb = NULL;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
static EITStorageStatusClBk f_eit_storage_status_clbkFunc = NULL;

static STATUS SendCommandToCore(_in_out_ EITSC_FLASH_COMMAND *command);
#endif

static void ConvertCoreErrorToEngineError(_in_ PL_EITSC_SCAN_STATUS *pl_ptr,
    _out_ ENG_EITSC_SCAN_STATUS *scan_status, _out_ ENG_EITSC_SCAN_ERROR_CODE *error);


#ifdef FEATURE_EIT_CACHE_IN_FLASH
void
    ENGAPIEITSchScanStoreRegisterEITStorageStatusHandler(_in_ EITStorageStatusClBk clbkFunc)
	{
		EPGE_ENTRY_DBG(("ENGAPIEITSchScanStoreRegisterEITStorageStatusHandler"));

		f_eit_storage_status_clbkFunc = clbkFunc;

        EPGE_DBG(("ENGAPIEITSchScanStoreRegisterEITStorageStatusHandler f_eit_storage_status_clbkFunc %u", f_eit_storage_status_clbkFunc));
        EPGE_EXIT_DBG(("ENGAPIEITSchScanStoreRegisterEITStorageStatusHandler"));
	}

STATUS
    ENGAPIEITSchScanStoreStoreInFlash(void)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIEITSchScanStoreStoreInFlash"));

        status = EITSCHSCANSTORE_StoreInFlash();

        EPGE_DBG(("ENGAPIEITSchScanStoreStoreInFlash return status %d", status));
        EPGE_EXIT_DBG(("ENGAPIEITSchScanStoreStoreInFlash"));

        return status;
    }
#endif /*FEATURE_EIT_CACHE_IN_FLASH*/

void ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler(
    _in_ EITscScanStatusClBk clbkFunc)
{
    EPGE_ENTRY_DBG(("ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler"));

    f_eit_scan_status_cb = clbkFunc;

    EPGE_DBG(("ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler \
        f_eit_scan_status_clbkFunc %u", f_eit_scan_status_cb));
    EPGE_EXIT_DBG(("ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler"));
}

STATUS ENGAPIEITSchScanStoreStartScan(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIEITSchScanStoreStartScan"));
#ifdef FEATURE_THIRDPARTY_EIT_IN_FLASH
/*Allow SI acquisition to be enabled for other networks - to allow for scanning of EIT of 3rdParty services*/
	status = APISetCoreConfigParam(NO_SI_ACQUIRE_FOR_OTHER_NETWORK,FALSE);
	status = ENGAPIOnSimEnableAllEITSchedule();
#endif
    status = APIEitscScanControl(EITSC_SCAN_START);

    EPGE_DBG(("ENGAPIEITSchScanStoreStartScan status %d", status));
    EPGE_EXIT_DBG(("ENGAPIEITSchScanStoreStartScan"));

    return status;
}

STATUS ENGAPIEITSchScanStoreStopScan(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIEITSchScanStoreStopScan"));

    status = APIEitscScanControl(EITSC_SCAN_STOP);

    EPGE_DBG(("ENGAPIEITSchScanStoreStopScan status %d", status));
    EPGE_EXIT_DBG(("ENGAPIEITSchScanStoreStopScan"));

    return status;
}

STATUS ENGAPIEITSchScanStoreGetLastStorageTime(_out_ ULONG *scan_time)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIEITSchScanStoreGetLastStorageTime"));

#ifdef FEATURE_EIT_CACHE_IN_FLASH
    if (scan_time)
    {
        NDS_TIME nds_time = {0};

        status = EITSCHSCANSTORE_GetLastStorageTime(&nds_time);

        if (status == OK)
            status = APINdsTimeToAnsiTimeType(&nds_time, scan_time);

        EPGE_DBG(("ENGAPIEITSchScanStoreGetLastStorageTime: scan_time:%u", scan_time));

    }
#endif

    EPGE_DBG(("ENGAPIEITSchScanStoreGetLastStorageTime: status %d", status));
    EPGE_EXIT_DBG(("ENGAPIEITSchScanStoreGetLastStorageTime"));
    return status;
}

/****************************** APPENGINE INTERNAL FUNCTION ******************************/
#ifdef FEATURE_EIT_CACHE_IN_FLASH
STATUS
    EITSCHSCANSTORE_StoreInFlash(void)
    {
        STATUS 				status = ERROR;
        EITSC_FLASH_COMMAND flash_command = {0};

        EPGE_ENTRY_DBG(("EITSCHSCANSTORE_StoreInFlash"));
        
        flash_command.eitsc_command = STORE_EITSC_IN_FLASH;
        status = SendCommandToCore(&flash_command);
        if (status == OK)
        {
            SWDOWNLOAD_BlockDwld(EIT_STORAGE);
        }

        EPGE_DBG(("EITSCHSCANSTORE_StoreInFlash return status %d", status));
        EPGE_EXIT_DBG(("EITSCHSCANSTORE_StoreInFlash"));
        
        return status;
    }

STATUS
    EITSCHSCANSTORE_DeleteFromFlash(void)
    {
        STATUS 				status = ERROR;
        EITSC_FLASH_COMMAND flash_command = {0};

        EPGE_ENTRY_DBG(("EITSCHSCANSTORE_DeleteFromFlash"));
        
        flash_command.eitsc_command = DELETE_EITSC_FROM_FLASH;
        status = SendCommandToCore(&flash_command);
        if (status == OK)
        {
            SWDOWNLOAD_BlockDwld(EIT_STORAGE);
        }

        EPGE_DBG(("EITSCHSCANSTORE_DeleteFromFlash return status %d", status));
        EPGE_EXIT_DBG(("EITSCHSCANSTORE_DeleteFromFlash"));
        
        return status;
    }

STATUS EITSCHSCANSTORE_LoadFromFlash(_in_ BOOLEAN force_load)
{
    static BOOLEAN  loaded  = FALSE;
    STATUS status = ERROR;
    EITSC_FLASH_COMMAND flash_command = {0};

    EPGE_ENTRY_DBG(("EITSCHSCANSTORE_LoadFromFlash"));
    EPGE_DBG(("EITSCHSCANSTORE_LoadFromFlash EIT-sch loaded %d, force_load %d",
        loaded, force_load));
    
    if ((FALSE == loaded) || (TRUE == force_load))
    {
        flash_command.eitsc_command = LOAD_EITSC_FROM_FLASH;
        status = SendCommandToCore(&flash_command);
    }

    if (status == OK)
    {
        loaded = TRUE;
    }

    EPGE_DBG(("EITSCHSCANSTORE_LoadFromFlash return status %d", status));
    EPGE_EXIT_DBG(("EITSCHSCANSTORE_LoadFromFlash"));

    return status;
}

STATUS
    EITSCHSCANSTORE_GetLastStorageTime(_out_ NDS_TIME *nds_time)
    {
        STATUS 				status = ERROR;
        EITSC_FLASH_COMMAND flash_command = {0};

        EPGE_ENTRY_DBG(("EITSCHSCANSTORE_GetLastStorageTime"));
        
        if (NULL != nds_time)
        {
            flash_command.eitsc_command = GET_EITSC_STORAGE_DATE_TIME;
            status = SendCommandToCore(&flash_command);
        }
        else
        {
            EPGE_DBG(("EITSCHSCANSTORE_GetLastStorageTime invalid parameter passed %u", nds_time));
        }
        
        if (status == OK)
        {
            nds_time->mjd  = flash_command.flash_data.nds_time.mjd;
            nds_time->mutc = flash_command.flash_data.nds_time.mutc;
        }

        EPGE_DBG(("EITSCHSCANSTORE_GetLastStorageTime return status %d", status));
        EPGE_EXIT_DBG(("EITSCHSCANSTORE_GetLastStorageTime"));

        return status;
    }

BOOLEAN
    EITSCHSCANSTORE_IsEITAccessAllowed(void)
    {
        STATUS 				status 			= ERROR;
        BOOLEAN				access_allowed 	= TRUE;
        EITSC_FLASH_COMMAND flash_command 	= {0};

        EPGE_ENTRY_DBG(("EITSCHSCANSTORE_IsEITAccessAllowed"));
        
        flash_command.eitsc_command = GET_EITSC_FLASH_DB_ACCESS_STATUS;
        status = SendCommandToCore(&flash_command);
        
        if (status == OK)
        {
            if (flash_command.flash_data.flash_access_status == FLASH_ACCESSING)
            {
                access_allowed = FALSE;
            }
        }
        else
        {
            EPGE_DBG(("EITSCHSCANSTORE_IsEITAccessAllowed SendCommandToCore return status %d", status));
        }

        EPGE_DBG(("EITSCHSCANSTORE_IsEITAccessAllowed access_allowed %d", access_allowed));
        EPGE_EXIT_DBG(("EITSCHSCANSTORE_IsEITAccessAllowed"));

        return access_allowed;
    }

#endif /* FEATURE_EIT_CACHE_IN_FLASH */

STATUS EITSCHSCANSTORE_StatusHandler(_in_ ULONG event, _in_ void *payload)
{
    EPGE_ENTRY_DBG(("EITSCHSCANSTORE_StatusHandler"));

    if (payload)
    {
        switch (event)
        {
#ifdef FEATURE_EIT_CACHE_IN_FLASH
        case EV_CDB_EITSC_FLASH_OPERATION_STATUS:
            {
                USHORT status  = ERROR;
                PL_EITSC_FLASH_STATUS *pl_ptr = (PL_EITSC_FLASH_STATUS *)payload;

                if ((pl_ptr->eit_operation == EIT_STORE_IN_FLASH) &&
                    (NULL != f_eit_storage_status_clbkFunc))
                {
                    if (pl_ptr->status == OK)
                    {
                        status = OK;
                    }
                    f_eit_storage_status_clbkFunc(status);
                }
                /* If we blocked SW Dwld due to FFS EIT access, unblock it as
                 * they are completed.
                 */
                if (pl_ptr->eit_operation == EIT_STORE_IN_FLASH)
                    SWDOWNLOAD_UnBlockDwld(EIT_STORAGE);

                EPGE_DBG(("EITSCHSCANSTORE_StatusHandler status %d", status));
            }
            break;
#endif
        case EV_EITSC_SCAN_STATUS:
            {
                ENG_EITSC_SCAN_STATUS scan_status = 0;
                ENG_EITSC_SCAN_ERROR_CODE error = ENG_EITSC_SCAN_ERR_NO_ERROR;
                PL_EITSC_SCAN_STATUS *pl_ptr = (PL_EITSC_SCAN_STATUS *)payload;

                if (f_eit_scan_status_cb)
                {
                    ConvertCoreErrorToEngineError(pl_ptr, &scan_status, &error);
                    f_eit_scan_status_cb(scan_status, error);
                }
                EPGE_DBG(("EITSCHSCANSTORE_StatusHandler error %d", error));
            }
            break;

        default:
            break;
        }
    }

    EPGE_EXIT_DBG(("EITSCHSCANSTORE_StatusHandler"));
    return OK;
}

/****************************** STATIC FUNCTION ******************************/
#ifdef FEATURE_EIT_CACHE_IN_FLASH
static STATUS
    SendCommandToCore(_in_out_ EITSC_FLASH_COMMAND *command)
    {
        STATUS 	status = ERROR;

        status = APIEitscStorageControl(command);

        EPGE_DBG(("SendCommandToCore return status %d", status));

        return status;
    }
#endif /* FEATURE_EIT_CACHE_IN_FLASH */

static void ConvertCoreErrorToEngineError(_in_ PL_EITSC_SCAN_STATUS *pl_ptr,
    _out_ ENG_EITSC_SCAN_STATUS *status, _out_ ENG_EITSC_SCAN_ERROR_CODE *error)
{
    switch(pl_ptr->eitsc_scan_status)
    {
    case EITSC_SCAN_STATUS_STARTED:
        *status = ENG_EITSC_SCAN_STATUS_STARTED;
        break;
    case EITSC_SCAN_STATUS_COMPLETED:
        *status = ENG_EITSC_SCAN_STATUS_COMPLETED;
        break;
    case EITSC_SCAN_STATUS_STOPPED:
        *status = ENG_EITSC_SCAN_STATUS_STOPPED;
        break;
    case EITSC_SCAN_STATUS_INPROGRESS:
        *status = ENG_EITSC_SCAN_STATUS_INPROGRESS;
        break;
    default:
        break;
    }

    switch(pl_ptr->eitsc_scan_error)
    {
    case EITSC_SCAN_ERR_NO_ERROR:
        *error = ENG_EITSC_SCAN_ERR_NO_ERROR;
        break;
    case EITSC_SCAN_ERR_STOPPED_BY_APP:
        *error = ENG_EITSC_SCAN_ERR_STOPPED_BY_APP;
        break;
    case EITSC_SCAN_ERR_STOPPED_BY_CORE:
        *error = ENG_EITSC_SCAN_ERR_STOPPED_BY_CORE;
        break;
    default:
        break;
    }
}

