/**********************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***********************************************************************
*
*  Project Name              :  HTTP Streaming Player
*  Task/Module Name          :  Service Monitor
*  File Name                 :  nwf_prod.c
*  Author                    :  Abdul Shukur
*  Originated                :  08/06/2009
*
*  Description               :  Contains functions which implement network file producer
*                                         init, config etc.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.78  $$Author:   Rohit Ballurgi, Srikanta Agarwala  $
*  $Date:       April 19 2011 15:01:52  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "xt_t048.h"

#ifdef ENABLE_NWFILE_PLAYBACK
/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"
#include "hdifront.h"
#include "device.h"
#include "shimip.h"
#include "hx_vcr.h"


/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiplay.h"
#include "api_cmm.h"
#include "apixdbg.h"    /*required for CORE_SEVERITY_ENTRY, etc...*/
#include "apisienq.h"
#include "apicontext.h"


/* Intermodule includes */
#include "ucos.h"
#include "coretask.h"
#include "database.h"
#include "dvb.h"
#include "svmevent.h"
#include "database.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"
#include "svmdiags.h"
#include "play.h"
#include "private_data.h"
#include "nwplbsi.h"
/* GET - IP  CQ1134276 */
#include "enqutils.h"

/* Intramodule includes */
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "hnsm_common.h"
#include "apievent.h"
#endif

#include "sienq.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "nwf_prod.h"
#include "svmmain.h"
#include "res_mang.h"
#include "servctrl.h"
#include "svmip.h"
#include "hdwrctrl.h"
#include "svmplayr.h"
#include "nwctrl.h"
#include "cmi_cmm.h"
#include "nwctrl.h"     /* CQ960162 */
#include "svmdrm.h"
#include "null_cons_desc.h"

#ifdef ENABLE_ABR_CLEAR
#include "content_util.h"
#endif

#if ((defined(FEATURE_USE_AVCU_WITH_LIBCURL) &&  defined(AVCU_STOP_DOWNLOAD)) || defined(ENABLE_MPEG_DASH))
#include "avcu_api.h"
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "plbsvm.h"
#endif

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

/* Create a pmt control structure for each xconnection */
PMT_NWF_PLBK_CTRL g_pmt_nwf_plbk_ctrl[MAX_OPEN_XCONNECTIONS] = {{0},};

#ifndef MAX_IPV4_ADDR_LENGTH
#define MAX_IPV4_ADDR_LENGTH (16)
#endif

#define NW_PB_MAX_PORT_STR_LENGTH   (12)

typedef STATUS (*CONFIG_DELEGATE_HANDLER)(XC_NWFILE_PRODUCER * nwfprod,
                                               UBYTE xconnindex,
                                               IP_DELIVERY_DESC_EX *nw_delivery_params,
                                               CORE_CONNECTION* pcc);

typedef STATUS (*SharedProducerConfigHandler)( XC_PRODUCER *pprod,
                                                                                        UBYTE xconn_index);

typedef void (*ProducerEndHandler)( XC_PRODUCER *pprod,
                                                                    UBYTE xconn_index);

/* CR1273069*/
typedef struct cb_func_list {
    PMT_Processed_cb cb_ptr_PMT;
    Remove_Multicast_Entries cb_ptr_Multicast;
    NwFileProducerTuneNewStream cb_ptr_TuneNewStream;
    SharedProducerConfigHandler cb_ptr_sharedProdConfig;
    ProducerEndHandler  cb_ptr_producerEnd;
}CB_FUNC_LIST;

/*******************************************************************************
    PRIVATE FUNCTION PROTOTYPES
*******************************************************************************/
static STATUS XCNwFileProducerConfig (XC_PRODUCER *pprod, UBYTE xconn_index);
static void XCNwFileProducerAllocate (XC_PRODUCER *pprod);
static STATUS XCNwFileProducerRun (XC_PRODUCER *pprod, UBYTE xconn_index);
static STATUS XCNwFileProducerStopRun (XC_PRODUCER *pprod);
static STATUS XCNwFileProducerLockPmt (XCONNECTION xconnection,
                                       UBYTE ** p_pmt,
                                       DB_ACCESS_CONTROL *pmt_access_control,
                                       USHORT service_id);
static void XCNwFileProducerUnlockPmt (XCONNECTION xconnection,
                                       DB_ACCESS_CONTROL *pmt_access_control);
static void XconnCreatedUpdatePMTControl(XCONNECTION xconnection);
static void XconnDestroyedUpdatePMTControl(XCONNECTION xconnection);
static NWF_PLAYBACK_TYPE XCGetNwpbkProdSubType(void *pprod);
static STATUS NwFileProducerLockPmtBuf(XCONNECTION xconnection, UBYTE **p_pmt, USHORT service_id);
static void NwFileProducerUnlockPmt (XCONNECTION xconnection);
static STATUS NwfTsPlbkPMTProcessed(CORE_CONNECTION* pcc);
static STATUS NwfAbrPlbkPMTProcessed(CORE_CONNECTION* pcc);
static STATUS NwfIPVodUdpPlbkPMTProcessed(CORE_CONNECTION* pcc);
static STATUS NwfIPLivePlbkPMTProcessed(CORE_CONNECTION* pcc);
static void NwfIPLiveRemoveMulticastEntries(XC_NWFILE_PRODUCER * nwfile_prod, UBYTE xconn_index);
static void NwfDummyRemoveMulticastEntries(XC_NWFILE_PRODUCER * nwfile_prod, UBYTE xconn_index);
static STATUS XCNwDummyPmtProcessed(void* pcc);
static STATUS XCNwDummyTuneNewStream(void *pprod, UBYTE xconn_index);/* ULive01469993 */
static void XCNwDummyRemoveMulticastEntries(void *pprod, UBYTE xconn_index);
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
static void XCNwFileProducerFileError(XC_FILE_PRODUCER *pfp, FILE_STATUS error);
#endif /*ENABLE_MEDIA_GATEWAY_CLIENT*/
extern HDI_STATUS HDISHIM_OpenPlayXt(XCONNECTION xconnection, SHIM_OPEN_PARAMS *params , TAG *tag_p);
extern HDI_STATUS HDISHIM_PMTProcessingComplete( XCONNECTION xconnection );
static STATUS GetProducerDeliveryParams(CORE_CONNECTION *pcc,IP_DELIVERY_DESC_EX *nw_delivery_params );
static STATUS GetDeliveryFromNullDescriptor(IP_DELIVERY_DESC_EX *nw_delivery_params);

static void SetTsref(BOOLEAN state_variable,XC_NWFILE_PRODUCER *pfp);
/* ULive01469993 */
static STATUS NwFileProducerTuneNewStream_TS(XC_NWFILE_PRODUCER *pfp, UBYTE xconn_index);
static STATUS NwFileProducerTuneNewStream_NonTS(XC_NWFILE_PRODUCER *pfp, UBYTE xconn_index);
static STATUS NwFileProducerTuneNewStream_Abr(XC_NWFILE_PRODUCER *pfp, UBYTE xconn_index);
static STATUS NwFileProducerTuneNewStream_Multicast(XC_NWFILE_PRODUCER *pfp, UBYTE xconn_index);
static STATUS NwFileProducerTuneNewStream_Unicast(XC_NWFILE_PRODUCER *pfp, UBYTE xconn_index);
/*CQ1465851*/
static STATUS GetNwfProducerDeliveryParam(SERVICE_REF *service_ref, DELIVERY_DESC *delivery);


#ifdef ENABLE_IP_ABR_SCRAMBLED
extern void MarkECMBufferAsUnused(UBYTE buffer_mask);
#endif /*ENABLE_IP_ABR_SCRAMBLED*/

/* ULive01469993 */
static STATUS NwFileSharedProdTuneNewStream_Multicast (
                                                                                            XC_NWFILE_PRODUCER *pfp,
                                                                                            UBYTE xconn_index);


static STATUS NwfProdConfigTS_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                                                          UBYTE xconnindex,
                                                                          IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                                          CORE_CONNECTION* pcc);

static STATUS NwfProdConfigNonTS_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                                                                  UBYTE xconnindex,
                                                                                  IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                                                  CORE_CONNECTION* pcc);

static STATUS NwfProdConfigABR_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                                                                  UBYTE xconnindex,
                                                                                  IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                                                  CORE_CONNECTION* pcc);

static STATUS NwfProdConfigABRVOD_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                                                                      UBYTE xconnindex,
                                                                                      IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                                                      CORE_CONNECTION* pcc);

static STATUS NwfProdConfigIPMulticast_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                                                                            UBYTE xconnindex,
                                                                                            IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                                                            CORE_CONNECTION* pcc);

static STATUS NwfProdConfigIPUnicast_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                              UBYTE xconnindex,
                                              IP_DELIVERY_DESC_EX *nw_delivery_params,
                                              CORE_CONNECTION* pcc);

static STATUS NwfProdConfigCable_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                              UBYTE xconnindex,
                                              IP_DELIVERY_DESC_EX *nw_delivery_params,
                                              CORE_CONNECTION* pcc);

static STATUS NwfProdConfigStreamFromVerticalDevice_delegate(
                                                XC_NWFILE_PRODUCER *nwfprod,
                                                UBYTE xconnindex,
                                                IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                CORE_CONNECTION* pcc);


static STATUS ConfigProdDefault(XCONNECTION this_xconn,
                                                           XC_NWFILE_PRODUCER * nwfprod,
                                                           IP_EVENTNFYCLBK callback,
                                                           SHIM_OPEN_PARAMS* params);

static void InitNwfInternalStatus(CB_FUNC_LIST *cb_list,
                                                       CORE_CONNECTION *pcc,
                                                       XC_NWFILE_PRODUCER *nwfprod);

static BOOLEAN  NwFileProducerIsShared (XC_PRODUCER *pprod);

static STATUS NwfSharedProdConfigTS (XC_PRODUCER *pprod,
                                                                        UBYTE xconn_index);

static STATUS NwfSharedProdConfigNonTS(XC_PRODUCER *pprod,
                                                                                 UBYTE xconn_index);

static STATUS NwfSharedProdConfigABR (XC_PRODUCER *pprod,
                                                                            UBYTE xconn_index);

static STATUS NwfSharedProdConfigIPMulticast (XC_PRODUCER *pprod,
                                                                                        UBYTE xconn_index);

static STATUS NwfSharedProdConfigIPUnicast (XC_PRODUCER *pprod,
                                                                                    UBYTE xconn_index);


static void XCNwFileSharedProducerEnd (XC_PRODUCER *pprod, UBYTE xconn_index);
static void XCNwFileProducerEnd_Abr (XC_PRODUCER *pprod, UBYTE xconn_index);
static void XCNwFileProducerEnd_AbrVod(XC_PRODUCER *pprod, UBYTE xconn_index);
static void XCNwFileProducerEnd_NonTs (XC_PRODUCER *pprod, UBYTE xconn_index);
static void XCNwFileProducerEnd (XC_PRODUCER *pprod, UBYTE xconn_index);
static void NwFileProducerUnAllocate (XC_PRODUCER *pprod, UBYTE xconn_index);
static void DeactivateRfFrontEndXt (XCONNECTION xconnection, DEVICE_NO device_no);

static CONFIG_DELEGATE_HANDLER g_deligateHandlers[] = {
                                                NwfProdConfigTS_delegate,
                                                NwfProdConfigNonTS_delegate,
                                                NwfProdConfigABR_delegate,
                                                NwfProdConfigABRVOD_delegate,
                                                NwfProdConfigIPMulticast_delegate,
                                                NwfProdConfigIPUnicast_delegate,
                                                NwfProdConfigCable_delegate,
                                                NwfProdConfigStreamFromVerticalDevice_delegate,
                                                NwfProdConfigNonTS_delegate/* reusing non-ts handler for HTTP_NONTS_PLAYBACK_SECURE nwf playback type as well */
                                               };
extern BOOLEAN GetNfwNullTunedBeforeFlag(void);

extern void SetAllNullTunedBeforeFlag(void);
extern void SetNfwNullTunedBeforeFlag(void);
STATUS PlbGetPlaybackFile(XCONNECTION xconnection, UBYTE * file_name, BOOLEAN drm_protected);

/*******************************************************************************
 *
 *  Function Name : XCInitializeNWFileClassMethods
 *  Description   : Initialises Function pointers for NW File producer
 *
 *  Parameters    :
 *        PRODUCER_CLASS *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCInitializeNWFileClassMethods(PRODUCER_CLASS *prod_class)
{
    /* Initialise internal producer methods */
    prod_class->allocate                    = XCNwFileProducerAllocate;
    prod_class->xconn_run                   = XCNwFileProducerRun;
    prod_class->xconn_stop                  = XCNwFileProducerStopRun;
    prod_class->lock_pmt                    = XCNwFileProducerLockPmt;
    prod_class->unlock_pmt                  = XCNwFileProducerUnlockPmt;
    prod_class->GetProducerSubtype          = XCGetNwpbkProdSubType;
    prod_class->PMT_Processed               = XCNwDummyPmtProcessed;
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    prod_class->file_error                  = XCNwFileProducerFileError;
#endif /*ENABLE_MEDIA_GATEWAY_CLIENT*/
}

/*******************************************************************************
*  Function Name : XCIpFrontendInitConstruct
*  Description       : Initialises pointers to IpFrontend_PRODUCER structure member
*                              functions and intialise front-end producer state machine.
*
*  Parameters      : [IN] XC_PRODUCER *fp * : Pointer to the producer structure to be initialised
*                              [IN] DEVICE_NO: Device number
*  Changes           : None
*  Returns            : None
*******************************************************************************/
void XCNwFileProducerInitConstruct(XC_PRODUCER *fp, DEVICE_NO dev_no)
{
    USHORT indx = 0;
    XC_NWFILE_PRODUCER *pfp = (XC_NWFILE_PRODUCER *)fp;


    XCGetLock();

    pfp->NwFileProducerTuneNewStream = XCNwDummyTuneNewStream;
    pfp->Remove_Multicast_Entries = XCNwDummyRemoveMulticastEntries;
    pfp->prod.config_before_demux_init = XCNwFileProducerConfig;
    pfp->prod.config_after_demux_init = XCNwDummyTuneNewStream;/* ULive01469993 */
    pfp->prod.end = XCNwFileProducerEnd;

    /* Initialise state machine as UNALLOCATED */
    pfp->prod.prod_device.dev_state = DEVICE_UNALLOCATED;

    /* Initialise device number of this resource */
    pfp->prod.prod_device.dev_no = dev_no;

    pfp->GetProducerSubtype = XCGetNwpbkProdSubType;
    pfp->PMT_Processed = XCNwDummyPmtProcessed;

    /* Initialise core_connection pointers */
    for (indx = 0; indx < MAX_XCONN_SHARING_PRODUCER; indx++)
    {
        pfp->prod.pcc[indx] = NULL;
    }

    memset(pfp->nwf_src_details.ip_stream_info, 0, (sizeof(IP_STREAM_INFORMATION) * MAX_IP_STREAM_INFO));

    pfp->nwfile_state = NW_FILE_INITIALISED ;

    XCFreeLock();
}


