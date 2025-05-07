/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  Pscsvm.c
*  Author              :  Karina Markarian
*  Originated          :  14 September 2001
*
*  Description         :  Implements interface between PSC and Service Monitor
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.49  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:52:44  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdievent.h"
#include "hdisys.h"
#include "hdiusrio.h"
#ifdef ENABLE_SYNC_AND_GO
#include "hdishim_transcoder.h"
#endif

/* CEB L includes. */
#ifdef ENABLE_RCE_SUPPORT
#include "cebl_api.h"
#endif /* ENABLE_RCE_SUPPORT */

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"

#ifdef ENABLE_RCE_SUPPORT
#include "api_cmm.h"
#endif /* ENABLE_RCE_SUPPORT */

#include "locator.h"

/* Intermodule includes*/
#include "coretask.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xtvfsapi.h"
#include "coredbg.h"
#include "svmevent.h"
#include "dvb.h"
#include "ca_crypto.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "stepscan.h"
#include "fav_hndl.h"
#include "file_hdl.h"
#include "svmmhc.h"
#include "nwplbsi.h"
#ifdef ENABLE_SYNC_AND_GO
#include "transcoder.h"
#endif /* ENABLE_SYNC_AND_GO */
#include "svmdiags.h"
#include "svmmain.h"
#include "hdwrctrl.h"

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
#include "svm_xcon_resmon.h"
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef ENABLE_MEDIA_GATEWAY
#include "network_cons.h"
#endif

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#ifdef ENABLE_DIAG_BDL_PROBE
#include "diag_bdl_probe.h"
#endif /*ENABLE_DIAG_BDL_PROBE*/

#ifdef SPIN_LED_SUPPORTED
/* Various speed defined used for Spin LED in trick mode */
#define SPIN_LED_NORMAL_PLAY    (XLED_SPEED_DEFAULT)
#define SPIN_LED_PAUSE            (XLED_SPEED_PAUSE)

#define SPIN_LED_SLOW_REWIND_BY_2    (XLED_SPEED_REVERSE_DEFAULT / 2)
#define SPIN_LED_SLOW_REWIND_BY_4    (XLED_SPEED_REVERSE_DEFAULT / 4)
#define SPIN_LED_SLOW_REWIND_BY_10    (XLED_SPEED_REVERSE_DEFAULT / 10)
#define SPIN_LED_SLOW_FORWAD_BY_2    (XLED_SPEED_DEFAULT / 2)
#define SPIN_LED_SLOW_FORWAD_BY_4    (XLED_SPEED_DEFAULT / 4)
#define SPIN_LED_SLOW_FORWAD_BY_10    (XLED_SPEED_DEFAULT / 10)

#define SPIN_LED_FF_2X            (XLED_SPEED_DEFAULT * 2)
#define SPIN_LED_FF_4X            (XLED_SPEED_DEFAULT * 4)
#define SPIN_LED_FF_6X            (XLED_SPEED_DEFAULT * 6)
#define SPIN_LED_FF_8X            (XLED_SPEED_DEFAULT * 8)
#define SPIN_LED_FF_12X            (XLED_SPEED_DEFAULT * 12)
#define SPIN_LED_FF_16X            (XLED_SPEED_DEFAULT * 16)
#define SPIN_LED_FF_30X            (XLED_SPEED_DEFAULT * 30)
#define SPIN_LED_FF_32X            (XLED_SPEED_DEFAULT * 32)
#define SPIN_LED_FF_64X            (XLED_SPEED_DEFAULT * 64)

#define SPIN_LED_RWD_2X            (XLED_SPEED_REVERSE_DEFAULT * 2)
#define SPIN_LED_RWD_4X            (XLED_SPEED_REVERSE_DEFAULT * 4)
#define SPIN_LED_RWD_6X            (XLED_SPEED_REVERSE_DEFAULT * 6)
#define SPIN_LED_RWD_8X            (XLED_SPEED_REVERSE_DEFAULT * 8)
#define SPIN_LED_RWD_12X        (XLED_SPEED_REVERSE_DEFAULT * 12)
#define SPIN_LED_RWD_16X        (XLED_SPEED_REVERSE_DEFAULT * 16)
#define SPIN_LED_RWD_30X        (XLED_SPEED_REVERSE_DEFAULT * 30)
#define SPIN_LED_RWD_32X        (XLED_SPEED_REVERSE_DEFAULT * 32)
#define SPIN_LED_RWD_64X        (XLED_SPEED_REVERSE_DEFAULT * 64)

#define SPIN_LED_MIN_INTENSITY     (0)
#define SPIN_LED_MAX_INTENSITY    (100)
#endif  /* SPIN_LED_SUPPORTED */


#define SECONDS_IN_MIN      (60)
#define TRANSCODING_BUFFER_TIME_SLICE_IN_MINS   (15)
#define TRANSCODING_BUFFER_TIME_IN_SECONDS      (1)

#ifndef KILOBYTE
#define KILOBYTE                        (1024U)
#endif

#ifndef MSEC_TO_SEC
#define MSEC_TO_SEC                     (1000U)
#endif

#define SELECT_AV_SERVICE_TIMEOUT       (500u)  /* in ticks. equal to 5 second */

/* For every 15 minutes add 1 second buffer for transcoding */
#define TRANSCODING_BUFFER_SIZE_BY_TIME(_SECS_) ((((_SECS_/ SECONDS_IN_MIN)  \
                                                        +  (TRANSCODING_BUFFER_TIME_SLICE_IN_MINS - 1)) \
                                                            / TRANSCODING_BUFFER_TIME_SLICE_IN_MINS) \
                                                                * (TRANSCODING_BUFFER_TIME_IN_SECONDS))

#ifdef LED_BLINK_SUPPORT
#define LED_BLINK_TASK_PRIORITY (210)
#define LED_BLINK_STACK_SIZE (1024)

static UBYTE is_recording_on = FALSE;
static ULONG TaskLEDBlinkStack[0];
static OS_EVENT *ledblink_sem;
#endif /* LED_BLINK_SUPPORT */

#define MAX_APP_INFO_LENGTH  (200)

/* Definition of the notification functions to be called when we need to inform PSC  */
/* about the different states of the xconnection - defined in xt48 header */

static const CLIENT_HANDLER_LIST Client_PSC =
{
    X48_CONN_Notify_Connected,
    X48_CONN_Notify_Running,
    X48_CONN_Notify_Stopped,
    X48_CONN_Notify_Disconnected,
    X48_CONN_Notify_Eof,
    X48_CONN_Notify_Speed,
    X48_CONN_Notify_Position,
    X48_CONN_Notify_Duration,
    NULL,
    NULL                                /* xconn_notify_service_change */
};

#ifdef ENABLE_MHC_SUPPORT
const CLIENT_HANDLER_LIST Client_MHC =
{
    MHC_CONN_Notify_Connected,
    MHC_CONN_Notify_Running,
    MHC_CONN_Notify_Stopped,
    MHC_CONN_Notify_Disconnected,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to notify service change */
    MHC_CONN_Notify_ServiceChange   /* xconn_notify_service_change */
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
};

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
const CLIENT_HANDLER_LIST Client_SVM_XCON_RESMON =
{
    SVM_XCON_RESMON_Notify_Connected,
    SVM_XCON_RESMON_Notify_Running,
    SVM_XCON_RESMON_Notify_Stopped,
    SVM_XCON_RESMON_Notify_Disconnected,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    SVM_XCON_RESMON_Notify_ServiceChange    /* xconn_notify_service_change */
};
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#endif /* ENABLE_MHC_SUPPORT */

#ifdef LED_BLINK_SUPPORT
extern USHORT CLIENT_GetRecIndicatorBlinkInterval(void);
static void LEDBlinkHandler(void *data);
static XSTATUS InitLEDBlinkTask ( void );
void LEDNotifyRecording(BOOLEAN rec_on);
#endif /* LED_BLINK_SUPPORT */


#ifdef ENABLE_USB_FRONTEND_SUPPORT
extern STATUS XCCheckTunerExists(PRODUCER_DEV_TYPE desc_type);
#endif
XSTATUS CORE_CONN_StopEx (XCONNECTION xconnection, XSTOP_MODE stop_mode, ULONG error_code);

XSTATUS XMW_CONN_IsVideoRecoding (XCONNECTION    xconnection,
                                  XBOOL  *is_video_recording);
XSTATUS XMW_GetFullStreamName ( const XCHAR *dir, XCHAR *fullpath);

/* Local functions*/
static STATUS SelectService(XCONNECTION xconnection, XLOCATOR *src_cfg);
XFRONTEND_TYPE GetXTVTunerTypeFromCoreType(UBYTE core_desc_tag);
static STATUS SelectDeliverySystemFromList(UBYTE *desc_tag_list,UBYTE desc_taglist_len, UBYTE *delivery_tag);

STATUS GetDeliverySystemDescriptorTag(TRANSPORT_REF *transport_ref, UBYTE *delivery_tag);
STATUS UpdateDeliveryDescMaskFromList(UBYTE *desc_tag_list,UBYTE desc_taglist_len, UBYTE *delivery_tag_mask);
 #if defined (ENABLE_HTTP_PLAYER) || defined (ENABLE_ABR_LIVE_STREAMING) || defined (IPSERVICE_ON_MEMORY_FRONTEND)
static void GetNumberOfNwfFrontends(XUCHAR *number_of_frontends);
#endif

#ifdef ENABLE_RCE_SUPPORT
static XSTATUS GetSnapshot (_in_ XCONNECTION xconn,
                             _in_ const XMW_SCREENSHOT_PARAM *in_param,
                             _in_ XUCHAR num_of_params,
                             _out_ XUCHAR *screen_buffer,
                             _in_out_ XULONG *buffer_len);
static CEBL_IMAGE_ENCODING_TYPE ConvertCoreEncodingTypetoCEBType(XMW_SCREENSHOT_ENCODING_TYPE enc_type);
static STATUS ValidateSnapshotParams(_in_ const XMW_SCREENSHOT_PARAM *in_param,
                             _in_ XUCHAR num_of_params);
#endif /* ENABLE_RCE_SUPPORT */

static XFRONTEND_TYPE GetXTVTunerTypeFromAPIFEType(FRONTEND_TYPE front_end_type);

extern STATUS GetFrontendTypes(FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types);
extern STATUS CLIENT_GetDefaultFETypeBasedOnConnectionType(_in_ SOURCE_CONNECTION_TYPE source_connection, _out_ FRONTEND_TYPE* front_end_source);
extern void SVM_NotifyPlayToHttpError(XCONNECTION xcon, ULONG error_code);
extern STATUS SetParentalRating(ULONG xconnection, UBYTE p_rating, XLONG *p_rating_time);

#ifdef ENABLE_MEDIA_GATEWAY
extern HDI_STATUS HDISHIM_SendAppInfo(XCONNECTION xconnection, char *app_info, BOOLEAN is_update);
extern HDI_STATUS HDISHIM_SetGrowingStatus(XCONNECTION xconnection, BOOLEAN growing_status);
extern HDI_STATUS HDISHIM_SetFileVirtualBoundary (TAG tag, ULONG start_pos_in_ms, ULONG end_pos_in_ms);
#endif

#if defined (ENABLE_MEDIA_GATEWAY_CLIENT) || defined(ENABLE_PVR_WITH_DRM)
extern void VGSS_UpdateLicenseDataToVGDRM(XCONNECTION xconn);
#endif

#ifndef RESERVE_EXTRA_IPMC_TUNER_PIP
#define RESERVE_EXTRA_IPMC_TUNER_PIP           (0)
#endif
/*********************************************************************/
/* Function: XMW_CONN_Configure                                      */
/*                                                                   */
/* Description:  Configure an XCONNECTION                            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_IN_USE         the resources required are in use        */
/*     XSTATUS_ASYNCHRONOUS    if a notification is expected to follow. */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNID        IN   ID of the connection to be configured       */
/*   XLOCATOR       IN   Src of the connection                       */
/*   XLOCATOR       IN   Destination of the connection.              */
/*   XCONNECTION*   OUT  unique handle that identifies this          */
/*                       configuration                               */
/*   XCONNECTION    IN     Existing Xconnection to share a resource     */
/*                         with. For non sharing == XCONNECTION_INVALID*/
/*   XRESOURCE_TYPE  IN     Bit mask of which type of resource to share.*/
/*********************************************************************/
XSTATUS XMW_CONN_Configure ( XCONNID       conn_id,
                            const XLOCATOR      *src_cfg,
                            const XLOCATOR      *dest_cfg,
                                  XCONNECTION   *new_connection,
                                  XCONNECTION   existing_connection,
                                  XRESOURCE_TYPE resource_to_share )
{
    XSTATUS xstatus = NOT_OK;

#ifdef ENABLE_MHC_SUPPORT
    NOTIFICATION_CLIENT_LIST   clientHandlerLlist = {0};
    NOTIFICATION_HANDLER_LIST  mhcHandlerList =  {CLIENT_MHC,{0}};
    NOTIFICATION_HANDLER_LIST  pscHandlerLlist = {CLIENT_PSC,{0}};
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    NOTIFICATION_HANDLER_LIST  resmonHandlerList = {CLIENT_SVM_XCON_RESMON,{0}};
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
#else
    NOTIFICATION_HANDLER_LIST  pscHandlerLlist = {CLIENT_PSC,{0}};
#endif

#ifdef ENABLE_MHC_SUPPORT
    clientHandlerLlist.num_clients = NUM_DEFAULT_CLIENTS;

    /* Handlers to be used to notify for XConn status */
    pscHandlerLlist.tag = CLIENT_PSC;
    pscHandlerLlist.xconn_notify_handler = Client_PSC;
    clientHandlerLlist.hndlr_list[0] = pscHandlerLlist;

    mhcHandlerList.tag = CLIENT_MHC;
    mhcHandlerList.xconn_notify_handler = Client_MHC;
    clientHandlerLlist.hndlr_list[1] = mhcHandlerList;

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    /* Add XCON Resource Monitor observer */
    if (clientHandlerLlist.num_clients < XC_MAX_NOTIFICATION_HANDLERS)
    {
        resmonHandlerList.tag = CLIENT_SVM_XCON_RESMON;
        resmonHandlerList.xconn_notify_handler = Client_SVM_XCON_RESMON;
        clientHandlerLlist.hndlr_list[clientHandlerLlist.num_clients] = resmonHandlerList;
        clientHandlerLlist.num_clients++;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "XMW_CONN_Configure",
                          "Maximum clients %u reached",
                          XC_MAX_NOTIFICATION_HANDLERS));
    }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

    xstatus = CORE_CONN_Configure(conn_id,src_cfg,dest_cfg,new_connection,
                            existing_connection,resource_to_share,&clientHandlerLlist);

