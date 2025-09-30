/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :
*  File Name           :    cacore.c
*  Author              :
*  Originated          :    23 Dec 2011
*
*  Description         : Contains CASM configuration/CA miscellaneous functions
*                      :
*
******************************************************************************/

/*Introduced to remove the PC LINT warnings*/
#if CORE >= 40
#define CORE_4_USED
#endif

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* Verifier includes */
#include "_n3t008.h"
#include "n3t009.h"

/* API includes */
#include "apicagen.h"
#ifdef CORE_4_USED
#include "apixdbg.h"
#endif

/* Intermodule includes*/
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "ca_core.h"
#include "gca_int.h"
#include "can3app.h"
#include "pmtclass.h"
#ifndef MOR_MAKEFILE_COMPILATION
#include "bld_opt.h"
#endif /* MOR_MAKEFILE_COMPILATION */
#include "casm_ev.h"

/* HDI includes */
#include "hdiboot.h"
#include "hdisys.h"
#include "coretask.h"

#define CA_IDENT_NUMBER_OFFSET  4

extern OS_EVENT *CASM_EV_QUEUE;

extern NDS_STATUS GetIrdIdentifier(X_RX_IDENTIFIER *ird_ident);
extern void CaOutputDebug(unsigned char *text);
extern void CORE_GetIrdCaNumber(uint32_t *ca_number);

/******************************************************************************
 *
 *  Function Name : X_GetIrdSerialNumber
 *  Description   : This function will get the IRD serialisation number from
 *                : the IRD
 *
 *  Parameters    : NDS_ULONG *ird_serial_number
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_GetIrdSerialNumber(NDS_ULONG *ird_serial_number)
{
#ifndef HARDCODED_SERIAL_NUMBER
    UBYTE *ca_ident_no;
#endif

#ifdef CA_DEBUG
    unsigned char debug_text[128];
    sprintf((char *)&debug_text[0], "GCA: IRD Serial Number");
                CaDebugPrintLine(&debug_text[0]);
#endif /* CA_DEBUG */

#ifdef HARDCODED_SERIAL_NUMBER
    *ird_serial_number = HARDCODED_SERIAL_NUMBER;
#else
       CORE_GetIrdCaNumber(ird_serial_number);
#endif

    return(OK);
    }

/******************************************************************************
 *
 *  Function Name : X_GetIrdIdentifier
 *  Description   : This function gets the IRD hardware and software
 *                : verification from the IRD
 *
 *  Parameters    : X_RX_IDENTIFIER *ird_ident
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_GetIrdIdentifier(X_RX_IDENTIFIER *ird_ident)
{
    return GetIrdIdentifier(ird_ident);
}

/******************************************************************************
 *
 *  Function Name : X_GetCurrentGMTDateTime
 *  Description   : This function gets the current GMT time from the IRD
 *
 *  Parameters    : X_DATETIME *dt
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_GetCurrentGMTDateTime(X_DATETIME *dt)
{
    struct tm gmt_time;

    if(CORE_GetCurrentTime(&gmt_time) == OK)
    {
        /* year is measured from 1900 but Verifier requires year from 0 */
        dt->year    = (NDS_USHORT)gmt_time.tm_year + 1900;
        dt->month   = (NDS_USHORT)gmt_time.tm_mon;
        dt->day     = (NDS_USHORT)gmt_time.tm_mday;
        dt->hours   = (NDS_USHORT)gmt_time.tm_hour;
        dt->minutes = (NDS_USHORT)gmt_time.tm_min;
        dt->seconds = (NDS_USHORT)gmt_time.tm_sec;
        return(OK);
        }
    return(NOT_OK);
}