/*******************************************************************************
*  Function Name : NwfProdConfigTS_delegate
*  Description   :    Delegate function for TS playback, constructs open params.
*
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*                         IP_DELIVERY_DESC_EX *:   pointer to delivery params
*                         CORE_CONNECTION * : pointer to core connection structure
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
 ******************************************************************************/
 static STATUS NwfProdConfigTS_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                              UBYTE xconnindex,
                                              IP_DELIVERY_DESC_EX *nw_delivery_params,
                                              CORE_CONNECTION* pcc)
{
    STATUS ret_status = NOT_OK;
    SHIM_OPEN_PARAMS params;
    CB_FUNC_LIST cb_list = {0};
    memset(&params, 0, sizeof(SHIM_OPEN_PARAMS));
    params.type = SHIM_PLAYER_TYPE_HTTP;

    strcpy((char*)(params.open_params.http_params.url_path),
        (const char *)(nw_delivery_params->delivery_prop.http_ts_playback_prop.url));

    NWF_STREAMING_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "NwfProdConfigTS_delegate", "url is %s",
                        nw_delivery_params->delivery_prop.http_ts_playback_prop.url ));

    /*CQ961001: Feature: Play From Last Viewed Byte Position support for Network Player*/
    sprintf((char *)(params.open_params.http_params.params),
                "average_bitrate_in_bps=\"%lu\" server_timeout=\"%lu\" last_viewed_byte_position=\"%s\" last_viewed_time_position=\"%lu\" audio_only=\"%s\"",
                nw_delivery_params->delivery_prop.http_ts_playback_prop.bitrate,
                nw_delivery_params->delivery_prop.http_ts_playback_prop.http_timeout,
                nw_delivery_params->delivery_prop.http_ts_playback_prop.last_viewed_position,
                nw_delivery_params->delivery_prop.http_ts_playback_prop.last_viewed_time_position,
                (nw_delivery_params->delivery_prop.http_ts_playback_prop.audio_only ? "true":"false"));


     NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NwfProdConfigTS_delegate",
                           "param = %s", params.open_params.http_params.params));


    ret_status =  ConfigProdDefault(pcc->xconnection,
                                    nwfprod,
                                    NwfPlbkServmonCallback_Generic,
                                    &params);
    if (OK == ret_status)
    {
        /* table_array_ptr contains table_set which shall be used in UpdateCommonTableXconnection */
        /* ulive01465851 */
        UpdateTSConfigTableArray(&pcc->table_param);
        cb_list.cb_ptr_Multicast = NwfDummyRemoveMulticastEntries;
        cb_list.cb_ptr_PMT = NwfTsPlbkPMTProcessed;
        cb_list.cb_ptr_TuneNewStream  = NwFileProducerTuneNewStream_TS;
        cb_list.cb_ptr_sharedProdConfig = NwfSharedProdConfigTS;
        cb_list.cb_ptr_producerEnd = XCNwFileProducerEnd;

        InitNwfInternalStatus(&cb_list, pcc, nwfprod);
    }

    return ret_status;

}

/*******************************************************************************
*  Function Name : NwfProdConfigNonTS_delegate
*  Description   :    Delegate function for Non TS playback, constructs open params.
*
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*                         IP_DELIVERY_DESC_EX *:   pointer to delivery params
*                         CORE_CONNECTION * : pointer to core connection structure
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
 ******************************************************************************/
static STATUS NwfProdConfigNonTS_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                                  UBYTE xconnindex,
                                                  IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                  CORE_CONNECTION* pcc)
{
    STATUS ret_status = NOT_OK;
    SHIM_OPEN_PARAMS params;
    CB_FUNC_LIST cb_list = {NULL};
#ifdef ENABLE_MPEG_DASH
    XCONN_EXT_INFO_TYPE xcon_info_type;
    XCONN_EXT_INFO xconn_ext_info;
    XSTATUS status = NOT_OK;

    /*Retrieve content type from HTTPNonTS plugin. 1-VOD 2-LINEAR (Refer DRM_CONTENT_TYPE from apiplay.h)*/
    memset((void*)&xconn_ext_info, 0, sizeof(xconn_ext_info));
    xcon_info_type = NON_TS_PLAYBACK_INFO;
    status = X48_GetXconnExtendedInfo(pcc->xconnection, xcon_info_type, &xconn_ext_info);
#endif /*ENABLE_MPEG_DASH*/

    memset(&params, 0, sizeof(SHIM_OPEN_PARAMS));
    params.type = SHIM_PLAYER_TYPE_HTTP;

    strcpy((char*)(params.open_params.http_params.url_path),
                (const char *)(nw_delivery_params->delivery_prop.http_ts_playback_prop.url));

    sprintf((char*)params.open_params.http_params.params,"user_content_abr=\"%s\"",(nw_delivery_params->delivery_prop.http_ts_playback_prop.ucf_type==CONTENT_FORMAT_TYPE_MPEGDASH)?"true":"false");
#ifdef ENABLE_MPEG_DASH
    switch(xconn_ext_info.INFO.nonts_play_param.content_type)
    {
        case CONTENT_TYPE_LINEAR:
        {
            params.open_params.http_params.content_type = (ULONG)AVCU_API_ABR_ASSET_TYPE_LIVE;
        }
        break;
        default:
        {
            params.open_params.http_params.content_type = (ULONG)AVCU_API_ABR_ASSET_TYPE_VOD;
        }
        break;
    }

    if(HTTP_NONTS_PLAYBACK_SECURE == nw_delivery_params->del_type)
    {
        params.open_params.http_params.is_secure = TRUE;
    }
#endif /*ENABLE_MPEG_DASH*/

    NWF_STREAMING_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "NwfProdConfigNonTS_delegate", "url is %s",
                        nw_delivery_params->delivery_prop.http_ts_playback_prop.url ));

    ret_status =  ConfigProdDefault(pcc->xconnection,
                                     nwfprod,
                                     NwfPlbkServmonCallback_Generic,
                                     &params);
    if(OK == ret_status)
    {
        cb_list.cb_ptr_Multicast = NwfDummyRemoveMulticastEntries;
        cb_list.cb_ptr_PMT = NwfAbrPlbkPMTProcessed;
        cb_list.cb_ptr_TuneNewStream  = NwFileProducerTuneNewStream_NonTS;
        cb_list.cb_ptr_sharedProdConfig = NwfSharedProdConfigNonTS;
        cb_list.cb_ptr_producerEnd = XCNwFileProducerEnd_NonTs;

        InitNwfInternalStatus(&cb_list, pcc, nwfprod);
    }
    /* Update PMT control structure with this xconnection */
    XconnCreatedUpdatePMTControl(pcc->xconnection);

    return ret_status;
}

/*******************************************************************************
*  Function Name : NwfProdConfigABR_delegate
*  Description   :    Delegate function for ABR playback, constructs open params.
*
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*                         IP_DELIVERY_DESC_EX *:   pointer to delivery params
*                         CORE_CONNECTION * : pointer to core connection structure
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
 ******************************************************************************/
static STATUS NwfProdConfigABR_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                               UBYTE xconnindex,
                                               IP_DELIVERY_DESC_EX *nw_delivery_params,
                                               CORE_CONNECTION* pcc)
{
    STATUS ret_status = NOT_OK;
    SHIM_OPEN_PARAMS params;
    CB_FUNC_LIST cb_list = {NULL};

    memset(&params, 0, sizeof(SHIM_OPEN_PARAMS));
    params.type = SHIM_PLAYER_TYPE_HTTP;

    strcpy((char*)(params.open_params.http_params.url_path),
                (const char *)(nw_delivery_params->delivery_prop.http_ts_playback_prop.url));


    NWF_STREAMING_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "NwfProdConfigABR_delegate", "url is %s",
                        nw_delivery_params->delivery_prop.http_ts_playback_prop.url ));

    ret_status =  ConfigProdDefault(pcc->xconnection,
                                     nwfprod,
                                     NwfPlbkServmonCallback_Abr,
                                     &params);
    if(OK == ret_status)
    {
        cb_list.cb_ptr_Multicast = NwfDummyRemoveMulticastEntries;
        cb_list.cb_ptr_PMT = NwfAbrPlbkPMTProcessed;
        cb_list.cb_ptr_TuneNewStream  = NwFileProducerTuneNewStream_Abr;
        cb_list.cb_ptr_sharedProdConfig = NwfSharedProdConfigABR;
        cb_list.cb_ptr_producerEnd = XCNwFileProducerEnd_Abr;

        InitNwfInternalStatus(&cb_list, pcc, nwfprod);
    }
    /* Update PMT control structure with this xconnection */
    XconnCreatedUpdatePMTControl(pcc->xconnection);

    return ret_status;
}

/*******************************************************************************
*  Function Name : NwfProdConfigABRVOD_delegate
*  Description   :    Delegate function for ABR VOD playback, does nothing
*
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*                         IP_DELIVERY_DESC_EX *:   pointer to delivery params
*                         CORE_CONNECTION * : pointer to core connection structure
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
******************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static STATUS NwfProdConfigABRVOD_delegate(XC_NWFILE_PRODUCER *nwfprod,
                                           UBYTE xconnindex,
                                           IP_DELIVERY_DESC_EX *nw_delivery_params,
                                           CORE_CONNECTION* pcc)
{
    STATUS ret_status = NOT_OK;
    SHIM_OPEN_PARAMS params;
    CB_FUNC_LIST cb_list = {NULL};

    nw_delivery_params = nw_delivery_params;
    xconnindex = xconnindex;

    memset(&params, 0, sizeof(SHIM_OPEN_PARAMS));
    params.type = SHIM_PLAYER_TYPE_HTTP;
#ifdef ENABLE_ABR_CLEAR
    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NwfProdConfigABRVOD_delegate","uri is %s",(nwfprod->nwf_src_details.uri)));

    ret_status =  CU_GetContentReference((const char *)(nwfprod->nwf_src_details.uri),
                                    CU_GET_REF_TYPE_URL,
                                    (char*)(params.open_params.http_params.url_path),
                                    sizeof(params.open_params.http_params.url_path));

    if (ret_status != OK)
    {
        strcpy((char*)(params.open_params.http_params.url_path),
               (const char*)(nwfprod->nwf_src_details.uri));
    }
    else
    {
        CU_ReleaseContentIdReference((const char *)(nwfprod->nwf_src_details.uri),CU_RELEASE_REF_TYPE_URL);
    }

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NwfProdConfigABRVOD_delegate","url_path is %s",(params.open_params.http_params.url_path)));
#else
    strcpy((char*)(params.open_params.http_params.url_path),
           (const char*)(nwfprod->nwf_src_details.uri));

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NwfProdConfigABRVOD_delegate","url is %s",(nwfprod->nwf_src_details.uri)));

#endif
    ret_status = ConfigProdDefault(pcc->xconnection,
                                   nwfprod,
                                   NwfPlbkServmonCallback_AbrVod,
                                   &params);
    if(OK == ret_status)
    {
        cb_list.cb_ptr_Multicast = NwfDummyRemoveMulticastEntries;
        cb_list.cb_ptr_PMT = NwfAbrPlbkPMTProcessed;
        cb_list.cb_ptr_TuneNewStream  = NwFileProducerTuneNewStream_Abr;
        cb_list.cb_ptr_sharedProdConfig = NwfSharedProdConfigABR;
        cb_list.cb_ptr_producerEnd = XCNwFileProducerEnd_AbrVod;

        InitNwfInternalStatus(&cb_list, pcc, nwfprod);
    }

    /* Update PMT control structure with this xconnection */
    XconnCreatedUpdatePMTControl(pcc->xconnection);

    return ret_status;
}

/*******************************************************************************
*  Function Name : NwfProdConfigABR_delegate
*  Description   :    Delegate function for Multicast IP Live Streaming , constructs open params.
*
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*                         IP_DELIVERY_DESC_EX *:   pointer to delivery params
*                         CORE_CONNECTION * : pointer to core connection structure
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
 ******************************************************************************/
static STATUS NwfProdConfigIPMulticast_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                                                                          UBYTE xconnindex,
                                                                                          IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                                                          CORE_CONNECTION* pcc)
{
    STATUS ret_status = NOT_OK;
    SHIM_OPEN_PARAMS params;
    BYTE url[NW_PB_MAX_URL_LENGTH] = {0};
    CB_FUNC_LIST cb_list = {NULL};
    BYTE port_str[NW_PB_MAX_PORT_STR_LENGTH] = {0};
#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    char ip_str[40];
#endif
    memset(&params, 0, sizeof(SHIM_OPEN_PARAMS));
    params.type = SHIM_PLAYER_TYPE_UDP;

    /* ULive01500914:When a different IP address is obtained at DHCP renewal, multicast drop fails as MS still uses the older IP
    as multicast local IP address further causing AV loss. So setting multicast_local_address to NULL string here ensures MS binds
    to INADDR_ANY and change in IP will not cause any drop/join failure */

#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    if(GetEthernetIPAddress(ip_str) == OK)
    {
        sprintf((char *)url,"multicast_local_address=\"%s",ip_str);
        strcat((char *)url, "\"");
    }
    else
#endif
    {
        strcpy((char *)url,"multicast_local_address=\"");
        strcat((char *)url, "\"");
    }
    if(pcc->conn_type == XCONNTYPE_NULL_CONSUMER)
    {
        /* CQ1469307, udp_bind_port should be used as per MS */
        strcat((char *)url," udp_bind_port=\"");
        sprintf ((char *)port_str, "%d", nw_delivery_params->delivery_prop.cable_plbk_property.network.ip.port);
        strcat((char *)port_str, "\"");
        strcat((char *)url, (const char *)port_str);
    }

    NWF_STREAMING_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                                            "NwfProdConfigIPMulticast_delegate", "url is %s",
                                                url ));

    strncpy((char*)(params.open_params.udp_params.url_path),
                        (const char *)url,
                        NW_PB_MAX_URL_LENGTH);

    ret_status =  ConfigProdDefault(pcc->xconnection,
                                                         nwfprod,
                                                         NwfPlbkServmonCallback_IPMulticast,
                                                         &params);
    if(OK == ret_status)
    {
        /*CQ1465851*/
        UpdateIPTVConfigTableArray(&pcc->table_param);

        cb_list.cb_ptr_Multicast = NwfIPLiveRemoveMulticastEntries;
        cb_list.cb_ptr_PMT = NwfIPLivePlbkPMTProcessed;
        cb_list.cb_ptr_TuneNewStream  = NwFileProducerTuneNewStream_Multicast;
        cb_list.cb_ptr_sharedProdConfig = NwfSharedProdConfigIPMulticast;
        cb_list.cb_ptr_producerEnd = XCNwFileProducerEnd;

         InitNwfInternalStatus(&cb_list, pcc, nwfprod);
    }

    return ret_status;
}

/*******************************************************************************
*  Function Name : NwfProdConfigIPUnicast_delegate
*  Description   :    Delegate function for IP VOD playback, constructs open params.
*
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*                         IP_DELIVERY_DESC_EX *:   pointer to delivery params
*                         CORE_CONNECTION * : pointer to core connection structure
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
 ******************************************************************************/
static STATUS NwfProdConfigIPUnicast_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                                                                        UBYTE xconnindex,
                                                                                        IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                                                        CORE_CONNECTION* pcc)
{
    STATUS ret_status = NOT_OK;
    SHIM_OPEN_PARAMS params;
    CB_FUNC_LIST cb_list = {NULL};

    xconnindex = xconnindex;

    memset(&params, 0, sizeof(SHIM_OPEN_PARAMS));
    params.type = SHIM_PLAYER_TYPE_UDP;

    strcpy((char*)(params.open_params.udp_params.url_path),
       (const char*)(nw_delivery_params->delivery_prop.udp_plbk_property.url));

    NWF_STREAMING_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "XCNwFileProducerConfig", "url is %s",
                    nw_delivery_params->delivery_prop.udp_plbk_property.url ));


    ret_status =  ConfigProdDefault(pcc->xconnection,
                                     nwfprod,
                                     NwfPlbkServmonCallback_IPUnicast,
                                     &params);
    if(OK == ret_status)
    {

        cb_list.cb_ptr_Multicast = NwfDummyRemoveMulticastEntries;
        cb_list.cb_ptr_PMT = NwfIPVodUdpPlbkPMTProcessed;
        cb_list.cb_ptr_TuneNewStream  = NwFileProducerTuneNewStream_Unicast;
        cb_list.cb_ptr_sharedProdConfig = NwfSharedProdConfigIPUnicast;
        cb_list.cb_ptr_producerEnd = XCNwFileProducerEnd;

        InitNwfInternalStatus(&cb_list, pcc, nwfprod);
    }

    return ret_status;
}

/*******************************************************************************
*  Function Name : NwfProdConfigCable_delegate
*  Description   :    Delegate function for Cable VOD playback, does nothing
*
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*                         IP_DELIVERY_DESC_EX *:   pointer to delivery params
*                         CORE_CONNECTION * : pointer to core connection structure
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
 ******************************************************************************/