#else

    /* we need to register the PSC handler list as this function is called only by PSC */
    pscHandlerLlist.tag =  CLIENT_PSC;
    pscHandlerLlist.xconn_notify_handler = Client_PSC;

    xstatus = CORE_CONN_Configure(conn_id,src_cfg,dest_cfg,new_connection,
                                existing_connection,resource_to_share,&pscHandlerLlist);
#endif

    return(xstatus);
}


/***********************************************************************/
/* Function: XMW_CONN_Id_Possible                                      */
/*                                                                     */
/* Description:  Check to see if it is possible to build a connection  */
/*               based on the XCONNID given.                           */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XCONNID        IN   ID of the connection to be checked            */
/*   XBOOL*         OUT  whether the connection is possible            */
/***********************************************************************/
XSTATUS XMW_CONN_Id_Possible (XCONNID  conn_id, XBOOL *possible)
{
    conn_id = conn_id;       /*To Solve PCLint warning 715:Symbol not referenced*/
    possible = possible;     /*To Solve PCLint warning 715:Symbol not referenced*/
    /* This function is to check if some XCONNID is supported by
    the STB. We are returning always OK, supposing that the hardware
    provides at least two front-ends, three demuxes, etc... */
    return XSTATUS_OK;
}


/*********************************************************************/
/* Function: XMW_CONN_GetConnID                                      */
/*                                                                   */
/* Description:  Get the XCONNID that is implemented by this         */
/*               connection                                          */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNECTION    IN   connection in question                      */
/*   XCONNID*       OUT  XCONNID that is configured                  */
/*********************************************************************/
XSTATUS XMW_CONN_GetConnID (XCONNECTION xconnection, XCONNID *conn_id)
{
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;

    XCGetLock();
    if (XCGetXconnId(xconnection, conn_id) == OK)
    {
        xstatus = XSTATUS_OK;
    }

    XCFreeLock();

    return(xstatus);
}


/*********************************************************************/
/* Function: XMW_CONN_Run                                            */
/*                                                                   */
/* Description:  Activates an XCONNECTION.                           */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_IN_USE         the resources required are in use        */
/*   XSTATUS_ASYNCHRONOUS    if a notification is expected to follow  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNECTION    IN   connection to be activated                  */
/*********************************************************************/
XSTATUS XMW_CONN_Run (XCONNECTION xconnection)
{
    SVM_PL_RUN_XCONN   payload;
    XC_STATE_MACHINE xc_state;
    XSTATUS xstatus;
    STATUS status;
    XCONNTYPE xconn_type;
    ULONG msg_ev = SVM_EV_RUN_XCONN;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_Run","CCA conn %d", xconnection));

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_Run", "---- ( X - %u ) ----", xconnection));

    XCGetLock();
    status = XCIsValid(xconnection, &xc_state);
    XCFreeLock();

    if (status != OK) /* check for xconnection to be valid */
    {
        xstatus = XSTATUS_PARAM_ERROR;
    }
    else if ((xc_state != XC_CONFIGURED) && (xc_state != XC_ESTABLISHED))
    {
        xstatus = XSTATUS_ERROR;
    }
    else
    {
        /* Set payload information */
        payload.xconnection = xconnection;

        XCGetXconnType(xconnection, &xconn_type);

        if (XCONNTYPE_TRANSFER_TO_NETWORK == xconn_type)
        {
            msg_ev = SVM_EV_RUN_PSEUDO_XCONN;
        }

        /* Post message to start ActionRunXConnection in SVM_TASK */
        if (OSQEasyPost(&payload, sizeof(SVM_PL_RUN_XCONN), SVM_EV_QUEUE, PSC_TASK, SVM_TASK,
                        msg_ev) == OK)
        {
            xstatus = XSTATUS_ASYNCHRONOUS;
        }
        else
        {
            xstatus = XSTATUS_ERROR;
        }
    }

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_Run","CCA conn %d status 0x%X", xconnection, xstatus));

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_Run", "Returns - 0x%X", xstatus));

    return(xstatus);

    /* Although XSTATUS_IN_USE is defined in 048 interfaces it will be never
    returned because if an x-connection is open, the resources will be available */
}


/*********************************************************************/
/* Function: XMW_CONN_IsRunning                                      */
/*                                                                   */
/* Description:  Find out if connection is currently active.         */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNECTION    IN   connection to be checked                    */
/*   XBOOL*         OUT  whether the connection is active            */
/*********************************************************************/
XSTATUS XMW_CONN_IsRunning (XCONNECTION xconnection, XBOOL *running)
{
    XC_STATE_MACHINE xc_state;
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;

    XCGetLock();
    if (XCIsValid(xconnection, &xc_state) == OK)
    {
        xstatus = OK;

        if (xc_state == XC_RUNNING)
        {
            *running = XTRUE;
        }
        else
        {
            *running = XFALSE;
        }
    }
    XCFreeLock();

    return(xstatus);
}


/***********************************************************************/
/* Function: CORE_CONN_StopEx                                             */
/*                                                                     */
/* Description:  Stops streaming on connection, but doesn't break it.  */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ASYNCHRONOUS    if a notification is expected to follow    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XCONNECTION    IN   connection to be stopped                      */
/*   XSTOP_MODE     IN   how to stop the connection.                   */
/*   ULONG          IN   error code on stopping                        */
/***********************************************************************/
XSTATUS CORE_CONN_StopEx (XCONNECTION xconnection, XSTOP_MODE stop_mode, ULONG error_code)
{
    SVM_PL_STOP_XCONN   payload;
    XSTATUS xstatus;
    XC_STATE_MACHINE xc_state;
    STATUS status;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_StopEx","CCA conn %d", xconnection));

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "CORE_CONN_StopEx",
                        "---- ( X - %u, Mode - %u error_code %u) ----",
                        xconnection,
                        stop_mode,
                        error_code));

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 1", "CORE_CONN_StopEx for Xconnection %u", xconnection));

    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 2", "CORE_CONN_StopEx for Xconnection %u", xconnection));

    XCGetLock();
    status = XCIsValid(xconnection, &xc_state);
    XCFreeLock();

    if (status != OK) /* check for xconnection to be valid */
    {
        xstatus = XSTATUS_PARAM_ERROR;
    }
    else if (xc_state < XC_CONFIGURED)     /* xconn not configured */
    {
        xstatus = XSTATUS_ERROR;
    }
    else
    {
        /* Set payload information */
        payload.xconnection = xconnection;
        payload.stop_mode = stop_mode;
        payload.error_code  = error_code;

        /* Post message to start ActionStopXConnection in SVM_TASK */
        if (OSQEasyPost(&payload, sizeof(SVM_PL_STOP_XCONN), SVM_EV_QUEUE, PSC_TASK, SVM_TASK,
            SVM_EV_STOP_XCONN) == OK)
        {
            xstatus = XSTATUS_ASYNCHRONOUS;
        }
        else
        {
            xstatus = XSTATUS_ERROR;
        }
    }

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_StopEx","CCA conn %d status 0x%X", xconnection, xstatus));

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_StopEx", "Returns - 0x%X", xstatus));

    return(xstatus);
}

/***********************************************************************/
/* Function: XMW_CONN_Stop                                             */
/*                                                                     */
/* Description:  Stops streaming on connection, but doesn't break it.  */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ASYNCHRONOUS    if a notification is expected to follow    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XCONNECTION    IN   connection to be stopped                      */
/*   XSTOP_MODE     IN   how to stop the connection.                   */
/***********************************************************************/
XSTATUS XMW_CONN_Stop (XCONNECTION xconnection, XSTOP_MODE stop_mode)
{
    return (CORE_CONN_StopEx(xconnection, stop_mode, OK));
}


#ifdef ENABLE_CONTENT_STREAMING
/* This interface is temporarily under switch to avoid dependencies. */
/***********************************************************************/
/* Function: XMW_CONN_StopEx                                          */
/*                                                                     */
/* Description:  Stops streaming on connection, but doesn't break it.  */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ASYNCHRONOUS    if a notification is expected to follow   */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XCONNECTION    IN   connection to be stopped                      */
/*   XSTOP_MODE     IN   how to stop the connection.                   */
/*   ULONG          IN   error code on stopping                        */
/***********************************************************************/
XSTATUS XMW_CONN_StopEx (XCONNECTION xconnection, XSTOP_MODE stop_mode, ULONG error_code)
{
    return (CORE_CONN_StopEx(xconnection, stop_mode, error_code));
}
#endif /* ENABLE_CONTENT_STREAMING */


/**********************************************************************/
/* Function: XMW_CONN_FreeConn                                         */
/*                                                                     */
/* Description:  Release the connection.                               */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XCONNECTION    IN   connection to be released                     */
/***********************************************************************/
XSTATUS XMW_CONN_FreeConn (XCONNECTION xconnection)
{
    SVM_PL_FREE_XCONNECTION payload;
    XSTATUS xstatus = XSTATUS_ERROR;
    XC_STATE_MACHINE xc_state;
    STATUS status;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_FreeConn","CCA conn %d", xconnection));

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_FreeConn", "---- ( X - %u ) ----", xconnection));

    XCGetLock();
    status = XCIsValid(xconnection, &xc_state);
    XCFreeLock();

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 5", "XMW_CONN_FreeConn for Xconnection %u", xconnection));

    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 6", "XMW_CONN_FreeConn for Xconnection %u", xconnection));

    if (status != OK) /* check for xconnection to be valid */
    {
        /* If xconnection doesn't exist, it is because the Core has released the
        xconnection already (problem configuring resources). We report status
        OK to the PSC in this case. */
        xstatus = XSTATUS_OK;
    }
    else
    {
        payload.xconnection = xconnection;

#ifdef ENABLE_DIAG_BDL_PROBE
        UBYTE file_locator_tag;
        XCGetConsumerLocatorTag(xconnection, &file_locator_tag);
        if(file_locator_tag == XLOCATOR_TYPE_FILE_BDL)
        {
            DIAG_LOG_BDL_PROBE_XCONN_DESTROY(xconnection);
        }
#endif /*ENABLE_DIAG_BDL_PROBE*/

        /* Post information to free xconnection and resources asynchronously */
        if (OSQEasyPost(&payload, sizeof(SVM_PL_FREE_XCONNECTION), SVM_EV_QUEUE,
            PSC_TASK, SVM_TASK, SVM_EV_FREE_XCONNECTION) == OK)
        {
            xstatus = XSTATUS_ASYNCHRONOUS;
        }
        else
        {
            xstatus = XSTATUS_PARAM_ERROR;
        }
    }

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_FreeConn","CCA conn %d status 0x%X", xconnection, xstatus));

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_FreeConn", "Returns - 0x%X", xstatus));

    return(xstatus);
}

/***********************************************************************/
/* Function: XMW_CONN_IsPending                                        */
/*                                                                     */
/* Description:  Check to see if this connection is pending.           */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XCONNECTION    IN   connection to check                           */
/*   XBOOL*         OUT  whether the connection is pending or not.     */
/***********************************************************************/
XSTATUS XMW_CONN_IsPending (XCONNECTION  connection, XBOOL *pending)
{
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;
    STATUS status;
    XC_STATE_MACHINE xc_state;

    XCGetLock();
    status = XCIsValid(connection, &xc_state);
    XCFreeLock();

    if(status == OK)
    {
        if (xc_state == XC_PENDING)
        {
            *pending = XTRUE;
        }
        else
        {
            *pending = XFALSE;
        }
        xstatus = XSTATUS_OK;
    }

    return(xstatus);
}


/***********************************************************************/
/* Function: XMW_SETUP_SetFavoriteAudioLangs                           */
/*                                                                     */
/* Description: Setup the Preferred Audio Language(s)                  */
/*               (NOTE: This is to support the EPG, through XT-T037)   */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XCDATA*        IN      The preferred languages.                   */
/***********************************************************************/
XSTATUS XMW_SETUP_SetFavoriteAudioLangs(XDATA *langs)
{
    /* Note:
    The Core is storing up to 5 languages
    MAX_LANGUAGES_LEN=15 defined in xtype.h.
    If more than 5 are given. XSTATUS_OK is returned anyway. */

    return(WriteFavouritesToNvRam((XCDATA *)(void*)langs, AUDIO_LANGS));
}

/***********************************************************************/
/* Function: XMW_SETUP_GetFavoriteAudioLangs                           */
/*                                                                     */
/* Description: Get the Preferred Audio Language(s)                    */
/*               (NOTE: This is to support the EPG, through XT-T037)   */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XDATA*         IN/OUT  The preferred languages. The length field  */
/*                          of the XDATA* parameter that is passed in  */
/*                          is the maximum available space for data.   */
/***********************************************************************/
XSTATUS XMW_SETUP_GetFavoriteAudioLangs(XDATA *langs)
{
    return(ReadFavouritesFromNvRam(langs, AUDIO_LANGS));
}


