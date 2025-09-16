/* 
     Copyright (c) NDS Limited 2005 
     P R O P R I E T A R Y  & C O N F I D E N T I A L 
     The copyright of this code and related documentation together with 
     any other associated intellectual property rights are vested in 
     NDS Limited and may not be used except in accordance with the terms 
     of the licence that you have entered into with NDS Limited. 
     Use of this material without an express licence from NDS Limited 
     shall be an infringement of copyright and any other intellectual 
     property rights that may be incorporated with this material. 
  */

/** @addtogroup ms_vgc ms_vgc
 * @{
 */
/**
 * 
 * @file   ms_vgc.c
 * @author Amiel Fisher
 * @date   Wed Feb  9 19:02:37 2011
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/ms_vgc.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/


extern "C"
{
/* project include files */						    
#include "frontend_server.h"
#include "ms.h"
#include "ms_xdebug.h"

}
#include "event_mgr.hpp"
#include "ms_vgc.hpp"
#include "item_mgr.hpp"

using namespace MSCPP;

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_MS_VGC_FILE_ID, "MS_VGC");

// typedef struct _ITEM ITEM;

#define MAX_TLV_BUFFER_LENGTH 512

/* for now thisis just a number as we're using vgc pec only for VOD,
   and we're not expecting more than one VOD session in a time */
#define MS_VGC_PEC_SESSION_ID 333 

enum MS_VGC_MSG_TYPE
{
    E_MS_VGC_MSG_TYPE_INVALID,
 
    /* ABR related msg types*/
    E_MS_VGC_MSG_TYPE_ABR_INIT,
    E_MS_VGC_MSG_TYPE_ABR_CREATE_CONFIGURE_SESSION,    
    E_MS_VGC_MSG_TYPE_ABR_CREATE_SESSION_DONE,
    E_MS_VGC_MSG_TYPE_ABR_SET_DATA_BLOB,
    E_MS_VGC_MSG_TYPE_ABR_DESTROY_SESSION,
    E_MS_VGC_MSG_TYPE_ABR_TERM,

    /* ABR VOD related msg types*/
    E_MS_VGC_MSG_TYPE_ABR_VOD_INIT,
    E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_CONFIGURE_SESSION,    
    E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_SESSION_DONE,
    E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION,
    E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION_DONE,
    E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION,
    E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION_DONE,
    E_MS_VGC_MSG_TYPE_ABR_VOD_DESTROY_SESSION,
    E_MS_VGC_MSG_TYPE_ABR_VOD_TERM,

    E_MS_VGC_MSG_TYPE_LAST
};

struct MS_VGC_VOD_ASSEET_DESCRIPTION
{    
    char   	 *p_asset_id;
    XULONG       asset_id_actual_size;

    char   	*p_offer_id;
    XULONG       offer_id_actual_size;
    char 	*p_third_party_data;
    XULONG   	 third_party_actual_size;
    char 	*p_oecm_file_uri;
    char  	 content_atrribute;	
};

struct MS_VGC_MSG
{
    MS_VGC_MSG_TYPE     		type;
    ITEM   	                       *p_item; /*item needed to be stored as coockie at the VGC_PEC object for VOD session */
};

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* a callback function from MS_vgc to notify action is done */
/* typedef void (*MS_VGC_NFY_FUNC)(_in_ ITEM   	        *p_item, */
/* 				_in_ MS_VGC_ACTION_DONE_TYPE action_type); */


MS_VGC_NFY_FUNC     MS_VGC::InternalMsVgcNfyFunc = NULL;

/*****************************************************************************/
/* Public Functions implementation                                           */
/*****************************************************************************/