/*lint -e715*/
static STATUS NwfProdConfigCable_delegate(XC_NWFILE_PRODUCER * nwfprod,
                                                UBYTE xconnindex,
                                                IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                CORE_CONNECTION* pcc)
{
    return OK;
}
/*lint +e715*/


/*******************************************************************************
*  Function Name : NwfProdConfigStreamFromVerticalDevice_delegate
*  Description   :    Delegate function for Stream from vertical device playback, does nothing
*
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*                         IP_DELIVERY_DESC_EX *:   pointer to delivery params
*                         CORE_CONNECTION * : pointer to core connection structure
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
******************************************************************************/
static STATUS NwfProdConfigStreamFromVerticalDevice_delegate(
                                                            XC_NWFILE_PRODUCER *nwfprod,
                                                            UBYTE xconnindex,
                                                            IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                            CORE_CONNECTION* pcc)
{
    STATUS ret_status = NOT_OK;
    SHIM_OPEN_PARAMS params;
    CB_FUNC_LIST cb_list = {NULL};
    XCONN_EXT_INFO xconn_ext_info;
    XSTATUS status = NOT_OK;
    XCONN_EXT_INFO_TYPE xcon_info_type;

    nw_delivery_params = nw_delivery_params;
    xconnindex = xconnindex;

    memset((void*)&xconn_ext_info, 0, sizeof(xconn_ext_info));

    xcon_info_type = LIVESTREAMING_IPC_INFO;

    status = X48_GetXconnExtendedInfo(pcc->xconnection, xcon_info_type, &xconn_ext_info);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NwfProdConfigStreamFromVerticalDevice_delegate",
                    " stat - [%x] CM ID- [%d] http session identifier 0x[%x], ",
                    status,
                    xconn_ext_info.INFO.ipc_param.cm_con_id,
                    xconn_ext_info.INFO.ipc_param.http_sesion_id));


    memset(&params, 0, sizeof(SHIM_OPEN_PARAMS));

    params.type = SHIM_PLAYER_TYPE_STREAM_FROM_NETWORK;
    params.open_params.streamFromNet_params.connection_manager_id = xconn_ext_info.INFO.ipc_param.cm_con_id;
    params.open_params.streamFromNet_params.http_request_id = xconn_ext_info.INFO.ipc_param.http_sesion_id;

    /*TODOLS; cechk with shim team on allocation of memory on this pointer; if allocaiton is not needed check for possinble scenarios where xconn core connectio structure
    may get freed and memory is overwritten; check how to handle such scenarios*/
    params.open_params.streamFromNet_params.gw_service_locator = pcc->src_cfg.type.ip_program.data.uri;


    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NwfProdConfigStreamFromVerticalDevice_delegate","url is %s",(params.open_params.streamFromNet_params.gw_service_locator)));

    ret_status = ConfigProdDefault(
                                    pcc->xconnection,
                                    nwfprod,
                                    NwfPlbkServmonCallback_StreamFromVerticalDevice,
                                    &params);
    if(OK == ret_status)
    {
        /*TODOLS: below is anyhow required because when freeing up of the resources, cb_ptr_Multicast funciton is called
         without NULL check*/
        cb_list.cb_ptr_Multicast = NwfDummyRemoveMulticastEntries;
        cb_list.cb_ptr_producerEnd = XCNwFileProducerEnd;

        /*TODOLS: check if this is required; if not required assign cb pointers to NULL so that the parent network file producer structure funtion pointers are
         properly SSIGNED during call to InitNwfInternalStatus*/
        /*cb_list.cb_ptr_PMT = NwfAbrPlbkPMTProcessed;
        cb_list.cb_ptr_TuneNewStream  = NwFileProducerTuneNewStream_Abr;
        cb_list.cb_ptr_sharedProdConfig = NwfSharedProdConfigABR;
        cb_list.cb_ptr_producerEnd = XCNwFileProducerEnd_AbrVod;*/

        InitNwfInternalStatus(&cb_list, pcc, nwfprod);

        if(xconn_ext_info.INFO.ipc_param.ipc_streaming_content_type == CONTENT_TYPE_LIVE)
        {
            XCGetLock();
            nwfprod->current_service.hardware_state = HS_AWAITING_SIGNAL_LOCK;
            XCFreeLock();
        }
    }

    /* Update PMT control structure with this xconnection */
    XconnCreatedUpdatePMTControl(pcc->xconnection);

    return ret_status;
}



/*******************************************************************************
*  Function Name : ConfigSharedProducer
*  Description   :    Handler for shared producer configuration.
*                          In case of shared producer, only we need to activate and register with SHIM
*                           for event notifications (locked/unlocked). we dont have to call
*                           HDISHIM_Openplayxt as we have already opened the session with SHIM
*                           at the time of producer config.
*
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*                         IP_DELIVERY_DESC_EX *:   pointer to delivery params
*                         CORE_CONNECTION * : pointer to core connection structure
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
 ******************************************************************************/
static STATUS ConfigSharedProducer (CORE_CONNECTION *pcc, IP_EVENTNFYCLBK callback)
{
    STATUS status = NOT_OK;

    status = HDIActivateRfFrontEndXt(pcc->xconnection, MEMORY, pcc->pprod->prod_device.dev_no);

    if( status == OK )
    {
        /* Register an event call back for the stream status with SHIM */
        status = HDISHIM_RegisterIPEventCb (pcc->xconnection, callback);

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                " ConfigSharedProducer",
                                                "Registered CB - ret_status = %d",
                                                 status));
    }
    else
    {

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                " ConfigSharedProducer",
                                                "Failed to Activate the Front End - ret_status = %d",
                                                status));
    }

    return status;
}

/*******************************************************************************
*  Function Name : NwfSharedProdConfigIPMulticast
*  Description   : Initialise front-end (NW FILE, an virtual front end) and internal
*                  fields of COREConnection related to service control. It also
*                  changes the front-end producer status machine from UNALLOCATED
*                  to ALLOCATED.
*
*  Parameters    : XC_PRODUCER *: pointer to the producer to be initialised.
*                      UBYTE: xconn index
*  Changes       : None
*  Returns       : STATUS : status saying if the initialisation has been done properly.
 ******************************************************************************/
 /* CR 1273069 - IP PVR - Demux Sharing support */
static STATUS NwfSharedProdConfigIPMulticast  (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    STATUS status = OK;
    XC_NWFILE_PRODUCER * pfp = NULL;
    CORE_CONNECTION *pcc = NULL;

    NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY,
                                            INS_FILE_LINE,
                                            "NwfSharedProdConfigIPMulitcast",
                                            "Entered for xconn_index = %d",
                                            xconn_index));

    pfp = (XC_NWFILE_PRODUCER *)pprod;

    if (NwFileProducerIsShared(pprod))
    {
        pcc = pprod->pcc[xconn_index];

        status  = ConfigSharedProducer (pcc, NwfPlbkServmonCallback_IPMulticast);

        if (status == OK)
        {
            /* Regiseter new function as we dont need to tune while sharing the producer,
                 we just need to schedule the tables */
            XCGetLock();
            pfp->prod.config_after_demux_init = NwFileSharedProdTuneNewStream_Multicast; /* ULive01469993 */
            pfp->NwFileProducerTuneNewStream = NwFileSharedProdTuneNewStream_Multicast;
            pprod->end = XCNwFileSharedProducerEnd;
            XCFreeLock();
        }
        else
        {
            NotifyXconnConnStatus(pcc, XCONN_CONNECT_RESULT_ERROR_FILEPRODUCER_CONFIG_FAIL);

            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                    " XCNwFileProducerConfig",
                                                    "Notify (conn) error Network File Producer for xconnection :  %d",
                                                    pcc->xconnection));
        }
    }

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                           INS_FILE_LINE,
                                           "NwfSharedProdConfigIPMulticast",
                                           "returning status %d",
                                            status));

    return(status);
}



/*******************************************************************************
*  Function Name : ConfigProdDefault
*  Description   :    Configures NwFile producer by changing the state to NW_FILE_OPENED
*
*  Parameters    :   XCONNECTION : Xconnection number which will be passed to SHIM
*                           XC_NWFILE_PRODUCER *: pointer to NwFIle producer
*                           IP_EVENTNFYCLBK : callback called by SHIM on receiving events from MS
*                           SHIM_OPEN_PARAMS * : pointer to open params passed to SHIM
*
*  Changes       :    None
*  Returns       :     STATUS: OK/NOT_OK
* *****************************************************************************/

static STATUS ConfigProdDefault(XCONNECTION this_xconn,
                                                           XC_NWFILE_PRODUCER * nwfprod,
                                                           IP_EVENTNFYCLBK callback,
                                                           SHIM_OPEN_PARAMS* params)
{
    STATUS ret_status = NOT_OK;

    ret_status = HDISHIM_OpenPlayXt(this_xconn, params, (TAG *)(&(nwfprod->nwfile_play_tag)));

     NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                           " ConfigProdDefault",
                                           "HDISHIM_OpenPlayXt : Status = %d Tag = %u",
                                           ret_status,(nwfprod->nwfile_play_tag)));
    if (ret_status == OK)
    {
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 11", "HDISHIM_OpenPlayXt called for Xconnection %u", this_xconn));
        nwfprod->nwfile_state = NW_FILE_OPENED;

        /* Register an event call back for the stream status with SHIM */
        ret_status = HDISHIM_RegisterIPEventCb(this_xconn, callback);

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                            " ConfigProdDefault",
                                            "HDISHIM_RegisterIPEventCb Status = %d",
                                            ret_status));
    }

    return ret_status;

}

/*******************************************************************************
*  Function Name : InitNwfInternalStatus
*  Description   :    Initialises NwFile producer states
*
*  Parameters    :   PMT_Processed_cb : pointer to PMT processed Callback
*                           CORE_CONNECTION * : pointer to core connection structure
*                           XC_NWFILE_PRODUCER *: pointer to NwFIle producer to be initialised.
*  Changes       :    None
*  Returns       :     None
* *****************************************************************************/

static void InitNwfInternalStatus( CB_FUNC_LIST  *list,
                                                           CORE_CONNECTION *pcc,
                                                           XC_NWFILE_PRODUCER *nwfprod)
{

    XCGetLock();
    /* Need to test the consequences of these changes */
    nwfprod->current_service.hardware_state = HS_STARTUP;
    nwfprod->current_service.tsref_valid = TRUE;
    nwfprod->current_service.signal_quality_enabled = FALSE;
    nwfprod->notify_pmt_complete = FALSE;
    nwfprod->nw_pb_ca_status_request = TRUE;
    nwfprod->present_speed = DRIVER_RESUME_SPEED;/* CQ960162*/
    /* Change ends here */
    InitialiseServiceMain(pcc);

    nwfprod->prod.prod_device.dev_state = DEVICE_CONFIGURED;
    nwfprod->prod.end = list->cb_ptr_producerEnd;
    nwfprod->PMT_Processed = list->cb_ptr_PMT;
    nwfprod->Remove_Multicast_Entries = list->cb_ptr_Multicast;
    nwfprod->NwFileProducerTuneNewStream = list->cb_ptr_TuneNewStream;
    nwfprod->prod.config_before_demux_init = list->cb_ptr_sharedProdConfig;
    nwfprod->prod.config_after_demux_init = list->cb_ptr_TuneNewStream; /* ULive01469993 */
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    nwfprod->vertical_device_status= STREAM_FROM_VERTICAL_DEVICE_STATUS_NONE;
#endif
    XCFreeLock();
}

/*******************************************************************************
*  Function Name : XCNwFileProducerConfig
*  Description   : Initialise front-end (NW FILE, an virtual front end) and internal
*                  fields of COREConnection related to service control. It also
*                  changes the front-end producer status machine from UNALLOCATED
*                  to ALLOCATED.
*
*  Parameters    : XC_PRODUCER *: pointer to the producer to be initialised.
*                      UBYTE: xconn index
*  Changes       : None
*  Returns       : STATUS : status saying if the initialisation has been done properly.
 ******************************************************************************/
static STATUS XCNwFileProducerConfig (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    STATUS status = NOT_OK;
    XC_NWFILE_PRODUCER * pfp = NULL;
    CORE_CONNECTION *pcc = NULL;
    IP_DELIVERY_DESC_EX nw_delivery_params;
    NWF_PLAYBACK_TYPE nw_plbk_type;

    NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"XCNwFileProducerConfig","Entered for xconn_index = %d",xconn_index));

    memset((void*)&nw_delivery_params, 0, sizeof(nw_delivery_params));

    /*lint -e717*/
    do
    {
        if(pprod == NULL)
        {
            status = ILLEGAL_PARAMETER;
            break;
        }

        pfp = (XC_NWFILE_PRODUCER *)pprod;
        pcc = pprod->pcc[xconn_index];

        if(pcc == NULL)
        {
            status = ILLEGAL_PARAMETER;
            break;
        }

        NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"XCNwFileProducerConfig","state = %d xcon_type: %d",pfp->nwfile_state,pcc->conn_type));

        if( pfp->nwfile_state == NW_FILE_OPENED)
        {
            status = OK;
            break;
        }

        /* Check if resource has to be totally configured */
        if(pprod->prod_device.dev_state != DEVICE_UNALLOCATED)
        {
            status = NOT_OK;
            break;
        }

        NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"XCNwFileProducerConfig","xconn = %d",pprod->pcc[xconn_index]->xconnection));

        /* ULive01170731-OTT VOD development in CORE */
        if((pcc->conn_id != GetXconnIdForAbrVod())&&
           (pcc->conn_id != GetXconnIdForStreamFromVerticalDevice()) &&
           (OK != GetProducerDeliveryParams(pcc,&nw_delivery_params)))
        {
            /*Mainly Null consumer case we shouldnt be going to shim with this NULL URLs*/
            /*This will make sure NULL is created and events are posted to application*/

            status = GetDeliveryFromNullDescriptor(&nw_delivery_params);
            if(status == OK)
            {
                pfp->plbk_type = nw_delivery_params.del_type;
            }

            if((status != OK)||(HTTP_ABR_PLAYBACK == pfp->plbk_type))
            {
                status = PARAMETER_ERROR;
                break;
            }
        }

        /* GET - IP  CQ1134276 */
        /* ULive01481552: [OTT CA] AV loss on all OTT Service while last chunk is getting
                          decoded (Empty Buffer) followed by enter & exit from standby*/
        status = HDIActivateRfFrontEndXt(pcc->xconnection, MEMORY, pprod->prod_device.dev_no);
        if( status != OK )
        {
            break;
        }

        /* ULive01170731-OTT VOD development in CORE */
        if(pcc->conn_id == GetXconnIdForAbrVod())
        {
            nw_plbk_type = HTTP_ABR_VOD_PLAYBACK;
        }
        else if(pcc->conn_id == GetXconnIdForStreamFromVerticalDevice())
        {
            nw_plbk_type  = STREAM_FROM_VERTICAL_DEVICE_PLAYBACK;
        }
        else
        {
            nw_plbk_type = nw_delivery_params.del_type;
        }

        XCGetLock();
        /* Configure producer subtype */
        pfp->plbk_type = nw_plbk_type;

        XCFreeLock();

        /* Now we know what is the subtype we can delegate the work to the required guy */
        status = g_deligateHandlers[nw_plbk_type](pfp,
                                                  xconn_index,
                                                  &nw_delivery_params,
                                                  pcc);
    }while(FALSE);
    /*lint +e717*/


    /* Check if resource in being shared and asign it to the new xconnection without
        initialising totally the frontend */


    if ((status != OK) && (pcc != NULL) && (pcc->notify_client))
    {
        NotifyXconnConnStatus(pcc,XCONN_CONNECT_RESULT_ERROR_FILEPRODUCER_CONFIG_FAIL);

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCNwFileProducerConfig",
                           "Notify (conn) error Network File Producer %d", pcc->xconnection));
    }

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                           INS_FILE_LINE,
                                           "XCNwFileProducerConfig",
                                           "returning status %d",
                                            status));

    return(status);
}

