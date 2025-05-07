/************************************************************************
*Copyright (c) 2010    : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : core_droid
*  File Name           : testsuite.c
*  Author              : Daniel Rex
*  Originated          : 23/06/2010
*
*  Description         : Gets the test case id and calls the
*                        corresponding testcase suite.
*
**************************************************************************/

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "tv_core.h"
#include "xt_t048.h"
#include "xtvtypes.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "droidapi.h"
#include "apisvm.h"

/* Intermodule includes */
#include "coredbg.h"
#include "suite_ffs.h"
#include "suite_AspectRatio.h"
/* #include "suite_nvram.h" */  /*will be uncommented in future when the
                                 *NVRAM recfactoring is done*/

#ifdef ENABLE_CORE_DROID_SUBTITLE
#include "suite_subtitle.h"
#endif

#ifdef ENABLE_CORE_DROID_PARAMBAG
#include "suite_parambag.h"
#endif /* ENABLE_CORE_DROID_PARAMBAG */

#ifdef ENABLE_CORE_DROID_IP_HTTP_TS_PLAYBACK
#include "suite_player.h"
#endif /* ENABLE_CORE_DROID_IP_HTTP_TS_PLAYBACK */

#if (defined(ENABLE_CORE_DROID_IP_PDL) || defined(ENABLE_CORE_DROID_IP_HTTP_TS_PLAYBACK))
#include "suite_flm.h"
#endif /* ENABLE_CORE_DROID_IP_PDL || ENABLE_CORE_DROID_IP_HTTP_TS_PLAYBACK */

/* Intramodule includes */
#include "testsuite.h"


/* MACRO DECLARATIONS */
/* none */


/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
/* none */


/* STATIC VARIABLE DECLERATIONS */
static BOOLEAN f_core_droid_sem_init = FALSE;


/* GLOBAL VARIABLE DECLERATIONS */
OS_EVENT * core_droid_sem;


/* STATIC FUNCTION DECLERATIONS */
/*  none */


/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */


/* GLOBAL FUNCTION IMPLEMENTATIONS */
/******************************************************************************
*
*  Function Name : CoreDroidSemPend
*
*  Description   : This function will be used by CORE DROID test cases
*                  as sem pend.
*
*  Param         : [in] USHORT time_out - timeout value to pend
*
*  Return        : none
*                           
******************************************************************************/
void CoreDroidSemPend(USHORT time_out)
{
    UBYTE core_droid_sem_err;

    if(f_core_droid_sem_init == FALSE)
    {
        core_droid_sem = OSSemCreate(0);
        f_core_droid_sem_init = TRUE;
    }

    OSSemPend(core_droid_sem, 
            time_out, 
            &core_droid_sem_err);
    if(core_droid_sem_err != OS_NO_ERR)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "CoreDroidSemPend", 
            "<<<<< FAILED >>>>>, core_droid_sem_err:[%d]", 
            core_droid_sem_err));
    }   
}


/******************************************************************************
*
*  Function Name : CoreDroidSemPost
*
*  Description   : This function will be used by CORE DROID test cases
*                  as sem post.
*
*  Param         : none
*
*  Return        : none
*                           
******************************************************************************/
void CoreDroidSemPost(void)
{
    if(f_core_droid_sem_init == FALSE)
    {
        core_droid_sem = OSSemCreate(0);
        f_core_droid_sem_init = TRUE;
    }
    if(f_core_droid_sem_init == TRUE)
    {
        OSSemPost(core_droid_sem);
    }
}


/******************************************************************************
*
*  Function Name :  DROID_API_Execute_TestSuite
*
*  Description   :  This function will be used by engine to call corresponding
*                   test suite.
*
*  Param[in]     : ULONG testcase_id, gives test case id.
*  Param[in]     : DROID_TEST_PARAM * test_data, data required for test case.
*  Param[in]     : UBYTE no_of_param, number of input parameters.
*
*  Return        : status - OK / NOT_OK, return status of the test case.
*                           If OK the test case Passes or If NOT_OK the
*                           test case fails.
******************************************************************************/
STATUS  DROID_API_Execute_TestSuite(
                                ULONG testcase_id,
                                DROID_TEST_PARAM * test_data,
                                UBYTE no_of_param)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "DROID_API_Execute_TestSuite",
                      "TestCase_ID:[%d] -- Entry",
                      testcase_id));

    no_of_param = no_of_param; /* PC Lint e715 */
    /* *test_data = *test_data ; */  /* PC Lint e715 */

