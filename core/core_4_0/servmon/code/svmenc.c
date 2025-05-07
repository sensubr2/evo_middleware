/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHSI
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmenc.c
*  Author              :  Akash
*  Originated          :  12/05/17
*
*  Description         : This file is having the interfaces used by DBMAN to
*                        post events to SVM when there is a language change.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   Sairam G  $$Date:   Jul 03 2010 14:48:56  $
*
******************************************************************************/

/* Includes */
#include "stdint.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "xt_t048.h"
#include "hditype.h"
#include "device.h"
#include "apitype.h"
#include "apisienq.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "database.h"
#include "xconn.h"
#include "svmenc.h"
#include "coredbg.h"

/* Listner for notifying the siganl state */
static ENC_SIGNAL_STATUS_LISTENER f_registered_state_cb_fn = NULL;
/* Listner for notifying the common xconnection */
static ENC_CONNECTION_CHANGE_LISTENER f_registered_connection_cb_fn = NULL;


void APIRegisterENCCallback(ENC_SIGNAL_STATUS_LISTENER state_cb_fn,
                            ENC_CONNECTION_CHANGE_LISTENER connection_cb_fn)
{
    ENC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIRegisterENCCallback done"));

    f_registered_state_cb_fn = state_cb_fn;
    f_registered_connection_cb_fn = connection_cb_fn;
}


/*******************************************************************************
 *  Function Name : SVM_MHSI_HandleSignalStatus
 ******************************************************************************/
 /*!
 *  \brief          This function informs MHSI about the signal status for the
 *                  particular xconnection
 *
 *  \param[in]      Xconnection - Xconnection value for which signal status is sent
 *  \param[in]      signal_status - signal locked or unlocked
 *
 *  \return         None
 *
 ******************************************************************************/
void SVM_ENC_HandleSignalStatus(uint32_t xconn, SVM_ENC_SIGNAL_STATUS signal_status)
{

    ENC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_ENC_HandleSignalStatus",
                "xconn %d signal_status %u",
                xconn,
                signal_status));

    if (f_registered_state_cb_fn)
    {
        f_registered_state_cb_fn(xconn, signal_status);
    }
}

/*******************************************************************************
 *  Function Name : SVM_ENC_UpdateCommonXConnection
 ******************************************************************************/
 /*!
 *  \brief          This function uses the given Xconnection if it is valid,
 *                  then suspends and resumes MHSI.
 *
 *  \param[in]      Xconnection - Used to suspend and resume MHSI.
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \pre            MHSI should be in Running state.
 *
 *  \post           MHSI will be suspended and then resumed with the new
 *                  Xconnection.
 *
 ******************************************************************************/
void SVM_ENC_UpdateCommonXConnection(uint32_t common_xconn)
{
    ENC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_ENC_UpdateCommonXConnection",
                "common_xconn %d",
                common_xconn ));

    if (f_registered_connection_cb_fn)
    {
        f_registered_connection_cb_fn(common_xconn);
    }
}
