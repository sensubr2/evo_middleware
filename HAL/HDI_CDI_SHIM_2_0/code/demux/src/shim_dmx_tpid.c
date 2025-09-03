/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_dmx_tpid.c
*  Author              :  Babu Shanmugam
*  Originated          :  01/09/2008
*
*  Description         :  Demux code
*
*******************************************************************************/
/*
CQ=>ULive00621527: SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00680153: Teletext Stop Start Handling not proper - Version 1.31
CQ=>ULive00689307: Crashing in the long run in the clock filter at the playback start/stop and switch to live case - Version 1.36
CQ=> ULive00692978 - Demux code error handling v1.37
CQ=>ULive00652912: Sometimes Review buffer doesnot split at all , when we pause the Live channel. v1.38
CQ=>ULive00758846 - Audio/ video Loss during continuous fast channel zaps  - v1.44
CQ=>ULive00776707 - CLONE of 776397: During 2 SR if the STB is rebooted, the AV is not available after resolving the live tuner conflict-v1.55
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=>ULive00785570 - Correct the debug prints for the error message corruption .. v1.60
CQ=> ULive00794529-CLONE of 778267: A change required in the CDI Shim v1.72
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00863326-SHIM Configuration SHIM_CONFIG_LEGACY_CDI_GLUE_INTERFACE needs to be used for backward compatibility v1.75
CQ=>ULive00863867 -Compatibility of SHIM code for both Little and big endian v1.75
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00954450 - Porting the NonTS playback related changes from dev baseline to MainStream v1.95
Changes done to remove warning - v2.07
CQ=>ULive00998993 - NonTS playback not working v2.34
CQ=>ULive00998462 - SHIM changes for NSK2.0 support - v2.38,v2.41
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
DEBUG WARNING message added - vCI_247
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (debug prints added)
CQ=>ULive01714933 - AV blank after few channel zaps on scrambled services CI_326
CQ=>ULive01715865-[PIP] - Audio loss is seen on catch upto live when PIP is in progress CI_344
CQ=> ULive01750533-Implement HTTP Smooth Streaming(HSS) feature support CI_387
CQ=>ULive01921976 Logging error due to incorrect format specifier CI_428

*/

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <string.h>
#include <pthread.h>
#include <poll.h>
#include <errno.h>
#include <sys/select.h>
#include <stdarg.h>
#include <sys/mman.h>

#include "xtvtypes_new_xi64.h"
#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdisectn.h"
#include "ucos.h"
#include "hdicore.h" /* driver sync sem */
#include "hx_vcr.h"
#include "common.h"
#include "demuxcommon.h"
#include "demuxcontrol.h"
#include "demuxelementaryfilter.h"
#include "demuxsectionfilter.h"
#include "demuxclockfilter.h"
#include "demuxtpidfilter.h"
#include "demuxremux.h"
#ifdef SHIM_CONFIG_LEGACY_CDI_GLUE_INTERFACE
#include "cdi_porting.h"
#else
#include "cdi_glue_api.h"
#endif

#include "drvinit.h"
#include "shim_dmx_common.h"
#include "shim_dmx_priv.h"
#include "shim_proc_hndlr.h"
#include "shim_ip.h"

/******************/
/*  LOCAL MACROS  */
/******************/



/*************************/
/*  FUNCTION PROTOTYPES  */
/*************************/
char *dmx_producer_type_to_str(int pd);
char *dmx_cons_type_to_str(int cd);
void tschannel_proc_read(char *b,unsigned int buffer_size, char *arglist);
char *dmx_filter_state_to_str(int state);
char *dmx_filter_type_to_str(int ft);
void tpid_proc_read(char *b,unsigned int buffer_size, char *arglist);
void esfilter_proc_read(char *b,unsigned int buffer_size, char *arglist);
void clock_proc_read(char *b,unsigned int buffer_size, char *arglist);
void section_proc_read(char *b,unsigned int buffer_size, char *arglist);
int dmx_proc_entry_init(void);
extern HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);



/**************************/
/*  FUNCTION DEFINITIONS  */
/**************************/

SHIM_DMX_STATUS dmx_tpid_get_open_es_params(int                 dmx_group_no,
                                        uint8_t                 tschannel_no,
                                        SHIM_DMX_ESFILTER       **param, /*An array*/
                                        int                     *no_filters){
    SHIM_DMX_TPID_FILTER            *tpid_filter        = NULL;
    SHIM_DMX_TSCHANNEL              *tschannel          = NULL;
    SHIM_DMX_TPID_FILTER_LIST       *tpid_filter_list   = NULL;

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_NTRY, "dmx_group_no = %d, tschannel_no = %d, tag = 0x%x",
                        dmx_group_no, tschannel_no, param);

    VALIDATE_DMX_GROUP(dmx_group_no);
    VALIDATE_DMX_TSCHANNEL_NO(tschannel_no);
    VALIDATE_PARAM(param);
    VALIDATE_PARAM(no_filters);

    *no_filters = 0;

    if(!shim_vdmx[dmx_group_no].ts_channel){
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "The tschannel structure is empty, check whether initialisation failed");
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);
    if(!tschannel || !tschannel->isRouted){
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_WARN, "The tschannel is not routed, check whether HDIDemuxRouteXt passed");
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    tpid_filter_list = tschannel->tpid_list_es_clock;
    while(tpid_filter_list){
        tpid_filter = (shim_vdmx[dmx_group_no].tpid_data + tpid_filter_list->_tpid_id);
        if((tpid_filter->filter_type == SHIM_DMX_FILTER_TYPE_ES_FILTER) &&
           (tpid_filter->es_filter->state == SHIM_DMX_FILTER_RUNNING)&&
           (tpid_filter->es_filter->consumer_type & SHIM_DMX_FILTER_CONSUMER_MW_CORE
            || tpid_filter->es_filter->consumer_type & SHIM_DMX_FILTER_CONSUMER_MW_SHIM)){
            DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "Found the tpid ID = %d", tpid_filter_list->_tpid_id);
            param[*no_filters] = tpid_filter->es_filter;
            *(no_filters) += 1;
        }
        tpid_filter_list = tpid_filter_list->next;
    }

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "All success, returning OK");
    return SHIM_DMX_OK;
}



SHIM_DMX_STATUS dmx_tpid_get_section_params(int                 dmx_group_no,
                                        uint8_t                 tschannel_no,
                                        SHIM_DMX_SECTION_FILTER **param, /*An array of pointers*/
                                        int                     *no_filters){
    SHIM_DMX_TPID_FILTER            *tpid_filter        = NULL;
    SHIM_DMX_TSCHANNEL              *tschannel          = NULL;
    SHIM_DMX_TPID_FILTER_LIST       *tpid_filter_list   = NULL;
    SHIM_DMX_SECTION_FILTER_LIST    *sect_filter_list   = NULL;

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_NTRY, "dmx_group_no = %d, tschannel_no = %d, tag = 0x%x",
                        dmx_group_no, tschannel_no, param);

    VALIDATE_DMX_GROUP(dmx_group_no);
    VALIDATE_DMX_TSCHANNEL_NO(tschannel_no);
    VALIDATE_PARAM(param);
    VALIDATE_PARAM(no_filters);

    *no_filters = 0;

    if(!shim_vdmx[dmx_group_no].ts_channel){
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "The tschannel structure is empty, check whether initialisation failed");
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);
    if(!tschannel || !tschannel->isRouted){
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "The tschannel is not routed, check whether HDIDemuxRouteXt passed");
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    tpid_filter_list = tschannel->tpid_list_sect;
    while(tpid_filter_list){
        tpid_filter      = (shim_vdmx[dmx_group_no].tpid_data + tpid_filter_list->_tpid_id);
        //arunm: added the below condition
           sect_filter_list = tpid_filter->sect_filter;
           while(sect_filter_list){
              if(sect_filter_list->sect_filter->state == SHIM_DMX_FILTER_RUNNING)
              {
               param[*no_filters] = sect_filter_list->sect_filter;
               *(no_filters) += 1;
               }
               sect_filter_list = sect_filter_list->next;
          }

        tpid_filter_list = tpid_filter_list->next;
    }

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "All success, returning OK");
    return SHIM_DMX_OK;
}


 int CDI_TranslateXconnection(unsigned long x_connection, int request_type, char *devfilename){
    char            *fmt;
#ifdef SHIM_CONFIG_NON_ICAM_EMM
    unsigned long   dev_num = x_connection; // TODO - get from xConnMgr
    UBYTE               os_err;
#endif
    HDI_STATUS          result = OK;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no,device_no;

    int                  icam_id = 0;
    long int            tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL  *tschannel = NULL;


    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_ENTRY, "xconn[%d] request_type[%d]", x_connection, request_type);
    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", 0);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }
    if(x_connection != 0)
    {
        result = COREResolveXconnectionXt(x_connection,(DEVICE_NO *) &device_no, &x_prod_type,
                                       &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
        if ( OK != result )
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR ,"COREResolveXconnectionXt failed for xconn %d  request_type: %d",
                               x_connection,request_type);

            if(request_type == CDI_TPID_ID_RELEASE)
            {
                device_no = 0;  /* Proceed further for TPID_ID_RELEASE - sort of hack*/
            }
            else
            {
                return NOT_OK;
            }
        }

        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,"hdidemux.c,\t CDI_TranslateXconnection() - xCon = %d Demux = %d",
                               x_connection, device_no);

        /* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
        /* PURPOSE: To connect descrambler at playback chain of swtsp  */