/*******************************************************************************
*  Function Name : GetProducerDeliveryParams
*  Description   :    Returns the delivery params of producer
*
*  Parameters    :  [IN]CORE_CONNECTION * : pointer to core connection structure
*                          [OUT]IP_DELIVERY_DESC_EX *  : pointer to the delivery params
*  Changes       : None
*  Returns       : STATUS : OK/NOT_OK
* *****************************************************************************/

static STATUS GetProducerDeliveryParams(CORE_CONNECTION *pcc,IP_DELIVERY_DESC_EX *nw_delivery_params )
{

    STATUS ret_status = NOT_OK;
    SERVICE_REF service_ref;
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
    XCONN_EXT_INFO xconn_ext_info;
#endif
    GetCurrentServiceRef(pcc, &service_ref);
    ret_status = GetNwfDeliveryParams(&service_ref, nw_delivery_params);

    if( ret_status != OK )
    {
       nw_delivery_params->delivery_prop.cable_plbk_property.tag = (UBYTE)DT_IP_DELIVERY_SYSTEM; /* Set the tag type to IP delivery tag. */
       ret_status = GetDeliveryDescriptor(&service_ref,&(nw_delivery_params->delivery_prop.cable_plbk_property));
       if(OK == ret_status)
       {
           /* Set the del_type as IP_MULTICAST_PLAYBACK */
           nw_delivery_params->del_type = IP_MULTICAST_PLAYBACK;

       }
    }
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
    else if((ret_status == OK) && (nw_delivery_params->del_type == HTTP_ABR_PLAYBACK))
    {
        memset((void*)&xconn_ext_info, 0, sizeof(xconn_ext_info));
        if(XSTATUS_OK == X48_GetXconnExtendedInfo(pcc->xconnection, ABR_LIVE_INFO, &xconn_ext_info))
        {
            strncpy(nw_delivery_params->delivery_prop.http_ts_playback_prop.url, xconn_ext_info.INFO.abr_live_param.abrcontent_url, NW_PB_MAX_URL_LENGTH);
			nw_delivery_params->delivery_prop.http_ts_playback_prop.url[NW_PB_MAX_URL_LENGTH - 1] = 0;
        }
    }
#endif
    return ret_status;

}

/*******************************************************************************
*  Function Name : GetDeliveryFromNullDescriptor
*  Description   :    Returns the delivery params present in Null consumer Xconnection
*
*  Parameters    :   [OUT]IP_DELIVERY_DESC_EX *  : pointer to the delivery params
*  Changes       :    None
*  Returns       :     STATUS : OK/NOT_OK
* *****************************************************************************/

static STATUS GetDeliveryFromNullDescriptor(IP_DELIVERY_DESC_EX *nw_delivery_params)
{
    STATUS ret_status = NOT_OK;
    DELIVERY_DESC null_cons_desc = {0};

    GetNULLConsumerDescriptor(&null_cons_desc);

    if ( (null_cons_desc.tag == (UBYTE)DT_IP_DELIVERY_SYSTEM) &&
         (null_cons_desc.network.ip.stream_type == IP_STREAM_TYPE_CMDC_DATA) )
    {
        /*Mainly Null consumer case we shouldnt be going to shim with this NULL URLs*/
        /*This will make sure NULL is created and events are posted to application*/

            nw_delivery_params->del_type = HTTP_ABR_PLAYBACK;
            ret_status = OK;

    }
    if((null_cons_desc.tag == (UBYTE)DT_IP_DELIVERY_SYSTEM) &&
        (null_cons_desc.network.ip.stream_type == IP_STREAM_TYPE_SI_DATA))
    {
        /* Set the del_type as IP_MULTICAST_PLAYBACK */
        nw_delivery_params->del_type = IP_MULTICAST_PLAYBACK;
        nw_delivery_params->delivery_prop.cable_plbk_property.network.ip.port = null_cons_desc.network.ip.port;
        ret_status = OK;

    }

    return ret_status;

}

/*******************************************************************************
 *
 *  Function Name : SetNonTsVodPlayPosition
 *  Description   : Get last viewed position from nw_delivery_params and set play position
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *                  OK: NOT_OK
 *
 ******************************************************************************/
STATUS SetNonTsVodPlayPosition(CORE_CONNECTION *pcc)
{
    STATUS status = NOT_OK;
    IP_DELIVERY_DESC_EX nwf_delivery_params;

    memset((void*)&nwf_delivery_params, 0, sizeof(nwf_delivery_params));

    status = GetProducerDeliveryParams(pcc,&nwf_delivery_params);
    if(status == OK)
    {
        status = AbrNwPlbSetPosition(pcc->xconnection, nwf_delivery_params.delivery_prop.http_ts_playback_prop.last_viewed_time_position);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetNonTsVodPlayPosition", "status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCNwFileProducerAllocate
 *  Description   : Change status of the frontend. Now it is assigned to an
 *                    active xconnection (not pending).
 *
 *  Parameters    : XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XCNwFileProducerAllocate (XC_PRODUCER *pprod)
{
    if(NULL != pprod)
    {
        if (pprod->prod_device.dev_state == DEVICE_CONFIGURED)
        {
            XCGetLock();
            pprod->prod_device.dev_state = DEVICE_ALLOCATED;
            XCFreeLock();

            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCNwFileProducerAllocate",
                                                 "OK: Changed prod res status to RES_ALLOCATED"));
        }
        else
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCNwFileProducerAllocate",
                                                     "NOT OK: res state is %d",pprod->prod_device.dev_state));
        }
    }
    return;
}

/*******************************************************************************
 *
 *  Function Name : XCNwFileProducerRun
 *  Description   : It only check if the state machine is in the correct
 *                  state to be changed to RUNNING. Else notify the client about the status.
 *
 *  Parameters    : XC_PRODUCER *: pointer to the producer to be started.
 *                      UBYTE: xconn index
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static STATUS XCNwFileProducerRun (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    STATUS status = NOT_OK;
    XC_NWFILE_PRODUCER *pfp = NULL;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif


    if(NULL != pprod)
    {
        pfp = (XC_NWFILE_PRODUCER *)pprod;

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCNwFileProducerRun",
                                              "index %d conn %d state %d", xconn_index,
                                              pprod->pcc[xconn_index]->xconnection, pprod->pcc[xconn_index]->state));

        if (pprod->pcc[xconn_index]->state > XC_CONFIGURED)
        {
            /* front end is locked means --> PMT has arrived and
               since data aquisition started properly via FLM
               Now we will change state to RUNNING  */

            status = OK;
            pfp->nwfile_state  = NW_FILE_RUNNING;
            pfp->present_speed = NW_PB_RESUME_SPEED;

        }
        else
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCNwFileProducerRun",
                                                 "notify_client = %d ",pprod->pcc[xconn_index]->notify_client));


            /* Front end is not locked - we can't run it */
            if(pprod->pcc[xconn_index]->notify_client)
            {

#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pprod->pcc[xconn_index]->client_list.num_clients; client_index++)
                {
                    if(NULL != (pprod->pcc[xconn_index]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pprod->pcc[xconn_index]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)
                              (pprod->pcc[xconn_index]->xconnection, XCONN_RUN_RESULT_OKAY);
                    }
                }
#else
                if(NULL != (pprod->pcc[xconn_index]->notification_functions.xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pprod->pcc[xconn_index]->notification_functions.xconn_notify_handler.xconn_notify_running)
                          (pprod->pcc[xconn_index]->xconnection, XCONN_RUN_RESULT_OKAY);
                }
#endif
                /* Notify that the connection has stopped due to signal lock failure */
                NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCNwFileProducerRun",
                                                        " Notify running (but front end not locked) %d",
                                                        pprod->pcc[xconn_index]->xconnection));

#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pprod->pcc[xconn_index]->client_list.num_clients; client_index++)
                {
                    if(NULL != (pprod->pcc[xconn_index]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                    {
                      (void)(*pprod->pcc[xconn_index]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)
                            (pprod->pcc[xconn_index]->xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                    }
                }
#else
                if(NULL != (pprod->pcc[xconn_index]->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                {
                        (void)(*pprod->pcc[xconn_index]->notification_functions.xconn_notify_handler.xconn_notify_stopped)
                              (pprod->pcc[xconn_index]->xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                }
#endif

                NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCNwFileProducerRun",
                                                   "Notify (stop) error tune failed (front end not locked) %d",
                                                   pprod->pcc[xconn_index]->xconnection));

            }
            status = ERROR;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : NwfStopRun
 *  Description   : calls HDIStopPlayXt
 *
 *  Parameters    : XC_NWFILE_PRODUCER *: pointer to the NW FIle producer
 *  Changes       : None.
 *  Returns       :  None
 *
 ******************************************************************************/
static void NwfStopRun(XC_NWFILE_PRODUCER *nwfile_prod)
{
    if(nwfile_prod->nwfile_state >= NW_FILE_STARTED)
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                                INS_FILE_LINE,
                                                " NwfStopRun",
                                                " Before calling HDIStopPlayXt()"));
        /* if the state is STARTED we will make it
                    STOPPED after success from HDIStopPlayXt
                 */
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 7-1", "NwfStopRun calling HDIStopPlayXt for Xconnection %u", nwfile_prod->prod.pcc[NOT_SHARED_INDEX]->xconnection));

        if(OK == HDIStopPlayXt(nwfile_prod->nwfile_play_tag))
        {
            IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 7-2", "NwfStopRun HDIStopPlayXt returned for Xconnection %u", nwfile_prod->prod.pcc[NOT_SHARED_INDEX]->xconnection));

            nwfile_prod->nwfile_state = NW_FILE_STOPPED;

            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                                   INS_FILE_LINE,
                                                   " NwfStopRun",
                                                   " HDIStopPlayXt() SUCCESS for Xconnection %d",
                                                   nwfile_prod->nwfile_play_tag));
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : NwFileProducerIsShared
 *  Description   : Informs the drivers ( MS through SHIM ) to stop streaming.
 *
 *  Parameters    : XC_PRODUCER *: pointer to the producer to be stopped.
 *  Changes       : None.
 *  Returns       : STATUS: saying if the front-end has been stopped properly.
 *
 ******************************************************************************/
  /* CR 1273069 - IP PVR - Demux Sharing support */
static BOOLEAN  NwFileProducerIsShared (XC_PRODUCER *pprod)
{
    UBYTE i = 0;
    BOOLEAN isProducerShared = FALSE;
    UBYTE num_prod_shared = 0;

    /*check if resources are being shared, if shared then dont sopt */
    for (i=0; i<MAX_XCONN_SHARING_PRODUCER; i++)
    {
         if (pprod->pcc[i] != NULL)
         {
            num_prod_shared++;

            if (num_prod_shared >  1)
            {
                isProducerShared = TRUE;
                break;
            }
         }
    }

    return isProducerShared;
}

/*******************************************************************************
 *
 *  Function Name : XCNwFileProducerStopRun
 *  Description   : Informs the drivers ( MS through SHIM ) to stop streaming.
 *
 *  Parameters    : XC_PRODUCER *: pointer to the producer to be stopped.
 *  Changes       : None.
 *  Returns       : STATUS: saying if the front-end has been stopped properly.
 *
 ******************************************************************************/
static STATUS XCNwFileProducerStopRun (XC_PRODUCER *pprod)
{
    pprod = pprod; /* ULive01729446 : To suppress compiler warning + PCLint warning */
    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                           INS_FILE_LINE,
                                           " XCNwFileProducerStopRun",
                                           "called"));

    return (OK);
}

/* ULive01718646 */
STATUS NwFileProducerStopRun (XC_PRODUCER *pprod)
{
    XC_NWFILE_PRODUCER *nwfile_prod = NULL;

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                           INS_FILE_LINE,
                                           "NwFileProducerStopRun",
                                           "START"));
    nwfile_prod = (XC_NWFILE_PRODUCER *)pprod;

    /* Stop the produer only if either producer not shared or signal not locked */
    if ((FALSE == NwFileProducerIsShared (pprod)) ||
        (HS_SIGNAL_NOT_LOCKED == nwfile_prod->current_service.hardware_state))
    {
        NwfStopRun(nwfile_prod);
    }

    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : NwFileProducerClose
 *  Description   : Invokes HDI call to close the producer
 *
 *
 *  Parameters    : XC_PRODUCER *: pointer to the front-end to be freed.
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void NwFileProducerClose (XC_NWFILE_PRODUCER *nwfile_prod)
{

    if(nwfile_prod->nwfile_state >= NW_FILE_OPENED)
    {
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 8-1", "Calling HDICloseFileXt for Xconnection %u", nwfile_prod->prod.pcc[NOT_SHARED_INDEX]->xconnection));

        if(OK == HDICloseFileXt(nwfile_prod->nwfile_play_tag))
        {
            IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 8-2", "HDICloseFileXt returned for Xconnection %u", nwfile_prod->prod.pcc[NOT_SHARED_INDEX]->xconnection));

            nwfile_prod->nwfile_state = NW_FILE_INITIALISED;
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                                   INS_FILE_LINE,
                                                   " NwFileProducerClose",
                                                   " HDICloseFileXt() SUCCESS"));
        }
        else
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                                   INS_FILE_LINE,
                                                   " NwFileProducerClose",
                                                   "HDICloseFileXt() FAILURE !!!"));

        }
    }
}

/*******************************************************************************
 *
 *  Function Name:DeactivateRfFrontEndXt
 *  Description :    Calls HDI interface to  deactivate the front end but nwfile is a virtual front end
 *  Parameters:     XCONNECTION : xconnection number
 *                         DEVICE_NO: deive no of producer
 *  Changes  :       None
 *  Returns  :        None
 *
 ******************************************************************************/
static void DeactivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no)
{
    RF_FRONT_ENDS type = MEMORY;

    if(HDIDeactivateRfFrontEndXt(xconnection, type, device_no) != OK)
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                " XCNwFileProducerEnd",
                                                 " Error in deactivating Memory Frontend "));
    }
}

/*******************************************************************************
 *
 *  Function Name : NwFileProducerUnAllocate
 *  Description   :  Status machine is set to UNALLOCATED and reassigns the config ptr to original
 *                          function pointer
 *
 *  Parameters    : XC_PRODUCER *: pointer to the front-end to be freed.
 *                      UBYTE: xconn index
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void NwFileProducerUnAllocate (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    XCGetLock();

    pprod->pcc[xconn_index] = NULL;    /* clear CORE_CONNECTION pointer */

    pprod->prod_device.dev_state = DEVICE_UNALLOCATED;

     /*CR1273069 -  IPPVR - replace with the original config function */
    pprod->config_before_demux_init = XCNwFileProducerConfig;

    XCFreeLock();
}

/****************************************************************************
*
*  Function Name : XCNwFileProducerEnd_AbrVod
*  Description   : Handle network file producer end for ABR vod
*  Parameters    : [In] XC_PRODUCER *pprod,
*                  [In] UBYTE xconn_index
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void XCNwFileProducerEnd_AbrVod(XC_PRODUCER *pprod, UBYTE xconn_index)
{
    XCNwFileProducerEnd_Abr(pprod, xconn_index);
}

/*******************************************************************************
 *
 *  Function Name : XCNwFileProducerEnd_Abr
 *  Description   : Deactivates the front end but nwfile is a virtual front end
 *                      nothing is requiered to stop and
 *                      Status machine is set to UNALLOCATED and front-end resources is freed.
 *
 *  Parameters    : XC_PRODUCER *: pointer to the front-end to be freed.
 *                      UBYTE: xconn index
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XCNwFileProducerEnd_Abr (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    XC_NWFILE_PRODUCER *nwfile_prod = NULL;
    /* GET - IP  CQ1134276 */
    CORE_CONNECTION *pcc = NULL;

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "XCNwFileProducerEnd_Abr",
                                             "Entry"));

    if(NULL != pprod)
    {
        nwfile_prod = (XC_NWFILE_PRODUCER *)pprod;
        pcc = pprod->pcc[xconn_index];

        /*End the CA Session in case the CA session is opened for ABR
        Playback*/
#ifdef ENABLE_IP_ABR_SCRAMBLED
        CA_EndCASession((TAG) pcc->xconnection);
        MarkECMBufferAsUnused(PRIMARY_ECM_FLAG);
        MarkECMBufferAsUnused(SECONDARY_ECM_FLAG);
#endif /*ENABLE_IP_ABR_SCRAMBLED */

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "XCNwFileProducerEnd_Abr",
                          "calling Stop Play"));

        NwfStopRun(nwfile_prod);

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "XCNwFileProducerEnd_Abr",
                          "calling close file"));

        NwFileProducerClose (nwfile_prod);

        /* Needs to be deactivated. */
        DeactivateRfFrontEndXt (pcc->xconnection, pprod->prod_device.dev_no);

        /* GET - IP  CQ1134276 */
        /* In case of ABR and NON ts playback we have our own
        PMT control structure, now we need to destroy the same.
        Update PMT control structure for the distroyed xconnection */
        XconnDestroyedUpdatePMTControl(pcc->xconnection);

        NwFileProducerUnAllocate (pprod, xconn_index);
    }

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "XCNwFileProducerEnd_Abr",
                      "Exit"));

}