#ifdef ENABLE_CORE_DROID_SUBTITLE
    /* Subtitle test suite */
    if( (testcase_id >= SUBTITLE_TESTCASE_ID_START) &&
        (testcase_id <= SUBTITLE_TESTCASE_ID_END))
    {
        status = TestSuite_Subtitle(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_SUBTITLE */

    /* FFS test suite */
    if( (testcase_id >= FFS_TESTCASE_ID_START) &&
        (testcase_id <= FFS_TESTCASE_ID_END))
    {
        status = TestSuite_FFS(testcase_id);
    }

	/* AspectRatio test suite */
    if( (testcase_id >= ASPECT_RATIO_TESTCASE_ID_START) &&
        (testcase_id <= ASPECT_RATIO_TESTCASE_ID_END))
    {
        status = TestSuite_AspectRatio(testcase_id);
    }
	
/*will be uncommented in future when the NVRAM recfactoring is done*/
/*  if( (testcase_id >= NVRAM_TESTCASE_ID_START) &&
        (testcase_id <= NVRAM_TESTCASE_ID_END))
    {
        status = TestSuite_NVRAM(testcase_id);
    }
*/

#ifdef ENABLE_CORE_DROID_PARAMBAG
	/* Parameter Bag test suite */
    if( (testcase_id >= PARAMBAG_TESTCASE_ID_START) &&
        (testcase_id <= PARAMBAG_TESTCASE_ID_END))
    {
        status = TestSuite_ParamBag(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_PARAMBAG */

#ifdef ENABLE_CORE_DROID_IP_HTTP_TS_PLAYBACK
	/* http player test suite */
    if( (testcase_id >= PLAYER_RATIO_TESTCASE_ID_START) &&
        (testcase_id <= PLAYER_RATIO_TESTCASE_ID_END))
    {
        status = TestSuite_Player(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_IP_HTTP_TS_PLAYBACK */

#if defined(ENABLE_CORE_DROID_IP_PDL) || defined(ENABLE_CORE_DROID_IP_HTTP_TS_PLAYBACK)
	/* FLM test suite */
    if( (testcase_id >= FLM_TESTCASE_ID_START) &&
       (testcase_id <= FLM_TESTCASE_ID_END))
    {
        status = TestSuite_flm(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_IP_PDL || ENABLE_CORE_DROID_IP_HTTP_TS_PLAYBACK */

	/* Resolution test suite */
    if( (testcase_id >= RESOLUTION_TESTCASE_ID_START) &&
        (testcase_id <= RESOLUTION_TESTCASE_ID_END))
    {
        status = TestSuite_Resolution(testcase_id);
    }

     /* Audio test suite */
    if( (testcase_id >= AUDIO_TESTCASE_ID_BASE) &&
        (testcase_id <= AUDIO_TESTCASE_ID_END))
    {
        status = TestSuite_Audio(testcase_id);
    }

#ifdef ENABLE_CORE_DROID_GSA
    /* GSA test suite */
    if( ((testcase_id >= GSA_TESTCASE_ID_BASE) && (testcase_id <= GSA_TESTCASE_ID_END)) 
		||((testcase_id >= GSA_ASTRO5C_TESTCASE_ID_BASE) && (testcase_id <= GSA_ASTRO5C_TESTCASE_ID_END)))
    {
        status = TestSuite_Gsa(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_GSA */


#ifdef ENABLE_CORE_DROID_GSAMS
    /* Mediashare search GSA test suite */
    if( (testcase_id >= GSAMS_TESTCASE_ID_BASE) &&
        (testcase_id <= GSAMS_TESTCASE_ID_END))
    {
        status = TestSuite_GSAMS(testcase_id);
    }
#endif

#ifdef ENABLE_CORE_DROID_OFS
    /* OFS test suite */
    if( (testcase_id >= OFS_TESTCASE_ID_BASE) &&
        (testcase_id <= OFS_TESTCASE_ID_END))
    {
        status = TestSuite_Ofs(testcase_id);
    }
#endif/* ENABLE_CORE_DROID_OFS */

	/* EIT test suite */
    if( (testcase_id >  EIT_TESTCASE_ID_BASE) &&
        (testcase_id <= EIT_TESTCASE_ID_END))
    {
        status = TestSuite_Eit(testcase_id);
    }

    /* RMD test suite */
#ifdef ENABLE_CORE_DROID_RICH_METADATA
    if( (testcase_id >= MDMRMD_TESTCASE_ID_BASE) &&
        (testcase_id <= MDMRMD_TESTCASE_ID_END))
    {
        status = TestSuite_MDMRMD(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_RICH_METADATA */


#if 0 /* Will uncomment once DVBT2 feature is checked-in */
    /* Checks whether the testcase id falls inside DVBT2 suite range */
    if( (testcase_id >= DVBT2_TESTCASE_ID_BASE) &&
        (testcase_id <= DVBT2_TESTCASE_ID_END))
    {
        /* DVBT2 test suite */
        status = TestSuite_DvbT2(testcase_id);
    }
#endif

#ifdef ENABLE_CORE_DROID_OTT
	/* OTT test suite */
    if( (testcase_id >= OTT_TESTCASE_ID_BASE) &&
        (testcase_id <= OTT_TESTCASE_ID_END))
    {
        status = TestSuite_OTT(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_OTT */

#ifdef ENABLE_CORE_DROID_WIFI
       /*WIFI Test Suit*/
    if( (testcase_id > WIFI_TESTCASE_ID_BASE) &&
        (testcase_id <= WIFI_TESTCASE_ID_END))
    {
        status = TestSuite_Wifi(testcase_id);
    }
#endif/* ENABLE_CORE_DROID_WIFI */

#ifdef ENABLE_CORE_DROID_WIFI_CC
       /*WIFI Test Suit*/
    if( (testcase_id > WIFI_CC_TESTCASE_ID_BASE) &&
        (testcase_id <= WIFI_CC_TESTCASE_ID_END))
    {
        status = TestSuite_Wifi_CC(testcase_id);
    }
#endif/* ENABLE_CORE_DROID_WIFI_CC */

#ifdef ENABLE_CORE_DROID_MDM_THUMBNAIL_CACHING
    /* Thumbnail caching test suite */
    if( (testcase_id >= MDMTHUMBNAILCACHE_TESTCASE_ID_BASE) &&
        (testcase_id <= MDMTHUMBNAILCACHE_TESTCASE_ID_END))
    {
        status = TestSuite_MDMTHUMBNAILCACHE(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_MDM_THUMBNAIL_CACHING */

#ifdef ENABLE_CORE_DROID_MRDVR
	/* NAV MRDVR test suite */
    if( (testcase_id >= NAVMRDVR_TESTCASE_ID_BASE) &&
        (testcase_id <= NAVMRDVR_TESTCASE_ID_END))
    {
        status = TestSuite_NAVMRDVR(testcase_id);
    }

    /* GSA MRDVR test suite */	
    if( (testcase_id >= GSAMRDVR_TESTCASE_ID_BASE) &&
        (testcase_id <= GSAMRDVR_TESTCASE_ID_END))
    {
        status = TestSuite_GSAMRDVR(testcase_id);
    }

	/* MDM MRDVR test suite */
	if( (testcase_id >= MDMMRDVR_TESTCASE_ID_BASE) &&
	    (testcase_id <= MDMMRDVR_TESTCASE_ID_END))
    {
        status = TestSuite_MDMMRDVR(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_MRDVR */	

#ifdef ENABLE_CORE_DROID_MS
	if( (testcase_id >= NAVMS_TESTCASE_ID_BASE) &&
        (testcase_id <= NAVMS_TESTCASE_ID_END))
    {
        /* MRDVR test suite */
        status = TestSuite_NAVMS(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_MS */

#ifdef ENABLE_CORE_DROID_CHLOGO 
		if( (testcase_id >= MDMCHLOGO_TESTCASE_ID_BASE) &&
			(testcase_id <= MDMCHLOGO_TESTCASE_ID_END))
		{
			/* channel logo suite */
			status = TestSuite_MDMCHLOGO(testcase_id);
		}
#endif

#ifdef ENABLE_CORE_DROID_MRDVR2
	if( (testcase_id >= MDMMRDVR2_TESTCASE_ID_BASE) &&
		(testcase_id <= MDMMRDVR2_TESTCASE_ID_END))
	{
		/* mrdvr phase 2 suite */
		status = TestSuite_MDMMRDVR2(testcase_id);
	}
#endif

#ifdef ENABLE_CORE_DROID_MHSI
	if( (testcase_id >= MHSI_TESTCASE_ID_BASE) &&
		(testcase_id <= MHSI_TESTCASE_ID_END))
	{
		/* MHSI test suite */
		status = TestSuite_MHSI(testcase_id);
	}
#endif /* ENABLE_CORE_DROID_MHSI */

    /* dynamic_lite_ngbh test suite */
#ifdef ENABLE_CORE_DROID_NGBH_SUPPORT
    if( (testcase_id >= DYNAMIC_LITE_NGBH_TESTCASE_ID_BASE) &&
        (testcase_id <= DYNAMIC_LITE_NGBH_TESTCASE_ID_END))
    {
        status = TestSuite_dynamic_lite_ngbh(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_NGBH_SUPPORT */

    /* RCE feature test suite */
#ifdef ENABLE_CORE_DROID_RCE
    if( (testcase_id >= RCE_TESTCASE_ID_BASE) &&
        (testcase_id <= RCE_TESTCASE_ID_END))
    {
        status = TestSuite_Rce(testcase_id);
    }
#endif /* ENABLE_CORE_DROID_RCE */

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
          "DROID_API_Execute_TestSuite",
          "status:[%d], testcase_id:[%d] -- Exit",
          status, testcase_id));

    return(status);
}

/*******************************************************************************
*
*  Function Name :  LocalConvertDVBtoXLocator
*
*  Description   :  This function converts the service_ref in DVB format to
*                   XLOCATOR format
*
*  Parameters    :  [IN] SERVICE_REF *current_obj - Contains the service_ref
*                                                   details in DVB format.
*                   [OUT]XLOCATOR_EVENT *event_ref - Fills up the structure with
*                                                    XLOCATOR format.
*
*  Returns       :  NONE
*
******************************************************************************/
void LocalConvertDVBtoXLocator(SERVICE_REF *current_obj, XLOCATOR_EVENT *event_ref)
{
    USHORT event_id =0;

    event_ref->service_id[0] = (XUCHAR)((current_obj->service_id)>> 8);;
    event_ref->service_id[1] = (XUCHAR)(current_obj->service_id);

    event_ref->transport_stream_id[0] = (XUCHAR)((current_obj->transport_stream_id)>>8);
    event_ref->transport_stream_id[1] = (XUCHAR)(current_obj->transport_stream_id);

    event_ref->original_network_id[0] = (XUCHAR)((current_obj->original_network_id)>>8);
    event_ref->original_network_id[1] = (XUCHAR)(current_obj->original_network_id);

    event_ref->event_id[0] = (XUCHAR)(event_id>>8);
    event_ref->event_id[1] = (XUCHAR)(event_id);
}

/*******************************************************************************
*
*  Function Name :  Get_SrcCfgAndDestCfg
*
*  Description   :  This function is used to get the src_cfg and dest_cfg for
*                   XMW_CONN_Configure
*
*  Parameters    :  [IN] USHORT ch_no - Channel number to which it has to tune.
*                   [OUT]XLOCATOR *src_cfg.
*                   [OUT]XLOCATOR *dest_cfg
*
*  Returns       :  NONE
*
******************************************************************************/
STATUS Test_Get_SrcCfgAndDestCfg(XLOCATOR *src_cfg, XLOCATOR *dest_cfg, USHORT ch_no)
{
    STATUS          status = NOT_OK;
    SERVICE_REF     service_ref;
    XLOCATOR_EVENT  event_ref;

    /* This API will get the service_ref details for the given channel number */
    APIPseudoChToServiceRef(ch_no, &service_ref, BAT);

    /* This local function converts the service_ref in DVB format to
       XLOCATOR */
    LocalConvertDVBtoXLocator(&service_ref, &event_ref);

    /* The event.tag value will be XLOCATOR_TYPE_EVENT_DVB_SI_INVALID for first
      time tune or Channel Zap*/
    src_cfg->type.event.tag = XLOCATOR_TYPE_EVENT_DVB_SI_INVALID;
    src_cfg->type.event.event_id[0] = event_ref.event_id[0];
    src_cfg->type.event.event_id[1] = event_ref.event_id[1];

    src_cfg->type.event.service_id[0] = event_ref.service_id[0];
    src_cfg->type.event.service_id[1] = event_ref.service_id[1];

    src_cfg->type.event.transport_stream_id[0] = event_ref.transport_stream_id[0];
    src_cfg->type.event.transport_stream_id[1] = event_ref.transport_stream_id[1];

    src_cfg->type.event.original_network_id[0] = event_ref.original_network_id[0];
    src_cfg->type.event.original_network_id[1] = event_ref.original_network_id[1];

    //dest_cfg->type.decoder.tag = XLOCATOR_TYPE_DECODER;
    //dest_cfg->type.decoder.decoder_id = 0;

	dest_cfg->type.context.tag = XLOCATOR_TYPE_CONTEXT;
	dest_cfg->type.context.context_id = 0; /* This value is '0' for LiveTuning & '1' for PIP tuning */

	return(OK);
}


/*******************************************************************************
*
*  Function Name :  DROID_Channel_Tune
*
*  Description   :  This function gets a channel number and uses a set of APIs
*                   to tune to a particular channel.
*
*  Parameters    :  [IN] USHORT ch_no - Channel number to which it has to tune.
*
*  Returns       :  OK / NOT_OK
*
******************************************************************************/
STATUS DROID_Channel_Tune(USHORT ch_no)
{

    STATUS          status = NOT_OK;
    STATUS          ret_status = NOT_OK;
    XCONNID         conn_id;
    XSTATUS         xmw_status = XSTATUS_ERROR;
    XLOCATOR        src_cfg;
    XLOCATOR        dest_cfg;
    XCONNECTION     new_connection;
    XSTOP_MODE      stop_mode;
    XCONNECTION     existing_connection;
    XRESOURCE_TYPE  resource_to_share;
    SERVICE_STATUS  service_status;
    SERVICE_REF     service_ref;
    XCONNECTION     xconnection;

    conn_id = XCONNID_T1_LIVE;
    existing_connection = 0;
    resource_to_share = 1;
	stop_mode = XSTOP_MODE_DEFAULT;

	DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "DROID_Channel_Tune",
	"Entered... ch_no - [%u]", ch_no));

	status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
	if(OK == status)
	{
	    //DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "DROID_Channel_Tune",
		//"APIGetXConnectionByType: xconnection - [%u]", xconnection));

		/* When we do channel zap previous xconnection has to be stopped.
		This function stops the xconnection which is given to it*/
	    xmw_status = XMW_CONN_Stop(xconnection, stop_mode);
	    if(xmw_status != XSTATUS_ASYNCHRONOUS)
	    {
	                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "DROID_Channel_Tune",
	        "XMW_CONN_Stop : xmw_status:[0x%x]\n", xmw_status));
	                    status = NOT_OK;

	                    return (status);
	    }
	    sleep(5);

	    /* When we do channel zap previous xconnection has to be stopped and freed.
	        This function frees the xconnection which is given to it*/
	    xmw_status = XMW_CONN_FreeConn(xconnection);
	    if(xmw_status != XSTATUS_ASYNCHRONOUS)
	    {
	                    DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "DROID_Channel_Tune",
	        "XMW_CONN_Free : xmw_status:[0x%x]\n", xmw_status));

	                    status = NOT_OK;

	                    return(status);
	    }
	    sleep(5);
	}
	do
	{
        /* This function is used to get the src_cfg and dest_cfg for XMW_CONN_Configure */
        status = Test_Get_SrcCfgAndDestCfg(&src_cfg, &dest_cfg, ch_no);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "DROID_Channel_Tune",
            "Test_Get_SrcCfgAndDestCfg : status=[%u]\n", status));

	        ret_status = NOT_OK;
            break;
        }

		/* This function is exposed by CORE to XTV to configure xconnection and
		schedule table acquisitions*/
		xmw_status = XMW_CONN_Configure(conn_id,&src_cfg,&dest_cfg,&new_connection,existing_connection,resource_to_share);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "DROID_Channel_Tune",
                "XMW_CONN_Configure : xmw_status:[0x%x]", xmw_status));
            break;
        }
        sleep(5);

        /* API to get the current service status */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                                     new_connection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "DROID_Channel_Tune",
                "APICurrentServiceStatus : status=[%d]\n", status));
            break;
        }

        /* 
                * This function is called to actually bring up the audio and video for
                * the channel we are trying to tune
                */
        xmw_status = XMW_CONN_Run(new_connection);
        if(xmw_status != XSTATUS_ASYNCHRONOUS)
        {
                        break;
        }
        else
        {
                        ret_status = OK;
        }
        sleep(10);

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DROID_Channel_Tune",
    "status :[%d]", ret_status));

   return(ret_status);
}