/***********************************************************************/
/* Function: XMW_SETUP_SetFavoriteSubtitleLangs                         */
/*                                                                      */
/* Description: Set the Preferred Subtitle Language(s)                  */
/*               (NOTE: This is to support the EPG, through XT-T037)    */
/*                                                                      */
/* Returns:                                                             */
/*   XSTATUS_OK             on successful completion                    */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.     */
/*   XSTATUS_ERROR          otherwise                                   */
/*                                                                      */
/* Parameters:                                                          */
/*   XCDATA*        IN      The preferred languages.                    */
/************************************************************************/
XSTATUS XMW_SETUP_SetFavoriteSubtitleLangs(XDATA *langs)
{
    /* Note:
    The Core is storing up to 5 languages
    MAX_LANGUAGES_LEN=15 defined in xtype.h.
    If more than 5 are given. XSTATUS_OK is returned anyway. */

    return(WriteFavouritesToNvRam((XCDATA *)(void*)langs, SUBTITLE_LANGS));
}


/************************************************************************/
/* Function: XMW_SETUP_GetFavoriteSubtitleLangs                         */
/*                                                                      */
/* Description: Get the Preferred Subtitle Language(s)                  */
/*               (NOTE: This is to support the EPG, through XT-T037)    */
/*                                                                      */
/* Returns:                                                             */
/*   XSTATUS_OK             on successful completion                    */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.     */
/*   XSTATUS_ERROR          otherwise                                   */
/*                                                                      */
/* Parameters:                                                          */
/*   XDATA*         IN/OUT  The preferred languages. The length field   */
/*                          of the XDATA* parameter that is passed in   */
/*                          is the maximum available space for data.    */
/************************************************************************/
XSTATUS XMW_SETUP_GetFavoriteSubtitleLangs(XDATA *langs)
{
    return(ReadFavouritesFromNvRam(langs, SUBTITLE_LANGS));
}


/***********************************************************************/
/* Function: XMW_SETUP_SetClosedCaptions                               */
/*                                                                     */
/* Description: Turn the Closed Captions to on/off                     */
/*               (NOTE: This is to support the EPG, through XT-T037)   */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XBOOL          IN      Turn Closed Captions on/off.               */
/***********************************************************************/
XSTATUS XMW_SETUP_SetClosedCaptions (XBOOL on)
{
    on = on;   /*To Solve PCLint warning 715:Symbol not referenced*/
    return XSTATUS_ERROR;
}


/**********************************************************************/
/* Function: XMW_SETUP_GetClosedCaptions                              */
/*                                                                    */
/* Description: Find out if the Closed Captions are on/off.           */
/*               (NOTE: This is to support the EPG, through XT-T037)  */
/*                                                                    */
/* Returns:                                                           */
/*   XSTATUS_OK             on successful completion                  */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.   */
/*   XSTATUS_ERROR          otherwise                                 */
/*                                                                    */
/* Parameters:                                                        */
/*   XBOOL*         OUT     Are Closed Captions on/off.               */
/**********************************************************************/
XSTATUS XMW_SETUP_GetClosedCaptions(XBOOL *on)
{
    on = on;    /*To Solve PCLint warning 715:Symbol not referenced*/
    return XSTATUS_ERROR;
}


/***********************************************************************/
/* Function: XMW_SETUP_SetShowRedundantSubtitle                        */
/*                                                                     */
/* Description: show/hide redundant subtitles.                         */
/*              Redundant subtitles are subtitles that are in the      */
/*              language as the audio.                                 */
/*               (NOTE: This is to support the EPG, through XT-T037)   */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XBOOL          IN      Turn redundant subtitles on/off.           */
/***********************************************************************/
XSTATUS XMW_SETUP_SetShowRedundantSubtitle(XBOOL show)
{
    show = show;    /*To Solve PCLint warning 715:Symbol not referenced*/
    /* managed by API  - no need to implement here*/
     return XSTATUS_ERROR;
}


/***********************************************************************/
/* Function: XMW_SETUP_GetShowRedundantSubtitle                        */
/*                                                                     */
/* Description: are we showing/hiding redundant subtitles.             */
/*              Redundant subtitles are subtitles that are in the      */
/*              language as the audio.                                 */
/*               (NOTE: This is to support the EPG, through XT-T037)   */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XBOOL          OUT     state of redundant subtitles.              */
/***********************************************************************/
XSTATUS XMW_SETUP_GetShowRedundantSubtitle(XBOOL *show)
{
    show = show;    /*To Solve PCLint warning 715:Symbol not referenced*/
   /* managed by API - no need to implement here */
   return XSTATUS_ERROR;
}


/***********************************************************************/
/* Function: XMW_CONN_GetAvailableAudioLangs                           */
/*                                                                     */
/* Description:  Get Audio languages available on this connection.     */
/*               (NOTE: This is to support the EPG, through XT-T037)   */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XCONNECTION    IN      connection to check                        */
/*   XDATA*         IN/OUT  the languages that are available           */
/*                          The length field of the XDATA* parameter   */
/*                          that is passed in is the maximum           */
/*                          available length for the data.             */
/***********************************************************************/
XSTATUS XMW_CONN_GetAvailableAudioLangs(XCONNECTION connection, XDATA *langs)
{
    connection = connection;/*To Solve PCLint warning 715:Symbol not referenced*/
    langs = langs;          /*To Solve PCLint warning 715:Symbol not referenced*/
   /* was decided to leave as a stub for now (Matthew Howe) */
    return XSTATUS_OK;
}


/**********************************************************************/
/* Function: XMW_CONN_GetAvailableSubtitleLangs                        */
/*                                                                     */
/* Description:  Get Subtitle languages available on this connection.  */
/*               (NOTE: This is to support the EPG, through XT-T037)   */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XCONNECTION    IN      connection to check                        */
/*   XDATA*         IN/OUT  the languages that are available           */
/*                          The length field of the XDATA* parameter   */
/*                          that is passed in is the maximum           */
/*                          available length for the data.              */
/***********************************************************************/
XSTATUS XMW_CONN_GetAvailableSubtitleLangs(XCONNECTION connection, XDATA *langs)
{
    connection = connection;/*To Solve PCLint warning 715:Symbol not referenced*/
    langs = langs;          /*To Solve PCLint warning 715:Symbol not referenced*/
    /* was decided to leave as a stub for now (Matthew Howe) */
    return XSTATUS_OK;
}


/***********************************************************************/
/* Function: XMW_CONN_GetAvailableClosedCaptionLangs                   */
/*                                                                     */
/* Description:  Get caption languages available on this connection.   */
/*               (NOTE: This is to support the EPG, through XT-T037)   */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XCONNECTION    IN      connection to check                        */
/*   XDATA*         IN/OUT  the languages that are available           */
/*                          The length field of the XDATA* parameter   */
/*                          that is passed in is the maximum           */
/*                          available length for the data.             */
/***********************************************************************/
XSTATUS XMW_CONN_GetAvailableClosedCaptionLangs(XCONNECTION connection, XDATA *langs)
{
    connection = connection;/*To Solve PCLint warning 715:Symbol not referenced*/
    langs = langs;          /*To Solve PCLint warning 715:Symbol not referenced*/
    /* was decided to leave as a stub for now (Matthew Howe) */
    return XSTATUS_OK;
}


/*********************************************************************
 * Function: XMW_CONN_IsVideoRecoding
 *
 * Description: Returns whether a video is being recorded on a given
 *                recording xconnection.
 *
 * NOTE - This function is temporary and to be replaced
 *
 * Returns:
 *   XSTATUS_OK             on successful completion
 *   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
 *   XSTATUS_ERROR          otherwise
 *
 * Parameters:
 *   XCONNECTION    IN       The recording xconnection
 *   XBOOL*        OUT         Whether a video is being recorded.
 *********************************************************************/
XSTATUS XMW_CONN_IsVideoRecoding (XCONNECTION    xconnection,
                                  XBOOL  *is_video_recording)
{
    CORE_CONNECTION *pcc;
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;
    CONSUMER_DEV_TYPE cons_dev_type;

    XCGetLock();    /* Lock semaphore because we are going to access directly
                    to core connection parameters */

    /* Get CORE_CONNECTION pointer */
    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        /* Check if this is really a playback xconnection */
        ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
        if(cons_dev_type == CDT_FILE)
        {
            *is_video_recording = (XBOOL)XCIsVideoRecording(pcc->pcons);
            xstatus = XSTATUS_OK;
        }
    }

    XCFreeLock();

    return(xstatus);

}
/*********************************************************************/
/* Function: XMW_LED_Request                                         */
/*                                                                   */
/* Description: Set the status of a front pannel LED.                */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLED_TYPE          IN  The LED to activate/deactivate           */
/*   XBOOL              IN  Whether the LED is to be turned on/off   */
/*********************************************************************/
XSTATUS XMW_LED_Request(XLED_REQUEST  request)
{
    /* TODO - Need to modify this based on the new types */

    LED_TYPE led_type = COMMAND_LED;
    XSTATUS status = XSTATUS_OK;

    switch(request.led_id)
    {
        case XLED_ID_RECORD:
             led_type = RECORD_LED;
			 /* used for rec led blink support */
#ifdef LED_BLINK_SUPPORT
			 if(request.mode == E_XLED_OP_MODE_OFF)
			 {
				 LEDNotifyRecording(FALSE);
			 }
			 else if (request.mode == E_XLED_OP_MODE_ON)
			 {
				 LEDNotifyRecording(TRUE);
			 }
#endif /* LED_BLINK_SUPPORT */
			 /* used for rec led blink support */

             break;

        case XLED_ID_PLAY:
             led_type = PLAY_LED;
             break;

        case XLED_ID_DISK_FULL:
        case XLED_ID_CONFLICT:
             led_type = ALARM_LED;
             break;

        case XLED_ID_SPIN:
#ifndef SPIN_LED_SUPPORTED
            return status;
#else
        {
            HDI_LED_PATTERN led_pattern;
            UBYTE led_intensity = SPIN_LED_MAX_INTENSITY;

            if (request.mode == E_XLED_OP_MODE_ANIMATE)
            {
                switch (request.request_data.speed)
                {
                    case SPIN_LED_NORMAL_PLAY:
                        led_pattern = HDI_LED_PLAY;
                        break;

                    case SPIN_LED_PAUSE:
                        led_pattern = HDI_LED_PAUSE;
                        break;

                    case SPIN_LED_SLOW_REWIND_BY_2:
                    case SPIN_LED_SLOW_REWIND_BY_4:
                    case SPIN_LED_SLOW_REWIND_BY_10:
                        led_pattern = HDI_LED_SLOW_RWD;
                        break;

                    case SPIN_LED_SLOW_FORWAD_BY_2:
                    case SPIN_LED_SLOW_FORWAD_BY_4:
                    case SPIN_LED_SLOW_FORWAD_BY_10:
                        led_pattern = HDI_LED_SLOW_FWD;
                        break;

                    case SPIN_LED_FF_2X:
                        led_pattern = HDI_LED_FAST_FWD1;
                        break;

                    case SPIN_LED_FF_4X:
                        led_pattern = HDI_LED_FAST_FWD2;
                        break;

                    case SPIN_LED_FF_6X:
                    case SPIN_LED_FF_8X:
                        led_pattern = HDI_LED_FAST_FWD3;
                        break;

                    case SPIN_LED_FF_12X:
                    case SPIN_LED_FF_16X:
                    case SPIN_LED_FF_30X:
                    case SPIN_LED_FF_32X:
                    case SPIN_LED_FF_64X:
                        led_pattern = HDI_LED_FAST_FWD4;
                        break;

                    case SPIN_LED_RWD_2X:
                        led_pattern = HDI_LED_REWIND1;
                        break;

                    case SPIN_LED_RWD_4X:
                        led_pattern = HDI_LED_REWIND2;
                        break;

                    case SPIN_LED_RWD_6X:
                    case SPIN_LED_RWD_8X:
                        led_pattern = HDI_LED_REWIND3;
                        break;

                    case SPIN_LED_RWD_12X:
                    case SPIN_LED_RWD_16X:
                    case SPIN_LED_RWD_30X:
                    case SPIN_LED_RWD_32X:
                    case SPIN_LED_RWD_64X:
                        led_pattern = HDI_LED_REWIND4;
                        break;

                    default:
                        led_pattern = HDI_LED_PAUSE;
                        break;
                }
            }
            else
            {
                led_pattern = HDI_LED_STOP;
                led_intensity = SPIN_LED_MIN_INTENSITY;
            }

            if ((status = HDISetLEDRingBehaviour(led_pattern, led_intensity)) != OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_LED_Request","HDISetLEDRingBehaviour(pattern=%d, Intensity=%d) FAILED", led_pattern, led_intensity));
            }
        }
#endif  /* SPIN_LED_SUPPORTED */
             break;

        case XLED_ID_DEMO:
        case XLED_ID_ALL:
            return status;

        default:
             return XSTATUS_PARAM_ERROR;
    }


    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]XMW_LED_Request", "led_type 0x%x", led_type));

    if (request.led_id != XLED_ID_SPIN)
    {
        status = HDIActivateFrontPanelLED(led_type, (BOOLEAN)request.mode);
    }

    if(status != OK)
    {
        if ((status == FEATURE_NOT_SUPPORTED) || (status == HARDWARE_RESTRICTION))
        {
            status = OK;
        }
        else
        {
            status = XSTATUS_ERROR;
        }
    }

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]XMW_LED_Request", "led_type 0x%x, return status %d", led_type, status));

    return status;
}