/******************************************************************************
 *
 *  Function Name : CaDebugPrintLine
 *  Description   : This function sends debug information to the low speed
 *                : data port of the IRD
 *
 *  Parameters    : unsigned char *text
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void CaDebugPrintLine(unsigned char *text)
{
#ifdef VERIFIER_DEBUG
  CaOutputDebug(text);
#endif
}

#ifndef VG_SESSION_SUPPORT
/******************************************************************************
 *
 *  Function Name : X_SetCasId
 *  Description   : This function sets the casID
 *
 *  Parameters    : NDS_USHORT cas_id
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/

NDS_STATUS X_SetCasId(NDS_USHORT cas_id)
    {
    OSQPostPayload(CASM_EV_QUEUE, CA_EV_SET_CAS_ID, &cas_id, sizeof(cas_id));

    return OK;
}
#endif /*VG_SESSION_SUPPORT*/

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
/******************************************************************************
 *  Function Name : CA_SetGatewayToClientCADRMViewingStatus
 *  Description   : This function changes the task context to CASM to post viewing status to App
 *  Parameters    : PL_GATEWAY_CLIENT_CADRM_VIEWING_STATUS *viewing_status
 *  Returns       : void
 ******************************************************************************/
void CA_SetGatewayToClientCADRMViewingStatus(PL_GATEWAY_CLIENT_CADRM_VIEWING_STATUS *viewing_status)
{
    if(viewing_status != NULL)
    {
        SendCasmEvent(CA_EV_GATEWAY_CLIENT_CADRM_VIEWING_STATUS, (void *)viewing_status, sizeof(PL_GATEWAY_CLIENT_CADRM_VIEWING_STATUS));
    }
}

/******************************************************************************
 *  Function Name : SendGatewayToClientCADRMViewingStatusToApp
 *  Description   : This function post viewing status to App from CASM
 *  Parameters    : void *payload
 *  Returns       : void
 ******************************************************************************/
void SendGatewayToClientCADRMViewingStatusToApp(void *payload)
{
    PL_GATEWAY_CLIENT_CADRM_VIEWING_STATUS *ca_drm_status = (PL_GATEWAY_CLIENT_CADRM_VIEWING_STATUS *)payload;
    PL_CA_CARD_STATUS           ca_card_payload = {0};
    PL_CADRM_VIEWING_STATUS     pl_cadrm_viewing_status = {{0}};
    static ULONG                last_card_status = CA_CARD_READY;

    /*In IP Client box we receive card status, ca/drm viewing status from gateway. These status are notified to application to handle */

    if(ca_drm_status->ca_card_error != last_card_status)
    {
        /*Post card status to application*/
        ca_card_payload.card_type = CA_VIEWING_CARD;
        ca_card_payload.card_status = ca_drm_status->ca_card_error;
        last_card_status = ca_drm_status->ca_card_error;

        OSQEasyPost(&ca_card_payload, sizeof(ca_card_payload),
                    APP_EV_QUEUE, OSGetTaskID(),
                    APP_TASK, EV_CA_CARD_STATUS);
    }

    pl_cadrm_viewing_status.xconnection = (void *)ca_drm_status->xconnection;
    pl_cadrm_viewing_status.generic_event_ref.type = CADRM_EVENT_REF_TYPE_DVB_EVENT;
    pl_cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref = ca_drm_status->dvb_ref;
    pl_cadrm_viewing_status.viewing_problem_ca[0] = ca_drm_status->ca_viewing_problem;
    pl_cadrm_viewing_status.viewing_problem_drm[0] = ca_drm_status->drm_viewing_problem;

    pl_cadrm_viewing_status.stream_types = (CA_STREAM_TYPE_VIDEO_MASK | CA_STREAM_TYPE_AUDIO_MASK);

    /*Post DRM viewing problem to application */
    pl_cadrm_viewing_status.encryption_type = CADRM_ENCRYPTION_TYPE_DRM;

    OSQEasyPost(&pl_cadrm_viewing_status, sizeof(pl_cadrm_viewing_status),
                APP_EV_QUEUE, OSGetTaskID(),
                APP_TASK, EV_CADRM_VIEWING_STATUS);

    /*Post CA viewing problem to application */
    pl_cadrm_viewing_status.encryption_type = CADRM_ENCRYPTION_TYPE_CA;

    OSQEasyPost(&pl_cadrm_viewing_status, sizeof(pl_cadrm_viewing_status),
                APP_EV_QUEUE, OSGetTaskID(),
                APP_TASK, EV_CADRM_VIEWING_STATUS);

}
#endif