#if defined (SHIM_ENABLE_DAI_SDK_SWTSP)|| defined (IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)
        /* For SWTSP based live viewing, In some platform TS data descramble happening in chunk
         * input connected TS channel. not in remux connected TS channel. Before proceed further,
         * retrieved chunk input connected demux device no.
         */
        if ((TRUE == XCIsLiveSubstitutionAvailable(x_connection)) &&
            (TRUE == SHIM_SwtspGetConfigDescramblerInPlaybackChain()))
        {
             device_no = SHIM_GetReservedDemuxForLiveViaSWTSP();
        }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP || IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
        /* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */

        VALIDATE_DMX_TSCHANNEL_NO(device_no);
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

        tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);

        if(!tschannel->isRouted)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Tschannel for %d demux id is not routed, REQ = %d",
                tschannel_no, request_type);
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT OK");
            if(request_type != CDI_TPID_ID_RELEASE)
            {
                return NOT_OK;  /* Proceed further for TPID_ID_RELEASE - sort of hack*/
            }
        }
        icam_id = tschannel->icam_device_group_id;

    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "CDI_TranslateXconnection() -\
            INVALID_XCONNECTION supplied REQTYPE = %d", request_type);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 0");
        //return 1;
    }

   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,"demux_id[%d] icam_id[%d] tschannel_no[%d] \n",shim_vdmx[dmx_group_no].demux_phys_id, icam_id, tschannel_no );

    switch ( request_type )
    {
        case CDI_TSCHANNEL_ID_REQUEST:
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG," ******* CDI_TranslateXconnections, CDI_TSCHANNEL_ID_REQUEST");
            devfilename[0] = (char)tschannel_no;
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 0 tschannel_no[%d]", tschannel_no);
            return OK;
#ifdef VERIFIER_SECTION_BANKS_SUPPORT_ENABLED
		case CDI_TS_CHANNEL_REQUEST:
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG," ******* CDI_TranslateXconnections, CDI_TS_CHANNEL_REQUEST");
            fmt = (char *)"/dev/nds/demux%d/tschannel%d";
            break;
#endif
        case CDI_REMUX_REQUEST:
#ifdef PVR_SUPPORTED
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG," ******* CDI_TranslateXconnections, CDI_REMUX_REQUEST");
#ifdef SHIM_CONFIG_LEGACY_CDI_GLUE_INTERFACE
            devfilename[0] = (char)tschannel->remux_no;
		DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 0  remux_no[%d]",tschannel->remux_no);

#else
            devfilename[0] = (char)dmx_group_no;
            devfilename[1] = (char)tschannel->remux_no;
	DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 0 dmx_group_no[%d]  remux_no[%d]",dmx_group_no,tschannel->remux_no);
#endif
            if (SHIM_INVALID_REMUX_ID == tschannel->remux_no)
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"Invalid Remux Id: %d devfilename: %s",tschannel->remux_no, devfilename[0]);
            }


            return OK;
#else
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Remux not supported and Status : 1");
            return NOT_OK;
#endif
        case CDI_EMM_REQUEST:
#ifdef SHIM_CONFIG_NON_ICAM_EMM
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_WARN, " SHIM_CONFIG_NON_ICAM_EMM is defined. Check if ICAM EMM is required for this project ");
#endif
            fmt = (char *)"/dev/nds/demux%d/icam%d/icamemmfilter";
            break;
        case CDI_ECM_REQUEST:
            fmt = (char *)"/dev/nds/demux%d/icam%d/icamecmfilter";
            break;
        case CDI_DESC_REQUEST:
            fmt = (char *)"/dev/nds/demux%d/icam%d/descrambler";
            break;
        case CDI_SC_REQUEST:
            fmt = (char *)"/dev/nds/demux%d/icam%d/screader";
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,"********* CDI_SC_REQUEST, fmt = %s", fmt);
            break;
        case CDI_ECM_CORRUPTOR_REQUEST:
            fmt = (char *)"/dev/nds/demux%d/ecmcorruptor";
            break;
#ifndef SHIM_CONFIG_LEGACY_CDI_GLUE_INTERFACE
        case CDI_DEVICE_IDS_REQUEST:
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG," ******* CDI_TranslateXconnections, CDI_DEVICE_IDS_REQUEST");
            devfilename[0] = (char) dmx_group_no;
            devfilename[1] = (char) icam_id;
            devfilename[2] = (char) tschannel_no;
#ifdef PVR_SUPPORTED
            devfilename[3] = (char) tschannel->remux_no;
#endif

            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,
                "******** CDI_TranslateXconnection reqtype = %d, dmx_group_no[%d] icam_id[%d] tschannel_no[%d] ", request_type, dmx_group_no, icam_id, tschannel_no);
            return OK;

        case CDI_ICAM_CONTROL_REQUEST:
           DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "CDI_ICAM_CONTROL_REQUEST not supported");
           return NOT_OK;
#endif
#ifdef SHIM_CONFIG_NON_ICAM_EMM
        case CDI_TPID_TRANSLATE_CMD:
            fmt = (char *)"/dev/nds/demux%d/tpidfilter%d";
            dev_num =((CDI_TPID_DEVICE_INFO*)devfilename)->tpid_id;
            if(dev_num >= MAX_NUM_TPID_FILTERS)
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,"********** CDI_TranslateXconnection for CDI_TPID_TRANSLATE_CMD \
                    command Got invalid tpid dev_no = %d", dev_num);
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 1");
                return (NOT_OK);
            }
            break;
        case CDI_TPID_ID_REQUEST:
        {
            SHIM_DMX_TPID_FILTER *tpid_filter = NULL;
            OS_EVENT             *race_sem = NULL;

            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG," ******* CDI_TranslateXconnections, CDI_TPID_ID_REQUEST");

            race_sem = shim_vdmx[dmx_group_no].tpid_sem;
            OSSemPend(race_sem,
                       0, &os_err);
            if(os_err != OS_NO_ERR)
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Pending on the semaphore failed");
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "returning NOT_OK");
                return NOT_OK;
            }

            DMX_TPID_FIND_FREE_TPID_FILTER(dmx_group_no, tpid_filter);
            if(!tpid_filter)
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Unable to find a free filter");
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "returning NOT_OK");
                OSSemPost(race_sem);
                return NOT_OK;
            }

            tpid_filter->filter_type      = SHIM_DMX_FILTER_TYPE_ICAM_FILTER;
            tpid_filter->state            = SHIM_DMX_FILTER_OPENED;

            devfilename[0] = (char)tpid_filter->_tpid_id;
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,
                "******* CDI_TranslateXconnections, CDI_TPID_ID_REQUEST, tpid = %d", devfilename[0]);
            OSSemPost(race_sem);
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 0");
            return OK;
        }
        break;
        case CDI_TPID_ID_RELEASE:
        {
            uint8_t             tpid_id = devfilename[0];
            OS_EVENT            *race_sem = NULL;

            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,
                " ******* CDI_TranslateXconnections, CDI_TPID_ID_RELEASE, tpid_id = %d", tpid_id);
            race_sem = shim_vdmx[dmx_group_no].tpid_sem;
            OSSemPend(race_sem,
                       0, &os_err);
            if(os_err != OS_NO_ERR){
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Pending on the semaphore failed");
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "returning NOT_OK");
                return NOT_OK;
            }

            DMX_TPID_CLOSE_TPID_STRUCTURE(dmx_group_no, tpid_id);
            OSSemPost(race_sem);
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 0");
            return OK;
        }
        break;
        case CDI_EMM_SECTION_TRANSLATE_CMD:
            /*Section filter is unnumbered device*/
            fmt = (char *)"/dev/nds/demux%d/sectionfilter";
            break;
#ifndef SHIM_CONFIG_LEGACY_CDI_GLUE_INTERFACE
        case CDI_ECM_SECTION_TRANSLATE_CMD:
            fmt = (char *)"/dev/nds/demux%d/sectionfilter";
            break;
#ifdef VERIFIER_SECTION_BANKS_SUPPORT_ENABLED
        case CDI_TPID_ID_AND_BANK_REQUEST:
            /* This request should be used if the section filter BANKs are supported. Otherwise, CDI_TPID_ID _REQUEST should be used */
            if(shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE)
            {

                SHIM_DMX_TPID_FILTER *tpid_filter = NULL;
                OS_EVENT             *race_sem = NULL;

                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG," ******* CDI_TranslateXconnections, CDI_TPID_ID_AND_BANK_REQUEST");

                race_sem = shim_vdmx[dmx_group_no].tpid_sem;
                OSSemPend(race_sem,
                           0, &os_err);
                if(os_err != OS_NO_ERR){
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Pending on the semaphore failed");
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "returning NOT_OK");
                    return NOT_OK;
                }

                DMX_TPID_FIND_FREE_TPID_FILTER(dmx_group_no, tpid_filter);
                if(!tpid_filter){
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Unable to find a free filter");
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "returning NOT_OK");
                    OSSemPost(race_sem);
                    return NOT_OK;
                }

                tpid_filter->filter_type      = SHIM_DMX_FILTER_TYPE_ICAM_FILTER;
                tpid_filter->state            = SHIM_DMX_FILTER_OPENED;

                ((CDI_TPID_BANK *)devfilename)->tpid_id = (unsigned char)tpid_filter->_tpid_id;
                ((CDI_TPID_BANK *)devfilename)->bank_id = (unsigned char)shim_vdmx[dmx_group_no].verifier_bank_id;


                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,
                    "******* CDI_TranslateXconnections, CDI_TPID_ID_AND_BANK_REQUEST, tpid = %d , bank_d = %d", ((CDI_TPID_BANK *)devfilename)->tpid_id, ((CDI_TPID_BANK *)devfilename)->bank_id);

                OSSemPost(race_sem);

            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "CDI_TPID_ID_AND_BANK_REQUEST not supported");
                return NOT_OK;

            }

            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 0");
            return OK;

            case CDI_TPID_ID_AND_BANK_RELEASE:
            if(shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE)
            {

                uint8_t             tpid_id = ((CDI_TPID_BANK *)devfilename)->tpid_id;
                OS_EVENT            *race_sem = NULL;

                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,
                    " ******* CDI_TranslateXconnections, CDI_TPID_ID_RELEASE, tpid_id = %d", tpid_id);
                race_sem = shim_vdmx[dmx_group_no].tpid_sem;
                OSSemPend(race_sem,
                           0, &os_err);
                if(os_err != OS_NO_ERR){
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Pending on the semaphore failed");
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "returning NOT_OK");
                    return NOT_OK;
                }

                DMX_TPID_CLOSE_TPID_STRUCTURE(dmx_group_no, tpid_id);
                OSSemPost(race_sem);
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 0");
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "CDI_TPID_ID_AND_BANK_RELEASE not supported");
                return NOT_OK;
            }
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 0");
            return OK;

        case CDI_GET_SECTION_FILTER_BANK_CAPABILITY:

            if(shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE)
            {
               devfilename[0] = TRUE;
            }
            else
            {
               devfilename[0] = FALSE;
            }

            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,
                    "******* CDI_TranslateXconnection, CDI_GET_SECTION_FILTER_BANK_CAPABILITY, Section filter bank capability  = %d",devfilename[0]);
            return OK;