/*********************************************************************/
/* Function: XMW_WarmBoot                                             */
/*                                                                   */
/*    Description: Invokes a warm boot of the STB.                     */
/*  Returns: None                                                    */
/*  Parameters: None                                                 */
/*********************************************************************/
void XMW_WarmBoot(void)
{
    HDIResetSTB();
}

/*********************************************************************/
/* Function: XMW_CONN_AllowMWStop                                    */
/*                                                                   */
/* Description:  recommends whether the MW may stop streaming on the */
/*               connection for MW actions                           */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNECTION    IN  connection to check                          */
/*   XBOOL          IN  XTRUE if connection may be stopped,          */
/*                      XFALSE if not                                */
/*********************************************************************/
XSTATUS XMW_CONN_AllowMWStop(XCONNECTION connection,
                             XBOOL       is_stop_allowed)
{
    connection = connection;          /*To Solve PCLint warning 715:Symbol not referenced*/
    is_stop_allowed = is_stop_allowed;/*To Solve PCLint warning 715:Symbol not referenced*/
    /* Stub function for NDS Core */
    return (XSTATUS_OK);
}

/* This function may be obsolete - XMW_PROGRAM_GetDuration used now */
XSTATUS XMW_CONN_GetDuration(XCONNECTION xconnection,
                             XDURATION   *pos_milli)
{
    xconnection = xconnection;  /*To Solve PCLint warning 715:Symbol not referenced*/
    pos_milli = pos_milli;      /*To Solve PCLint warning 715:Symbol not referenced*/

    *pos_milli = 0;
    return (XSTATUS_OK);
}

/*********************************************************************/
/* Function: XMW_CONN_GetMWInfo                                      */
/*                                                                   */
/* Description:  get MW connection specific information.             */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNECTION    IN  connection to check                          */
/*   MW_XCONN_INFO  OUT MW connection specific information           */
/*********************************************************************/
XSTATUS XMW_CONN_GetMWInfo(XCONNECTION   connection,
                           MW_XCONN_INFO *pMw_xconn_info)
{
    MW_XCONN_INFO info = {0};

    connection = connection;  /*To Solve PCLint warning 715:Symbol not referenced*/

    if (pMw_xconn_info == NULL)
    {
        return (XSTATUS_PARAM_ERROR);
    }

    /* Stub function for NDS Core */
    *pMw_xconn_info = info;

    return (XSTATUS_OK);
}

/*********************************************************************/
/* Function: XMW_CONN_GetFromTag                                     */
/*                                                                   */
/* Description:  get xconnection from the identifying MW tag.        */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONN_MW_TAG    IN     MW tag identifying the connection        */
/*   XCONNECTION*    OUT    the xconnection matching the tag         */
/*********************************************************************/
XSTATUS XMW_CONN_GetFromTag(XCONN_MW_TAG tag,
                            XCONNECTION  *pConnection)
{
    if (pConnection == NULL)
    {
        return (XSTATUS_PARAM_ERROR);
    }

    /* Stub function for NDS Core */
    *pConnection = tag;

    return (XSTATUS_OK);
}

/*********************************************************************/
/* Function: XMW_CONN_GetTag                                         */
/*                                                                   */
/* Description:  get the identifying MW tag from the xconnection.    */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNECTION     IN     the xconnection                          */
/*   XCONN_MW_TAG*   OUT    MW tag identifying the connection        */
/*********************************************************************/
XSTATUS XMW_CONN_GetTag(XCONNECTION  connection,
                        XCONN_MW_TAG *pTag)
{
    if (pTag == NULL)
    {
        return (XSTATUS_PARAM_ERROR);
    }

    /* Stub function for NDS Core */
    *pTag = connection;

    return (XSTATUS_OK);
}

/*********************************************************************/
/* Function: XMW_CONN_QueryStreamComponent                           */
/*                                                                   */
/* Description:  check if a stream component of a given reference is */
/*               currently running on the xconnection, and get MW    */
/*               information about the running component.            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNECTION              IN  connection to check                */
/*   MW_STREAM_COMPONENT_REF  IN  reference to queried stream        */
/*   XBOOL                    OUT XTRUE if such a component is       */
/*                                currently running in the stream,   */
/*                                XFALSE if not                      */
/*   MW_STREAM_COMPONENT_DATA OUT component specific data            */
/*********************************************************************/
XSTATUS XMW_CONN_QueryStreamComponent(      XCONNECTION               connection,
                                      const MW_STREAM_COMPONENT_REF  *component_ref,
                                            XBOOL                    *pIs_running,
                                            MW_STREAM_COMPONENT_DATA *pComponent_data)
{
    COMPONENT_STATUS comp_status;
    USHORT pid;
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status;

    if ((component_ref == NULL) ||
        (pIs_running == NULL) ||
        (pComponent_data == NULL))
    {
        return (XSTATUS_PARAM_ERROR);
    }

    /* Init values as not running and invalid pid */
    *pIs_running = (XBOOL)FALSE;
    /* Commented out for linking */
    /* pComponent_data->stream_pid = NOT_PRESENT;*/

    XCGetLock();
    status = XCQueryStreamComponent(connection, component_ref->stream_type, &comp_status, &pid);
    XCFreeLock();

    if(status == OK)
    {
        /* Commented out for linking */
        /* pComponent_data->stream_pid = pid; */
        if (comp_status == CS_RUNNING)
        {
            *pIs_running = (XBOOL)TRUE;
        }
        xstatus = XSTATUS_OK;
    }

    return (xstatus);
}


/*********************************************************************/
/* Function: XMW_CONN_GetStreamInfo                                   */
/*                                                                   */
/* Description: Fills the stream related information for a           */
/* given XCONNECTION                                                 */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNECTION*         IN      XCONNECTION for which info needed    */
/*   XSTREAM_INFO*        OUT     reference where the info to be filled*/
/*********************************************************************/

XSTATUS XMW_CONN_GetStreamInfo (_in_  XCONNECTION         connection,
                                _out_ XSTREAM_INFO        *pStream_info)
{
    XSTATUS        status    = XSTATUS_OK;
    XC_STATE_MACHINE xconn_state;

    if (pStream_info == NULL)
    {
        status    = XSTATUS_PARAM_ERROR;
    }
    else
    {
        XCGetLock();
        status    = XCIsValid(connection, &xconn_state);
        XCFreeLock();

        if (status != OK)
        {
            status    = XSTATUS_PARAM_ERROR;
        }
        else
        {
            status    = XSTATUS_OK;
            /* Currently its being hard coded. To be extended */
            pStream_info->transport_type        = XSTREAM_TRANSPORT_TYPE_MPEG2;
            pStream_info->system_type            = XSTREAM_SYSTEM_TYPE_DVB;
            pStream_info->stream_data.reserved    = 0;
        }
    }

    return status;
}

/*************************************************************************************/
/* Function: XMW_CONN_GetStreamComponentInfo                              */
/*                                                                                                              */
/* Description: Gets the stream component reference and extracts         */
/* component info from corresponding locations and                               */
/* returns to xtv                                                                                       */
/*                                                                                                            */
/* Returns:                                                                                              */
/*   XSTATUS_OK             on successful completion                             */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                                                            */
/* Parameters:                                                                                        */
/*   XCONNECTION                       IN      xconnection for which the info is needed */
/*   MW_STREAM_COMPONENT_REF*          IN      component for which the info is needed   */
/*   XBOOL                          OUT     XTRUE if the comp is running else XFALSE */
/*   XSTREAM_COMPONENT_INFO*        OUT     Locator for the file specified             */
/*************************************************************************************/
XSTATUS XMW_CONN_GetStreamComponentInfo (_in_  XCONNECTION                connection,
                                         _in_  MW_STREAM_COMPONENT_REF     *pComponent_ref,
                                         _out_ XBOOL                    *pIs_running,
                                         _out_ XSTREAM_COMPONENT_INFO    *pComponent_info)
{
    XSTATUS            status    = XSTATUS_OK;
    XC_STATE_MACHINE xconn_state;

    if (pComponent_ref == NULL
        || pComponent_info == NULL
        || pIs_running == NULL)
    {
        status    = XSTATUS_PARAM_ERROR;
    }
    else
    {
        XCGetLock();
        status    = XCIsValid(connection, &xconn_state);
        XCFreeLock();

        if (status != OK)
        {
            status    = XSTATUS_PARAM_ERROR;
        }
        else
        {
            status    = XSTATUS_OK;
            /* Currently its being hard coded. To be extended. Refer XMW_CONN_GetStreamInfo also */
            pComponent_info->stream_info.transport_type            = XSTREAM_TRANSPORT_TYPE_MPEG2;
            pComponent_info->stream_info.system_type            = XSTREAM_SYSTEM_TYPE_DVB;
            pComponent_info->stream_info.stream_data.reserved    = 0;

            if ( XCGetStreamComponentInfo(
                                    connection,
                                    pComponent_ref,
                                    pComponent_info,
                                    pIs_running) != OK)
            {
                status = XSTATUS_ERROR;
            }
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CORE_SelectAVService
 *  Description   : Select an audio-visual service. [Selects video, audio, data
 *                  and subtitles components if they are avaialable]
 *  NOTE       : This function is called from psclite, so function prototype
 *                  is only present in pvr.cpp file.
 *  Parameters    : IN: service
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CORE_SelectAVService(XCONNECTION xconnection, XLOCATOR *src_cfg)
{
    SVM_PL_SELECT_AV_SERVICE payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS post_status;
    STATUS return_to_app_status = ERROR;
    DVB_EVENT_REF dvb_event_ref = {0};
    SERVICE_REF    service;
#ifdef ENABLE_USB_FRONTEND_SUPPORT
    PRODUCER_DEV_TYPE device_type = PDT_UNSPECIFIED;
    PL_SERVICE_STATUS req_payload;
    CORE_CONNECTION *pccon;
#endif

    do
    {
        /* reject call if performing a step scan */
        if ( StepScan_IsSearching() == TRUE )
        {
            return_to_app_status = SEARCH_IN_PROGRESS;
            break;
        }

        ConvertXLocatorToDVB (&(src_cfg->type.event), &dvb_event_ref);
/*CQ 01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
        XCGetDeviceTypeFromXLocator(src_cfg, &device_type);

        /*If tuner does not exist for the request, post service status to Engine*/
        if( XCCheckTunerExists(device_type) != OK)
        {
            XCGetCoreConnection(xconnection, &pccon);
            req_payload.status = SS_TUNER_NON_EXISTENT;
            req_payload.service_ref.service_id = dvb_event_ref.service_id;
            req_payload.service_ref.transport_stream_id= dvb_event_ref.transport_stream_id;
            req_payload.service_ref.original_network_id=  dvb_event_ref.original_network_id;
            req_payload.xconnection = xconnection;

            OSQEasyPost(&req_payload, sizeof(PL_SERVICE_STATUS), APP_EV_QUEUE,
                OSGetTaskID(), APP_TASK, EV_SERVICE_STATUS);
            return_to_app_status = OK;
            break;
        }
#endif
        /* Setup payload */

        service.original_network_id = dvb_event_ref.original_network_id;
        service.transport_stream_id = dvb_event_ref.transport_stream_id;
        service.service_id = dvb_event_ref.service_id;

        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_SelectAVService","CCA - %d.%d.%d",
                            service.service_id,
                            service.transport_stream_id,
                            service.original_network_id));

        payload.service_ref = service;
        payload.xconnection = xconnection;
        payload.service_change_on_same_xconn = TRUE;

        /* Post message */
        /* CQ:1921729*/
#ifndef STBS
        /* BEGIN_IRIS_LIVE_FIX_SELECT_SERVICE_TIMEOUT */
        /* PURPOSE: Increase SelectService TIMEOUT to avoid AV Blank */
#if defined(ENABLE_DAI_SDK_SESSION) || defined(IRIS_LIVE_FIX)
        /* In Astro HDZAPPER platforms, we are observing timeout intermittently
         * resulting in AV Blank for the user if service is parental controlled.
         * So increasing TIMEOUT to 5 seconds to get successful tune. Further
         * analysis in progress for SVM_EV_SELECT_AV_SERVICE processing delay.
         */
        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_SELECT_AV_SERVICE),
                                             SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                                             SVM_EV_SELECT_AV_SERVICE, &ret_ev,
                                             &returned_payload, sizeof(returned_payload),
                                             SELECT_AV_SERVICE_TIMEOUT);
#else
        post_status = OSQEasyPostSync(&payload, sizeof(SVM_PL_SELECT_AV_SERVICE),
                                      SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                                      SVM_EV_SELECT_AV_SERVICE, &ret_ev,
                                      &returned_payload, sizeof(returned_payload));
#endif
        /* END_IRIS_LIVE_FIX_SELECT_SERVICE_TIMEOUT */
#else
        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_SELECT_AV_SERVICE),
                                        SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                                        SVM_EV_SELECT_AV_SERVICE, &ret_ev,
                                        &returned_payload, sizeof(returned_payload),
                                        OS_NO_TIMEOUT);
#endif

        if (post_status == OK)
        {
            return_to_app_status = returned_payload.status;
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CORE_SelectAVService",
                              "OSQEasyPostSync FAILED, stat %u", post_status));
        }

    } while (FALSE);
    return(return_to_app_status);
}