/*******************************************************************************
 *
 *  Function Name : XCNwFileProducerEnd_NonTs
 *  Description   : Deactivates the front end and
 *                      Status machine is set to UNALLOCATED and front-end resources arefreed.
 *
 *  Parameters    : XC_PRODUCER *: pointer to the front-end to be freed.
 *                      UBYTE: xconn index
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XCNwFileProducerEnd_NonTs (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    XC_NWFILE_PRODUCER *nwfile_prod = NULL;
    /* GET - IP  CQ1134276 */
    CORE_CONNECTION *pcc = NULL;

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                           INS_FILE_LINE,
                                           "XCNwFileProducerEnd_NonTs",
                                           "START"));

    if(NULL != pprod)
    {
        nwfile_prod = (XC_NWFILE_PRODUCER *)pprod;
        pcc = pprod->pcc[xconn_index];
#if defined (FEATURE_USE_AVCU_WITH_LIBCURL) &&  defined (AVCU_STOP_DOWNLOAD)
		AVCU_API_Stop_Download();
#endif
        NwfStopRun(nwfile_prod);

        NwFileProducerClose (nwfile_prod);

        /* Needs to be deactivated. */
        DeactivateRfFrontEndXt (pcc->xconnection, pprod->prod_device.dev_no);

        /* GET - IP  CQ1134276 */
        /* In case of ABR and NON ts playback we have our own
        PMT control structure, now we need to destroy the same.
        Update PMT control structure for the distroyed xconnection */
        XconnDestroyedUpdatePMTControl(pcc->xconnection);

        NwFileProducerUnAllocate (pprod, xconn_index);
    }

}

/*******************************************************************************
 *
 *  Function Name : XCNwFilProducereEnd
 *  Description   :   Dont have to stop and close the produer just deactivate the front end
 *                          as the producer is shared
 *  Parameters    : XC_PRODUCER *: pointer to the front-end to be freed.
 *                      UBYTE: xconn index
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XCNwFileSharedProducerEnd (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    /* GET - IP  CQ1134276 */
    CORE_CONNECTION *pcc = NULL;

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                           INS_FILE_LINE,
                                           "XCNwFileSharedProducerEnd",
                                           "START"));

    if(NULL != pprod)
    {
        pcc = pprod->pcc[xconn_index];

        /* Needs to be deactivated. */
        DeactivateRfFrontEndXt (pcc->xconnection, pprod->prod_device.dev_no);

        XCGetLock();

        pprod->pcc[xconn_index] = NULL;    /* clear CORE_CONNECTION pointer */

        if (!NwFileProducerIsShared(pprod))
        {
            pprod->end = XCNwFileProducerEnd;
        }

        XCFreeLock();
    }

}

/*******************************************************************************
 *
 *  Function Name : XCNwFilProducereEnd
 *  Description   : Actually have to deactivate the front end but nwfile is a virtual front end
 *                      nothing is requiered to stop.
 *                      Status machine is set to UNALLOCATED and front-end resources is freed.
 *
 *  Parameters    : XC_PRODUCER *: pointer to the front-end to be freed.
 *                      UBYTE: xconn index
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XCNwFileProducerEnd (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    XC_NWFILE_PRODUCER *nwfile_prod = NULL;
    /* GET - IP  CQ1134276 */
    CORE_CONNECTION *pcc = NULL;

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                           INS_FILE_LINE,
                                           "XCNwFileProducerEnd",
                                           "START"));

    if(NULL != pprod)
    {
        nwfile_prod = (XC_NWFILE_PRODUCER *)pprod;
        pcc = pprod->pcc[xconn_index];

        NwfStopRun(nwfile_prod);

        NwFileProducerClose (nwfile_prod);

        /* Needs to be deactivated. */
        DeactivateRfFrontEndXt (pcc->xconnection, pprod->prod_device.dev_no);

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        XconnDestroyedUpdatePMTControl(pcc->xconnection);
#endif

        NwFileProducerUnAllocate (pprod, xconn_index);
    }

}


/*******************************************************************************
 *
 *  Function Name : XCNwFileProducerLockPmt
 *  Description   : Call the function to lock the PMT of the current service
 *                  in the DB Manager.
 *
 *  Parameters    : XCONNECTION: xconnection where PMT should be locked.
 *                  UBYTE **: Pointer to a pointer where PMT will be placed.
 *                  DB_ACCESS_CONTROL *: Pointer to a structure to be used by the DBManager to lock this PMT.
 *                                       It will be used later as a tag to unlock this table.
 *                  USHORT: service_id of the program whose PMT is going to be locked.
 *
 *  Changes       : None
 *  Returns       : STATUS: directly the status returned by LockPmtSection notifing if the
 *                          PMT has been correctly locked.
 *
 ******************************************************************************/
static STATUS XCNwFileProducerLockPmt (XCONNECTION xconnection, UBYTE **p_pmt,
        DB_ACCESS_CONTROL *pmt_access_control, USHORT service_id)
{
    STATUS status = NOT_OK;
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;

    if(XCGetNwProducerSubTypeByXconn(xconnection, &nw_prod_sub_type) == OK)
    {
        /* ULive01170731-OTT VOD development in CORE */
        if((HTTP_ABR_PLAYBACK == nw_prod_sub_type)||
           (HTTP_ABR_VOD_PLAYBACK == nw_prod_sub_type)||
           (HTTP_NONTS_PLAYBACK == nw_prod_sub_type) ||
           (HTTP_NONTS_PLAYBACK_SECURE == nw_prod_sub_type) ||
           (STREAM_FROM_VERTICAL_DEVICE_PLAYBACK == nw_prod_sub_type))
        {
            status = NwFileProducerLockPmtBuf(xconnection, p_pmt, service_id);
        }
        else
        {
            status = (LockPmtSection(xconnection, p_pmt, pmt_access_control, service_id));
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : XCNwFileProducerUnlockPmt
 *  Description   : Call the function to unlock the PMT before locked with
 *                      XCNwFileProducerLockPmt.
 *
 *  Parameters    : XCONNECTION : xconnection where PMT should be unlocked
 *                  DB_ACCESS_CONTROL * : pointer to the tag to indicate the DBM the
 *                                        table which has to be unlocked.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void XCNwFileProducerUnlockPmt(XCONNECTION xconnection, DB_ACCESS_CONTROL *pmt_access_control)
{
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;

    if(XCGetNwProducerSubTypeByXconn(xconnection, &nw_prod_sub_type) == OK)
    {
        /* ULive01170731-OTT VOD development in CORE */
        if((HTTP_ABR_PLAYBACK == nw_prod_sub_type)||
           (HTTP_ABR_VOD_PLAYBACK == nw_prod_sub_type)||
           (HTTP_NONTS_PLAYBACK == nw_prod_sub_type) ||
           (HTTP_NONTS_PLAYBACK_SECURE == nw_prod_sub_type) ||
           (STREAM_FROM_VERTICAL_DEVICE_PLAYBACK == nw_prod_sub_type))
        {
            NwFileProducerUnlockPmt(xconnection);
        }
        else
        {
            UnlockPmtSection(pmt_access_control);
        }
    }

    return;
}



/*******************************************************************************
 *
 *  Function Name   : SetTsref
 *  Description     :  Sets/Resets tsref_valid flag which is used for scheduling tables
 *
 *  Parameters      :   BOOLEAN  : state variable
 *                      XC_NWFILE_PRODUCER *: pointer to NW File Playback producer
 *  Returns         : None
 *
 ******************************************************************************/
static void SetTsref(BOOLEAN state_variable,XC_NWFILE_PRODUCER *pfp)
{
    XCGetLock();
    pfp->current_service.tsref_valid = state_variable;
    XCFreeLock();

}

/*******************************************************************************
 *
 *  Function Name   : NwFileProducerTuneNewStream_TS
 *  Description     : Tune the Network File FE given as parameter and select the
 *                             service stored in XC_NWFILE_PRODUCER.
 *
 *  Parameters      :   XC_NWFILE_PRODUCER * : pointer to NW File playback producer
 *                             UBYTE: xconn index
 *  Changes         :   Update structures because of tuning and service selection.
 *  Returns         :   None
 *
 ******************************************************************************/

static STATUS NwFileProducerTuneNewStream_TS(XC_NWFILE_PRODUCER *pfp, UBYTE xconn_index)
{

    CORE_CONNECTION *pcc = NULL;
    SERVICE_REF service_ref = {0};
    DELIVERY_DESC delivery = {0};

    pcc = pfp->prod.pcc[xconn_index];

    GetCurrentServiceRef(pcc, &service_ref);

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                           INS_FILE_LINE,
                                           " NwFileProducerTuneNewStream_TS",
                                           " INFORMATION !!!! -Xconnection = %u XConnIndex = %d SId = %d TSId = %d NetId = %d",
                                           pcc->xconnection,
                                           xconn_index,
                                           service_ref.service_id,
                                           service_ref.transport_stream_id,
                                           service_ref.original_network_id
                       ));

    delivery.tag = (UBYTE)DT_IP_NTW_TS_STREAMING;

    SetTsref(TRUE,pfp);

    memcpy(&pfp->current_service.delivery, &delivery, sizeof(DELIVERY_DESC));

    /* GET - IP  CQ1134276 */

    /* Try to tune the front-end with the delivery descriptor */
    /* Other bits of notify_client now used - do not test if == TRUE */
    if (NewTransportStream_TS(pcc,&delivery) != OK)

    {

        NotifyXconnConnStatus(pcc, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                               INS_FILE_LINE,
                                               " NwFileProducerTuneNewStream_TS",
                                               " Notify (conn) tune failed %d", pcc->xconnection));

    }
    else
    {
        /* Playback successfully started now so change the state */
        pfp->nwfile_state = NW_FILE_STARTED;
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                               INS_FILE_LINE,
                                               " NwFileProducerTuneNewStream_TS",
                                               " NW File state is now STARTED"));

    }
    return OK; /* ULive01469993 */

}

/*******************************************************************************
 *
 *  Function Name   : NwFileProducerTuneNewStream_NonTS
 *  Description     : Tune the Network File FE given as parameter and select the
 *                             service stored in XC_NWFILE_PRODUCER.
 *
 *  Parameters      :   XC_NWFILE_PRODUCER * : pointer to NW File playback producer
 *                             UBYTE: xconn index
 *  Changes         :   Update structures because of tuning and service selection.
 *  Returns         :   None
 *
 ******************************************************************************/

static STATUS NwFileProducerTuneNewStream_NonTS(XC_NWFILE_PRODUCER *pfp, UBYTE xconn_index)
{

    CORE_CONNECTION *pcc = NULL;
    SERVICE_REF service_ref = {0};
    DELIVERY_DESC delivery = {0};


    pcc = pfp->prod.pcc[xconn_index];

    GetCurrentServiceRef(pcc, &service_ref);

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       " NwFileProducerTuneNewStream_NonTS",
                       " INFORMATION !!!! -Xconnection = %u XConnIndex = %d SId = %d TSId = %d NetId = %d",
                       pcc->xconnection,
                       xconn_index,
                       service_ref.service_id,
                       service_ref.transport_stream_id,
                       service_ref.original_network_id
                       ));

    delivery.tag = (UBYTE)DT_IP_NTW_NON_TS_STREAMING;

    SetTsref(TRUE,pfp);

    memcpy(&pfp->current_service.delivery, &delivery, sizeof(DELIVERY_DESC));

    /* Try to tune the front-end with the delivery descriptor */
    /* Other bits of notify_client now used - do not test if == TRUE */
    if (NewTransportStream_NonTS(pcc,&delivery) != OK)

    {
         NotifyXconnConnStatus(pcc, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
         NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               " NwFileProducerTuneNewStream_NonTS",
                               " Notify (conn) tune failed %d", pcc->xconnection));
    }
    else
    {
        /* Playback successfully started now so change the state */
        pfp->nwfile_state = NW_FILE_STARTED;
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           " NwFileProducerTuneNewStream_NonTS",
                           " NW File state is now STARTED"));

    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name   : NwFileProducerTuneNewStream_Abr
 *  Description     : Tune the Network File FE given as parameter and select the
 *                             service stored in XC_NWFILE_PRODUCER.
 *
 *  Parameters      :   XC_NWFILE_PRODUCER * : pointer to NW File playback producer
 *                             UBYTE: xconn index
 *  Changes         :   Update structures because of tuning and service selection.
 *  Returns         :   None
 *
 ******************************************************************************/
static STATUS NwFileProducerTuneNewStream_Abr(XC_NWFILE_PRODUCER *pfp, UBYTE xconn_index)
{

    CORE_CONNECTION *pcc = NULL;
    SERVICE_REF service_ref = {0};
    DELIVERY_DESC delivery = {0};

    pcc = pfp->prod.pcc[xconn_index];

    GetCurrentServiceRef(pcc, &service_ref);

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            " NwFileProducerTuneNewStream_Abr",
                                           " INFORMATION !!!! - Xconnection = %u XConnIndex = %d SId = %d TSId = %d NetId = %d",
                                           pcc->xconnection,
                                           xconn_index,
                                           service_ref.service_id,
                                           service_ref.transport_stream_id,
                                           service_ref.original_network_id
                                           ));

    delivery.tag = (UBYTE)DT_IP_ABR_DELIVERY_SYSTEM;

    SetTsref(TRUE,pfp);

    memcpy(&pfp->current_service.delivery, &delivery, sizeof(DELIVERY_DESC));

    /* GET - IP  CQ1134276 */

    /* Try to tune the front-end with the delivery descriptor */
    /* Other bits of notify_client now used - do not test if == TRUE */
    if (NewTransportStream_Abr(pcc,&delivery) != OK)
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                               INS_FILE_LINE,
                                               " NwFileProducerTuneNewStream_Abr",
                                               " Notify (conn) tune failed %d",
                                               pcc->xconnection));

        NotifyXconnConnStatus(pcc, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);

    }
    else
    {
        /* Playback successfully started now so change the state */
        pfp->nwfile_state = NW_FILE_STARTED;
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           " NwFileProducerTuneNewStream_Abr",
                           " NW File state is now STARTED"));

    }

    return OK ;
}

/*******************************************************************************
 *
 *  Function Name   : NwFileSharedProdTuneNewStream_Multicast
 *  Description        : Tunning is not required as  producer is shared, so just need to
 *                  post an event to DBMAN to schedule tables.
 *
 *  Parameters       :   XC_NWFILE_PRODUCER * : pointer to NW File playback producer
 *                             UBYTE: xconn index
 *  Changes           :   Update structures because of tuning and service selection.
 *  Returns            :   None
 *
 ******************************************************************************/
 /* CR 1273069 - IP PVR - Demux Sharing support */