#endif /* VERIFIER_SECTION_BANKS_SUPPORT_ENABLED */
#endif
#endif /* SHIM_CONFIG_NON_ICAM_EMM */
        default:
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"****** CDI_TranslateXconnection Received Invalid command ");
            devfilename[0] = 0;
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 0");
            return ( NOT_OK );
    }

    if(request_type == CDI_ECM_CORRUPTOR_REQUEST)
    {
        sprintf(devfilename, fmt, dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,"******** CDI_TranslateXconnection xconn[%d] reqtype[%d] devfilename[%s]", x_connection, request_type, devfilename);
    }
#ifdef VERIFIER_SECTION_BANKS_SUPPORT_ENABLED
    else if (request_type == CDI_TS_CHANNEL_REQUEST)
    {
        sprintf(devfilename, fmt, dmx_group_no, tschannel_no);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,
            "******** CDI_TranslateXconnection xconn[%d] reqtype[%d] devfilename[%s]", x_connection, request_type, devfilename);
    }
#endif
#ifdef SHIM_CONFIG_NON_ICAM_EMM
    else if( request_type == CDI_TPID_TRANSLATE_CMD)
    {
        sprintf((char *)((CDI_TPID_DEVICE_INFO*)devfilename)->tpid_device_name, fmt, dmx_group_no, dev_num);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,"******** CDI_TranslateXconnection req = %d, devfilename = %s", request_type,
            ((CDI_TPID_DEVICE_INFO*)devfilename)->tpid_device_name);
    }
    else if(request_type == CDI_EMM_SECTION_TRANSLATE_CMD
#ifndef SHIM_CONFIG_LEGACY_CDI_GLUE_INTERFACE
            || request_type == CDI_ECM_SECTION_TRANSLATE_CMD
#endif
            )
    {
        sprintf(devfilename, fmt, dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,
            "******** CDI_TranslateXconnection req = %d, devfilename = %s", request_type, devfilename);
    }
#endif /* SHIM_CONFIG_NON_ICAM_EMM */
    else
    {
        sprintf(devfilename, fmt, dmx_group_no, icam_id);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,
            "******** CDI_TranslateXconnection xconn[%d] reqtype[%d] devfilename[%s]", x_connection, request_type, devfilename);
    }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Status : 0");

    return OK;
}


/* Following function are used for the SHIM proc debug system */
char *dmx_producer_type_to_str(int pd){

    switch(pd){
    	case PDT_UNSPECIFIED:
            return "unspecified";
    	case PDT_SATFRONTEND:
    	case PDT_CABLEFRONTEND:
    	case PDT_DTTVFRONTEND:
            return "tuner";
    	case PDT_FILE:
            return "chunkinput";
    	case PDT_MEMORYFRONTEND:
            return "memory";
        default:
            return "invalid";
    }
    return "invalid";
}

char *dmx_cons_type_to_str(int cd){

    switch(cd){
    	case CDT_UNSPECIFIED:
            return "null xconnection";
    	case CDT_DECODER:
            return "decoder";
    	case CDT_FILE:
            return "disk";
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: converting consumer type to string for SCD */
        case CDT_PES_FILTER:
            return "pesfilter";
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

        default:
            return "invalid";
    }
    return "invalid";
}

void tschannel_proc_read(char *b,unsigned int buffer_size, char *arglist){
    int                 buf_len = 0, dmx_grp_no = 0, tschannel_no = 0;
    SHIM_DMX_TSCHANNEL *tschannel = NULL;
    OS_EVENT            *race_sem;
    UBYTE               os_err;
    int temp_n;
    race_sem = shim_vdmx[dmx_grp_no].ts_sem;
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, "");
    OSSemPend(race_sem,
               0, &os_err);
    if(os_err != OS_NO_ERR){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Pending on the semaphore failed");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return;
    }

    if (arglist){
        if (!strcmp(arglist,"help"))
        {
               buf_len += sprintf(b+buf_len,"\t If arguments are not passed, this will return all the tschannels present  \n\t tschannel_no");
               buf_len += sprintf(b+buf_len,"\t Following arguments are valid. [help/tschannel_no].\n");
               buf_len += sprintf(b+buf_len,"\t [tschannel_no] - Displays the State, Producer and Consumer type and the Xconnection id\n\t for the particular tschannel number passed\n");
        }
        else
        {      temp_n = atoi(arglist);
               if(temp_n < shim_vdmx[dmx_grp_no].caps.numTransportStreamsMax) {
                   tschannel = (shim_vdmx[dmx_grp_no].ts_channel + tschannel_no);
                   if(tschannel->isRouted){
                      buf_len += sprintf(b + buf_len, "\tState    : %s\n", (tschannel->isRouted?"Routed" : "Unrouted"));
                      buf_len += sprintf(b + buf_len, "\tProducer : %s %lu\n",
                                                                  dmx_producer_type_to_str(tschannel->prod_type),
                                                                  tschannel->prod_device);
                      buf_len += sprintf(b + buf_len, "\tConsumer : %s %lu\n",
                                                                  dmx_cons_type_to_str(tschannel->cons_type),
                                                                  tschannel->cons_device);
                      buf_len += sprintf(b + buf_len, "\tXConn id : %lu\n", tschannel->xconn);

                      buf_len += sprintf(b + buf_len, "\n");
                   }
                   else{
                      buf_len += sprintf(b+buf_len,"\t Invalid arguments passed to the component. (%s)\n",arglist);
                      buf_len += sprintf(b+buf_len,"\t Valid arguments: [help/tschannel_no]. \n");
                   }
                }
                else{
                    buf_len += sprintf(b+buf_len,"\t Invalid arguments passed to the component. (%s)\n",arglist);
                    buf_len += sprintf(b+buf_len,"\t Valid arguments: [help/tschannel_no]. \n");
                }
          }
    }

    else {
         while(dmx_grp_no < MAX_NUM_DEMUX_GROUPS){
             while(tschannel_no < shim_vdmx[dmx_grp_no].caps.numTransportStreamsMax){
                 tschannel = (shim_vdmx[dmx_grp_no].ts_channel + tschannel_no);
                 if(tschannel->isRouted){
                     buf_len += sprintf(b + buf_len, "tschannel : %d\n" , tschannel_no);
                     buf_len += sprintf(b + buf_len, "\tState    : %s\n", (tschannel->isRouted?"Routed" : "Unrouted"));
                     buf_len += sprintf(b + buf_len, "\tProducer : %s %lu\n",
                                                                 dmx_producer_type_to_str(tschannel->prod_type),
                                                                 tschannel->prod_device);
                     buf_len += sprintf(b + buf_len, "\tConsumer : %s %lu\n",
                                                                 dmx_cons_type_to_str(tschannel->cons_type),
                                                                 tschannel->cons_device);
                     buf_len += sprintf(b + buf_len, "\tXConn id : %lu\n", tschannel->xconn);

                     buf_len += sprintf(b + buf_len, "\n");
                 }
                 tschannel_no++;
             }
             dmx_grp_no++;
         }

     }

    OSSemPost(race_sem);
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning OK");
        return;
}

char *dmx_filter_state_to_str(int state){
    switch(state){
        case SHIM_DMX_FILTER_CLOSED:
            return "closed";
        case SHIM_DMX_FILTER_OPENED:
            return "opened";
        case SHIM_DMX_FILTER_BUFFER_ALLOCATED:
            return "buffer allocated";
        case SHIM_DMX_FILTER_CONFIGURED:
            return "configured";
        case SHIM_DMX_FILTER_ATTACHED:
            return "attached";
        case SHIM_DMX_FILTER_STOPPED:
            return "stopped";
        case SHIM_DMX_FILTER_RUNNING:
            return "started";
        default:
            return "invalid";
    }
    return "invalid";
}

char *dmx_filter_type_to_str(int ft){
    switch(ft){
        case SHIM_DMX_FILTER_TYPE_ES_FILTER:
            return "esfilter";
        case SHIM_DMX_FILTER_TYPE_SECTION_FILTER:
            return "sectionfilter";
        case SHIM_DMX_FILTER_TYPE_CLOCK_FILTER:
            return "clockfilter";
        case SHIM_DMX_FILTER_TYPE_ICAM_FILTER:
            return "icamfilter";
        default:
            return "invalid";
    }
    return "invalid";
}

