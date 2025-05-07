/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHSI
*  Task/Module Name    :CC
*  File Name           :mhsi_extended.c
*  Author              :
*  Originated          :16/05/2018
*
*  Description         :This file manages callback function registeration
*                             for DB updates.
*
******************************************************************************/

#include <stdlib.h>

/* Core specefic */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include "apitype.h"

/* CMCF Inc */
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemtime.h"
#include "diag_log.h"
#include "systemstring.h"

/* MHSI API Includes  */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_log.h"
#include "mhsi_extended.h"

static MHSIFileStatusCallback NotifyFileStatusUpdateHandler = NULL;
static MHSIDBScheduleStatusCallback NotifyScheduleStatusUpdateHandler = NULL;


/*******************************************************************************
 *  Function Name : MHSIAPIRegisterDBStatusHandler
 ******************************************************************************/
 /*!
 *  \brief          This function registers the handler for MHSI_DB Status.
 *
 *  \param[in]      handler - handler for MHSI_DB Status.
 *
 *  \return         None.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/
void MHSIAPIRegisterDBStatusHandler(MHSIFileStatusCallback handler)
{
    MHSI_DECLARE_FUNCTION("MHSIAPIRegisterDBStatusHandler");
    MHSI_LOG_FN_ENTRY();

    NotifyFileStatusUpdateHandler = handler;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/*******************************************************************************
 *  Function Name : MHSIAPIRegisterDBScheduleStatusHandler
 ******************************************************************************/
 /*!
 *  \brief          This function registers the handler for MHSI_DBSchedule Status.
 *
 *  \param[in]      handler - handler for MHSI_DB Schedule Status.
 *
 *  \return         None.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For MHSI Profile.
 ******************************************************************************/
void MHSIAPIRegisterDBScheduleStatusHandler(MHSIDBScheduleStatusCallback handler)
{
    MHSI_DECLARE_FUNCTION("MHSIAPIRegisterDBScheduleStatusHandler");
    MHSI_LOG_FN_ENTRY();

    NotifyScheduleStatusUpdateHandler = handler;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : MHSI_NotifyDBStatusUpdate
 ******************************************************************************/
 /*!
 *  \brief          This function notifies the MHSI_DB update via registered handler.
 *
 *  \param[in]    file_name - File name of MHSI_DB.
 *
 *  \param[in]    db_status - MHSI_DB_STATUS.
 *                db_type - MHSI_DIR_DB_TYPE.
 *
 *  \return         None.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For MHSI Profile.
 ******************************************************************************/
void MHSI_NotifyDBStatusUpdate(char *file_name, MHSI_DB_STATUS db_status, MHSI_DIR_DB_TYPE db_type)
{
    MHSI_CONFIG_STORAGE_INFO    storage_cfg_info;

    MHSI_DECLARE_FUNCTION("MHSI_NotifyDBStatusUpdate");
    MHSI_LOG_FN_ENTRY();

    if (NotifyFileStatusUpdateHandler != NULL)
    {
         (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);
         strcat((char *)storage_cfg_info.path, (const char *)storage_cfg_info.dcmp_path);
         MHSI_LOG_INFO1(("NotifyFileStatusUpdateHandler file [%s] with status=%d & db_type=%d", 
            file_name, db_status, db_type));         
         NotifyFileStatusUpdateHandler(file_name, (char *)storage_cfg_info.path, db_status, db_type);
    }
    else
    {
         MHSI_LOG_ERROR(("NotifyFileStatusUpdateHandler handler is not registered "));
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : MHSI_NotifyDBScheduleStatusUpdate
 ******************************************************************************/
 /*!
 *  \brief          This function notifies the MHSI_DB update via registered handler.
 *
 *  \param[in]    DBScheduleStatus - MHSI_DB_SCHEDULE_STATUS.
 *                db_type - MHSI_DIR_DB_TYPE.
 *
 *  \return         None.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For MHSI Profile.
 ******************************************************************************/
void MHSI_NotifyDBScheduleStatusUpdate(MHSI_DB_SCHEDULE_STATUS  DBScheduleStatus,
                                                     MHSI_DIR_DB_TYPE         db_type)
{
    MHSI_DECLARE_FUNCTION("MHSI_NotifyDBScheduleStatusUpdate");
    MHSI_LOG_FN_ENTRY();

    if (NotifyScheduleStatusUpdateHandler != NULL)
    {
        NotifyScheduleStatusUpdateHandler(DBScheduleStatus, db_type);
    }
    else
    {
         MHSI_LOG_ERROR(("NotifyScheduleStatusUpdateHandler handler is not registered "));
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : MHSIAPICloseDB
 ******************************************************************************/
 /*!
 *  \brief          This function closes the MHSI_DB.
 *
 *  \param[in]    file_name - File name of MHSI_DB.
 *
 *  \param[in]    path - Path of MHSI_DB.
 *
 *  \param[in]    db_category - Directory DB category.
 *
 *  \return         status of the closure of MHSI_DB.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/
void MHSIAPICloseDB(const char *file_name, const char *path, MHSI_DIR_DB_TYPE db_category)
{
    STATUS status = OK;
    char full_file_name[128] = "\0";

    MHSI_DECLARE_FUNCTION("MHSIAPICloseDB");
    MHSI_LOG_FN_ENTRY();

    if (MHSI_DIR_DB_BASIC == db_category)
    {
        sprintf(full_file_name,"%s%s",path,file_name);

        MHSI_LOG_INFO1(("MHSIAPICloseDB: MHSI_DIR_DB_BASIC full_file_name [%s]", full_file_name));

        /* First handle the difference in the 2 db's. */
        MHSI_QC_HandleCloseDB(full_file_name);

        /* Now, delete the old db completely. */
        MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,full_file_name);
    }
    else
    {
#ifdef ENABLE_IBSI_RMD
        MHSI_LOG_INFO1(("MHSIAPICloseDB: MHSI_DIR_DB_RMD file_name [%s]", file_name));
        RMD_ProcessCloseAck(file_name);
#endif
    }

    MHSI_LOG_FN_EXIT(status);
    return(status);
}

/*******************************************************************************
 *  Function Name : MHSIAPIDBOpened
 ******************************************************************************/
 /*!
 *  \brief          This function is called when dCTAP notifies that the new directory reading is completed.
 *                   This is an indication to MW to send the close notification to the older version of db.
 *
 *  \param[in]    file_name - File name of MHSI_DB.
 *
 *  \param[in]    path - Path of MHSI_DB.
 *
 *  \param[in]    db_category - Directory DB category.
 *
 *  \return         None
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/
void MHSIAPIDBOpened(const char *file_name, const char *path, MHSI_DIR_DB_TYPE db_category)
{
    MHSI_DECLARE_FUNCTION("MHSIAPIDBOpened");
    MHSI_LOG_FN_ENTRY();

    if (MHSI_DIR_DB_BASIC == db_category)
    {
        MHSI_LOG_INFO1(("MHSIAPIDBOpened: MHSI_DIR_DB_BASIC file_name [%s]", file_name));
        /* No action required */
    }
    else
    {
#ifdef ENABLE_IBSI_RMD
        MHSI_LOG_INFO1(("MHSIAPIDBOpened: MHSI_DIR_DB_RMD file_name [%s]", file_name));
        RMD_ProcessOpenAck(file_name);
#endif
    }
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