static STATUS NwFileSharedProdTuneNewStream_Multicast (XC_NWFILE_PRODUCER *pfp,
                                                                                            UBYTE xconn_index)
{
    DBM_PL_NEW_TRANSPORT_STREAM new_ts = {{0},0};
    DBM_PL_NEW_TS_STATUS new_ts_status = {0};
    CORE_CONNECTION *pcc = NULL;
    SERVICE_REF service_ref = {0};
    BOOLEAN ts_ref_val = TRUE;

    pcc = pfp->prod.pcc[xconn_index];

    XCGetLock();
    InitialiseServiceMain(pcc);
    XCFreeLock();

    GetCurrentServiceRef(pcc, &service_ref);

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                           INS_FILE_LINE,
                                           " NwFileProducerTuneNewStream_MulticastEx",
                                           " INFORMATION !!!! - Xconnection = %d XConnIndex = %d SId = %d TSId = %d NetId = %d",
                                           pcc->xconnection,
                                           xconn_index,
                                           service_ref.service_id,
                                           service_ref.transport_stream_id,
                                           service_ref.original_network_id
                                           ));

    new_ts.transport.transport_stream_id = service_ref.transport_stream_id;
    new_ts.transport.original_network_id = service_ref.original_network_id;
    new_ts.transport.valid = ts_ref_val;
    new_ts.xconnection = pcc->xconnection;

    /* ulive01465851, associating core config table array with memory frontend*/
    UpdateIPTVConfigTableArray(&pcc->table_param);
    UpdateNewTs(&new_ts,&pfp->prod.table_param);


    XCSendEventFromProducer(pcc->xconnection,
                            &new_ts, sizeof(DBM_PL_NEW_TRANSPORT_STREAM),
                            DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                            DBM_EV_NEW_TRANSPORT_STREAM, 1, 0);

    /* Notify DBM if tuner is already locked */
    /* For shared producer, we dont join to the multicast group as we
         have already joined , so we dont expect TUNER LOCKED
         event from SHIM. This is the reason we are postign the event NEW_TS internally */
    if (pfp->current_service.hardware_state == HS_SIGNAL_LOCKED)
    {
        new_ts_status.ts_status = TRANSPORT_STREAM_ACTIVE;
        new_ts_status.xconnection = pcc->xconnection;

        XCSendEventFromProducer(
                                pcc->xconnection,
                                &new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
                                DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                                DBM_EV_NEW_TS_STATUS, 1, 0);
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name   : NwFileProducerTuneNewStream_Multicast
 *  Description        : Tune the Network File FE given as parameter and select the
 *                             service stored in XC_NWFILE_PRODUCER.
 *
 *  Parameters      :   XC_NWFILE_PRODUCER * : pointer to NW File playback producer
 *                             UBYTE: xconn index
 *  Changes         :   Update structures because of tuning and service selection.
 *  Returns         :   None
 *
 ******************************************************************************/

static STATUS NwFileProducerTuneNewStream_Multicast(XC_NWFILE_PRODUCER *pfp, UBYTE xconn_index)
{

    CORE_CONNECTION *pcc = NULL;
    SERVICE_REF service_ref = {0};
    DELIVERY_DESC delivery = {0};
    /* GET - IP  CQ1134276 */
    BOOLEAN ts_ref_val = TRUE;
    STATUS status = NOT_OK;

    pcc = pfp->prod.pcc[xconn_index];

    GetCurrentServiceRef(pcc, &service_ref);

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                           INS_FILE_LINE,
                                           " NwFileProducerTuneNewStream_Multicast",
                                           " INFORMATION !!!! - Xconnection = %d XConnIndex = %d SId = %d TSId = %d NetId = %d",
                                           pcc->xconnection,
                                           xconn_index,
                                           service_ref.service_id,
                                           service_ref.transport_stream_id,
                                           service_ref.original_network_id
                                           ));

    /*CQ1465851*/
    status = GetNwfProducerDeliveryParam(&service_ref,&delivery);

    if(OK != status)
    {
        ts_ref_val = GetNfwNullTunedBeforeFlag();
        GetNULLConsumerDescriptor(&delivery);
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        SetAllNullTunedBeforeFlag();
#else
        SetNfwNullTunedBeforeFlag();
#endif
    }

    SetTsref(ts_ref_val,pfp);

    memcpy(&pfp->current_service.delivery, &delivery, sizeof(DELIVERY_DESC));

    /* GET - IP  CQ1134276 */

    /* Try to tune the front-end with the delivery descriptor */
    /* Other bits of notify_client now used - do not test if == TRUE */
   if (NewTransportStream_Multicast(pcc,&delivery) != OK)

    {

        NotifyXconnConnStatus(pcc, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                               INS_FILE_LINE,
                                               " NwFileProducerTuneNewStream_Multicast",
                                               " Notify (conn) tune failed %d",
                                               pcc->xconnection));
    }
    else
    {
        /* Playback successfully started now so change the state */
        pfp->nwfile_state = NW_FILE_STARTED;

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                       INS_FILE_LINE,
                                       " NwFileProducerTuneNewStream_Multicast",
                                       " NW File state is now STARTED"));

    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name   : NwFileProducerTuneNewStream_Unicast
 *  Description        : Tune the Network File FE given as parameter and select the
 *                             service stored in XC_NWFILE_PRODUCER.
 *
 *  Parameters      :   XC_NWFILE_PRODUCER * : pointer to NW File playback producer
 *                             UBYTE: xconn index
 *  Changes         :   Update structures because of tuning and service selection.
 *  Returns         :   None
 *
 ******************************************************************************/
static STATUS NwFileProducerTuneNewStream_Unicast(XC_NWFILE_PRODUCER *pfp, UBYTE xconn_index)
{

    CORE_CONNECTION *pcc = NULL;
    SERVICE_REF service_ref = {0};
    DELIVERY_DESC delivery = {0};
    /* GET - IP  CQ1134276 */


    pcc = pfp->prod.pcc[xconn_index];

    GetCurrentServiceRef(pcc, &service_ref);

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       " NwFileProducerTuneNewStream_Unicast",
                       " INFORMATION !!!! - Xconnection = %u XConnIndex = %d SId = %d TSId = %d NetId = %d",
                       pcc->xconnection,
                       xconn_index,
                       service_ref.service_id,
                       service_ref.transport_stream_id,
                       service_ref.original_network_id
                       ));

    delivery.tag = (UBYTE)DT_IP_NTW_UDP_PLAYBACK;

    SetTsref(TRUE,pfp);

    memcpy(&pfp->current_service.delivery, &delivery, sizeof(DELIVERY_DESC));

    /* GET - IP  CQ1134276 */

    /* Try to tune the front-end with the delivery descriptor */
    /* Other bits of notify_client now used - do not test if == TRUE */
   if (NewTransportStream_Unicast(pcc,&delivery) != OK)
    {

        NotifyXconnConnStatus(pcc, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           " NwFileProducerTuneNewStream_Unicast",
                           " Notify (conn) tune failed %d", pcc->xconnection));
    }
    else
    {
        /* Playback successfully started now so change the state */
        pfp->nwfile_state = NW_FILE_STARTED;
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           " NwFileProducerTuneNewStream_Unicast",
                           " NW File state is now STARTED"));

    }

    return OK;
}

/*CQ1465851*/
/*******************************************************************************
 *
 *  Function Name   : GetNwfProducerDeliveryParam
 *  Description        : Gets delivery parameters for a given service reference
 *
 *  Parameters       :   [IN]SERVICE_REF * : service reference
 *                             [OUT]DELIVERY_DESC *: delivery descriptor
 *  Changes           :   None
 *  Returns            :   None
 *
 ******************************************************************************/
static STATUS GetNwfProducerDeliveryParam(SERVICE_REF *service_ref, DELIVERY_DESC *delivery)
{
    STATUS ret_status = NOT_OK;
    IP_DELIVERY_DESC_EX nw_delivery_params;

    ret_status = GetNwfDeliveryParams(service_ref, &nw_delivery_params);

    if( OK == ret_status )
    {
        ret_status = ConstructDeliveryDescriptor(&nw_delivery_params,delivery);
    }
    else
    {
       delivery->tag = (UBYTE)DT_IP_DELIVERY_SYSTEM; /* Set the tag type to IP delivery tag. */
       ret_status = GetDeliveryDescriptor(service_ref,delivery);

    }

    return ret_status;

}

/*******************************************************************************
 *
 *  Function Name : XconnCreatedUpdatePMTControl
 *  Description   : Make xconnection entry in to pmt control structure
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XconnCreatedUpdatePMTControl(XCONNECTION xconnection)
{
    USHORT indx_pmt_ctrl;
    USHORT indx_clbk;

    /* Check whether xconnection is already registered */
    for(indx_pmt_ctrl = 0; indx_pmt_ctrl < MAX_OPEN_XCONNECTIONS; indx_pmt_ctrl++)
    {
        if(g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].xconnection == xconnection)
        {
            break;
        }
    }

    if(indx_pmt_ctrl >= MAX_OPEN_XCONNECTIONS)
    {
        for(indx_pmt_ctrl = 0; indx_pmt_ctrl < MAX_OPEN_XCONNECTIONS; indx_pmt_ctrl++)
        {
            if(g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].xconnection == XCONNECTION_INVALID)
            {
                g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].xconnection = xconnection;
                g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].primary_pmt_tag = NULL;
                g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].secondary_pmt_tag = NULL;
                g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].locked = 0;
                g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].pmt_version = INVALID_PMT_VERSION;
                g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].is_pmt_updated = FALSE;

                for(indx_clbk = 0; indx_clbk < MAX_NUM_NWF_PLBK_ST_CLBCK_FNS; indx_clbk++)
                {
                    g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].nwf_sub_table_handle[indx_clbk] = NULL;
                }

                break;
            }
        }
    }

    return;
}


/*******************************************************************************
 *
 *  Function Name : XconnCreatedUpdatePMTControl
 *  Description   : Deletes xconnection entry from pmt control structure
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XconnDestroyedUpdatePMTControl(XCONNECTION xconnection)
{
    USHORT indx_pmt_ctrl = 0;
    USHORT indx_clbk = 0;

    for(indx_pmt_ctrl = 0; indx_pmt_ctrl < MAX_OPEN_XCONNECTIONS; indx_pmt_ctrl++)
    {
        if(g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].xconnection == xconnection)
        {
            g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].xconnection = XCONNECTION_INVALID;

            if(g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].primary_pmt_tag  != NULL)
            {
                CMIMemoryRelease(&g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].primary_pmt_tag);
            }

            if(g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].secondary_pmt_tag != NULL)
            {
                CMIMemoryRelease(&g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].secondary_pmt_tag);
            }

            g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].primary_pmt_tag = NULL;
            g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].secondary_pmt_tag = NULL;
            g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].locked = 0;
            g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].pmt_version = INVALID_PMT_VERSION;

            for(indx_clbk = 0; indx_clbk < MAX_NUM_NWF_PLBK_ST_CLBCK_FNS; indx_clbk++)
            {
                /*Make the id zero so that subtable handle can be used by somebody else*/
                if(NULL != g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].nwf_sub_table_handle[indx_clbk])
                {
                    g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].nwf_sub_table_handle[indx_clbk]->id = 0;
                }

                g_pmt_nwf_plbk_ctrl[indx_pmt_ctrl].nwf_sub_table_handle[indx_clbk] = NULL;
            }

            break;
        }
    }

    return;
}


/*******************************************************************************
 *
 *  Function Name : XCGetNwpbkProdSubType
 *  Description   : Gives network playbck producer sub type
 *
 *  Parameters    : [IN] XC_IP_PRODUCER *pprod
 *  Changes       : None
 *  Returns       : NWF_PLAYBACK_TYPE: network playback producer subtype
 *
 ******************************************************************************/
static NWF_PLAYBACK_TYPE XCGetNwpbkProdSubType(void *pprod)
{
    return (((XC_NWFILE_PRODUCER*)pprod)->plbk_type);
}

/*******************************************************************************
 *
 *  Function Name : NWPBEdgeStatusHandler
 *  Description   : handle the EOF/BOF event coming from SHIM in SVM context
 *  Parameters    : XCONNECTION xconn,
 *                  XEOF_POSITION edge_status
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NWPBEdgeStatusHandler(XCONNECTION xconn,XEOF_POSITION begin_or_end)
{

    CORE_CONNECTION *pccon = NULL;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    if (XCGetCoreConnection(xconn,&pccon) == OK)
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pccon->client_list.num_clients; client_index++)
        {
             if(NULL != (pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_EOF))
             {
                (void)(*pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_EOF)
                       (xconn, begin_or_end);
             }
        }
#else
        if(NULL != (pccon->notification_functions.xconn_notify_handler.xconn_notify_EOF))
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," NWPBEdgeStatusHandler",
                             "Notify EOF for xconn %d", xconn));

           (void)(*pccon->notification_functions.xconn_notify_handler.xconn_notify_EOF)
                 (xconn, begin_or_end);
        }
#endif
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           " NWPBEdgeStatusHandler",
                           "FAILED Invalid xconnection!!!"));
    }
}

/*******************************************************************************
 *
 *  Function Name : NWPBSpeedStatusHandler
 *  Description   : handle the speed event coming from SHIM in SVM context
 *  Parameters    : XCONNECTION xconn,
 *                  XLONG speed,
 *                  STATUS status
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NWPBSpeedStatusHandler(XCONNECTION xconn,XLONG speed,XLONG set_speed_status)
{
    CORE_CONNECTION *pccon = NULL;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    /* CQ960162 */
    LONG present_speed = NW_PLB_INVALID_SPEED;
    XC_NWFILE_PRODUCER *prod = NULL;

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       " NWPBSpeedStatusHandler",
                       "speed = %d,set_speed_status=%d",speed,set_speed_status));

    if (XCGetCoreConnection(xconn,&pccon) == OK)
    {
        prod = (XC_NWFILE_PRODUCER *)pccon->pprod;
        if(prod != NULL)
        {
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pccon->client_list.num_clients; client_index++)
            {
                if(NULL != (pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_speed))
                {
                    if(pccon->client_list.hndlr_list[client_index].tag == CLIENT_HTTP_PLAYER)
                    {
                       (void)(*pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_speed)
                             (xconn, speed,set_speed_status);
                    }
                    else
                    {
                        (void)(*pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_speed)
                              (xconn, speed,prod->set_speed_request_tag);
                    }
                }
            }
#else
            if(NULL != (pccon->notification_functions.xconn_notify_handler.xconn_notify_speed))
            {
                NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," NWPBSpeedStatusHandler",
                                 "Notify speed for xconn %d", xconn));

               if(pccon->notification_functions.tag == CLIENT_HTTP_PLAYER)
               {
                   (void)(*pccon->notification_functions.xconn_notify_handler.xconn_notify_speed)
                         (xconn, speed,set_speed_status);
               }
               else
               {
                   (void)(*pccon->notification_functions.xconn_notify_handler.xconn_notify_speed)
                         (xconn, speed,prod->set_speed_request_tag);
               }
            }
#endif
        }
        if(NULL != (prod = (XC_NWFILE_PRODUCER *)pccon->pprod))
        {/* CQ960162 */
            /* Fetch the current playback speed value */
            present_speed = prod->present_speed;

            /* Update the requested speed to current */
            prod->present_speed = (LONG) speed;

            /* Apply subtitle control operations */
            NwPlbUpdateSubtitleDisplay(present_speed, (LONG) speed);
        }
    }
    else
    {
         NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           " NWPBSpeedStatusHandler",
                           "FAILED Invalid xconnection!!!"));
    }
}