void tpid_proc_read(char *b,unsigned int buffer_size, char *arglist){
    int                         buf_len = 0, dmx_grp_no = 0;
    int                         tschannel_no = 0;
    SHIM_DMX_TSCHANNEL          *tschannel = NULL;
    OS_EVENT                    *race_sem;
    UBYTE                       os_err;
    SHIM_DMX_TPID_FILTER_LIST   *tpid_list = NULL;
    int temp_n;

    race_sem = shim_vdmx[dmx_grp_no].ts_sem;
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_NTRY, "");
    OSSemPend(race_sem,
               0, &os_err);
    if(os_err != OS_NO_ERR){
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Pending on the semaphore failed");
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning NOT_OK");
        return;
    }

    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
               buf_len += sprintf(b+buf_len,"\t If arguments are not passed, this will return Tpid id, PID, State and type of the filters \n\t present under all the tschannels\n");
               buf_len += sprintf(b+buf_len,"\t Following arguments are valid. [help/tschannel_no].\n");
               buf_len += sprintf(b+buf_len,"\t [tschannel_no] - Displays the Tpid id, PID, State and type of the filters present in under \n\t the passed tschannel_no \n ");
        }
        else
        {      temp_n = atoi(arglist);
               if(temp_n < shim_vdmx[dmx_grp_no].caps.numTransportStreamsMax) {
               tschannel = (shim_vdmx[dmx_grp_no].ts_channel + tschannel_no);
               tpid_list = tschannel->tpid_list_es_clock;

                   while(tpid_list){
                       buf_len += sprintf(b + buf_len, "Tpid : %d\n", tpid_list->_tpid_id);
                       buf_len += sprintf(b + buf_len, "\tPID   : %d\n", tpid_list->_pid);
                       buf_len += sprintf(b + buf_len, "\tState : %s (%d)\n",
                                               dmx_filter_state_to_str(tpid_list->state), tpid_list->state);
                       buf_len += sprintf(b + buf_len, "\tType  : %s\n",
                                       dmx_filter_type_to_str((shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->filter_type));
                       buf_len += sprintf(b + buf_len, "\n");
                       tpid_list = tpid_list->next;
                   }

                   tpid_list = tschannel->tpid_list_sect;

                   while(tpid_list){
                       buf_len += sprintf(b + buf_len, "Tpid : %d\n", tpid_list->_tpid_id);
                       buf_len += sprintf(b + buf_len, "\tPID   : %d\n", tpid_list->_pid);
                       buf_len += sprintf(b + buf_len, "\tState : %s (%d)\n",
                                               dmx_filter_state_to_str(tpid_list->state), tpid_list->state);
                       buf_len += sprintf(b + buf_len, "\tType  : sectionfilter\n");
                       buf_len += sprintf(b + buf_len, "\n");
                       tpid_list = tpid_list->next;
                   }
               }
               else {
                      buf_len += sprintf(b+buf_len,"\t Invalid arguments passed to the component. (%s)\n",arglist);
                      buf_len += sprintf(b+buf_len,"\t Valid arguments: [help/tschannel_no]. \n");
               }
        }
    }
    else{

        while(dmx_grp_no < MAX_NUM_DEMUX_GROUPS){
            while(tschannel_no < shim_vdmx[dmx_grp_no].caps.numTransportStreamsMax){
                tschannel = (shim_vdmx[dmx_grp_no].ts_channel + tschannel_no);
                tpid_list = tschannel->tpid_list_es_clock;

                while(tpid_list){
                    buf_len += sprintf(b + buf_len, "Tpid : %d\n", tpid_list->_tpid_id);
                    buf_len += sprintf(b + buf_len, "\tTS ID : %d\n", tschannel_no);
                    buf_len += sprintf(b + buf_len, "\tPID   : %d\n", tpid_list->_pid);
                    buf_len += sprintf(b + buf_len, "\tState : %s (%d)\n",
                                            dmx_filter_state_to_str(tpid_list->state), tpid_list->state);
                    buf_len += sprintf(b + buf_len, "\tType  : %s\n",
                                    dmx_filter_type_to_str((shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->filter_type));
                    buf_len += sprintf(b + buf_len, "\n");
                    tpid_list = tpid_list->next;
                }

                tpid_list = tschannel->tpid_list_sect;

                while(tpid_list){
                    buf_len += sprintf(b + buf_len, "Tpid : %d\n", tpid_list->_tpid_id);
                    buf_len += sprintf(b + buf_len, "\tTS ID : %d\n", tschannel_no);
                    buf_len += sprintf(b + buf_len, "\tPID   : %d\n", tpid_list->_pid);
                    buf_len += sprintf(b + buf_len, "\tState : %s (%d)\n",
                                            dmx_filter_state_to_str(tpid_list->state), tpid_list->state);
                    buf_len += sprintf(b + buf_len, "\tType  : sectionfilter\n");
                    buf_len += sprintf(b + buf_len, "\n");
                    tpid_list = tpid_list->next;
                }
                tschannel_no++;
            }
            dmx_grp_no++;
        }
    }
    OSSemPost(race_sem);
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "");
    return;
}

void esfilter_proc_read(char *b,unsigned int buffer_size, char *arglist){
    int                         buf_len = 0, dmx_grp_no = 0;
    int                         tschannel_no = 0, escount = 0;
    SHIM_DMX_TSCHANNEL          *tschannel = NULL;
    OS_EVENT                    *race_sem, *ts_sem;
    UBYTE                       os_err;
    SHIM_DMX_TPID_FILTER_LIST   *tpid_list = NULL;
    SHIM_DMX_ESFILTER           *esfilter =NULL;
    int temp_n;

    ts_sem = shim_vdmx[dmx_grp_no].ts_sem;
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "");
    OSSemPend(ts_sem,
               0, &os_err);
    if(os_err != OS_NO_ERR){
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "Pending on the semaphore failed");
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "returning NOT_OK");
        return ;
    }

    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
               buf_len += sprintf(b+buf_len,"\t If arguments are not passed, this will return esfilters, TPID ID,mode and state of the esfilters \n\t on all the tschannels present \n");
               buf_len += sprintf(b+buf_len,"\t Following arguments are valid. [help/tschannel_no].\n");
               buf_len += sprintf(b+buf_len,"\t [tschannel_no] - Displays the ESFilter, TPID ID, Mode and State of the esfilters present under the \n\t passed tschannel_no \n");
        }
        else
        {      temp_n = atoi(arglist);
               if(temp_n < shim_vdmx[dmx_grp_no].caps.numTransportStreamsMax) {
               tschannel = (shim_vdmx[dmx_grp_no].ts_channel + tschannel_no);
               tpid_list = tschannel->tpid_list_es_clock;

               race_sem = tschannel->es_sem;
               OSSemPend(race_sem,
                          0, &os_err);
                  if(os_err != OS_NO_ERR){
                      DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR, "Pending on the semaphore failed");
                      DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "returning NOT_OK");
                      return ;
                  }
                  while(tpid_list){
                      if((shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->filter_type ==
                          SHIM_DMX_FILTER_TYPE_ES_FILTER){
                          esfilter = (shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->es_filter;
                          buf_len += sprintf(b + buf_len, "ESFilter : %d\n", escount);
                          buf_len += sprintf(b + buf_len, "\tTPID ID : %d\n", tpid_list->_tpid_id);
                          buf_len += sprintf(b + buf_len, "\tMode    : %s\n",
                              ((esfilter->consumer_type == SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER )|(esfilter->consumer_type == SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER))?(esfilter->consumer_type == SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER)?"Audio Decoder":"Video Decoder":"Buffered");
                              /*(esfilter->isDecoder_or_Pes?
                              (esfilter->dec.decoder_type?"Video Decoder":"Audio Decoder"):
                              "Buffered"));*/
                          buf_len += sprintf(b + buf_len, "\tState   : %s\n",
                              dmx_filter_state_to_str(esfilter->state));
                          buf_len += sprintf(b + buf_len, "\n");
                          escount++;
                      }
                      tpid_list = tpid_list->next;
                  }
               OSSemPost(race_sem);
               }
               else{
                      buf_len += sprintf(b+buf_len,"\t Invalid arguments passed to the component. (%s)\n",arglist);
                      buf_len += sprintf(b+buf_len,"\t Valid arguments: [help/tschannel_no]. \n");
               }
          }
    }
    else
    {
        while(dmx_grp_no < MAX_NUM_DEMUX_GROUPS){
            while(tschannel_no < shim_vdmx[dmx_grp_no].caps.numTransportStreamsMax){
                tschannel = (shim_vdmx[dmx_grp_no].ts_channel + tschannel_no);
                tpid_list = tschannel->tpid_list_es_clock;

                race_sem = tschannel->es_sem;
                OSSemPend(race_sem,
                           0, &os_err);
                if(os_err != OS_NO_ERR){
                    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR, "Pending on the semaphore failed");
                    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "returning NOT_OK");
                    return ;
                }

                while(tpid_list){
                    if((shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->filter_type ==
                        SHIM_DMX_FILTER_TYPE_ES_FILTER){
                        esfilter = (shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->es_filter; //abhiram
                        buf_len += sprintf(b + buf_len, "ESFilter : %d\n", escount);
                        buf_len += sprintf(b + buf_len, "\tTPID ID : %d\n", tpid_list->_tpid_id);
                        buf_len += sprintf(b + buf_len, "\tMode    : %s\n",
                            ((esfilter->consumer_type == SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER )|(esfilter->consumer_type == SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER))?(esfilter->consumer_type == SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER)?"Audio Decoder":"Video Decoder":"Buffered"); //abhiram
                            /*(esfilter->isDecoder_or_Pes?
                            (esfilter->dec.decoder_type?"Video Decoder":"Audio Decoder"):
                            "Buffered"));*/
                        buf_len += sprintf(b + buf_len, "\tState   : %s\n",
                            dmx_filter_state_to_str(esfilter->state));
                        buf_len += sprintf(b + buf_len, "\n");
                        escount++;
                    }
                    tpid_list = tpid_list->next;
                }
                OSSemPost(race_sem);
                tschannel_no++;
            }
            dmx_grp_no++;
        }
     }
    OSSemPost(ts_sem);
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "");
    return;
}