/*****************************************************************************/
/* ABR public functions                                                      */
/*****************************************************************************/
MS_STATUS MS_VGC::AbrInit(void)
{
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::AbrCreatAdnConfigureSession(_in_ ITEM   	*p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_VGC_AbrCreatAdnConfigureSession");
    XDEBUG_TRACE1_0("in");
    
    return MS_STATUS_OK;
}
/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::AbrSessionDestrroyObject(_in_ ITEM   	*p_item)
{

    XDEBUG_DEFINE_FUNC_INFO("MS_VGC_AbrSessionDestrroyObject");
    XDEBUG_TRACE1_0("in");

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::SetDataBlob(_in_ ITEM    		*p_item,
			      _in_ ITEM_EVENT_ECM  	*p_ecm_event)
{    
    XDEBUG_DEFINE_FUNC_INFO("MS_VGC_SetDataBlob");
    XDEBUG_TRACE1_0("in");

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::ABRTerm(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_VGC_ABRTerm");
    XDEBUG_TRACE1_0("in");

    return MS_STATUS_OK;
}


/*****************************************************************************/
/* ABR VOD public functions                                                  */
/*****************************************************************************/

MS_STATUS MS_VGC::AbrVodInit(void)
{
    return MS_STATUS_OK;
}
/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::AbrVodCreateAndConfigureSession(_in_ ITEM   	*p_item)
{
    MS_VGC_MSG msg;
    
    memset(&msg, 0, sizeof(msg));

    msg.type = E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_CONFIGURE_SESSION; 
    msg.p_item = p_item;
    
    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, &msg, sizeof(msg));

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::StartVodSession(_in_ ITEM   	*p_item,
					 uint32_t        vod_locator_handle)
{
    MS_VGC_MSG 		msg;
    
    memset(&msg, 0, sizeof(msg));

    msg.type 		   = E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION; 
    msg.p_item 		   = p_item;
    
    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, &msg, sizeof(msg));

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::AbrVodSetPlaySpeedPosition(ITEM   	*p_item,
						    XI64   	*p_position64,
						    uint8_t      speed,
						    uint8_t      play_direction,
						    XBOOL        is_CB_needed)
{

    MS_VGC_MSG 		msg;
    
    memset(&msg, 0, sizeof(msg));

    msg.type 		   = E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION; 
    msg.p_item 		   = p_item;
   
    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, &msg, sizeof(msg));

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::AbrVodSessionDestrroyObject(_in_ ITEM   	*p_item)
{

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::ABRVodTerm(void)
{
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::RegisterNfyFunc(MS_VGC_NFY_FUNC  nfy_func)
{    
    XDEBUG_DEFINE_FUNC_INFO("MS_VGC_RegisterNfyFunc");
    
    MS_STATUS  ms_status = MS_STATUS_OK;

    if(InternalMsVgcNfyFunc == NULL)
    {
	InternalMsVgcNfyFunc = nfy_func;
    }
    else
    {
	MS_ASSERT_ZERO("internal MS VGC callback was alrady set");
	ms_status = MS_STATUS_ERROR;
    }
    
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void MS_VGC::MsVgcFrontEndCallback(FRONTEND_NFY_DATA nfy_data)
{

    XDEBUG_DEFINE_FUNC_INFO("MsVgcFrontEndCallback");    
    /* this function runs on the frontend thread */    
    /* and just needed in order to go back to the event manager thread */

    MS_VGC_MSG         	*p_req = (MS_VGC_MSG*)XNULL; /*for the msg sent to the frontend thread to b used in this function*/
    MS_VGC_MSG           msg; /*for the msg sent by this function back to the event manager thread */    

    p_req = (MS_VGC_MSG*)nfy_data.data.nfy_requested_data.p_arg;

    switch(p_req->type)
    {
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_CONFIGURE_SESSION:

	    memset(&msg, 0, sizeof(msg));
	    msg.type = E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_SESSION_DONE;
	    msg.p_item = p_req->p_item;
	
	    XDEBUG_TRACE1_0("ms_vgc_stub: sending msg to event mgr from the frontend thread");    
	    /* sending a msg to the event mgr back in order to store the vgc_abr session handle in Item */
	    EVENTMGR::CallNfyFunc(MsVgcEventMgrCallback, NULL, &msg, sizeof(msg));
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION:
	    memset(&msg, 0, sizeof(msg));
	    msg.type = E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION_DONE;
	    msg.p_item = p_req->p_item;

	    XDEBUG_TRACE1_0("ms_vgc_stub: sending msg to event mgr from the frontend thread");    	    
	    /* sending a msg to the event mgr back in order to store the vgc_abr session handle in Item */
	    EVENTMGR::CallNfyFunc(MsVgcEventMgrCallback, NULL, &msg, sizeof(msg));
	    break;

	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION:
	    memset(&msg, 0, sizeof(msg));
	    msg.type = E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION_DONE;
	    msg.p_item = p_req->p_item;
	    
	    XDEBUG_TRACE1_0("ms_vgc_stub: sending msg to event mgr from the frontend thread");    
	    /* sending a msg to the event mgr back in order to store the vgc_abr session handle in Item */
	    EVENTMGR::CallNfyFunc(MsVgcEventMgrCallback, NULL, &msg, sizeof(msg));
	    break;
	    
	case E_MS_VGC_MSG_TYPE_INVALID:
	case E_MS_VGC_MSG_TYPE_LAST:
	    MS_ASSERT("invalid message");
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_INIT:
	case E_MS_VGC_MSG_TYPE_ABR_CREATE_CONFIGURE_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_SET_DATA_BLOB:
	case E_MS_VGC_MSG_TYPE_ABR_DESTROY_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_TERM:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_DESTROY_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_INIT:
	case E_MS_VGC_MSG_TYPE_ABR_CREATE_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_TERM:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION_DONE:
	    MS_ASSERT("shouldn't reached here");
	    break;
    }    
}

/*---------------------------------------------------------------------------*/
void MS_VGC::MsVgcEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO("MsVgcEventMgrCallback");

    MS_VGC_MSG  	*p_req = (MS_VGC_MSG*)XNULL;

    p_req = (MS_VGC_MSG*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT((p_req->type >= E_MS_VGC_MSG_TYPE_INVALID) &&
	      (p_req->type <= E_MS_VGC_MSG_TYPE_LAST));

    switch(p_req->type)
    {
	case E_MS_VGC_MSG_TYPE_ABR_INIT:
	case E_MS_VGC_MSG_TYPE_ABR_CREATE_CONFIGURE_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_SET_DATA_BLOB:
	case E_MS_VGC_MSG_TYPE_ABR_DESTROY_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_TERM:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_INIT:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_CONFIGURE_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_DESTROY_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_TERM:
	case E_MS_VGC_MSG_TYPE_ABR_CREATE_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION:
	    MS_ASSERT("shouldn't reached here");
	    break;
	case E_MS_VGC_MSG_TYPE_INVALID:
	case E_MS_VGC_MSG_TYPE_LAST:
	    MS_ASSERT("invalid message");
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_SESSION_DONE:

	    if(InternalMsVgcNfyFunc != NULL)
	    {
		InternalMsVgcNfyFunc(p_req->p_item,
				     MS_VGC_ACTION_TYPE_CREATE_VOD_SESSION_DONE);
	    }
	    else
	    {
		MS_ASSERT_ZERO("no MS_vgc internal callback function set");
	    }
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION_DONE:
	    if(InternalMsVgcNfyFunc != NULL)
	    {
		InternalMsVgcNfyFunc(p_req->p_item,
				     MS_VGC_ACTION_TYPE_START_VOD_SESSION_DONE);	    	  
	    }
	    else
	    {
		MS_ASSERT_ZERO("no MS_vgc internal callback function set");
	    }	    
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION_DONE:
	    if(InternalMsVgcNfyFunc != NULL)
	    {
		InternalMsVgcNfyFunc(p_req->p_item,
				     MS_VGC_ACTION_TYPE_SET_VOD_PLAY_POSITION_DONE);	    	  		
	    }
	    else
	    {
		MS_ASSERT_ZERO("no MS_vgc internal callback function set");
	    }

	    break;
    }
    return;
}

/****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/

/** @} end addtogroup ms_vgc
 */