/*******************************************************************************
 *
 *  Function Name : NWPBDurationStatusHandler
 *  Description   : handle the position event coming from SHIM in SVM context
 *  Parameters    : XCONNECTION xconn,
 *                  XLONG duration,
 *                  STATUS status
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NWPBDurationStatusHandler(XCONNECTION xconn,ULONG duration,LONG duration_status)
{
    CORE_CONNECTION *pccon = NULL;

#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    if (XCGetCoreConnection(xconn,&pccon) == OK)
    {
        if(NULL == (XC_NWFILE_PRODUCER *)pccon->pprod)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " NWPBDurationStatusHandler",
                              "ERROR! Invalid Parameter"));
        }
        else
        {
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pccon->client_list.num_clients; client_index++)
            {
                 if(NULL != (pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_duration))
                 {
                    (void)(*pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_duration)
                          (xconn, (LONG)duration,duration_status);
                 }
            }
#else
            if(NULL != (pccon->notification_functions.xconn_notify_handler.xconn_notify_duration))
            {
                NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," NWPBDurationStatusHandler",
                                 "Notify duration for xconn %d", xconn));

               (void)(*pccon->notification_functions.xconn_notify_handler.xconn_notify_duration)
                     (xconn, (LONG)duration,duration_status);
            }
#endif
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           " NWPBDurationStatusHandler",
                           "FAILED Invalid xconnection!!!"));
    }
}

/*******************************************************************************
 *
 *  Function Name : NWPBPositionStatusHandler
 *  Description   : handle the position event coming from SHIM in SVM context
 *  Parameters    : XCONNECTION xconn,
 *                  XLONG position,
 *                  SHIM_POSITION_EVENT_TYPE event_type,
 *                  STATUS status
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NWPBPositionStatusHandler(XCONNECTION xconn,XLONG position,SHIM_POSITION_EVENT_TYPE event_type, int position_status)
{
    CORE_CONNECTION *pccon = NULL;
    XC_NWFILE_PRODUCER          *prod = NULL;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    SHIM_IP_NW_PB_POSITION_EVENT_INFO pos_event_info = {0};

#ifdef SAFEC_LIB_SUPPORT
    memzero_s(&pos_event_info, sizeof(SHIM_IP_NW_PB_POSITION_EVENT_INFO));
#else
    memset(&pos_event_info, 0, sizeof(SHIM_IP_NW_PB_POSITION_EVENT_INFO));
#endif

    pos_event_info.event_status = position_status;
    pos_event_info.event_type = event_type;

    if (XCGetCoreConnection(xconn,&pccon) == OK)
    {
        if(NULL == (prod = (XC_NWFILE_PRODUCER *)pccon->pprod))
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " NWPBPositionStatusHandler",
                              "ERROR! Invalid Parameter"));
        }
        else
        {
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pccon->client_list.num_clients; client_index++)
            {
                 if(NULL != (pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_position))
                 {
                    if(pccon->client_list.hndlr_list[client_index].tag == CLIENT_HTTP_PLAYER)
                    {
                        /* NOTE: client knows about data payload.. hence the cast..*/
                        (void)(*pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_position)
                              (xconn, position, (XULONG)(&pos_event_info));
                    }
                    else
                    {
                        (void)(*pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_position)
                              (xconn, position,prod->set_pos_request_tag);
                    }
                 }
            }
#else
            if(NULL != (pccon->notification_functions.xconn_notify_handler.xconn_notify_position))
            {
                NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," NWPBPositionStatusHandler",
                                 "Notify position for xconn %d", xconn));

                if(pccon->notification_functions.tag == CLIENT_HTTP_PLAYER)
                {
                    /* NOTE: client knows about data payload.. hence the cast..*/
                    (void)(*pccon->notification_functions.xconn_notify_handler.xconn_notify_position)
                          (xconn, position, (XULONG)(&pos_event_info));

                }
                else
                {
                    (void)(*pccon->notification_functions.xconn_notify_handler.xconn_notify_position)
                          (xconn, position,prod->set_pos_request_tag);
                }

            }
#endif
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           " NWPBPositionStatusHandler",
                           "FAILED Invalid xconnection!!!"));
    }
}

/*******************************************************************************
 *
 *  Function Name : NWPBVideoProfileChangeHandler
 *  Description   : handle the video profile change event coming from SHIM in SVM context
 *  Parameters    : XCONNECTION xconn,
 *                  SHIM_VIDEO_PROFILE_CHANGED_INFO* new_video_profile,
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NWPBVideoProfileChangeHandler(XCONNECTION xconn, SHIM_VIDEO_PROFILE_CHANGED_INFO* new_video_profile)
{
    CORE_CONNECTION *pccon = NULL;

#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    if (XCGetCoreConnection(xconn,&pccon) == OK)
    {
        if(NULL == (XC_NWFILE_PRODUCER *)pccon->pprod)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " NWPBVideoProfileChangeHandler",
                              "ERROR! Invalid Parameter"));
        }
        else
        {
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pccon->client_list.num_clients; client_index++)
            {
                 if(NULL != (pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_video_profile_change))
                 {
                    (void)(*pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_video_profile_change)
                          (xconn, (ULONG)new_video_profile->horizontal_res, (ULONG)new_video_profile->vertical_res, (ULONG)new_video_profile->bitrate, new_video_profile->is_interlaced);
                 }
            }
#else
            if(NULL != (pccon->notification_functions.xconn_notify_handler.xconn_notify_video_profile_change))
            {
                NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," NWPBVideoProfileChangeHandler",
                                 "Notify video profile change for xconn %d", xconn));

               (void)(*pccon->notification_functions.xconn_notify_handler.xconn_notify_video_profile_change)
                     (xconn, (ULONG)new_video_profile->horizontal_res, (ULONG)new_video_profile->vertical_res, (ULONG)new_video_profile->bitrate,  new_video_profile->is_interlaced);
            }
#endif
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           " NWPBVideoProfileChangeHandler",
                           "FAILED Invalid xconnection!!!"));
    }
}


/*******************************************************************************
 *
 *  Function Name : NWPBEventGenericHandler
 *  Description   : all Player Generic events to be handled via this callback
 *  Parameters    : XCONNECTION xconn,
 *                  void *pl_event_payload_info,
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NWPBEventGenericHandler(XCONNECTION xconn, void *pl_event_payload_info)
{
    CORE_CONNECTION *pccon = NULL;

#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    if (XCGetCoreConnection(xconn,&pccon) == OK)
    {
        if(NULL == (XC_NWFILE_PRODUCER *)pccon->pprod)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " NWPBEventGenericHandler",
                              "ERROR! Invalid Parameter"));
        }
        else
        {
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pccon->client_list.num_clients; client_index++)
            {
                 if(NULL != (pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_generic_event_handler))
                 {
                    (void)(*pccon->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_generic_event_handler)
                          (xconn, pl_event_payload_info);
                 }
            }
#else
            if(NULL != (pccon->notification_functions.xconn_notify_handler.xconn_notify_generic_event_handler))
            {
                NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," NWPBEventGenericHandler",
                                 "Notify generic event handler for xconn %d", xconn));

               (void)(*pccon->notification_functions.xconn_notify_handler.xconn_notify_generic_event_handler)
                       (xconn, pl_event_payload_info);
            }
#endif
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           " NWPBEventGenericHandler",
                           "FAILED Invalid xconnection!!!"));
    }
}

/*******************************************************************************
 *
 *  Function Name : NwFileProducerLockPmtBuf
 *  Description   : Call the function to lock the PMT of the current service
 *                  in the DB Manager.
 *
 *  Parameters    : XCONNECTION: xconnection where PMT should be locked.
 *                  UBYTE **: Pointer to a pointer where PMT will be placed.
 *                  DB_ACCESS_CONTROL *: Pointer to a structure to be used by the DBManager to lock this PMT.
 *                                       It will be used later as a tag to unlock this table.
 *                  USHORT: service_id of the program whose PMT is going to be locked.
 *
 *  Changes       : None
 *  Returns       : STATUS: directly the status returned by LockPmtSection notifing if the
 *                          PMT has been correctly locked.
 *
 ******************************************************************************/
static STATUS NwFileProducerLockPmtBuf(XCONNECTION xconnection, UBYTE **p_pmt, USHORT service_id)
{
    USHORT indx;
    STATUS status = NOT_OK;

    service_id = service_id; /* to shut pc lint warning */

    for(indx = 0; indx < MAX_OPEN_XCONNECTIONS; indx++)
    {
        if(g_pmt_nwf_plbk_ctrl[indx].xconnection == xconnection)
        {
            if(NULL != g_pmt_nwf_plbk_ctrl[indx].primary_pmt_tag)
            {
                status = CMIMemoryLock(g_pmt_nwf_plbk_ctrl[indx].primary_pmt_tag, (void **)p_pmt);
                g_pmt_nwf_plbk_ctrl[indx].locked++;
                break;
            }
            else
            {
                break;
            }

        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : XCIpFrontendUnlockPmt
 *  Description   : Call the function to unlock the PMT before locked with
 *                  xc_IpFrontend_lockpmt.
 *
 *  Parameters    : XCONNECTION : xconnection where PMT should be unlocked
 *                  DB_ACCESS_CONTROL * : pointer to the tag to indicate the DBM the
 *                                        table which has to be unlocked.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void NwFileProducerUnlockPmt (XCONNECTION xconnection)
{
    USHORT indx;

    for(indx = 0; indx < MAX_OPEN_XCONNECTIONS; indx++)
    {
        if(g_pmt_nwf_plbk_ctrl[indx].xconnection == xconnection)
        {
            if(NULL == g_pmt_nwf_plbk_ctrl[indx].primary_pmt_tag)
                break;

            CMIMemoryUnlock(g_pmt_nwf_plbk_ctrl[indx].primary_pmt_tag);
            g_pmt_nwf_plbk_ctrl[indx].locked--;

            /* Check if there is a pmt update */
            if( (g_pmt_nwf_plbk_ctrl[indx].locked == 0) && (g_pmt_nwf_plbk_ctrl[indx].secondary_pmt_tag != NULL) )
            {
                 CMIMemoryRelease(g_pmt_nwf_plbk_ctrl[indx].primary_pmt_tag);

                g_pmt_nwf_plbk_ctrl[indx].primary_pmt_tag = g_pmt_nwf_plbk_ctrl[indx].secondary_pmt_tag;
            }

            break;
        }
    }

    return;
}

/*******************************************************************************
*  Function Name : NwfIPVodUdpPlbkPMTProcessed
*  Description   : A handler function called for IP VOD UDP playback on arrival of
*                  PMT, currently a stub does nothing.
*  Parameters    : CORE_CONNECTION* pcc: pointer to core connection structure
*  Changes       : None
*  Returns       : status
*******************************************************************************/
/*lint -e715*/
static STATUS NwfIPVodUdpPlbkPMTProcessed(CORE_CONNECTION* pcc)
{

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           " NwfIPVodUdpPlbkPMTProcessed ", " dummy function "));
    return OK;
}
/*lint +e715*/

/*******************************************************************************
*  Function Name : NwfIPLivePlbkPMTProcessed
*  Description   : A handler function called for IP VOD UDP playback on arrival of
*                  PMT, currently a stub does nothing.
*  Parameters    : CORE_CONNECTION* pcc: pointer to core connection structure
*  Changes       : None
*  Returns       : status
*******************************************************************************/
/*lint -e715*/
static STATUS NwfIPLivePlbkPMTProcessed(CORE_CONNECTION* pcc)
{
   NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       " NwfIPLivePlbkPMTProcessed ", " dummy function "));

    return OK;
}
/*lint +e715*/

/*******************************************************************************
*  Function Name : NwfTsPlbkPMTProcessed
*  Description   : A handler function called for http ts playback on arrival of
*                  PMT
*  Parameters    : CORE_CONNECTION* pcc: pointer to core connection structure
*  Changes       : None
*  Returns       : None
*******************************************************************************/
static STATUS NwfTsPlbkPMTProcessed(CORE_CONNECTION* pcc)
{
    STATUS status = NOT_OK;

    status = HDISHIM_PMTProcessingComplete(pcc->xconnection);

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       " NwfTsPlbkPMTProcessed ",
                       " status = %d",status));

    return status;
}


/*******************************************************************************
*  Function Name :  NwfAbrPlbkPMTProcessed
*  Description       :   A handler function called for http ABR network playback on
*                               arrival of PMT
*  Parameters      :  CORE_CONNECTION* pcc: pointer to core connection structure
*  Changes           :  None
*  Returns            :  None
*******************************************************************************/
static STATUS NwfAbrPlbkPMTProcessed(CORE_CONNECTION* pcc)
{
    STATUS status = NOT_OK;

    status = HDIStartPlayXt(((XC_NWFILE_PRODUCER *)pcc->pprod)->nwfile_play_tag);

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       " NwfAbrPlbkPMTProcessed ",
                       " status = %d",status));

    return status;
}

/*******************************************************************************
*  Function Name : NwfIPLiveRemoveMulticastEntries
*  Description   : A handler function called for IP Live Multicast streaming to remove
*                       the multicast addresses it has joined
*  Parameters    : XC_NWFILE_PRODUCER* nwfile_prod: pointer to NW File producer
*                         UBYTE : xconn_index
*  Changes       : None
*  Returns       : None
*******************************************************************************/
static void NwfIPLiveRemoveMulticastEntries(XC_NWFILE_PRODUCER * nwfile_prod, UBYTE xconn_index)
{
    XCONNID conn_id;
    USHORT i = 0;
    STATUS status = NOT_OK;

    /* Stop the produer only if its not shared */
    if ( FALSE == NwFileProducerIsShared(&nwfile_prod->prod) )
    {

        /* We need to make sure that Network File Playback producer state should be
           in NW_FILE_STOPPED state before removing the multicast entries */
        NwfStopRun(nwfile_prod);

        status = XCGetXconnId(nwfile_prod->prod.pcc[xconn_index]->xconnection, &conn_id);

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "NwfIPLiveRemoveMulticastEntries",
                      "XCGetXconnId function returned %u for Xconnection = %d",
                      status,
                      nwfile_prod->prod.pcc[xconn_index]->xconnection));

        switch(conn_id)  /*CQ1459191*/
        {
            case E_XCONNID_T1_LIVE1:
            case E_XCONNID_T2_LIVE1:
            case E_XCONNID_T3_LIVE1:
            case E_XCONNID_T4_LIVE1:
            case E_XCONNID_T1_LIVE2:
            case E_XCONNID_T2_LIVE2:
            case E_XCONNID_T3_LIVE2:
            case E_XCONNID_T4_LIVE2:
            case E_XCONNID_T1_RECORD:
            case E_XCONNID_T2_RECORD:
            case E_XCONNID_T3_RECORD:
            case E_XCONNID_T4_RECORD:
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to remove the multicast addresses */
            case E_XCONNID_LDAI_SCD:
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
            case E_XCONNID_UNDEF:       /* In case of NULL xconnection this will be unspecified so perform activate. */
                    for (i=0; i<MAX_XCONN_SHARING_PRODUCER; i++)
                    {
                        if ((nwfile_prod->prod.pcc[i] == NULL))
                        {
                            break;
                        }
                    }

                    /* We need to remove all stream info attached to this Xconnection */
                    if( (i<=1) && (RemoveAllStreamFromXconnection(nwfile_prod->prod.pcc[xconn_index]) != OK))
                    {
                        NWF_STREAMING_MSG( (CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            " XCRemoveMulticastEntries",
                                            "RemoveAllStreamFromXconnection failed !!!") );
                    }
                    break;

            default:
                    break;
        }
    }
}

/*******************************************************************************
*  Function Name : NwfDummyRemoveMulticastEntries
*  Description   :  Dummy function, does nothing
*
*  Parameters    : XC_NWFILE_PRODUCER* nwfile_prod: pointer to NW File producer
*  Changes       : None
*  Returns       : None
*******************************************************************************/
/*lint -e715*/
static void NwfDummyRemoveMulticastEntries(XC_NWFILE_PRODUCER * nwfile_prod, UBYTE xconn_index)
{

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      " NwfDummyRemoveMulticastEntries ", " dummy function "));
}
/*lint +e715*/


/*******************************************************************************
*  Function Name : XCNwDummyPmtProcessed
*  Description   : Dummy function, does nothing
*
*  Parameters    : void *pcc
*  Changes       : None
*  Returns       : STATUS
*******************************************************************************/
/*lint -e715*/
static STATUS XCNwDummyPmtProcessed(void* pcc)
{
    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "XCNwDummyPmtProcessed",
                       "Dummy function"));

    return OK;
}
/*lint +e715*/


/*******************************************************************************
*  Function Name : XCNwDummyTuneNewStream
*  Description   : Dummy function, does nothing
*
*  Parameters    : void *pcc, UBYTE xconn_index
*  Changes       : None
*  Returns       : OK
*******************************************************************************/
/*lint -e715*/
static STATUS XCNwDummyTuneNewStream(void *pprod, UBYTE xconn_index)
{
    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "XCNwDummyTuneNewStream",
                       "Dummy function"));
    return OK;
}
/*lint +e715*/