void clock_proc_read(char *b,unsigned int buffer_size, char *arglist){
    int                         buf_len = 0, dmx_grp_no = 0;
    int                         tschannel_no = 0;
    SHIM_DMX_TSCHANNEL          *tschannel = NULL;
    OS_EVENT                    *race_sem, *ts_sem;
    UBYTE                       os_err;
    SHIM_DMX_TPID_FILTER_LIST   *tpid_list = NULL;
    SHIM_DMX_CLOCK_FILTER       *clock_proc_read_clk;
    int temp_n;

    ts_sem = shim_vdmx[dmx_grp_no].ts_sem;
    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_NTRY, "");
    OSSemPend(ts_sem,
               0, &os_err);
    if(os_err != OS_NO_ERR){
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "Pending on the semaphore failed");
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_XIT, "returning NOT_OK");
        return ;
    }

    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
               buf_len += sprintf(b+buf_len,"\t If arguments are not passed, this will return Clockfilter id, TPID ID, Clocksync id, State of \n\t clockfilter under all the tschannels present  \n");
               buf_len += sprintf(b+buf_len,"\t Following arguments are valid. [help/tschannel_no].\n");
               buf_len += sprintf(b+buf_len,"\t [tschannel_no] - Displays the Clockfilter id, TPID ID, Clocksync id, State of clockfilter for the \n\t passed tschannel_no \n");
        }
        else
        {      temp_n = atoi(arglist);
               if(temp_n < shim_vdmx[dmx_grp_no].caps.numTransportStreamsMax) {
               tschannel = (shim_vdmx[dmx_grp_no].ts_channel + tschannel_no);
               tpid_list = tschannel->tpid_list_es_clock;

               race_sem = tschannel->es_sem;
               OSSemPend(race_sem,
                          0, &os_err);
                  if(os_err != OS_NO_ERR){
                      DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR, "Pending on the semaphore failed");
                      DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "returning NOT_OK");
                      return ;
                  }

                  while(tpid_list){
                      if((shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->filter_type ==
                          SHIM_DMX_FILTER_TYPE_CLOCK_FILTER){
                          clock_proc_read_clk= (shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->clock_filter;
                          buf_len += sprintf(b + buf_len, "ClockFilter : %d\n", clock_proc_read_clk->filter_id);
                          buf_len += sprintf(b + buf_len, "\tTPID ID : %d\n", tpid_list->_tpid_id);
                          buf_len += sprintf(b + buf_len, "\tSync ID : %d\n", clock_proc_read_clk->clock_sync_id);
                          buf_len += sprintf(b + buf_len, "\tState   : %s\n",
                              dmx_filter_state_to_str(clock_proc_read_clk->state));
                          buf_len += sprintf(b + buf_len, "\n");
                      }
                      tpid_list = tpid_list->next;
                  }
               OSSemPost(race_sem);
               }
               else {
                      buf_len += sprintf(b+buf_len,"\t Invalid arguments passed to the component. (%s)\n",arglist);
                      buf_len += sprintf(b+buf_len,"\t Valid arguments: [help/tschannel_no]. \n");
               }
         }
    }
    else
    {

        while(dmx_grp_no < MAX_NUM_DEMUX_GROUPS){
            while(tschannel_no < shim_vdmx[dmx_grp_no].caps.numTransportStreamsMax){
                tschannel = (shim_vdmx[dmx_grp_no].ts_channel + tschannel_no);
                tpid_list = tschannel->tpid_list_es_clock;

                race_sem = tschannel->es_sem;
                OSSemPend(race_sem,
                           0, &os_err);
                if(os_err != OS_NO_ERR){
                    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR, "Pending on the semaphore failed");
                    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "returning NOT_OK");
                    return ;
                }

                while(tpid_list){
                    if((shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->filter_type ==
                        SHIM_DMX_FILTER_TYPE_CLOCK_FILTER){
                        clock_proc_read_clk= (shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->clock_filter;
                        buf_len += sprintf(b + buf_len, "ClockFilter : %d\n", clock_proc_read_clk->filter_id);
                        buf_len += sprintf(b + buf_len, "\tTPID ID : %d\n", tpid_list->_tpid_id);
                        buf_len += sprintf(b + buf_len, "\tSync ID : %d\n", clock_proc_read_clk->clock_sync_id);
                        buf_len += sprintf(b + buf_len, "\tState   : %s\n",
                            dmx_filter_state_to_str(clock_proc_read_clk->state));
                        buf_len += sprintf(b + buf_len, "\n");
                    }
                    tpid_list = tpid_list->next;
                }
                OSSemPost(race_sem);
                tschannel_no++;
            }
            dmx_grp_no++;
        }
     }
     OSSemPost(ts_sem);
     DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "");
     return;
}

void section_proc_read(char *b,unsigned int buffer_size, char *arglist){
    int                         buf_len = 0, dmx_grp_no = 0;
    int                         tschannel_no = 0;
    SHIM_DMX_TSCHANNEL          *tschannel = NULL;
    OS_EVENT                    *race_sem, *ts_sem;
    UBYTE                       os_err;
    SHIM_DMX_TPID_FILTER_LIST   *tpid_list = NULL;
    SHIM_DMX_SECTION_FILTER_LIST *sect_list;
    int temp_n;

    ts_sem = shim_vdmx[dmx_grp_no].ts_sem;
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_NTRY, "");
    OSSemPend(ts_sem,
               0, &os_err);
    if(os_err != OS_NO_ERR){
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Pending on the semaphore failed");
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning NOT_OK");
        return ;
    }

    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
               buf_len += sprintf(b+buf_len,"\t If arguments are not passed, this will return SectionFilter id, TPID ID, Table ID, Subtable mask,\n\t Acq mask, version and State under all the tschannels present  \n");
               buf_len += sprintf(b+buf_len,"\t Following arguments are valid. [help/tschannel_no].\n");
               buf_len += sprintf(b+buf_len,"\t [tschannel_no] - Displays the SectionFilter id, TPID ID, Table ID, Subtable mask,Acq mask, version \n\t and State for the\n\t passed tschannel_no \n");
        }
        else
        {      temp_n = atoi(arglist);
               if(temp_n < shim_vdmx[dmx_grp_no].caps.numTransportStreamsMax) {
               tschannel = (shim_vdmx[dmx_grp_no].ts_channel + tschannel_no);
               tpid_list = tschannel->tpid_list_sect;

               race_sem = tschannel->sect_sem;
               OSSemPend(race_sem,
                          0, &os_err);
                  if(os_err != OS_NO_ERR){
                      DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Pending on the semaphore failed");
                      DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning NOT_OK");
                      return ;
                  }

                  while(tpid_list){
                      sect_list = (shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->sect_filter;
                      while(sect_list){
                          buf_len += sprintf(b + buf_len, "SectionFilter : %d\n", sect_list->list_id);
                          buf_len += sprintf(b + buf_len, "\tTPID ID       : %d\n", tpid_list->_tpid_id);
                          buf_len += sprintf(b + buf_len, "\tTable ID      : %d\n", sect_list->sect_filter->table_id);
                          buf_len += sprintf(b + buf_len, "\tSubtable mask : %d\n", sect_list->sect_filter->sub_table_id_mask);
                          buf_len += sprintf(b + buf_len, "\tAcq mask      : %d\n", sect_list->sect_filter->acquisition_mask);
                          buf_len += sprintf(b + buf_len, "\tversion       : %d\n", sect_list->sect_filter->version);
                          buf_len += sprintf(b + buf_len, "\tState         : %s\n",
                              dmx_filter_state_to_str(sect_list->sect_filter->state));
                          buf_len += sprintf(b + buf_len, "\n");
                          sect_list = sect_list->next;
                      }
                      tpid_list = tpid_list->next;
                  }
               OSSemPost(race_sem);
               }
               else {
                      buf_len += sprintf(b+buf_len,"\t Invalid arguments passed to the component. (%s)\n",arglist);
                      buf_len += sprintf(b+buf_len,"\t Valid arguments: [help/tschannel_no]. \n");
               }
          }
    }
    else
    {
        while(dmx_grp_no < MAX_NUM_DEMUX_GROUPS){
            while(tschannel_no < shim_vdmx[dmx_grp_no].caps.numTransportStreamsMax){
                tschannel = (shim_vdmx[dmx_grp_no].ts_channel + tschannel_no);
                tpid_list = tschannel->tpid_list_sect;

                race_sem = tschannel->sect_sem;
                OSSemPend(race_sem,
                           0, &os_err);
                if(os_err != OS_NO_ERR){
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Pending on the semaphore failed");
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning NOT_OK");
                    return ;
                }

                while(tpid_list){
                    sect_list = (shim_vdmx[dmx_grp_no].tpid_data + tpid_list->_tpid_id)->sect_filter;
                    while(sect_list){
                        buf_len += sprintf(b + buf_len, "SectionFilter : %d\n", sect_list->list_id);
                        buf_len += sprintf(b + buf_len, "\tTPID ID       : %d\n", tpid_list->_tpid_id);
                        buf_len += sprintf(b + buf_len, "\tTable ID      : %d\n", sect_list->sect_filter->table_id);
                        buf_len += sprintf(b + buf_len, "\tSubtable mask : %d\n", sect_list->sect_filter->sub_table_id_mask);
                        buf_len += sprintf(b + buf_len, "\tAcq mask      : %d\n", sect_list->sect_filter->acquisition_mask);
                        buf_len += sprintf(b + buf_len, "\tversion       : %d\n", sect_list->sect_filter->version);
                        buf_len += sprintf(b + buf_len, "\tState         : %s\n",
                            dmx_filter_state_to_str(sect_list->sect_filter->state));
                        buf_len += sprintf(b + buf_len, "\n");
                        sect_list = sect_list->next;
                    }
                    tpid_list = tpid_list->next;
                }
                OSSemPost(race_sem);
                tschannel_no++;
            }
            dmx_grp_no++;
        }
    }
    OSSemPost(ts_sem);
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "");
    return;
}

int dmx_proc_entry_init(void){
    /*proc debug for tschannel, tpid, esfilter, clockfilter, sectionfilter*/
    int rval = 0;
    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY, "");
    {
        PROC_REGISTRY p = {"tschannel", tschannel_proc_read,DEFAULT_PROC_BUFFER};
        rval |= proc_register_hndlr(&p);
    }
    {
        PROC_REGISTRY p = {"tpid", tpid_proc_read,DEFAULT_PROC_BUFFER};
        rval |= proc_register_hndlr(&p);
    }
    {
        PROC_REGISTRY p = {"es", esfilter_proc_read,DEFAULT_PROC_BUFFER};
        rval |= proc_register_hndlr(&p);
    }
    {
        PROC_REGISTRY p = {"clock", clock_proc_read,DEFAULT_PROC_BUFFER};
        rval |= proc_register_hndlr(&p);
    }
    {
        PROC_REGISTRY p = {"section", section_proc_read,DEFAULT_PROC_BUFFER};
        rval |= proc_register_hndlr(&p);
    }
    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "returning rval = %d", rval);
    return rval;
}