/*********************************************************************/
/* Function: XMW_GetFullStreamName                                   */
/*                                                                   */
/* Description:  Returns the full stream name                        */
/*                                                                   */
/* Returns: XSTATUS_OK, XSTATUS_PARAM_ERROR                          */
/*                                                                   */
/* Parameters:                                                       */
/*   XCHAR *        IN   dir Input directoy name                     */
/*   XCHAR *        OUT  fullpath returns the fullpath of the file   */
/*********************************************************************/
XSTATUS XMW_GetFullStreamName ( const XCHAR *dir, XCHAR *fullpath)
{
    XSTATUS xstatus;

    if((dir != NULL) && (fullpath != NULL))
    {
        /* Build the full path */
        sprintf((char *)fullpath, "%s\\stream.str", dir);
        xstatus = OK;
    }
    else
    {
        xstatus = XSTATUS_PARAM_ERROR;
    }

    return(xstatus);
}


/*******************************************************************************
 *
 *  Function Name : XMW_GetNumberOfFrontends
 *  Description   : This function is called by PSC to get total number of
 *                  frontends of given frontend type
 *  Parameters    : [IN] const XFRONTEND_TYPE front_end_type
 *                  [OUT] XUCHAR *number_of_frontends: total number of frontends
 *                        for front_end_type passed as input parameter
 *  Changes       : number_of_frontends
 *  Returns       : XSTATUS_OK: Success
 *                  XSTATUS_ERROR: Failure
 *
 ******************************************************************************/
XSTATUS XMW_GetTotalFrontendsOfType(const XFRONTEND_TYPE front_end_type, XUCHAR *number_of_frontends)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(number_of_frontends != NULL)
    {
        xstatus = XSTATUS_OK;

        switch(front_end_type)
        {
            case XSATELLITE_FRONTEND:
                *number_of_frontends =   (UBYTE)XCGetNumberOfConnectedSatFrontends();
                break;
            case XCABLE_FRONTEND:
                *number_of_frontends =   (UBYTE)XCGetNumberOfConnectedCableFrontends();
                break;
            case XTERRESTRIAL_FRONTEND:
                *number_of_frontends = (UBYTE)XCGetNumberOfConnectedDTTFrontends();
                break;
             case XHTTP_FRONTEND:
                /* CQ 1462340 */
#ifdef ENABLE_ABR_LIVE_STREAMING
                GetNumberOfNwfFrontends(number_of_frontends) ;
#else
                *number_of_frontends = 0;
#endif

                break;

            case XMEMORY_FRONTEND:
                /* CQ 1462340 */
                /* CQ 1464861 */
#if defined(ENABLE_HTTP_PLAYER)  && !defined(IPSERVICE_ON_MEMORY_FRONTEND)
                if( 0 == XCGetNumberOfIPFrontends())
                {
                    GetNumberOfNwfFrontends(number_of_frontends);
                }
                else
                {
                    *number_of_frontends = 0;
                }
#else
                *number_of_frontends = 0;
#endif
                break;
            /* GET - IP  CQ1134276 */
            case XIP_FRONTEND:
                *number_of_frontends = (UBYTE)XCGetNumberOfIPFrontends();
                /* CQ 1464861 */
#ifdef IPSERVICE_ON_MEMORY_FRONTEND
                if( 0 == *number_of_frontends )
                {
                    GetNumberOfNwfFrontends(number_of_frontends);

                }
/* For PIP to display for IPMC service with 2SR in background, need to reserved an extra tuner for Live.
   So increasing no of FE type of XIP_FRONTEND by 1*/

                (*number_of_frontends)+=RESERVE_EXTRA_IPMC_TUNER_PIP;
#endif
                break;
            default:
                *number_of_frontends =0;
                break;
        }
    }

    return xstatus;
}

#ifdef ENABLE_RCE_SUPPORT
/*******************************************************************************
 *
 *  Function Name : XMW_CONN_GrabScreen
 *  Description   : This function is called by PSC to grab the current video frame
 *                  for the screen. Screen from where to grab the data is identified
 *                  using the input XCONNECTION.
 *  Parameters    : [IN] XCONNECTION xconn
 *                  [IN] const XMW_SCREENSHOT_PARAM *in_param
 *                  [IN] XUCHAR num_of_params
 *                  [OUT] XUCHAR *screen_buffer
 *                  [IN/OUT] XULONG *buffer_len
 *  Changes       :
 *  Returns       : XSTATUS_OK: Success
 *                  XSTATUS_PARAM_ERROR: Invalid params
 *                  XSTATUS_ERROR: Failure
 *
 ******************************************************************************/
XSTATUS XMW_CONN_GrabScreen (_in_ XCONNECTION xconn,
                             _in_ const XMW_SCREENSHOT_PARAM *in_param,
                             _in_ XUCHAR num_of_params,
                             _out_ XUCHAR *screen_buffer,
                             _in_out_ XULONG *buffer_len)
{
    XC_STATE_MACHINE xc_state;
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;
    STATUS status = ERROR;

    /* Validate input params. */
    if ((NULL == in_param) || (0 == num_of_params) || (NULL == screen_buffer) ||
        (NULL == buffer_len) || (0 == *buffer_len))
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"XMW_CONN_GrabScreen",
            "Invalid input params!!!"));

        return xstatus;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_GrabScreen",
        "xconn: [%d], in_param: [0x%x], num_of_params: [%d] screen_buffer: [0x%x] buffer_len: [%d]",
        xconn, in_param, num_of_params, screen_buffer, *buffer_len));

    /* Validate input XCONN and input screenshot params. */
    XCGetLock();
    status = XCIsValid(xconn, &xc_state);
    XCFreeLock();

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_GrabScreen",
        "XCIsValid() returned status: [%d]", status));

    status |= ValidateSnapshotParams(in_param, num_of_params);
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_GrabScreen",
        "ValidateSnapshotParams() returned status: [%d]", status));

    if (status != OK)
    {
        xstatus = XSTATUS_PARAM_ERROR;
    }
    else
    {
        xstatus = GetSnapshot(xconn, in_param, num_of_params, screen_buffer,
            buffer_len);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONN_GrabScreen",
        "Returns - 0x%X", xstatus));

    return xstatus;
}
#endif /* ENABLE_RCE_SUPPORT */

/* CQ 1462340 */
/*******************************************************************************
 *
 *  Function Name : GetNumberOfNwfFrontends
 *  Description      : This function is called to return the number of Nwf frontends
 *  Parameters     : [OUT] XUCHAR *number_of_frontends: total number of Nwf frontends
 *
 *  Changes         : None
 *  Returns           : None
 *
 ******************************************************************************/
 #if defined (ENABLE_HTTP_PLAYER) || defined (ENABLE_ABR_LIVE_STREAMING) || defined (IPSERVICE_ON_MEMORY_FRONTEND)
static void GetNumberOfNwfFrontends(XUCHAR *number_of_frontends)
{

    *number_of_frontends = XCGetNumberOfNwfFrontends();

    if( *number_of_frontends > MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED )
    {
        *number_of_frontends = MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED;
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : XMW_LOCATOR_GetFrontEndType
 *  Description   : Gets the frontend type from xlocator.
 *  Parameters    : src_cfg in source config for which frontend type needs to be
 *                  indentified.
 *                  frontend_type :- Out parameter
 *  Changes       : None
 *  Returns       : XSTATUS_ERROR :- Invalid parameter or not able to findout
 *                  the frontend type.
 *                  XSTATUS_OK :- If everything goes fine
 *
 ******************************************************************************/
XSTATUS XMW_LOCATOR_GetFrontEndType(const XLOCATOR *src_cfg, XFRONTEND_TYPE *frontend_type )
{
    DVB_EVENT_REF dvb_event_ref = {0};
    SERVICE_REF service_ref = {0};
    TRANSPORT_REF transport_ref = {0};
    STATUS status = NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    UBYTE  desc_tag = 0;

    IP_DELIVERY_DESC_EX ip_delivery_params;

    if( (frontend_type != NULL) && ((src_cfg->type.event.tag & 0xF0) == XLOCATOR_TYPE_EVENT_DVB_SI) )
    {
        ConvertXLocatorToDVB (&(src_cfg->type.event), &dvb_event_ref);

        service_ref.service_id = dvb_event_ref.service_id;
        service_ref.transport_stream_id = transport_ref.transport_stream_id  =  dvb_event_ref.transport_stream_id;
        service_ref.original_network_id = transport_ref.original_network_id = dvb_event_ref.original_network_id;

        do
        {
            /* Search the service ref in NIT and in ip_service_list_table for
               network file playback */

            xstatus = XSTATUS_OK;

             /*CQ1459191*/
            status = GetNwfDeliveryParams(&service_ref, &ip_delivery_params);

            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_LOCATOR_GetFrontEndType",
                                            "serv ref %d %d %d status %d ", service_ref.service_id ,  service_ref.transport_stream_id, service_ref.original_network_id, status ));
            if(OK == status)
            {
                *frontend_type = GetXTVTunerTypeFromCoreType((UBYTE)(ip_delivery_params.del_type));
                break;
            }

            status = GetDeliverySystemDescriptorTag(&transport_ref, &desc_tag);

            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_LOCATOR_GetFrontEndType",
                                            "TS Ref %d %d status %d ", transport_ref.transport_stream_id, transport_ref.original_network_id, status ));

            if(OK == status)
            {
                *frontend_type = GetXTVTunerTypeFromCoreType(desc_tag);
                break;
            }


        }while(FALSE);

        if((status != OK ) || (*frontend_type == XINVALID_FRONTEND))
        {
            *frontend_type = XINVALID_FRONTEND;
            xstatus = XSTATUS_ERROR;
        }
    }
    return xstatus;
}

/*******************************************************************************
 *
 *  Function Name : XMW_LOCATOR_GetXconFrontEndType
 *  Description   : Gets the frontend type from xcon.
 *  Parameters    : xconn  for which frontend type needs to be
 *                  identified.
 *                  frontend_type :- Out parameter
 *  Changes       : None
 *  Returns       : XSTATUS_ERROR :- Invalid parameter or not able to findout
 *                  the frontend type.
 *                  XSTATUS_OK :- If everything goes fine
 *
 ******************************************************************************/

XSTATUS XMW_LOCATOR_GetXconFrontEndType(_in_ XCONNECTION xconn, _out_  XFRONTEND_TYPE *frontend_type )
{
    XSTATUS xstatus = XSTATUS_OK;
    CORE_CONNECTION *pcc;

    if(frontend_type == NULL)
    {
        return XSTATUS_ERROR;
    }

    if((XCGetCoreConnection(xconn, &pcc) == OK) && (pcc->pprod != NULL))
     {
        switch(pcc->pprod->selected_fe)
        {
            case PDT_CABLEFRONTEND:
                *frontend_type = XCABLE_FRONTEND;
            break;

            case PDT_SATFRONTEND:
                *frontend_type = XSATELLITE_FRONTEND;
            break;

            case PDT_IPFRONTEND:
            case PDT_MEMORYFRONTEND:
                *frontend_type = XIP_FRONTEND;
            break;
#if 0
            case PDT_MEMORYFRONTEND:
                *frontend_type = XMEMORY_FRONTEND;
            break;
#endif
            case PDT_DTTVFRONTEND:
                *frontend_type = XTERRESTRIAL_FRONTEND;
            break;

            case PDT_UNSPECIFIED:
            default:
                *frontend_type = XINVALID_FRONTEND;
                xstatus = XSTATUS_ERROR;
            break;

        }
     }

    return xstatus;
}

/*******************************************************************************
 *
 *  Function Name : XMW_GetDefaultFrontEndTypeHybridService
 *  Description   : Gets the default frontend type for hybrid service.
 *  Parameters    : pointer to front end.
 *  Changes       : None
 *  Returns       : XSTATUS_ERROR :- Invalid parameter or not able to findout
 *                  the frontend type.
 *                  XSTATUS_OK :- If everything goes fine
 *
 ******************************************************************************/
XSTATUS XMW_GetDefaultFrontEndTypeHybridService(_out_ XFRONTEND_TYPE *frontend_type )
{
    XSTATUS xstatus = XSTATUS_ERROR;
    FRONTEND_TYPE default_front_end_type = INVALID_FRONTEND;
    if(frontend_type != NULL)
    {
        if(CLIENT_GetDefaultFETypeBasedOnConnectionType(SOURCE_CONNECTION_TYPE_HYBRID_SERVICE, &default_front_end_type) == OK)
        {
            *frontend_type = GetXTVTunerTypeFromAPIFEType(default_front_end_type);
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_GetDefaultFrontEndTypeHybridService", "front end = %d",
                        *frontend_type));
            xstatus = XSTATUS_OK;
        }
    }
    return xstatus;
}

/*******************************************************************************
 *
 *  Function Name : XMW_LOCATOR_GetPrefLevelFrontEndType
 *  Description   : Gets the frontend type from xcon and prefered level (primary or Secondary).
 *  Parameters    : xconn  for which frontend type needs to be
 *                  identified.
 *                  pref_level :- prefered level (primary or secondary)
 *                  frontend_type :- Out parameter
 *  Changes       : None
 *  Returns       : XSTATUS_ERROR :- Invalid parameter or not able to findout
 *                  the frontend type.
 *                  XSTATUS_OK :- If everything goes fine
 *
 ******************************************************************************/