/*******************************************************************************
*  Function Name : XCNwDummyRemoveMulticastEntries
*  Description   : Dummy function, does nothing
*
*  Parameters    : void *pcc, UBYTE xconn_index
*  Changes       : None
*  Returns       : void
*******************************************************************************/
/*lint -e715*/
static void XCNwDummyRemoveMulticastEntries(void *pprod, UBYTE xconn_index)
{
    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                       INS_FILE_LINE,
                       "XCNwDummyRemoveMulticastEntries",
                       "Dummy function"));

}
/*lint +e715*/


/* GET - IP  CQ1134276 */

/*******************************************************************************
*  Function Name    :  NWPbStartPlay
*  Description      :   Function called for IPTV  on
*                       connecting back the Ethernet cable, after joining multicast IPs
*  Parameters       :  CORE_CONNECTION * : pcc pointer to core connection structure
*  Changes          :  None
*  Returns          :  None
*******************************************************************************/

void NWPbStartPlay(CORE_CONNECTION *pcc )
{
    XC_NWFILE_PRODUCER *nwfile_prod = NULL;
    NWF_PLAYBACK_TYPE nw_prod_sub_type;

    if((OK == XCGetNwProducerSubType(pcc, &nw_prod_sub_type)) &&
        (IP_MULTICAST_PLAYBACK == nw_prod_sub_type))

    {

        nwfile_prod = (XC_NWFILE_PRODUCER *)pcc->pprod;
        if((nwfile_prod->nwfile_state > NW_FILE_INITIALISED) &&
           (nwfile_prod->nwfile_state < NW_FILE_STARTED))
        {

            if( OK == HDIStartPlayXt(nwfile_prod->nwfile_play_tag))
            {
                NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   " NWPbStartPlay",
                                   " HDIStartPlayXt() SUCCESS"));

                nwfile_prod->nwfile_state = NW_FILE_STARTED;
            }

        }
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               " NWPbStartPlay ",
                               " nwfile_state is %u", nwfile_prod->nwfile_state));
    }


}

/* GET - IP  CQ1134276 */

/*******************************************************************************
*  Function Name    :  NWPbStopPlay
*  Description      :   Function called for IPTV on
*                               connecting back the Ethernet cable, before removing/adding multicast entries
*  Parameters       :  CORE_CONNECTION *  : pcc pointer to core connection structure
*  Changes          :  None
*  Returns          :  None
*******************************************************************************/

void NWPbStopPlay(CORE_CONNECTION *pcc)
{

    XC_NWFILE_PRODUCER *nwfile_prod = NULL;
    NWF_PLAYBACK_TYPE nw_prod_sub_type;

    if( (OK == XCGetNwProducerSubType(pcc, &nw_prod_sub_type)) &&
        (IP_MULTICAST_PLAYBACK == nw_prod_sub_type))

    {

            nwfile_prod = (XC_NWFILE_PRODUCER *)pcc->pprod;

            NwfStopRun(nwfile_prod);

            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                           " NWPbStopPlay ",
                           " nwfile_state is %u", nwfile_prod->nwfile_state));
    }
}


/*******************************************************************************
 *
 *  Function Name : FindNwfPlbkCtrl
 *  Description       : Search abr pmt control structure for the xconnection passed
 *                             as the parameter
 *
 *  Parameters     : XCONNECTION xconnection
 *  Changes          : none
 *  Returns           : PMT_PLAYBACK_CONTROL: a pointer to pmt control for the given
 *                            xconnection
 *
 ******************************************************************************/
PMT_NWF_PLBK_CTRL *FindNwfPlbkCtrl(XCONNECTION xconnection)
{
    USHORT indx;
    PMT_NWF_PLBK_CTRL *pmt_control = NULL;

    /* search the array for an instance for this xconnection */
    for(indx = 0; indx < MAX_OPEN_XCONNECTIONS; indx++)
    {
        if(g_pmt_nwf_plbk_ctrl[indx].xconnection == xconnection)
        {
            /* return a pointer to this array element */
            pmt_control = &g_pmt_nwf_plbk_ctrl[indx];

            break;
        }
    }

    /* if(pmt_control == NULL), we have not found an array instance for this xconnection
       somthing is wrong, this should never happen, this means
       that some one has not freed the memory when the xconnection
       was destroyed */

    return pmt_control;
}
/*******************************************************************************
*  Function Name : NwfSharedProdConfigIPUnicast
*  Description   :    Handler for shared producer config for IP unicast, does nothing at present
*
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
 ******************************************************************************/
/*lint -e715*/
static STATUS NwfSharedProdConfigIPUnicast (XC_PRODUCER *pprod,
                                                                                    UBYTE xconn_index)
{
    return OK;

}
/*lint +e715*/

/*******************************************************************************
*  Function Name : NwfSharedProdConfigTS
*  Description   :    Handler for shared producer config for TS, does nothing
*                           at present
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
 ******************************************************************************/
 /*lint -e715*/
static STATUS NwfSharedProdConfigTS (XC_PRODUCER *pprod,
                                                                        UBYTE xconn_index)
{
    return OK;

}
/*lint +e715*/

/*******************************************************************************
*  Function Name : NwfSharedProdConfigNonTS
*  Description   :    Handler for shared producer config for NonTS, does nothing
*                           at present
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
 ******************************************************************************/
/*lint -e715*/
static STATUS NwfSharedProdConfigNonTS(XC_PRODUCER *pprod,
                                                                                 UBYTE xconn_index)
{
    return OK;

}
/*lint +e715*/

/*******************************************************************************
*  Function Name : NwfSharedProdConfigABR
*  Description   :    Handler for shared producer config for ABR, does nothing
*                           at present
*
*  Parameters    : XC_NWFILE_PRODUCER *: pointer to NW File producer to be initialised.
*                         UBYTE : Xconn Imdex
*
*  Changes       :  None
*  Returns       : STATUS : OK/NOT_OK
 ******************************************************************************/
/*lint -e715*/
static STATUS NwfSharedProdConfigABR (XC_PRODUCER *pprod,
                                                                            UBYTE xconn_index)
{
    return OK;

}
/*lint +e715*/

#if defined (ENABLE_MEDIA_GATEWAY_CLIENT)
/*******************************************************************************
 *
 *  Function Name : ActionSetPRData
 *  Description   : This function takes care of holding the PMT as received on xconnection. It also notifies
 *              SVM clients of PMT arrioval.
 *  Parameters    : [IN] xconnection, CMI mem tag that contains PMT data
 *  Changes       : PMT playback control structure
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSetPRData(void *payload)
{
    STATUS status = NOT_OK;
    PL_MW_PARENTAL_RATING_INFO pl_mw_parental = {0};

    memcpy_s(&pl_mw_parental, sizeof(PL_MW_PARENTAL_RATING_INFO), payload, sizeof(PL_MW_PARENTAL_RATING_INFO));

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetPRData","CCA pl_mw_parental.xconnection = %d, pl_mw_parental.parental_rating = %d, status = %d ", pl_mw_parental.xconnection, pl_mw_parental.parental_rating, status));

    status = OSQEasyPost(&pl_mw_parental, sizeof(pl_mw_parental),
                        APP_EV_QUEUE,
                        OSGetTaskID(),
                        APP_TASK,
                        EV_CA_MW_PARENTAL_RATING);

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetPRData","CCA pl_mw_parental.xconnection = %d, pl_mw_parental.parental_rating = %d, status = %d ", pl_mw_parental.xconnection, pl_mw_parental.parental_rating, status));


    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ActionSetPMTData
 *  Description   : This function takes care of holding the PMT as received on xconnection. It also notifies
 *              SVM clients of PMT arrioval.
 *  Parameters    : [IN] xconnection, CMI mem tag that contains PMT data
 *  Changes       : PMT playback control structure
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSetPMTData(void *payload)
{
    XCONNECTION xconnection = 0;
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    SVM_PL_NEW_PMT_DATA* pmt_data_pl = NULL;
    PMT_NWF_PLBK_CTRL* pmt_transfer_slot = NULL;
    CONSUMER_CLASS *cons_class;

    pmt_data_pl = ((SVM_PL_NEW_PMT_DATA*)payload);

    /* Extract xconnection from payload */
    xconnection = pmt_data_pl->xconnection;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetPMTData","CCA conn %d", xconnection));

    /* Get CORE_CONNECTION structure */
    status = XCGetCoreConnection(xconnection, &pcc);

    if (status == OK)
    {
        XconnCreatedUpdatePMTControl(xconnection);

        /* Hold the PMT in this slot; CMI memory ios already allocated byu caller */
        if((pmt_transfer_slot = FindNwfPlbkCtrl(xconnection))!= NULL)
        {
            /*PMT doesnot need to be parsed*/
            /*TODOLS: just check how PMT uopdates can be contained within the implementation; Do we really need to do versionm cheecking
            in that case; PMT needs to be parsed and secondary tag must be used; should suffice for drop1*/
            pmt_transfer_slot->primary_pmt_tag = pmt_data_pl->pmt_mem_tag;
            pmt_transfer_slot->xconnection = pmt_data_pl->xconnection;
        }

        if(pcc->state >= XC_CONFIGURED)
        {
            /*Notyfy PMT arrival now*/
            /* Update the service_id */
            ExtractPlaybackServiceId(&pcc->tuned_service_id, xconnection);

            /* Notify the arrival to the consumer */
            if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
            {
                (*(cons_class->cons_notify_new_pmt))(pcc->pcons);
            }
        }

    }

    return(status);
}

static void XCNwFileProducerFileError(XC_FILE_PRODUCER *pfp, FILE_STATUS error)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNwFileProducerFileError","CCA conn %d, file error %u", pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection, error));
    XEOF_POSITION edge;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    switch(error)
    {
        case FILE_EOF:
        case FILE_START_OF_FILE:
        case NETWORK_READ_TIME_OUT:

            if(pfp->prod.pcc[NOT_SHARED_INDEX]->state > XC_ESTABLISHED)
            {
                /* Notify Playback task */
                if (pfp->prod.pcc[NOT_SHARED_INDEX]->notify_client)
                {
                    if(error == FILE_EOF)
                    {
                        edge = XEOF_POSITION_END;
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNwFileProducerFileError","CCA conn %d, FILE_EOF", pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection));
                    }
                    else if(error == FILE_START_OF_FILE)
                    {
                        edge = XEOF_POSITION_BEGIN;
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNwFileProducerFileError","CCA conn %d, XEOF_POSITION_BEGIN", pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection));
                    }
                    else
                    {
                        edge = XEOF_POSITION_NETWORK_TIMEOUT;
                        /* CQ 1152647 : Exposing ARA error code To EPGE for MRDVR Phase-1.*/
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNwFileProducerFileError","CCA conn %d, NETWORK_READ_TIME_OUT", pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection));
                    }

#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pfp->prod.pcc[NOT_SHARED_INDEX]->client_list.num_clients; client_index++)
                    {
                         if(NULL != (pfp->prod.pcc[NOT_SHARED_INDEX]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_EOF))
                         {
                            (void)(*pfp->prod.pcc[NOT_SHARED_INDEX]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_EOF)
                                   (pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection, edge);
                         }
                    }
#else
                    if(NULL != (pfp->prod.pcc[NOT_SHARED_INDEX]->notification_functions.xconn_notify_handler.xconn_notify_EOF))
                    {
                        NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCNwFileProducerFileError",
                                         "Notify EOF for xconn %d", edge));

                       (void)(*pfp->prod.pcc[NOT_SHARED_INDEX]->notification_functions.xconn_notify_handler.xconn_notify_EOF)
                             (pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection, edge);
                    }
#endif
                }
            }
            break;

        /* Imposible or not processed values */
        case FILE_OK:           /* no action is taken */
        default:
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNwFileProducerFileError","CCA conn %d default", pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection));
            break;
    }
}
#endif
#endif /* ENABLE_NWFILE_PLAYBACK */

/****************************************************************
 *
 *  Function Name : IsNWFilePbkPMTUpdated
 *  Description   : Check whether the xconnection is of type XCONNTYPE_NETWORK_FILE_PLAYBACK
 *                  and the pmt version is changed.
 *
 *  Parameters    : XCONNECTION xconnection
 *  Changes       : none
 *  Returns       : true if pmt version is changed for nw file playback, false otherwise.
 *
 *****************************************************************/

BOOLEAN IsNWFilePbkPMTUpdated(XCONNECTION xconnection)
{
    BOOLEAN     is_nwfpbk_pmt_updated = FALSE;

#ifdef ENABLE_NWFILE_PLAYBACK
    PMT_NWF_PLBK_CTRL       *pmt_nwf_plbk_ctrl = NULL;

    if((XCIsNWFilePlaybackXConnection(xconnection)
            && ((pmt_nwf_plbk_ctrl = FindNwfPlbkCtrl(xconnection)) != NULL)
            && pmt_nwf_plbk_ctrl->is_pmt_updated))
    {
        is_nwfpbk_pmt_updated = TRUE;
    }
#endif

    return is_nwfpbk_pmt_updated;
}

/****************************************************************
 *
 *  Function Name : ResetNWFilePbkPMTUpdatedFlag.
 *  Description   : Reset the pmt updated flag on NW flile playback control.
 *
 *  Parameters    : XCONNECTION xconnection.
 *  Changes       : None.
 *  Returns       : None.
 *
 *****************************************************************/

void ResetNWFilePbkPMTUpdatedFlag(XCONNECTION xconnection)
{
#ifdef ENABLE_NWFILE_PLAYBACK
    PMT_NWF_PLBK_CTRL   *pmt_nwf_plbk_ctrl = NULL;

    if((((pmt_nwf_plbk_ctrl = FindNwfPlbkCtrl(xconnection)) != NULL)
            && pmt_nwf_plbk_ctrl->is_pmt_updated))
    {
        pmt_nwf_plbk_ctrl->is_pmt_updated = FALSE;
    }
#endif
}

/*******************************************************************************
 *
 *  Function Name : IsNWFilePlaybackCodecChangeDetected
 *  Description   : Check whether codec change is detected or not for the xcon and the pid given.
 *
 *  Parameters    : XCONNECTION xconnection, USHORT es_pid.
 *  Changes       : Return codec change flag if success. FALSE otherwise.
 *  Returns       : none
 *
 ******************************************************************************/

BOOLEAN IsNWFilePlaybackCodecChangeDetected(XCONNECTION xconnection)
{
    BOOLEAN     is_codec_change_detected = FALSE;

#ifdef ENABLE_NWFILE_PLAYBACK
    PMT_NWF_PLBK_CTRL       *pmt_nwf_plbk_ctrl = NULL;

    if(XCIsNWFilePlaybackXConnection(xconnection) && (pmt_nwf_plbk_ctrl = FindNwfPlbkCtrl(xconnection)) != NULL)
    {
        is_codec_change_detected = pmt_nwf_plbk_ctrl->is_codec_change_detected;
    }
#endif
    return is_codec_change_detected;
}

/*******************************************************************************
 *
 *  Function Name : UpdateNWFilePlaybackCodecChangeFlag
 *  Description   : Update codec change flag to true/false for the given xconnection.
 *
 *  Parameters    : XCONNECTION xconnection, USHORT es_pid.
 *  Changes       : Return codec change flag if success. FALSE otherwise.
 *  Returns       : none
 *
 ******************************************************************************/

void UpdateNWFilePlaybackCodecChangeFlag(XCONNECTION xconnection, BOOLEAN flag)
{
#ifdef ENABLE_NWFILE_PLAYBACK
    PMT_NWF_PLBK_CTRL       *pmt_nwf_plbk_ctrl = NULL;

    if(XCIsNWFilePlaybackXConnection(xconnection) && (pmt_nwf_plbk_ctrl = FindNwfPlbkCtrl(xconnection)) != NULL)
    {
        pmt_nwf_plbk_ctrl->is_codec_change_detected = flag;
    }
#endif
}