HDI_STATUS dmx_tpid_set_pid(SHIM_DMX_TPID_FILTER *tpidfilter, int pid)
{
    int retval=OK, rv;
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_NTRY, "pid %d", pid);
    //if(tpidfilter->_pid != pid)
    {
       rv = DEMUX_TPID_IOCTL(tpidfilter->fd, DEMUX_TPIDFILTER_SET_TPID, &pid);
       if(rv == -1){
           DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "IOCTL DEMUX_TPIDFILTER_SET_TPID failed err = %d", errno);
           DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning NOT_OK");
           retval = SHIM_DMX_NOT_OK;
       }
       else
       {
         tpidfilter->state       = SHIM_DMX_FILTER_CONFIGURED;
         tpidfilter->_pid        = pid;
         DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "TPID filter move to configured state");
       }
    }
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning %d", retval);
    return retval;
}
HDI_STATUS dmx_tpid_open_and_attach_tschannel(int dmx_group_no, int tschannel_no, SHIM_DMX_TPID_FILTER *tpidfilter)
{
    char     tpid_filter_path[NDS_MAX_DEV_LENGTH];
    int      retval;
    uint8_t u8tschannel_no;

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_NTRY, "demuxgroup %d, tschannelno %d", dmx_group_no, tschannel_no);
    sprintf(tpid_filter_path, "%s%d%s%d", DEMUX_DEVICE_NAME, dmx_group_no, TPID_FILTER, tpidfilter->_tpid_id);
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "Opening a TPID device at %s", tpid_filter_path);
    /*Open and attach a tpid filter*/
    //open the tpid filter

    tpidfilter->fd = DEMUX_TPID_OPEN(tpid_filter_path, O_RDWR);
    if ( tpidfilter->fd < 0 )
    {
       DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "TPID filter open failed and errno :%d",errno);
       DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning NOT_OK");
       tpidfilter->b_is_used = FALSE;
       return NOT_OK;
    }

    u8tschannel_no =  (uint8_t)tschannel_no;
    tpidfilter->state = SHIM_DMX_FILTER_OPENED;
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "TPID filter ID:%d moved to opened state and fd is :%d",tpidfilter->_tpid_id,tpidfilter->fd);

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "Attaching the TPID filter to tschannel no %d", tschannel_no);
    //attach the tpid to tschannel
    retval = DEMUX_TPID_IOCTL(tpidfilter->fd, DEMUX_ATTACH_TSCHANNEL, &u8tschannel_no);
    if(retval == -1){
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "IOCTL DEMUX_ATTACH_TSCHANNEL failed err = %d", errno);

        if ( (retval = dmx_tpid_close(tpidfilter)) != OK  )
        {
           DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "TPID close failed");
        }

        DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }
    tpidfilter->tschannel_id = tschannel_no;
    tpidfilter->state = SHIM_DMX_FILTER_ATTACHED;
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "TPID filter move to attached state");

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning %d", retval);
    return retval;
}

HDI_STATUS dmx_tpid_add_to_section_filter_list(SHIM_DMX_SECTION_FILTER *filter, SHIM_DMX_TPID_FILTER *tpidfilter, int *acq_tag)
{
   SHIM_DMX_SECTION_FILTER_LIST *new_section_node, *section_node;
   int list_id=0;
   uint8_t tpid_id;

   DEMUX_DBG(FEATURE_DMX_TPID,DMX_NTRY,"tpid_id %d", tpidfilter->_tpid_id);

   new_section_node = DMX_CALLOC(1, sizeof(SHIM_DMX_SECTION_FILTER_LIST));
   if (NULL == new_section_node)
   {
       DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Failed to allocate memory of size %d bytes ",sizeof(SHIM_DMX_SECTION_FILTER_LIST));
       return NOT_OK;
   }
   new_section_node->prev=new_section_node->next=NULL;
   new_section_node->sect_filter=filter;

   tpid_id = tpidfilter->_tpid_id;
     list_id = new_section_node->list_id = filter->section_filter_id;

   if(tpidfilter->sect_filter == NULL)
   {
      tpidfilter->sect_filter=new_section_node;
      DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "This is the first node in section list of this tpid");
   }
   else
   {
      //go to the first node which is missing in the list
      /*find the better insertion later */
      for(section_node=tpidfilter->sect_filter;section_node->next != NULL;section_node=section_node->next)
      {
       /*
        if(section_node->list_id != section_node->next->list_id-1)
        {
            break;
        }
        */
      }

      new_section_node->prev=section_node;
      new_section_node->next=section_node->next;
      section_node->next=new_section_node;
   }

    if(acq_tag != NULL)
    {
      *acq_tag = tpid_id | list_id<<8;
      DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG,"pid:0x%x tpid_id: %d section_id: %d acq_tag: %d", tpidfilter->_pid, tpidfilter->_tpid_id, new_section_node->list_id,*((int *)acq_tag));
    }
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "acquistion_tag %d tpid_id %d, list_id %d", *((int *)acq_tag), tpidfilter->_tpid_id, new_section_node->list_id);
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT,"returning OK");

    //printf("In ADD--> acquistion_tag %d tpid_id %d, list_id %d\n", *((int *)acq_tag), tpidfilter->_tpid_id, new_section_node->list_id);

   return OK;
}

HDI_STATUS dmx_tpid_attach_filter(SHIM_DMX_TPID_FILTER *tpidfilter, SHIM_DMX_FILTER_TYPE filter_type, void *filter, int *acquisition_tag)
{
   int retval=OK;

   DEMUX_DBG(FEATURE_DMX_TPID,DMX_NTRY,"filter_type %d, tpid_id %d", filter_type, tpidfilter->_tpid_id);

   switch(filter_type)
   {
     case SHIM_DMX_FILTER_TYPE_SECTION_FILTER:
         {
            retval=dmx_section_filter_attach_tpid(filter, tpidfilter->_tpid_id);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_section_filter_attach_tpid() FAILED");
            }
  		 else
  		 {
            retval=dmx_tpid_add_to_section_filter_list(filter, tpidfilter, acquisition_tag);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_add_to_section_filter_list() FAILED");
            }
          }
          }
          break;

     case SHIM_DMX_FILTER_TYPE_CLOCK_FILTER:
         {
            retval=dmx_clock_filter_attach_tpid(filter, tpidfilter->_tpid_id);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_section_filter_attach_tpid() FAILED");
            }
            else
            {
                tpidfilter->clock_filter = filter;
            }

			DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_MSG,"DEVICE_CHAIN filter_type[CLOCK] %d, tpid_id %d tschannel_id[%d] pid[%d]\n",
				filter_type, tpidfilter->_tpid_id, tpidfilter->tschannel_id, tpidfilter->_pid);
         }
         break;

      case SHIM_DMX_FILTER_TYPE_ES_FILTER:
         {

            retval=dmx_es_filter_attach_tpid(filter, tpidfilter->_tpid_id);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_es_filter_attach_tpid() FAILED");
            }
            else
            {
                tpidfilter->es_filter = filter;
            }

		 DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG,"DEVICE_CHAIN filter_type[ES] %d, tpid_id %d tschannel_id[%d] pid[%d]\n",
			 filter_type, tpidfilter->_tpid_id, tpidfilter->tschannel_id, tpidfilter->_pid);

         }
         break;
       default:
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "INVALID filter_type %d", filter_type);
		 retval = NOT_OK;
   }

   if(retval == OK)
   {
      tpidfilter->filter_type |= filter_type;
   }
   DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT,"retval %d", retval);
   return retval;
}


HDI_STATUS dmx_tpid_get_sectionfilter(SHIM_DMX_TPID_FILTER *tpidfilter, int list_id, SHIM_DMX_SECTION_FILTER **section_filter)
{
   SHIM_DMX_SECTION_FILTER_LIST *sect_list;
   int retval;

   DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_NTRY, "list_id %d", list_id);

   for(sect_list=tpidfilter->sect_filter; (sect_list != NULL) && (sect_list->list_id != list_id); sect_list=sect_list->next);
   if(sect_list == NULL)
   {
      DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "NO SECTIONFILTER found ERROR");
      return NOT_OK;
   }
   if(sect_list->list_id == list_id)
   {
      *section_filter = sect_list->sect_filter;
      retval = OK;
   }
   else
   {
      DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR,"sect_list->list_id[%d] list_id[%d] not matched",sect_list->list_id, list_id);

      retval = NOT_OK;
   }
   DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_XIT, "retval %d", retval);
   return retval;
}
HDI_STATUS dmx_tpid_get_clockfilter(SHIM_DMX_TPID_FILTER *tpidfilter, SHIM_DMX_CLOCK_FILTER **clockfilter)
{
   int retval = OK;
    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_NTRY, "");
   if(tpidfilter)
   {
      *clockfilter = tpidfilter->clock_filter;
   }
   else
   {
      retval = NOT_OK;
   }
    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_XIT, "");
   return retval;
}
HDI_STATUS dmx_tpid_remove_section_from_list(SHIM_DMX_TPID_FILTER *tpidfilter, int list_id)
{
   SHIM_DMX_SECTION_FILTER_LIST *sect_list;

   DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_NTRY," list id %d",list_id);

   for(sect_list=tpidfilter->sect_filter; (sect_list != NULL) && (sect_list->list_id != list_id); sect_list=sect_list->next);
   if(sect_list == NULL)
   {
      //this should not happen.. check why this error when comes
      DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR," ERROR in logic.. FIX it");
      return NOT_OK;
   }

   if(sect_list->prev == NULL)
   {
     //this is the first and last section node
     if(sect_list->next == NULL)
     {
         tpidfilter->sect_filter = NULL;
         DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_MSG, "NO Other section filters attached to the tpid");
     }
     else
     {
         tpidfilter->sect_filter=sect_list->next;
         sect_list->next->prev=NULL;
     }
   }
   else
   {
      if(sect_list->next == NULL)
      {
         sect_list->prev->next=NULL;
      }
      else
      {
         sect_list->prev->next=sect_list->next;
         sect_list->next->prev=sect_list->prev;
      }
   }

   DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG,"section_id :%d", sect_list->list_id);

   free(sect_list);

   DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_XIT, "returning OK");
   return OK;

}