XSTATUS XMW_LOCATOR_GetPrefLevelFrontEndType(_in_ XCONNECTION xconn, XFRONTEND_TYPE_PREF_LEVEL pref_level, XFRONTEND_TYPE *frontend_type )
{
    DVB_EVENT_REF dvb_event_ref = {0};
    SERVICE_REF transport_ref = {0};
    STATUS status = NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    DELIVERY_DESC delivery;
    UBYTE front_end_count, count = 0;
    ULONG front_end_types[MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED] = {0};
    FRONTEND_TYPE pref_level_front_end_type = INVALID_FRONTEND;
    FRONTEND_TYPE default_front_end_type = INVALID_FRONTEND;
    PRODUCER_DEV_TYPE prod_type;
    CORE_CONNECTION *pcc;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                      "XMW_LOCATOR_GetPrefLevelFrontEndType",
                      "request for xconn [%d] pref_level = %d",
                      xconn,
                      pref_level));

    if(NULL != frontend_type)
    {
        status = GetFrontendTypes((FRONTEND_TYPE *)front_end_types, &front_end_count);
        if((status == OK) && (front_end_count > 1))
        {
            if((XCGetCoreConnection(xconn, &pcc) == OK) && ((pcc->src_cfg.type.event.tag & 0xF0) == XLOCATOR_TYPE_EVENT_DVB_SI))
            {
                if(CLIENT_GetDefaultFETypeBasedOnConnectionType(SOURCE_CONNECTION_TYPE_HYBRID_SERVICE, &default_front_end_type) == OK)
                {
                    if(pref_level == XFRONTEND_TYPE_PREF_LEVEL_PRIMARY)
                    {
                        pref_level_front_end_type = default_front_end_type;
                    }
                    else
                    {
                        for (count = 0; count < front_end_count; count++)
                        {
                            if (front_end_types[count] != default_front_end_type)
                            {
                                pref_level_front_end_type = front_end_types[count];
                                break;
                            }
                        }
                    }

                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                                      "XMW_LOCATOR_GetPrefLevelFrontEndType",
                                      "pref_level_front_end_type = %d",
                                      pref_level_front_end_type));

                    prod_type = ConvertAPIFETypeToCoreFEType(pref_level_front_end_type);
                    if(prod_type != PDT_UNSPECIFIED)
                    {
                        ConvertXLocatorToDVB (&(pcc->src_cfg.type.event), &dvb_event_ref);

                        transport_ref.service_id = dvb_event_ref.service_id;
                        transport_ref.transport_stream_id = dvb_event_ref.transport_stream_id;
                        transport_ref.original_network_id = dvb_event_ref.original_network_id;

                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "XMW_LOCATOR_GetPrefLevelFrontEndType",
                            "TS Ref %d %d %d status %d ",
                            transport_ref.service_id,
                            transport_ref.transport_stream_id,
                            transport_ref.original_network_id,
                            status ));
                        delivery.tag = GetDeliveryDescTagFromProdType(prod_type);
                        status = GetDeliveryDescriptor(&transport_ref, &delivery);
                        if(status == OK)
                        {
                            *frontend_type = GetXTVTunerTypeFromCoreType(delivery.tag);
                            if(*frontend_type != XINVALID_FRONTEND)
                            {
                                xstatus = XSTATUS_OK;
                            }
                        }
                    }
                }
            }
        }
    }
    return xstatus;
}

/*******************************************************************************
 *
 *  Function Name : XMW_SelectAVService
 *  Description   : Select an audio-visual service. [Selects video, audio, data
 *                  and subtitles components if they are avaialable]
 *  NOTE          : This function is called from psclite
 *  Parameters    : IN: XCONNECTION xconnection, XLOCATOR *src_cfg
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
XSTATUS XMW_SelectAVService(XCONNECTION xconnection, XLOCATOR *src_cfg)
{
    STATUS status = NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SelectAVService",
                                            "xconnection = %d", xconnection ));
    if(src_cfg != NULL)
    {
        status = SelectService(xconnection, src_cfg);

    }
    else
    {
        xstatus = XSTATUS_PARAM_ERROR;
    }

    if(status == OK)
    {
        xstatus = XSTATUS_ASYNCHRONOUS;
    }
    else
    {
        xstatus = XSTATUS_ERROR;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_SelectAVService",
                                            "xstatus = %d", xstatus ));
    return xstatus;
}

/*********************************************************************
 * Function: XMW_PerformVerifierOperation
 *
 * Description: API to perform encryption and decryption on
 *                  given data
 *
 * Parameters:
 * VERIFIER_OPERATION_TYPE - CA Operation required
 * VERIFIER_OPERATION_CRYPTO_KEY_DATA - encryption key information
 * input_data                        -  Input to be encrypted/decrypted
 * input_data_size                  - Size of input data
 * output_data                      - Output data
 * output_data_size               - Size of output (bytes)
 *
 * Returns:
 *   XSTATUS_OK                  - on successful completion
 *   XSTATUS_PARAM_ERROR   - if one of the parameters was incorrect.
*********************************************************************/
XSTATUS XMW_PerformVerifierOperation(_in_ VERIFIER_OPERATION_TYPE operation_type,
                                        _in_ VERIFIER_OPERATION_CRYPTO_KEY_DATA *key_data,
                                        _in_ XUCHAR *input_data,
                                        _in_ XULONG input_data_size,
                                        _out_ XUCHAR *output_data,
                                        _out_ XULONG *output_data_size)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status   = NOT_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"-> XMW_PerformVerifierOperation",
                                            "operation_type = %d", operation_type));

    status = CA_PerformVerifierOperation(operation_type,
                                        key_data,
                                        input_data,
                                        input_data_size,
                                        output_data,
                                        output_data_size);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_PerformVerifierOperation",
                                            "CA_PerformVerifierOperation status = %d",
                                            status));
    if(OK == status)
    {
        xstatus = XSTATUS_OK;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"<- XMW_PerformVerifierOperation",
                                            "xstatus = %d", xstatus));
    return xstatus;

}

/*******************************************************************************
 *
 *  Function Name : SelectService
 *  Description   : Select an audio-visual service. [Selects video, audio, data
 *                  and subtitles components if they are avaialable]
 *  NOTE          : This function is called from psclite, so function prototype
 *                  is only present in pvr.cpp file.
 *  Parameters    : IN: service
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SelectService(XCONNECTION xconnection, XLOCATOR *src_cfg)
{
    SVM_PL_TUNE_TO_SERVICE payload = {{0},0,FALSE};
    SVM_PL_SYNC_RETURN returned_payload = {0};
    STATUS post_status = NOT_OK;
    STATUS return_to_app_status = ERROR;
    DVB_EVENT_REF dvb_event_ref = {0};
    SERVICE_REF    service = {0};
    ULONG ret_ev = 0;

    /* reject call if performing a step scan */
    if ( StepScan_IsSearching() == TRUE )
    {
        return_to_app_status = SEARCH_IN_PROGRESS;
    }
    else
    {
        /* Setup payload */
        ConvertXLocatorToDVB (&(src_cfg->type.event), &dvb_event_ref);
        service.original_network_id = dvb_event_ref.original_network_id;
        service.transport_stream_id = dvb_event_ref.transport_stream_id;
        service.service_id = dvb_event_ref.service_id;

        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectService","CCA - %d.%d.%d",
                            service.service_id,
                            service.transport_stream_id,
                            service.original_network_id));

        payload.service_ref = service;
        payload.xconnection = xconnection;
        payload.service_change_on_same_xconn = TRUE;
        /* Post message */
        post_status = OSQEasyPostSync(&payload, sizeof(SVM_PL_TUNE_TO_SERVICE), SVM_EV_QUEUE,
                                        SVM_TASK, SVM_TASK, SVM_EV_TUNE_TO_SERVICE, &ret_ev,
                                        &returned_payload, sizeof(returned_payload));
        if (post_status == OK)
        {
            return_to_app_status = returned_payload.status;
        }
    }
    return(return_to_app_status);
}

/*******************************************************************************
 *
 *  Function Name : GetXTVUSBTunerTypeFromCoreType
 *
 *  Parameters    : The function returns the XTV tuner type for a corresponding delivery
 *                         descriptor type.
 *
 *  Returns       : returns XFRONTEND_TYPE.
 *
 ******************************************************************************/
XFRONTEND_TYPE GetXTVTunerTypeFromCoreType(UBYTE core_desc_tag)
{
    XFRONTEND_TYPE xtv_tuner_type = XINVALID_FRONTEND;

    /*CQ1459191*/
    switch (core_desc_tag)
    {
        case DT_SAT_DELIVERY_SYSTEM:
        case DT_DMV_SAT_DELIVERY_SYSTEM:
        case DT_DMV_S2_SAT_DELIVERY_SYSTEM:
            xtv_tuner_type =  XSATELLITE_FRONTEND;
        break;

        case DT_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
            xtv_tuner_type = XTERRESTRIAL_FRONTEND;
        break;

        case DT_CABLE_DELIVERY_SYSTEM:
        case DT_PRIVATE_CABLE_DELIVERY_SYSTEM:
        case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
        case CABLE_PLAYBACK:
            xtv_tuner_type = XCABLE_FRONTEND;
        break;

        case DT_IP_DELIVERY_SYSTEM:
        case DT_PRIVATE_IP_DELIVERY_SYSTEM:
        case IP_MULTICAST_PLAYBACK:
        case IP_UDP_PLAYBACK:
            /* CQ 1462340 */
            /* CQ 1464861 */
            xtv_tuner_type = XIP_FRONTEND;
        break;

        /* CQ 1462340 */
        case HTTP_ABR_PLAYBACK:
        case HTTP_ABR_VOD_PLAYBACK:
            xtv_tuner_type = XHTTP_FRONTEND;
        break;

        case HTTP_TS_PLAYBACK:
        case HTTP_NONTS_PLAYBACK:
        case HTTP_NONTS_PLAYBACK_SECURE:
            xtv_tuner_type = XMEMORY_FRONTEND;
        break;

        default:
            xtv_tuner_type = XINVALID_FRONTEND;
        break;

    }

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetXTVTunerTypeFromCoreType"," xtv_tuner_type %d",
                             xtv_tuner_type));

    return(xtv_tuner_type);

}

/*******************************************************************************
 *
 *  Function Name : GetXTVTunerTypeFromAPIFEType
 *
 *  Parameters    : Get xtv tuner type from api fe type
 *
 *  Returns       : returns XFRONTEND_TYPE.
 *
 ******************************************************************************/
static XFRONTEND_TYPE GetXTVTunerTypeFromAPIFEType(FRONTEND_TYPE front_end_type)
{
    XFRONTEND_TYPE xtv_tuner_type = XINVALID_FRONTEND;

    /*CQ1459191*/
    switch (front_end_type)
    {
        case SATELLITE_FRONTEND:
            xtv_tuner_type =  XSATELLITE_FRONTEND;
        break;

        case TERRESTRIAL_FRONTEND:
            xtv_tuner_type = XTERRESTRIAL_FRONTEND;
        break;

        case CABLE_FRONTEND:
            xtv_tuner_type = XCABLE_FRONTEND;
        break;

        case IP_FRONTEND:
        case NWF_FRONTEND:
            xtv_tuner_type = XIP_FRONTEND;
        break;

        default:
            xtv_tuner_type = XINVALID_FRONTEND;
        break;

    }

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetXTVTunerTypeFromCoreType"," xtv_tuner_type %d",
                             xtv_tuner_type));

    return(xtv_tuner_type);

}


/*******************************************************************************
 *
 *  Function Name : GetDeliverySystemDescriptorTag
 *
 *  Parameters    : The function returns the delivery tag based on tuner type for a
 *                  corresponding delivery descriptor list got from NIT.
 *
 *  Returns       : status OK       : Success
 *                         NOT_OK   : Fail to get delivery tag
 *
 ******************************************************************************/
STATUS GetDeliverySystemDescriptorTag(TRANSPORT_REF *transport_ref, UBYTE *delivery_tag)
{
    UBYTE desc_tag_list[MAX_DELIVERY_DESC_PER_TS] = {0};
    UBYTE desc_taglist_len = MAX_DELIVERY_DESC_PER_TS;
    STATUS status = NOT_OK;

    /*CQ01301675*/
    status = GetDeliveryDescriptorTag(transport_ref, desc_tag_list, &desc_taglist_len);

    if(OK == status)
    {
        (void)SelectDeliverySystemFromList(desc_tag_list, desc_taglist_len, delivery_tag);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UpdateDeliveryDescMaskFromList
 *                    The function updates the delivery type mask based on the descriptor tags present
 *
 *  Parameters    : in: *desc_tag_list
 *                         in: desc_taglist_len
 *                         out: *delivery_tag_mask
 *
 *  Returns       : status OK       : Success
 *                         NOT_OK   : Fail to get delivery tag
 *
 ******************************************************************************/
STATUS UpdateDeliveryDescMaskFromList(UBYTE *desc_tag_list, UBYTE desc_taglist_len,
                                                UBYTE *delivery_tag_mask)
{
    UBYTE loop = 0;
    STATUS status = NOT_OK;

    if(NULL != desc_tag_list)
    {
        *delivery_tag_mask = SERVICE_DELIVERY_TYPE_NONE;

        for(loop = 0; loop < desc_taglist_len; loop++)
        {
            switch(desc_tag_list[loop])
            {
                case DT_SAT_DELIVERY_SYSTEM:
                case DT_DMV_SAT_DELIVERY_SYSTEM:
                case DT_DMV_S2_SAT_DELIVERY_SYSTEM:
                case DT_SC_SAT_DELIVERY_SYSTEM:
                {
                    if (XCGetNumberOfConnectedSatFrontends() > 0)
                    {
                        *delivery_tag_mask |= SERVICE_DELIVERY_TYPE_SAT;
                    }
                }
                break;

                case DT_TERRESTRIAL_DELIVERY_SYSTEM:
                case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
                case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
                case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
                {
                    if (XCGetNumberOfConnectedDTTFrontends() > 0)
                    {
                        switch(desc_tag_list[loop])
                        {
                            case DT_TERRESTRIAL_DELIVERY_SYSTEM:
                            {
                                *delivery_tag_mask |= SERVICE_DELIVERY_TYPE_TERRESTRIAL;
                            }
                            break;

                            case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
                            {
                                *delivery_tag_mask |= SERVICE_DELIVERY_TYPE_TERRESTRIAL2;
                            }
                            break;

                            case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
                            {
                                *delivery_tag_mask |= SERVICE_DELIVERY_TYPE_ATSC_TERRESTRIAL;
                            }
                            break;

                            case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
                            {
                                *delivery_tag_mask |= SERVICE_DELIVERY_TYPE_ISDB_TERRESTRIAL;
                            }
                            break;

                            default:
                                break;

                        }
                    }
                }
                break;

                case DT_CABLE_DELIVERY_SYSTEM:
                case DT_PRIVATE_CABLE_DELIVERY_SYSTEM:
                case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
                case DT_SC_CABLE_DELIVERY_SYSTEM:
                {
                    if (XCGetNumberOfConnectedCableFrontends() > 0)
                    {
                        *delivery_tag_mask |= SERVICE_DELIVERY_TYPE_CABLE;
                    }
                }
                break;

                case DT_IP_DELIVERY_SYSTEM:
                case DT_PRIVATE_IP_DELIVERY_SYSTEM:
                case DT_IP_ABR_DELIVERY_SYSTEM:
                case DT_IP_NTW_TS_STREAMING:
                case DT_IP_NTW_NON_TS_STREAMING:
                case DT_IP_STREAM:
                case DT_IP_NTW_UDP_PLAYBACK:
                {
                    if (XCGetNumberOfIPFrontends() > 0)
                    {
                        *delivery_tag_mask |= SERVICE_DELIVERY_TYPE_IP;
                    }
                    else
                    if(XCGetNumberOfNwfFrontends() > 0)
                    {
                        *delivery_tag_mask |= SERVICE_DELIVERY_TYPE_IP;
                    }
                }
                break;

                default:
                    break;
            }
        }

        if (SERVICE_DELIVERY_TYPE_NONE != *delivery_tag_mask)
        {
            status = OK;
        }
    }

    return(status);
}

/*******************************************************************************
*
*  Function Name : SelectDeliverySystemFromList
*  Description   : From the input list of descriptors, Check for which desc we have
*                  atleast one tuner. We need to select that is returned, else the
*                  first one is returned.
*
*  Parameters    : IN   : UBYTE *desc_tag_list
*                  IN   : UBYTE desc_taglist_len
*                  OUT  : UBYTE *delivery_tag
*
*  Returns       : STATUS   OK      : Success.
*                          NOT_OK  : Otherwise.
*
******************************************************************************/
static STATUS SelectDeliverySystemFromList(UBYTE *desc_tag_list,UBYTE desc_taglist_len, UBYTE *delivery_tag)
{
    UBYTE loop = 0;
    STATUS status = NOT_OK;

    /* ULive01464264
     * Added missing delivery descriptor tags
     */
    if(NULL != desc_tag_list)
    {
        /* From the input list of descriptors, Check for which desc we have atleast one
           tuner. We need to select that is returned, else the first one is returned. */
        *delivery_tag = desc_tag_list[loop];

        for(loop = 0; loop < desc_taglist_len; loop++)
        {
            switch(desc_tag_list[loop])
            {
                case DT_SAT_DELIVERY_SYSTEM:
                case DT_DMV_SAT_DELIVERY_SYSTEM:
                case DT_DMV_S2_SAT_DELIVERY_SYSTEM:
                case DT_SC_SAT_DELIVERY_SYSTEM:
                {
                    if (XCGetNumberOfConnectedSatFrontends() > 0)
                    {
                        *delivery_tag = desc_tag_list[loop];
                        status = OK;
                    }
                }
                break;

                case DT_TERRESTRIAL_DELIVERY_SYSTEM:
                case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
                case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
                case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
                {
                    if (XCGetNumberOfConnectedDTTFrontends() > 0)
                    {
                        *delivery_tag = desc_tag_list[loop];
                        status = OK;
                    }
                }
                break;

                case DT_CABLE_DELIVERY_SYSTEM:
                case DT_PRIVATE_CABLE_DELIVERY_SYSTEM:
                case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
                case DT_SC_CABLE_DELIVERY_SYSTEM:
                {
                    if (XCGetNumberOfConnectedCableFrontends() > 0)
                    {
                        *delivery_tag = desc_tag_list[loop];
                        status = OK;
                    }
                }
                break;

                case DT_IP_DELIVERY_SYSTEM:
                case DT_PRIVATE_IP_DELIVERY_SYSTEM:
                case DT_IP_ABR_DELIVERY_SYSTEM:
                case DT_IP_NTW_TS_STREAMING:
                case DT_IP_NTW_NON_TS_STREAMING:
                case DT_IP_STREAM:
                case DT_IP_NTW_UDP_PLAYBACK:
                /* CQ 1462340, STB can support IP Frontend or Memory frontend*/
                {
                    if (XCGetNumberOfIPFrontends() > 0)
                    {
                        *delivery_tag = desc_tag_list[loop];
                        status = OK;
                    }
                    else
                    if(XCGetNumberOfNwfFrontends() > 0)
                    {
                        *delivery_tag = desc_tag_list[loop];
                        status = OK;

                    }
                }
                break;

                default:
                    break;
            }

            if (OK == status)
            {
                break;
            }
        }
    }

    return(status);
}

/* TEMPORARY following XMW interfaces are kept under the switch just to avoid XTV dependencies */

#ifdef ENABLE_CONTENT_STREAMING
/************************************************************************************/
/* Function: XMW_GetNumberofDecoders                                                */
/*                                                                                  */
/* Description: returns the number of decoders present in the                       */
/* box and the max number of decoders supported                                     */
/* by the middleware                                                                */
/*                                                                                  */
/* Returns:                                                                         */
/*   XSTATUS_OK             on success                                              */
/*   XSTATUS_PARAM_ERROR    if parameters are incorrect.                            */
/*                                                                                  */
/* Parameters:                                                                      */
/*   XUCHAR *        OUT     number of decoders present in the box                  */
/*   XUCHAR *        OUT     maximum number of decoders supported                   */
/************************************************************************************/
XSTATUS XMW_GetNumberofDecoders(_out_ XUCHAR *number_of_decoders, _out_ XUCHAR *max_num_decoders)
{
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;

    if (number_of_decoders != NULL)
    {
        *number_of_decoders = XCGetNumberOfDecoders();
        xstatus = XSTATUS_OK;
    }

    if (max_num_decoders != NULL)
    {
        *max_num_decoders = CORE_MAX_NUM_DECODERS;
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}
#endif /* ENABLE_CONTENT_STREAMING */

PUBFUNC XSTATUS  XMW_SetXconnExtendedInfo (_in_ XCONNECTION connection              /* \XRPC IN */ ,
                                           _in_ XCONN_EXT_INFO_TYPE info_type          /* \XRPC IN */ ,
                                           _in_ XCONN_EXT_INFO *xconn_ext_info         /* \XRPC IN */)
{
    XSTATUS status = XSTATUS_OK;
#ifdef ENABLE_MEDIA_GATEWAY
    char    app_info[MAX_APP_INFO_LENGTH];
    XSHORT signal_status = 0;
#endif
    XCONNTYPE xconn_type = XCONNTYPE_INVALID;
    STATUS xconn_status = NOT_OK;
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING

#if defined(ENABLE_MEDIA_GATEWAY)
SVM_PL_CADRM_FINGER_PRINT_INFO fp_info = {0};
#endif

#if defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)
    OVERT_FINGER_PRINT_INFO ofp_info = {0};
#endif
#endif


    if((connection != XCONNECTION_INVALID) && (xconn_ext_info != NULL))
    {
        xconn_status = XCGetXconnType((XCONNECTION)connection, &xconn_type);
        if(xconn_status == OK)
        {
            switch (info_type)
            {
                case DRM_LICENSE_EXT_INFO:
                {
#if defined (ENABLE_MEDIA_GATEWAY_CLIENT) || defined(ENABLE_PVR_WITH_DRM)
                    VGSS_UpdateLicenseDataToVGDRM(connection);
#endif
                }
                break;

#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
#if defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)
                case FINGER_PRINT_INFO:
                {

                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      "XMW_SetXconnExtendedInfo","xconn_type=[%d]",xconn_type));

                    if (xconn_type == XCONNTYPE_PLAYBACK)
                    {
                        /* FINGER_PRINT_INFO will come only for Recorded content
                         * playback, and source of OFP for recorded content is ECM only.
                         */
                        ofp_info.ofp_source = OFP_SOURCE_ECM;
                        ofp_info.ofp_active = xconn_ext_info->INFO.fingerprint_info.ofp_active;

                        if(ofp_info.ofp_active == TRUE)
                        {
                            memcpy(
                                &ofp_info.text,
                                &xconn_ext_info->INFO.fingerprint_info.text,
                                MAX_OFP_TEXT_LENGTH);

                            ofp_info.text_length = xconn_ext_info->INFO.fingerprint_info.text_length;

                            memcpy(
                                &ofp_info.region_data,
                                &xconn_ext_info->INFO.fingerprint_info.region_data,
                                OFP_REGION_DATA_LENGTH);
                        }
                        CA_OvertFingerPrintData(connection, &ofp_info);
                    }
#ifdef ENABLE_MEDIA_GATEWAY
                    else if(xconn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE)
                    {

                        fp_info.xconnection = connection;
                        fp_info.ofp_info.ofp_source = OFP_SOURCE_ECM;
                        fp_info.ofp_info.ofp_active = xconn_ext_info->INFO.fingerprint_info.ofp_active;



                        if(fp_info.ofp_info.ofp_active == TRUE)
                        {
                            memcpy_s(
                                     &fp_info.ofp_info.text,
                                     MAX_OFP_TEXT_LENGTH,
                                     &xconn_ext_info->INFO.fingerprint_info.text,
                                     MAX_OFP_TEXT_LENGTH);

                            fp_info.ofp_info.text_length = xconn_ext_info->INFO.fingerprint_info.text_length;

                            memcpy_s(
                                    &fp_info.ofp_info.region_data,
                                    OFP_REGION_DATA_LENGTH,
                                    &xconn_ext_info->INFO.fingerprint_info.region_data,
                                    OFP_REGION_DATA_LENGTH);
                        }

                        status = XCNetworkConsumerHandleCADRMFingerPrintInfo(&fp_info);
                    }
                    else if(xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
                    {
                         ofp_info.ofp_source = OFP_SOURCE_ECM;
                         ofp_info.ofp_active = xconn_ext_info->INFO.fingerprint_info.ofp_active;

                         if(ofp_info.ofp_active == TRUE)
                         {
                             memcpy_s(
                                 &ofp_info.text,
                                 MAX_OFP_TEXT_LENGTH,
                                 &xconn_ext_info->INFO.fingerprint_info.text,
                                 MAX_OFP_TEXT_LENGTH);

                             ofp_info.text_length = xconn_ext_info->INFO.fingerprint_info.text_length;

                             memcpy_s(
                                 &ofp_info.region_data,
                                 OFP_REGION_DATA_LENGTH,
                                 &xconn_ext_info->INFO.fingerprint_info.region_data,
                                 OFP_REGION_DATA_LENGTH);
                         }
                         CA_GetFprintDatainString(&ofp_info,app_info);
                         HDISHIM_SendAppInfo(connection,app_info,TRUE);
                    }
#endif
                }
                break;
#endif
#endif
#ifdef ENABLE_MW_PARENTAL_HANDLING
                case PARENTAL_RATING_INFO:
                {
                    SetParentalRating( connection, xconn_ext_info->INFO.parental_rating_info.parental_rating,
                                    &xconn_ext_info->INFO.parental_rating_info.p_rating_time);
                }
                break;
#endif /*ENABLE_MW_PARENTAL_HANDLING*/
#ifdef ENABLE_MEDIA_GATEWAY
                case SIGNAL_STATUS_INFO:
                {
                    if (xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
                    {
                        if(xconn_ext_info->INFO.signal_info==XCONN_SIGNAL_LOSS)
                        {
                            signal_status = 1;
                        }
                        else if(xconn_ext_info->INFO.signal_info==XCONN_SIGNAL_GAIN)
                        {
                            signal_status = 0;
                        }

                        sprintf(
                            app_info,
                            "signal_info=%d;",
                            signal_status);


                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "XMW_SetXconnExtendedInfo",
                          "xcon = %d, app_info = %s ",
                          connection,app_info));

                        /*
                         * signal_info may keep toggling between signal_loss and signal_gain.
                         * So if app_info buffer already has a particular signal_info, and if signal_info changes,
                         * we can update the existing signal_info to the latest one.
                         */
                        HDISHIM_SendAppInfo(connection,app_info,TRUE);
                    }
                }
                break;

               case PB_FILE_VIRTUAL_BOUNDARY_INFO:
                {
                    HDISHIM_SetFileVirtualBoundary(
                            (TAG)connection,
                            xconn_ext_info->INFO.boundary_info.start_position_in_ms,
                            xconn_ext_info->INFO.boundary_info.end_position_in_ms );
                }
                break;

                case EXT_INFO_START_OFFSET_INFO:
                {
                    if (xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
                    {
                        sprintf(
                            app_info,
                            "play_position_base_offset=%ld;",
                            xconn_ext_info->INFO.start_offset_info.start_offset );

                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "XMW_SetXconnExtendedInfo",
                          "xcon = %d, app_info = %s ",
                          connection,app_info));

                        HDISHIM_SendAppInfo(connection, app_info,FALSE);
                    }
                }
                break;

                case EXT_INFO_SPLIT_OCCURRED:
                {
                    if (xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
                    {
                        sprintf(
                            app_info,
                            "split_occurred;");

                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "XMW_SetXconnExtendedInfo",
                          "xcon = %d, app_info = %s ",
                          connection,app_info));

                        HDISHIM_SendAppInfo(connection, app_info,FALSE);
                    }
                }
                break;

                case EXT_INFO_GROWING_STATUS:
                {
                    if (xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "XMW_SetXconnExtendedInfo",
                          "xcon = %d, growing_status = %d ",
                          connection,xconn_ext_info->INFO.growing_status));

                        HDISHIM_SetGrowingStatus(connection, xconn_ext_info->INFO.growing_status);
                    }
                }
                break;
#endif
                default:
            {
                status = XSTATUS_ERROR;
            }
                break;
            }
        }
        else
        {
            status = XSTATUS_ERROR;
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "XMW_SetXconnExtendedInfo",
                "xcon = %d, status = %d ",
                connection,status));
        }
    }
    else
    {
        status = XSTATUS_PARAM_ERROR;
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "XMW_SetXconnExtendedInfo",
        "xcon = %d, status = %d ",
        connection,status));
    return status;
}