HDI_STATUS dmx_tpid_resource_deallocate(int dmx_group_no, int tschannel_no,
                    SHIM_DMX_FILTER_TYPE filter_type,
                    SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type,
                    int tag)
{
    uint8_t                      tpid_id = 0;
    int sect_id, retval,filter_status;
    SHIM_DMX_TSCHANNEL         *tschannel;
    SHIM_DMX_TPID_FILTER        *tpidfilter=NULL;
    SHIM_DMX_SECTION_FILTER  *sect_filter=NULL;
    SHIM_DMX_ESFILTER              *es_filter=NULL;
    SHIM_DMX_CLOCK_FILTER      *clock_filter=NULL;
    OS_EVENT                  *tpid_sem, *filter_sem;
    UBYTE                     os_err;
    int                       close_tpid=0;
    SHIM_DMX_FILTER_CONSUMER_TYPE cons_types;
	uint8_t temp_bank_id = 0;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, "dmx_group_no %d  tschannel_no %d filter_type %d acquisition_tag %d",dmx_group_no, tschannel_no,filter_type, tag);

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,&tschannel);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        return NOT_OK;
    }

     retval = dmx_tschannel_get_sem(tschannel, filter_type, &filter_sem);
     if(retval != OK)
    {
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_sem() FAILED");
      return NOT_OK;
    }
     retval = dmx_tschannel_check_filters_availability(tschannel, filter_type, &filter_status);
      if(retval != OK)
      {
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"dmx_tschannel_check_filters_availability() failed");
         return NOT_OK;
      }
      if(0 == filter_status)
      {
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "Section might have already freed in HDIDemuxUnrouteXt tag %d, filter_type %d, filter_cons_type %d", tag, filter_type, filter_cons_type);
         return NO_ACQUISITION;
      }
    OSSemPend(filter_sem, 0, &os_err);
   switch(filter_type)
   {
    case SHIM_DMX_FILTER_TYPE_SECTION_FILTER:

            tpid_id = tag & 0xff;
            sect_id = (tag & 0xff00)>>8;
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "acquistiontag %d tpid_id %d sect_id %d", tag, tpid_id, sect_id);
            //printf("REMOVE --> acquistiontag %d tpid_id %d sect_id %d", tag, tpid_id, sect_id);
            tpidfilter = (shim_vdmx[dmx_group_no].tpid_data + tpid_id);
            //try to merge these two functions into one
            retval = dmx_tpid_get_sectionfilter(tpidfilter, sect_id,&sect_filter);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "dmx_tpid_get_sectionfilter FAILED .. retuning NOT_OK");
               OSSemPost(filter_sem);
               return NOT_OK;
            }

            DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG,"filter pid:0x%x filter-tpid_id: %d tpid_id: %d section_id: %d acq_tag: %d",
            tpidfilter->_pid, tpidfilter->_tpid_id,tpid_id, sect_id,tag );

            retval = dmx_tpid_remove_section_from_list(tpidfilter, sect_id);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "dmx_tpid_remove_from_section_filter_list FAILED");
               OSSemPost(filter_sem);
               return NOT_OK;
            }

            if(tpidfilter->sect_filter == NULL)
            {
               close_tpid=1;
            }
            if(shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE)
            {
                temp_bank_id = sect_filter->bank_id;

            }
            retval = dmx_section_filter_close(sect_filter);
             if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "dmx_section_filter_close FAILED");
               OSSemPost(filter_sem);
               return NOT_OK;
            }
			else
			{
               if(shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE)
               {
			       shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_section_filters_inuse--;
               }
			}

            break;
    case SHIM_DMX_FILTER_TYPE_ES_FILTER:
		DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG,"DEVICE_CHAIN [ES]: dmx_group_no %d	tschannel_no %d filter_type %d \n",
			dmx_group_no, tschannel_no,filter_type);

            tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
            retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, filter_cons_type,
                                                               tag, &tpidfilter);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "dmx_tschannel_get_tpid_of_esfilter FAILED .. retuning NOT_OK");
                OSSemPost(filter_sem);
                return NOT_OK;
            }
            if(tpidfilter)
            {
               es_filter = tpidfilter->es_filter;

               retval = dmx_es_filter_get_consumers(es_filter, &cons_types);
                if(retval != OK)
               {
                  DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "dmx_es_filter_get_consumers FAILED");
                  OSSemPost(filter_sem);
                  return NOT_OK;
               }


                retval = dmx_es_filter_close(es_filter, filter_cons_type);
                if(retval != OK)
                {
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "dmx_es_filter_close FAILED");
                    OSSemPost(filter_sem);
                    return NOT_OK;
                }
                cons_types -= filter_cons_type;
                if(cons_types ==SHIM_DMX_FILTER_CONSUMER_NONE)
                {
                tpidfilter->es_filter = NULL;
                tpidfilter->filter_type -= SHIM_DMX_FILTER_TYPE_ES_FILTER;

                    if(tpidfilter->filter_type == 0)
                    {
                    close_tpid = 1;
                    tpid_id = tpidfilter->_tpid_id;
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "Marked TPID for close");
                    }
                    else
                    {
                      DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "TPID filter already used Filter Type:%d",tpidfilter->filter_type);
                    }
                }
                else
                {
                   DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "Cannot Close TPID customers still available Cons type:%d",cons_types);
                }

            }

            break;
     case SHIM_DMX_FILTER_TYPE_CLOCK_FILTER:

			DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_MSG,"DEVICE_CHAIN [CLOCK]: dmx_group_no %d tschannel_no %d filter_type %d \n",
				dmx_group_no, tschannel_no,filter_type);

            tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
            retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, filter_cons_type, -1, &tpidfilter);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "dmx_tschannel_get_tpid_of_esfilter FAILED .. retuning NOT_OK");

               OSSemPost(filter_sem);
               return NOT_OK;
            }
            if(tpidfilter)
            {
               clock_filter = tpidfilter->clock_filter;
               tpidfilter->clock_filter = NULL;
               tpidfilter->filter_type -= SHIM_DMX_FILTER_TYPE_CLOCK_FILTER;
               //tpidfilter->filter_type = 0;
               if(tpidfilter->filter_type == 0)
               {
                  close_tpid = 1;
                  tpid_id = tpidfilter->_tpid_id;
               }
		 DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_MSG,"DEVICE_CHAIN [CLOCK]: clock_filter %d \n",clock_filter->filter_id);
               retval = dmx_clock_filter_close(clock_filter);

                if(retval != OK)
               {
                  DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "dmx_clock_filter_close FAILED");

                  OSSemPost(filter_sem);
                  return NOT_OK;
               }

            }

            break;
           default:
              DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "INVALID filter type %d", filter_type);
   }


   if(close_tpid)
   {
      tpid_sem = shim_vdmx[dmx_group_no].tpid_sem;
      OSSemPend(tpid_sem, 0, &os_err);

      retval = dmx_tschannel_remove_tpid(tschannel, tpid_id, filter_type);
      if(retval != OK)
      {
         DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "dmx_tschannel_remove_tpid FAILED");
      }
     /*  close this tpid */
     retval = dmx_tpid_close(tpidfilter);
      if(retval != OK)
      {
         DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "dmx_tpid_close FAILED");
      }

     OSSemPost(tpid_sem);
   }
   OSSemPost(filter_sem);
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "retval %d", retval);
   return retval;
}

HDI_STATUS dmx_tpid_open_to_configure_and_attach_filter(int dmx_group_no, int tschannel_no, int pid, SHIM_DMX_FILTER_TYPE filter_type, void *filter, int *acquisition_tag,XCONNECTION   xconnection)
{
    int                  retval, new_tpid=0,xconn = 0;
    SHIM_DMX_TSCHANNEL  *tschannel=NULL;
    SHIM_DMX_TPID_FILTER *tpidfilter=NULL;
    OS_EVENT             *filter_sem = NULL, *tpid_sem=NULL;
    UBYTE                 os_err;
#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK)
  PRODUCER_DEV_TYPE  t_prod_dev_type;
  PRODUCER_DEV_SUB_TYPE t_prod_sub_type = PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_NTRY, "dmx_group_no          = %d, tschannel_no %d",dmx_group_no, tschannel_no);
    do
    {
    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);

    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        retval=NOT_OK;
        break;
    }

    if(xconnection == 0 )
    {
         retval=dmx_tschannel_get_xconn(tschannel,&xconn);
         if(retval != OK)
         {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_xconn() FAILED");
            retval=NOT_OK;
            break;
         }
    }
    else
    {
	DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, " Demx Sharing -> Using the xconnection passed by CORE ");
	xconn = xconnection;
    }

    if(filter_type == SHIM_DMX_FILTER_TYPE_SECTION_FILTER)
    {
            retval=dmx_section_filter_set_xconnection((SHIM_DMX_SECTION_FILTER *)filter, xconn);
         if(retval != OK)
         {
           DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_section_filter_set_xconnection() FAILED");
           retval=NOT_OK;
           break;
         }
    }
    else if (filter_type == SHIM_DMX_FILTER_TYPE_ES_FILTER)
    {
        SHIM_DMX_ESFILTER *es_filter = ((SHIM_DMX_ESFILTER*)filter);
        if (es_filter->mw_info != NULL)
        {
            es_filter->mw_info->xconnection = xconn;
        }

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to set the owning xconnection for the esfilter */
        dmx_es_filter_set_owning_xcon(es_filter, xconn);
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

    }

    retval = dmx_tschannel_get_sem(tschannel, filter_type, &filter_sem);
     if(retval != OK)
    {
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_sem() FAILED");
      retval=NOT_OK;
      break;
    }
    OSSemPend(filter_sem, 0, &os_err);

    /* pass pointer to the beginning of tpid list in the demux group as arg to the below function */
    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;

    retval = dmx_tschannel_find_tpid(tschannel, filter_type, pid, &tpidfilter);
    /*siva: If tpid is set for the first time than above api will obviosly return error*/
    if(retval != OK)
    {
      DEMUX_DBG(FEATURE_DMX_TPID, DMX_MSG, "Warning dmx_tpid_find_tpid_in_tschannel() Failed May be first time pid set");
      retval = OK;
    }

    if(tpidfilter == NULL)
    {
         tpid_sem = shim_vdmx[dmx_group_no].tpid_sem; //use this directly instead using another variable

          OSSemPend(tpid_sem, 0, &os_err); //try to move this inside macro
          DMX_TPID_FIND_FREE_TPID_FILTER(dmx_group_no, tpidfilter);
          OSSemPost(tpid_sem);
          if(!tpidfilter)
          {
              DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "tpid filter is not vaild");
              DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning NOT_OK");
              //post semaphores here.. but move this return to bottom
              OSSemPost(filter_sem);
              retval=NOT_OK;
              break;
          }  //use else here
         retval = dmx_tpid_open_and_attach_tschannel(dmx_group_no,tschannel_no,tpidfilter);
         if(retval != OK)
         {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_open_to_configure_filter() FAILED");
            OSSemPost(filter_sem);
            retval=NOT_OK;
            break;
         }

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
	 retval = COREGetProducerDevInfo(
	 				xconn,
	 				&t_prod_dev_type,
	 				&t_prod_sub_type );

    if ( retval != OK )
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "xconnection:%d COREGetProducerDevInfo failed retval:%d", xconn,retval);
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "ProducerDevInfo t_prod_dev_type:%d t_prod_sub_type:%d",t_prod_dev_type,t_prod_sub_type);
    }