PUBFUNC XSTATUS XMW_GetXconnExtendedInfo(_in_ XCONNECTION connection               /* \XRPC IN */ ,
                                         _in_ XCONN_EXT_INFO_TYPE info_type          /* \XRPC IN */ ,
                                         _out_ XCONN_EXT_INFO *xconn_ext_info        /* \XRPC IN */)
{
    return XSTATUS_OK;
}


/************************************************************************************/
/* Function: XMW_GetExpectedTranscodeSize                                           */
/*                                                                                  */
/* Description: Returns the estimated size of the Transcoded file in KB             */
/*                                                                                  */
/* Returns:                                                                         */
/*   XSTATUS_OK             on success                                              */
/*   XSTATUS_PARAM_ERROR    if parameters are incorrect.                            */
/*                                                                                  */
/* Parameters:                                                                      */
/*   XULONG IN  transcode_profile_id - Transcoding Profile ID                       */
/*   XULONG IN  src_duration - Duration of source content in milliseconds           */
/*   XULONG *OUT expected_size_kb - The expected size of the destination content is*/
/*                                   computed and stored here in KB                 */
/************************************************************************************/
XSTATUS XMW_GetExpectedTranscodeSize (_in_ XULONG transcode_profile_id /* \XRPC IN */,
                                        _in_ XULONG src_duration /* \XRPC IN */,
                                        _out_ XULONG *expected_size_kb/* \XRPC OUT */)
{
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;

#ifdef ENABLE_SYNC_AND_GO
    ULONG   op_bit_rate = 0;
    ULONG   src_dur_secs = 0;

    if (expected_size_kb != NULL)
    {
        op_bit_rate = TRANSCODER_GetOutputBitRate(transcode_profile_id);

        /* Duration passed is in milliseconds so convert it to seconds */
        src_dur_secs = (src_duration)/MSEC_TO_SEC;

        *expected_size_kb = ((src_dur_secs + TRANSCODING_BUFFER_SIZE_BY_TIME(src_dur_secs))
                              * (op_bit_rate >> 3))/KILOBYTE;

        if (*expected_size_kb != 0)
        {
            xstatus = XSTATUS_OK;

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "XMW_GetExpectedTranscodeSize",
                              "src_duration = %lu, op_bit_rate = %lu expected_size_kb = %lu ",
                              src_duration,op_bit_rate,*expected_size_kb));
        }
        else
        {
            xstatus = XSTATUS_ERROR;
        }
    }
#else
    transcode_profile_id = transcode_profile_id;
    src_duration = src_duration;
    expected_size_kb = expected_size_kb;
    xstatus = XSTATUS_ERROR;
#endif /* ENABLE_SYNC_AND_GO */

    return xstatus;
}

/************************************************************************************/
/* Function: XMW_CONN_SetXconError                                                  */
/*                                                                                  */
/* Description: Returns the estimated size of the Transcoded file in KB             */
/*                                                                                  */
/* Returns:                                                                         */
/*   XSTATUS_OK             on success                                              */
/*                                                                                  */
/* Parameters:                                                                      */
/*   XCONNECTION IN  xconnection - Xconnection Number                               */
/*   XULONG IN  error_code       - Error Code                                       */
/************************************************************************************/
XSTATUS XMW_CONN_SetXconError(XCONNECTION xconnection, XULONG error_code)
{
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    SVM_NotifyPlayToHttpError(xconnection, error_code);
    return OK;
#else
    xconnection = xconnection;
    error_code = error_code;
    return XSTATUS_ERROR;
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)*/

}

#ifdef ENABLE_RCE_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ValidateSnapshotParams
 *  Description   : Validates the input parameters passed by PSC.
 *  Parameters    : IN: const XMW_SCREENSHOT_PARAM *in_param
 *                  IN: XUCHAR num_of_params
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ValidateSnapshotParams(_in_ const XMW_SCREENSHOT_PARAM *in_param,
                             _in_ XUCHAR num_of_params)
{
    STATUS status = OK;
    UBYTE count = 0;

    for (count = 0; count < num_of_params; count++)
    {
        switch (in_param[count].param_type)
        {
            case XMW_PARAM_TYPE_BASIC_INFO:
                if (NULL == in_param[count].param.basic_info)
                {
                    status = ERROR;
                }
                else
                {
                    if (!((XMW_SCREENSHOT_ENCODING_TYPE_UNDEF < in_param[count].param.basic_info->encoding_type) &&
                        (XMW_SCREENSHOT_ENCODING_TYPE_LAST_VALUE > in_param[count].param.basic_info->encoding_type)) ||
                        (0 == in_param[count].param.basic_info->resolution.height) ||
                        (0 == in_param[count].param.basic_info->resolution.width))
                    {
                        status = ERROR;
                    }
                    else
                    {
                        /* Parameters are valid. Nothing to be done. */
                    }
                }
                break;

            default:
                status = ERROR;
                break;
        }

        if (ERROR == status)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "ValidateSnapshotParams","Parameter validation failed param type: [%d]", in_param[count].param_type));
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ConvertCoreEncodingTypetoCEBType
 *  Description   : Converts the PSC Screenshot encoding type to CEB-L Encoding type.
 *  Parameters    : IN: XMW_SCREENSHOT_ENCODING_TYPE enc_type
 *  Changes       : None
 *  Returns       : CEBL_IMAGE_ENCODING_TYPE
 *
 ******************************************************************************/
static CEBL_IMAGE_ENCODING_TYPE ConvertCoreEncodingTypetoCEBType(_in_ XMW_SCREENSHOT_ENCODING_TYPE enc_type)
{
    CEBL_IMAGE_ENCODING_TYPE ceb_enc_type = CEBL_IMAGE_ENCODING_TYPE_UNDEF;

    switch (enc_type)
    {
        case XMW_SCREENSHOT_ENCODING_TYPE_BMP:
            ceb_enc_type = CEBL_IMAGE_ENCODING_TYPE_BMP;
            break;

        default:
            break;
    }

    return ceb_enc_type;
}

/*******************************************************************************
 *
 *  Function Name : GetSnapshot
 *  Description   : Copy the PSC input params to CEB-L output param buffer and
 *                  call CEB-L API to fetch the Snapshot data.
 *  Parameters    : IN: XCONNECTION xconn
 *                  IN: const XMW_SCREENSHOT_PARAM *in_param
 *                  IN: XUCHAR num_of_params
 *                  OUT: XUCHAR *screen_buffer
 *                  OUT: XULONG *buffer_len
 *  Changes       : None
 *  Returns       : XSTATUS
 *
 ******************************************************************************/
static XSTATUS GetSnapshot (_in_ XCONNECTION xconn,
                             _in_ const XMW_SCREENSHOT_PARAM *in_param,
                             _in_ XUCHAR num_of_params,
                             _out_ XUCHAR *screen_buffer,
                             _in_out_ XULONG *buffer_len)
{
    CEBL_IN_PARAM *out_param = NULL;
    CEBL_API_STATUS cebl_status = CEBL_API_STATUS_INVALID_PARAM;
    MEMORY_TAG cebl_params_tag = NULL;
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    UBYTE count = 0;
    CEBL_IN_PARAM_BASIC basic_param = {0};

    do
    {
        /* Allocate memory for the CEB-L params. */
        if (OK != CMIMemoryRequest(&cebl_params_tag, NO_DISCARD, (sizeof(CEBL_IN_PARAM) * num_of_params)))
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"GetSnapshot",
                "Malloc failed for size: [%d]", (sizeof(CEBL_IN_PARAM) * num_of_params)));
            break;
        }

        /* Lock the memory tag. */
        if (OK == CMIMemoryLock(cebl_params_tag, (void **)&out_param))
        {
            do
            {
                /* Copy param by Param. */
                for (count = 0; count < num_of_params; count++)
                {
                    switch (in_param[count].param_type)
                    {
                        case XMW_PARAM_TYPE_BASIC_INFO:
                            out_param[count].param_type = CEBL_IN_PARAM_TYPE_BASIC;

                            basic_param.encoding_type = ConvertCoreEncodingTypetoCEBType(
                                in_param[count].param.basic_info->encoding_type);

                            basic_param.resolution.width =
                                in_param[count].param.basic_info->resolution.width;
                            basic_param.resolution.height =
                                in_param[count].param.basic_info->resolution.height;

                            out_param[count].param.basic = &basic_param;

                            status = OK;
                            break;

                        default:
                            status = ERROR;
                            break;
                    }

                    if (OK != status)
                    {
                        break;
                    }
                } /* for () */

                if (OK != status)
                {
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GetSnapshot",
                        "Copying Params failed!!!"));
                    break;
                }

                /* Call the CEB-L API. */
                cebl_status = CEBL_API_GetSnapshot(xconn, out_param, num_of_params,
                                    screen_buffer, buffer_len);

                if (CEBL_API_STATUS_OK != cebl_status)
                {
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"GetSnapshot",
                        "CEBL_API_GetSnapshot failed with cebl_status: [%d]", cebl_status));
                    break;
                }

                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSnapshot",
                    "CEBL_API_GetSnapshot() copied buffer size: [%d]", *buffer_len));

                xstatus = XSTATUS_OK;
            } while(0);

            (void)CMIMemoryUnlock(cebl_params_tag);
        }
        else
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                "GetSnapshot", "CMI Memory Lock Failed"));
        }

        (void)CMIMemoryRelease(&cebl_params_tag);
    } while(0);

    return xstatus;
}
#endif /* ENABLE_RCE_SUPPORT */

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
XSTATUS XMW_CONN_ReConfigResources(_in_ XCONNECTION xconnection, _in_ XFRONTEND_TYPE frontend_type , _in_ XRESOURCE_TYPE resource_to_share )
{
    SVM_PL_RECONFIG_XCONN payload;
    XSTATUS xstatus = XSTATUS_ERROR;

    payload.xconnection = xconnection;
    payload.frontend_type = frontend_type;
    payload.resource_to_share = resource_to_share;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
        "XMW_CONN_ReConfigResources", "xconnection = %d, frontend_type = %d, resource_to_share = %d",
    xconnection, frontend_type,resource_to_share));
    if(OSQEasyPost(&payload, sizeof(SVM_PL_RECONFIG_XCONN), SVM_EV_QUEUE,
    PSC_TASK, SVM_TASK, SVM_EV_XCON_RECONFIG_RESOURCE) == OK)
    {
        xstatus = XSTATUS_ASYNCHRONOUS;
    }
    else
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
            "XMW_CONN_ReConfigResources", "OSQEasyPost is failed"));

        xstatus = XSTATUS_PARAM_ERROR;
    }

    return(xstatus);
}
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

#ifdef LED_BLINK_SUPPORT
/* used for rec led blink support */
static void LEDBlinkIndicator(void)
{
	OPERATING_MODES stand_by;

	APIGetStandby(&stand_by);
	if(stand_by == NORMAL_MODE){

		HDIActivateFrontPanelLED(PRIVATE_LED_1, TRUE);
		OSTimeDly(10);
		HDIActivateFrontPanelLED(PRIVATE_LED_1, FALSE);
	}
	else
	{
		HDIActivateFrontPanelLED(PRIVATE_LED_2, FALSE);
		OSTimeDly(10);
		HDIActivateFrontPanelLED(PRIVATE_LED_2, TRUE);
	}
	OSTimeDly(CLIENT_GetRecIndicatorBlinkInterval());
}

static void LEDBlinkHandler(void *data)
{
    UBYTE err;
	while (1)
	{
		if (is_recording_on == true)
			LEDBlinkIndicator();
		else
			OSSemPend(ledblink_sem, OS_NO_TIMEOUT, &err);
	}
}

static XSTATUS InitLEDBlinkTask (void)
{
	static UBYTE LED_blink_task_created = FALSE;
    XSTATUS Status = XSTATUS_OK;

	if (LED_blink_task_created == FALSE)
	{
		LED_blink_task_created = TRUE;
		ledblink_sem = OSSemCreate(0);
		OSAddTask(LEDBlinkHandler, LED_BLINK_TASK_PRIORITY, TaskLEDBlinkStack, LED_BLINK_STACK_SIZE);
	}
	return Status;
}

void LEDNotifyRecording(BOOLEAN rec_on)
{
	InitLEDBlinkTask();

	if(is_recording_on == TRUE && rec_on == FALSE)
	{
		is_recording_on = FALSE;
	}
	else if (rec_on == TRUE && is_recording_on == FALSE)
	{
		is_recording_on = TRUE;
		OSSemPost(ledblink_sem);
	}
}
/* used for rec led blink support */
#endif /* LED_BLINK_SUPPORT */