#endif /* #ifdef SHIM_IP_HTTP_NONTS_PLAYBACK*/

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
	if (t_prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
        && t_prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
		&& t_prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
       {

         retval = dmx_tpid_set_pid(tpidfilter, pid);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_set_pid() FAILED");
            if ((retval =  dmx_tpid_close(tpidfilter) ) != OK )
            {
               DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_close() FAILED");
            }
            OSSemPost(filter_sem);
            retval=NOT_OK;
            break;
        }
       }
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
	else
	{
         tpidfilter->state       = SHIM_DMX_FILTER_CONFIGURED;
         tpidfilter->_pid        = pid;
         DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "TPID filter move to configured state");

	}
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
         new_tpid=1;
    }

    retval = dmx_tpid_attach_filter(tpidfilter, filter_type, filter, acquisition_tag);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_attach_filter() FAILED");
        if ((retval =  dmx_tpid_close(tpidfilter) ) != OK )
        {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_close() FAILED");
        }

        OSSemPost(filter_sem);
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning NOT_OK");
        return NOT_OK;
    }

    if(new_tpid)
    {
         retval = dmx_tschannel_add_tpid_to_list(tschannel, filter_type, tpidfilter->_tpid_id, tpidfilter->_pid, tpidfilter->state);
         if(retval != OK)
         {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_add_to_tschannel_list() FAILED");
            OSSemPost(filter_sem);
            return NOT_OK;
         }
    }

    OSSemPost(filter_sem);
    }while(0);

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT,"returning retval %d",retval);
    return retval;

}

HDI_STATUS dmx_tpid_match_consumer_filter(SHIM_DMX_TPID_FILTER *tpidfilter, SHIM_DMX_FILTER_CONSUMER_TYPE cons_type, int pes_data_filter_id, int *found)
{
  int retval = OK;
  SHIM_DMX_FILTER_TYPE filter_type = SHIM_DMX_FILTER_TYPE_NONE;
 DEMUX_DBG(FEATURE_DMX_TPID, DMX_NTRY, "consumer type %d", cons_type);
  switch(cons_type)
  {
   case SHIM_DMX_FILTER_CONSUMER_CLOCK:
          filter_type = SHIM_DMX_FILTER_TYPE_CLOCK_FILTER;
          break;
   case SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER:
   case SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER:
   case SHIM_DMX_FILTER_CONSUMER_MW_SHIM:
   case SHIM_DMX_FILTER_CONSUMER_MW_CORE:
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to retreive matched consumer filter */
   case SHIM_DMX_FILTER_CONSUMER_MW_CDI_CLIENT:
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
          filter_type = SHIM_DMX_FILTER_TYPE_ES_FILTER;
           break;
   default:
           DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "Invalid consumer type %d", cons_type);
  }
  if(tpidfilter)
  {
      if(filter_type & tpidfilter->filter_type)
      {
         if(filter_type == SHIM_DMX_FILTER_TYPE_CLOCK_FILTER)
         {
            *found = 1;
         }
         else
         {
            retval = dmx_es_filter_match_filter(tpidfilter->es_filter, cons_type, pes_data_filter_id, found);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_match_filter() FAILED");
            }
         }
      }
      else
      {
         *found = 0;
      }
  }
  else
  {
      retval = NOT_OK;
  }
   DEMUX_DBG(FEATURE_DMX_TPID, DMX_XIT, "returning retval=%d",retval);
  return retval;
}

HDI_STATUS dmx_tpid_get_opened_es_filter(SHIM_DMX_TPID_FILTER *tpidfilter, SHIM_DMX_ESFILTER **es_filter)
{
   int retval = OK;
 DEMUX_DBG(FEATURE_DMX_TPID, DMX_NTRY, "");
   if(!tpidfilter)
   {
      retval = NOT_OK;
   }
   else
   {
     *es_filter = tpidfilter->es_filter;
   }
 DEMUX_DBG(FEATURE_DMX_TPID, DMX_XIT, "returning retval=%d",retval);
   return retval;
}
HDI_STATUS dmx_tpid_get_pid(SHIM_DMX_TPID_FILTER *tpidfilter, int *tpid_pid)
{
   int retval = OK;
    DEMUX_DBG(FEATURE_DMX_TPID, DMX_NTRY, "");
   if(!tpidfilter)
   {
      retval = NOT_OK;
   }
   else
   {
      *tpid_pid = tpidfilter->_pid;
   }
 DEMUX_DBG(FEATURE_DMX_TPID, DMX_XIT, "");
   return retval;
}
HDI_STATUS dmx_tpid_close(SHIM_DMX_TPID_FILTER *tpidfilter)
{
   int retval = OK;
    DEMUX_DBG(FEATURE_DMX_TPID, DMX_NTRY, "");
   if(!tpidfilter)
   {
      retval = NOT_OK;
   }
   else
   {
      if(tpidfilter->clock_filter)
      {
      DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_MSG,"DEVICE_CHAIN [CLOCK]: dmx_clock_filter_close clock_filter %d \n",tpidfilter->clock_filter->filter_id);
         retval = dmx_clock_filter_close(tpidfilter->clock_filter);
          if(retval != OK)
         {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "dmx_clock_filter_close FAILED");
         }
      }
      if(tpidfilter->es_filter)
      {
         retval = dmx_es_filter_close(tpidfilter->es_filter, -1);
         if(retval != OK)
         {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "dmx_es_filter_close FAILED");
         }
      }
      if(tpidfilter->sect_filter)
      {
         DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "TPID close went WRONG.. FIX IT ");
      }
      if(tpidfilter->fd != -1)
      {
       if(DMX_CLOSE(tpidfilter->fd) <0)
       {
         DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "failed to close TPID filter ID:%d and fd is :%d errno:%d",tpidfilter->_tpid_id,tpidfilter->fd, errno);
       }
       else
       {
       DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "TPID filter ID:%d is closed and fd is :%d",tpidfilter->_tpid_id,tpidfilter->fd);
       }
      }
      memset((void *)tpidfilter, 0, sizeof(SHIM_DMX_TPID_FILTER));
      tpidfilter->fd = -1;
    }
    DEMUX_DBG(FEATURE_DMX_TPID, DMX_XIT, "returning retval=%d",retval);
    return retval;
}

HDI_STATUS dmx_tpid_open_and_configure_tpidfilter(int dmx_group_no, int tschannel_no, int pid, SHIM_DMX_FILTER_TYPE filter_type)
{
    int                  retval = 0;
    int                  new_tpid=0;
    SHIM_DMX_TSCHANNEL  *tschannel=NULL;
    SHIM_DMX_TPID_FILTER *tpidfilter=NULL;
    OS_EVENT             *filter_sem = NULL, *tpid_sem=NULL;
    UBYTE                 os_err;

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_NTRY, "dmx_group_no = %d, tschannel_no %d",dmx_group_no, tschannel_no);
    do
    {
    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);

    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        retval=NOT_OK;
        break;
    }

    retval = dmx_tschannel_get_sem(tschannel, filter_type, &filter_sem);
     if(retval != OK)
    {
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_sem() FAILED");
      retval=NOT_OK;
      break;
    }
    OSSemPend(filter_sem, 0, &os_err);

    /* pass pointer to the beginning of tpid list in the demux group as arg to the below function */
    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;

    retval = dmx_tschannel_find_tpid(tschannel, filter_type, pid, &tpidfilter);
    /*siva: If tpid is set for the first time than above api will obviosly return error*/
    if(retval != OK)
    {
      DEMUX_DBG(FEATURE_DMX_TPID, DMX_MSG, "Warning dmx_tpid_find_tpid_in_tschannel() Failed May be first time pid set");
      retval = OK;
    }

    if(tpidfilter == NULL)
    {
         tpid_sem = shim_vdmx[dmx_group_no].tpid_sem; //use this directly instead using another variable

          OSSemPend(tpid_sem, 0, &os_err); //try to move this inside macro
          DMX_TPID_FIND_FREE_TPID_FILTER(dmx_group_no, tpidfilter);
          OSSemPost(tpid_sem);
          if(!tpidfilter)
          {
              DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "tpid filter is not vaild");
              DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning NOT_OK");
              //post semaphores here.. but move this return to bottom
              OSSemPost(filter_sem);
              retval=NOT_OK;
              break;
          }
         retval = dmx_tpid_open_and_attach_tschannel(dmx_group_no,tschannel_no,tpidfilter);
         if(retval != OK)
         {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_open_to_configure_filter() FAILED");
            OSSemPost(filter_sem);
            retval=NOT_OK;
            break;
         }

         retval = dmx_tpid_set_pid(tpidfilter, pid);
         if(retval != OK)
         {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_set_pid() FAILED");
            if ((retval =  dmx_tpid_close(tpidfilter) ) != OK )
            {
               DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_close() FAILED");
            }
            OSSemPost(filter_sem);
            retval=NOT_OK;
            break;
         }
         new_tpid=1;
    }

    if (new_tpid)
    {
         retval = dmx_tschannel_add_tpid_to_list(tschannel, filter_type, tpidfilter->_tpid_id, tpidfilter->_pid, tpidfilter->state);
         if(retval != OK)
         {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_add_to_tschannel_list() FAILED");
            OSSemPost(filter_sem);
            return NOT_OK;
         }
    }

    OSSemPost(filter_sem);
    }while(0);

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT,"returning retval %d",retval);
    return retval;
}

