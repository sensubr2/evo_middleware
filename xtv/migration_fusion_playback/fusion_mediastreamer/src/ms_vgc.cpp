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
/* system include files */							    
#if (defined(ENABLE_VGC) || defined(ENABLE_SCRAMBLE_ABR))
#include "vgc_abr.h"
#endif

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

#if (defined(ENABLE_VGC) || defined(ENABLE_SCRAMBLE_ABR))
struct MS_VGC_MSG
{
    MS_VGC_MSG_TYPE     		type;

    XCONNECTION         		xcon;
    VGC_ABR_HANDLE      		vgc_abr_handle;
#ifdef ENABLE_SCRAMBLE_ABR
    VGC_PEC_HANDLE              	vgc_abr_vod_handle;
#endif

    XULONG              		ecm_size;       	  
    XI64                  		start_ecm_packet_num;
    ITEM_EVENT_ECM_FLAGS   		ecm_flags;

    ITEM   	                       *p_item; /*item needed to be stored as coockie at the VGC_PEC object for VOD session */
    uint32_t                    	vod_locator_handle; /* vod locator tvo be passed to VGC */
    XI64                                position64;
    uint8_t                             speed; /* only one byte is needed as VGC gets speed as it's (1,2,3,4..) */
    uint8_t                             play_direction; /* only one byte is needed: 0=forward, 1=rewind */   
    XBOOL                               is_CB_needed; /* flags if CB is needed on the operation */
    MS_VGC::VGC_ABR_INJECTION_MODE      injection_mode;
};

#else

struct MS_VGC_MSG
{
    MS_VGC_MSG_TYPE     		type;
    ITEM   	                       *p_item; /*item needed to be stored as coockie at the VGC_PEC object for VOD session */
};
#endif

/*****************************************************************************\
  \Variables
\*****************************************************************************/

MS_VGC_NFY_FUNC 	 MS_VGC::InternalMsVgcNfyFunc = NULL;

#ifdef ENABLE_SCRAMBLE_ABR
/* semaphore to be used to make async calls to verifier 
    (e.g  . VGC_PEC_PreEnc_StartSession) synchoronized */
void*                    MS_VGC::MsVgcSynSem;
XBOOL    	         MS_VGC::MsVgcSemReleaseNeeded = XTRUE;
#endif

/*****************************************************************************/
/* Public Functions implementation                                           */
/*****************************************************************************/


#ifdef ENABLE_VGC

/*****************************************************************************/
/* ABR public functions                                                      */
/*****************************************************************************/

MS_STATUS MS_VGC::AbrInit(void)
{

    MS_VGC_MSG msg;
    
    msg.type = E_MS_VGC_MSG_TYPE_ABR_INIT;

    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, &msg, sizeof(msg));

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::AbrCreatAdnConfigureSession(_in_ ITEM   	*p_item,
					      _in_ VGC_ABR_INJECTION_MODE  mode /* = E_VGC_ABR_INJECTION_MODE_INVALID */)
{
    MS_VGC_MSG msg;
    
    memset(&msg, 0, sizeof(msg));

    msg.type = E_MS_VGC_MSG_TYPE_ABR_CREATE_CONFIGURE_SESSION; 
    msg.xcon = p_item->GetXconnection();
    msg.injection_mode = mode;
    
    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, &msg, sizeof(msg));

    return MS_STATUS_OK;
}
/*---------------------------------------------------------------------------*/
 MS_STATUS MS_VGC::AbrSessionDestrroyObject(_in_ ITEM   	*p_item)
{
    MS_VGC_MSG 		msg;
    ITEM_VARIABLE   	item_var;
    
    p_item->GetVariable( 
	E_ITEM_VAR_TYPE_VGC_ABR_HANDLE,
	&item_var);
    
    memset(&msg, 0, sizeof(msg));
    
    msg.type 	       = E_MS_VGC_MSG_TYPE_ABR_DESTROY_SESSION;     
    msg.vgc_abr_handle = item_var.u.vgc_abr_handle.handle;        
    msg.xcon 	       = p_item->GetXconnection();    
    
    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, &msg, sizeof(msg));

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::SetDataBlob(_in_ ITEM    		*p_item,
			      _in_ ITEM_EVENT_ECM  	*p_ecm_event)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_VGC_SetDataBlob");

    MS_VGC_MSG 		msg;
    ITEM_VARIABLE   	item_var;    
    static char 	p_buf[MAX_ECM_SIZE + sizeof(MS_VGC_MSG)];
    int 		buf_size = 0;
    
    XDEBUG_TRACE1_0("in");

    p_item->GetVariable( 
	E_ITEM_VAR_TYPE_VGC_ABR_HANDLE,
	&item_var);
           
    memset(&msg, 0, sizeof(msg));

    msg.type 	       	     = E_MS_VGC_MSG_TYPE_ABR_SET_DATA_BLOB; 
    msg.vgc_abr_handle 	     = item_var.u.vgc_abr_handle.handle;    
    msg.ecm_size       	     = p_ecm_event->size;    
    msg.start_ecm_packet_num = *p_ecm_event->p_start_packet_num;
    msg.ecm_flags 	     = p_ecm_event->ecms_flags;

    /* first copy the message */
    memcpy(p_buf, &msg, sizeof(MS_VGC_MSG));
    buf_size = sizeof(MS_VGC_MSG);
    
    /* then copy the ECM into the buffer */
    memcpy((p_buf + sizeof(MS_VGC_MSG)), 
	   p_ecm_event->p_data, 
	   p_ecm_event->size);
    buf_size += p_ecm_event->size;    
    
    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, p_buf, buf_size);
    
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
 MS_STATUS MS_VGC::ABRTerm(void)
{

    MS_VGC_MSG msg;
    
    msg.type = E_MS_VGC_MSG_TYPE_ABR_TERM;

    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, &msg, sizeof(msg));

    return MS_STATUS_OK;
}

#else /* use vgc stubs only */

MS_STATUS MS_VGC::AbrInit(void)
{
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MS_VGC::AbrCreatAdnConfigureSession(_in_ ITEM   	*p_item,
					      _in_ VGC_ABR_INJECTION_MODE  mode /* = E_VGC_ABR_INJECTION_MODE_INVALID */)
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


#endif /* ENABLE_VGC */



#ifdef ENABLE_SCRAMBLE_ABR

/*****************************************************************************/
/* ABR VOD public functions                                                  */
/*****************************************************************************/

 MS_STATUS MS_VGC::AbrVodInit(void)
{

    MS_VGC_MSG msg;
    
    MS_PORT_CreateSemaphore(&MsVgcSynSem, 0); /* created locked */

    msg.type = E_MS_VGC_MSG_TYPE_ABR_VOD_INIT;

    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, &msg, sizeof(msg));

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
					 _in_ uint32_t   abr_vod_locator_handle)
    
{
    MS_VGC_MSG 		msg;
    ITEM_VARIABLE   	item_var;    
    
    p_item->GetVariable( 
	E_ITEM_VAR_TYPE_VGC_ABR_VOD_HANDLE,
	&item_var);
    
    memset(&msg, 0, sizeof(msg));

    msg.type 		   = E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION; 
    msg.p_item 		   = p_item;
    msg.vgc_abr_vod_handle = item_var.u.vgc_abr_vod_handle.handle;    
    msg.vod_locator_handle = abr_vod_locator_handle;
    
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
    ITEM_VARIABLE   	item_var;    

    p_item->GetVariable( 
	E_ITEM_VAR_TYPE_VGC_ABR_VOD_HANDLE,
	&item_var);
    
    memset(&msg, 0, sizeof(msg));

    msg.type 		   = E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION; 
    msg.p_item 		   = p_item;
    msg.xcon 		   = p_item->GetXconnection();
    msg.vgc_abr_vod_handle = item_var.u.vgc_abr_vod_handle.handle;    
    msg.speed 		   = speed;
    msg.play_direction 	   = play_direction;
    XI64Set(&msg.position64, p_position64);
    msg.is_CB_needed       = is_CB_needed;

    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, &msg, sizeof(msg));

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
 MS_STATUS MS_VGC::AbrVodSessionDestrroyObject(_in_ ITEM   	*p_item)
{
    MS_VGC_MSG 		msg;
    ITEM_VARIABLE   	item_var;
    
    p_item->GetVariable(
	E_ITEM_VAR_TYPE_VGC_ABR_VOD_HANDLE,
	&item_var);
    
    memset(&msg, 0, sizeof(msg));
    
    msg.type 	       =     E_MS_VGC_MSG_TYPE_ABR_VOD_DESTROY_SESSION;     
    msg.vgc_abr_vod_handle = item_var.u.vgc_abr_vod_handle.handle;        
    
    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, &msg, sizeof(msg));

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
 MS_STATUS MS_VGC::ABRVodTerm(void)
{

    MS_VGC_MSG msg;
    
    msg.type 		   = E_MS_VGC_MSG_TYPE_ABR_VOD_TERM;
    
    FRONTEND_CallNfyFunc(MsVgcFrontEndCallback, NULL, &msg, sizeof(msg));

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
 MS_STATUS MS_VGC::RegisterNfyFunc(MS_VGC_NFY_FUNC  nfy_func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_VGCg_RegisterNfyFunc");
    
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

#else /* use stubs for VOD */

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


#endif /* ENABLE_SCRAMBLE_ABR */


/****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#if (defined(ENABLE_VGC) || defined(ENABLE_SCRAMBLE_ABR))
void MS_VGC::MsVgcFrontEndCallback(FRONTEND_NFY_DATA nfy_data)
{
    
    /* this function runs on the frontend thread */    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsVgcFrontEndCallback");

    MS_VGC_MSG         	*p_req = NULL; /*for the msg sent to the frontend thread to b used in this function*/
    MS_VGC_MSG           msg; /*for the msg sent by this function back to the event manager thread */    
    VGC_ABR_HANDLE      vgc_abr_handle;
    uint32_t            injection_mode;

#ifdef ENABLE_SCRAMBLE_ABR
    VGC_PEC_HANDLE      vgc_pec_handle;
    XULONG              position64_low = 0;
#endif

    uint8_t             descriptors_buffer[MAX_TLV_BUFFER_LENGTH];/* buffer to hold the TLVs (descriptors) to be sent to VGC */    
    XULONG              tlv_pointer    		 = 0;
    XULONG              actual_tlv_buffer_length = 0;    
#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
    VGC_ABR_STATUS 	vgc_abr_status 		 = VGC_ABR_STATUS_OK;
#ifdef ENABLE_SCRAMBLE_ABR
    VGC_PEC_STATUS      vgc_pec_status           = VGC_PEC_STATUS_OK;
    XULONG              status_descriptors_length = 0;
#endif
#endif
    char               *p_ecm;
    XULONG              blob_instructions_flags = 0;

    char    ecm_title[40] = "------ECM-ms_vgc-----\0";

    p_req = (MS_VGC_MSG*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT(nfy_data.type == E_FRONTEND_NFY_TYPE_NFY_REQUESTED);

    MS_ASSERT((nfy_data.data.nfy_requested_data.arg_size == (int)sizeof(MS_VGC_MSG)) ||
	      ((p_req->type == E_MS_VGC_MSG_TYPE_ABR_SET_DATA_BLOB) && (nfy_data.data.nfy_requested_data.arg_size <= (int)(sizeof(MS_VGC_MSG)+ MAX_ECM_SIZE ))));

    MS_ASSERT((p_req->type >= E_MS_VGC_MSG_TYPE_INVALID) &&
	      (p_req->type <= E_MS_VGC_MSG_TYPE_LAST));


    switch (p_req->type)
    {
	case E_MS_VGC_MSG_TYPE_ABR_INIT:

#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	    vgc_abr_status = VGC_ABR_Init();
	    MS_ASSERT(vgc_abr_status == VGC_ABR_STATUS_OK);
	    XDEBUG_TRACE1_1("from VGC_ABR_Init(), vgc_abr_status=%d", vgc_abr_status); 
#endif
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_CREATE_CONFIGURE_SESSION:

	    XDEBUG_TRACE1_0("Creating VGC_ABR session");

#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	    vgc_abr_status = VGC_ABR_Session_CreateObject (&vgc_abr_handle);
	    MS_ASSERT(vgc_abr_status == VGC_ABR_STATUS_OK);
#endif
	
	    XDEBUG_TRACE1_1("VGC_ABR handle=%d", vgc_abr_handle);

	    /* session configure stuff */
	    memset(descriptors_buffer, 0, MAX_TLV_BUFFER_LENGTH);

	    /*----- build the TLV for the session configure call ----*/
	    tlv_pointer = 0;

	    /* put session info tag */
	    injection_mode = TranslateInjectionMode(p_req->injection_mode);
	    descriptors_buffer[tlv_pointer] = VGC_ABR_SESSION_INFO_DESC_TAG;
	    descriptors_buffer[tlv_pointer+1] = sizeof(p_req->xcon) + 4;
	    UlongToFourBytes((unsigned char*)&descriptors_buffer[tlv_pointer+2],
			     (unsigned long*)&p_req->xcon);	    		
	    UlongToFourBytes((unsigned char*)&descriptors_buffer[tlv_pointer+6],
			     (unsigned long*)&injection_mode);

            UlongToFourBytes((unsigned char*)&descriptors_buffer[tlv_pointer+6],
			     (unsigned long*)&injection_mode);	    

	    XDEBUG_TRACE1_1("Xcon goes to vgc is %d",p_req->xcon);	    
	    tlv_pointer += descriptors_buffer[tlv_pointer+1] + 2; /* next location in the descriptors_buffer buffer is: (size of the previwes TLV payload + tag and length 2 bytes) */ 	   	    

	    /* put data format tag */
	    descriptors_buffer[tlv_pointer] = VGC_ABR_DATA_FORMAT_DESC_TAG;
	    descriptors_buffer[tlv_pointer+1] = 1;
	    descriptors_buffer[tlv_pointer+2] = VGC_ABR_TS_PACKET_DATA_FORMAT;

	    XDEBUG_TRACE1_1("VGC_ABR_DATA_FORMAT_DESC_TAG - data format is VGC_ABR_TS_PACKET_DATA_FORMAT=%d", (int)VGC_ABR_TS_PACKET_DATA_FORMAT);
	    tlv_pointer += descriptors_buffer[tlv_pointer+1] + 2; /* next location in the descriptors_buffer buffer is: (size of the previwes TLV payload + tag and length 2 bytes) */ 	   
	    


            /* add format desc tag*/

            descriptors_buffer[tlv_pointer] = VGC_ABR_DATA_FORMAT_DESC_TAG ; 

            descriptors_buffer[tlv_pointer + 1] = 1 ;  

            descriptors_buffer[tlv_pointer + 2] = (unsigned char)VGC_ABR_TS_PACKET_DATA_FORMAT ; 

	    tlv_pointer += descriptors_buffer[tlv_pointer+1] + 2; /* next location in the descriptors_buffer buffer is: (size of the previwes TLV payload + tag and length 2 bytes) */ 	   
	    actual_tlv_buffer_length = tlv_pointer;

	    XDEBUG_TRACE1_1("calling VGC_ABR_Session_Configure, handle=%d", vgc_abr_handle);
	    
#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	    vgc_abr_status = VGC_ABR_Session_Configure (vgc_abr_handle, 
							descriptors_buffer, 
							(uint32_t)actual_tlv_buffer_length);
	    MS_ASSERT(vgc_abr_status == VGC_ABR_STATUS_OK);
	    XDEBUG_TRACE1_1("from VGC_ABR_Session_Configure(), vgc_abr_status=%d", vgc_abr_status); 
#endif
	    	    

	    /* sending a message to the event manager with the returned handle from VGC
	       to be stored at the item of this connetcion */ 
	    memset(&msg, 0, sizeof(msg));
	    msg.type = E_MS_VGC_MSG_TYPE_ABR_CREATE_SESSION_DONE;
	    msg.vgc_abr_handle = vgc_abr_handle;
	    msg.xcon = p_req->xcon;

	    /* sending a msg to the event mgr back in order to store the vgc_abr session handle in Item */
	    EVENTMGR::CallNfyFunc(MsVgcEventMgrCallback, NULL, &msg, sizeof(msg));
	    break;

	case E_MS_VGC_MSG_TYPE_ABR_SET_DATA_BLOB:

	    p_ecm = ((char*)nfy_data.data.nfy_requested_data.p_arg)+sizeof(MS_VGC_MSG);	    	    	    


	    /*----- build the TLV for the session configure call ----*/
	    memset(descriptors_buffer, 0, MAX_TLV_BUFFER_LENGTH);
	    
	    blob_instructions_flags = 0;

	    if(p_req->ecm_flags.first_data_blob == XTRUE)
	    {
		XDEBUG_TRACE1_0("first_data_blob ECM flag is set");
		blob_instructions_flags |= VGC_ABR_CONTENT_START_FLAG;
	    }
	    
	    if(p_req->ecm_flags.is_content_lost == XTRUE)
	    {
		XDEBUG_TRACE1_0("is_content_lost ECM flag is set");
		blob_instructions_flags |= VGC_ABR_CONTENT_DATA_LOST_FLAG;
	    }

	    if(p_req->ecm_flags.is_content_jump == XTRUE)
	    {
		XDEBUG_TRACE1_0("is_content_jump ECM flag is set");
		blob_instructions_flags |= VGC_ABR_CONTENT_JUMP_FLAG;
	    }
	    	    
	    tlv_pointer = 0;

	    descriptors_buffer[tlv_pointer] = VGC_ABR_DATA_INSTRUCTIONS_DESC_TAG;
	    descriptors_buffer[tlv_pointer+1] = sizeof(blob_instructions_flags);
	    UlongToFourBytes((unsigned char*)&descriptors_buffer[tlv_pointer+2],
			     (unsigned long*)&blob_instructions_flags);

	    tlv_pointer += descriptors_buffer[tlv_pointer+1] + 2; /* next location in the descriptors_buffer buffer is: (size of the previwes TLV payload + tag and length 2 bytes) */ 	   

	    descriptors_buffer[tlv_pointer] =  VGC_ABR_DATA_FORMAT_DESC_TAG; 
	    descriptors_buffer[tlv_pointer+1] = 1;
	    descriptors_buffer[tlv_pointer+2] = (unsigned char)VGC_ABR_TS_PACKET_DATA_FORMAT;
	    
	    /*afisher: @todo in the future add here a "VGC_ABR_DATA_INFO_DESC_TAG" descriptor 
	      to pass a coocky to be return in a CASI object in case of CA problem */ 
	    
	    /*afisher: @todo in the future VGC should add a new descriptor to contain the packet number.
	      this support will be added for the PVR WP*/	   
	    
	    tlv_pointer += descriptors_buffer[tlv_pointer+1] + 2; /* next location in the descriptors_buffer buffer is: (size of the previwes TLV payload + tag and length 2 bytes) */
	    
	    actual_tlv_buffer_length = tlv_pointer;

	    XDEBUG_TRACE1_1("Calling VGC_ABR_Session_SetDataBlob, handle=%d", p_req->vgc_abr_handle);
	    
	    MSUTILS::PrintPacket(ecm_title,
				(char *)p_ecm,
				p_req->ecm_size);	
#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	    vgc_abr_status = VGC_ABR_Session_SetDataBlob (p_req->vgc_abr_handle,
							  (uint8_t*) p_ecm, 
							  (uint32_t)p_req->ecm_size,
							  descriptors_buffer,
							  (uint32_t)actual_tlv_buffer_length);
	    MS_ASSERT(vgc_abr_status == VGC_ABR_STATUS_OK);
	    XDEBUG_TRACE1_1("from VGC_ABR_Session_SetDataBlob(), vgc_abr_status=%d", vgc_abr_status);
#endif	    
	    
	    break;
	    
	case E_MS_VGC_MSG_TYPE_ABR_DESTROY_SESSION:
#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	    vgc_abr_status = VGC_ABR_Session_DestroyObject (p_req->vgc_abr_handle);	
	    MS_ASSERT(vgc_abr_status == VGC_ABR_STATUS_OK);	    
	    XDEBUG_TRACE1_1("from VGC_ABR_Session_DestroyObject(), vgc_abr_status=%d", vgc_abr_status);
#endif	
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_TERM:
#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	    vgc_abr_status = VGC_ABR_Term();
	    MS_ASSERT(vgc_abr_status == VGC_ABR_STATUS_OK);
	    XDEBUG_TRACE1_1("from VGC_ABR_Term(), vgc_abr_status=%d", vgc_abr_status);
#endif
	    break;

#ifdef ENABLE_SCRAMBLE_ABR

	case E_MS_VGC_MSG_TYPE_ABR_VOD_INIT:
#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	    vgc_pec_status = VGC_PEC_Init();
	    MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK);
#endif
	    break;
	    
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_CONFIGURE_SESSION:
#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	    vgc_pec_status = VGC_PEC_PreEnc_CreateObject(&vgc_pec_handle);
	    MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK);

	    vgc_pec_status = VGC_PEC_PreEnc_SetCookie(vgc_pec_handle,
						      (void*)p_req->p_item);
	    MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK);
	    
	    vgc_pec_status = VGC_PEC_PreEnc_SetClientNotify (vgc_pec_handle, MsVgcPecCallback);
	    MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK);

	    vgc_pec_status = VGC_PEC_PreEnc_SetSessionID (vgc_pec_handle, MS_VGC_PEC_SESSION_ID);
	    MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK);
	    
	    vgc_pec_status = VGC_PEC_PreEnc_SetSessionType (vgc_pec_handle, VGC_PEC_SESSION_TYPE_PULL_VOD);
	    MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK);

#else
	    vgc_pec_handle = 0xc0fee;
#endif

	    
	    /* sending a message back to the event manager with the returned handle from VGC
	       to be stored at the item of this connetcion */ 
	    memset(&msg, 0, sizeof(msg));
	    msg.type = E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_SESSION_DONE;
	    msg.vgc_abr_vod_handle = vgc_pec_handle;
	    msg.p_item = p_req->p_item;
	    
	    /* sending a msg to the event mgr back in order to store the vgc_abr session handle in Item */
	    EVENTMGR::CallNfyFunc(MsVgcEventMgrCallback, NULL, &msg, sizeof(msg));
	    break;
	    
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION:	    

        /*----- build the TLV for the start session call ----*/
	    memset(descriptors_buffer,0, sizeof(descriptors_buffer));

	    tlv_pointer = 0;
	    XDEBUG_TRACE1_1("VOD source_locator goes to VGC is %lu", p_req->vod_locator_handle);

	    descriptors_buffer[tlv_pointer] = VGC_PEC_URI_SYSTEM_LOCATOR_DESCRIPTOR_TAG;
	    descriptors_buffer[tlv_pointer+1] = sizeof(p_req->vod_locator_handle);
	    UlongToFourBytes((unsigned char*)&descriptors_buffer[tlv_pointer+2],
			     (unsigned long*)&p_req->vod_locator_handle);	    
	    
	    tlv_pointer += descriptors_buffer[tlv_pointer+1] + 2; /* next location in the descriptors_buffer buffer is: (size of the previews TLV payload + tag and length 2 bytes) */ 	   	    

	    actual_tlv_buffer_length = tlv_pointer;		

#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	    MsVgcSemReleaseNeeded = XTRUE;
	    vgc_pec_status =  VGC_PEC_PreEnc_StartSession (p_req->vgc_abr_vod_handle,
							   descriptors_buffer,
							   actual_tlv_buffer_length);	    
	    MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK);

	    if(vgc_pec_status == VGC_PEC_STATUS_OK)
	    {

		XDEBUG_TRACE1_0("Taking MsVgcSynSem");
		/* waiting on semaphore until VGC_PEC calling our cvallback to signal that this operation was done */
		MS_PORT_AcquireSemaphore(MsVgcSynSem);        
		XDEBUG_TRACE1_0("MsVgcSynSem was released");
		/* clean the descriptors buffer before passing it oi VGC to be filled */
		memset(descriptors_buffer, 0, sizeof(descriptors_buffer));
		
		status_descriptors_length = sizeof(descriptors_buffer);
		
		/* once this operation done we can call VGC to ask the result */
		if (VGC_PEC_SESSION_STATUS_OK != VGC_PEC_PreEnc_GetStatus(p_req->vgc_abr_vod_handle,
									   descriptors_buffer,
									   (uint32_t*)&status_descriptors_length))
		{
		    MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK);
		}
	    }
#endif
	    
	    /* parsing the status descriptor */
	    /* afisher: @todo !!!!!!!!! defined in document: VERN3-API-1021-VideoGuard_Pre-Encrypted_Content_Clien*/

	    /* sending a message back to the event manager */ 
	    memset(&msg, 0, sizeof(msg));
	    msg.type = E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION_DONE;
	    msg.p_item = p_req->p_item;
	    
	    /* afisher: @todo pass the status to ms_fusion back and failure the activity if failed */
	    /* sending a msg to the event mgr back in order to store the vgc_abr session handle in Item */
	    EVENTMGR::CallNfyFunc(MsVgcEventMgrCallback, NULL, &msg, sizeof(msg));

	    break;

	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION:

	    memset(descriptors_buffer,0, sizeof(descriptors_buffer));

	    tlv_pointer = 0;

	    descriptors_buffer[tlv_pointer] = VGC_PEC_SESSION_INFO_DESC_TAG;
	    descriptors_buffer[tlv_pointer+1] = sizeof(p_req->xcon);
	    UlongToFourBytes((unsigned char*)&descriptors_buffer[tlv_pointer+2],
			     (unsigned long*)&p_req->xcon);	    
	    
	    tlv_pointer += descriptors_buffer[tlv_pointer+1] + 2; /* next location in the descriptors_buffer buffer is: (size of the previwes TLV payload + tag and length 2 bytes) */ 	   
	    
	    /* asserting if the high part of the position is not zero as verifier takes only 4 bytes !! */
	    MS_ASSERT(MSUTILS::XI64Hi(&p_req->position64) == 0);

	    position64_low = MSUTILS::XI64Low(&p_req->position64);
	    
	    descriptors_buffer[tlv_pointer]   = VGC_PEC_POSITION_DESC_TAG;
	    descriptors_buffer[tlv_pointer+1] = sizeof(position64_low);
	    UlongToFourBytes((unsigned char*)&descriptors_buffer[tlv_pointer+2],
			     (unsigned long*)&position64_low);	    
	    
	    tlv_pointer += descriptors_buffer[tlv_pointer+1] + 2; /* next location in the descriptors_buffer buffer is: (size of the previwes TLV payload + tag and length 2 bytes) */ 	   

	    descriptors_buffer[tlv_pointer]   = VGC_PEC_SPEED_DESC_TAG;
	    descriptors_buffer[tlv_pointer+1] = sizeof(p_req->speed) + sizeof(p_req->play_direction);
	    descriptors_buffer[tlv_pointer+2] = p_req->speed;
	    descriptors_buffer[tlv_pointer+3] = p_req->play_direction;
	    
	    tlv_pointer += descriptors_buffer[tlv_pointer+1] + 2; /* next location in the descriptors_buffer buffer is: (size of the previwes TLV payload + tag and length 2 bytes) */ 	   

	    actual_tlv_buffer_length = tlv_pointer;		
	    
	    MsVgcSemReleaseNeeded = XFALSE;

	    XDEBUG_TRACE1_1("caling VGC to set position. position=%lu", position64_low);
#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	    vgc_pec_status = VGC_PEC_PreEnc_SetPlayPosition (p_req->vgc_abr_vod_handle,
							     descriptors_buffer,
							     actual_tlv_buffer_length);	    
	    MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK);
#endif
	    
	    /* the next code is commented out as we're not waiting on sem to the setplayposition call to be done, so we can't call GetStatus yet */
/* clean the descriptors buffer before passing it oi VGC to be filled */
	    /* memset(descriptors_buffer, 0, sizeof(descriptors_buffer)); */
	    
/* 	    /\* once this operation done we can call VGC to ask the result *\/ */
/* 	    status_descriptors_length = sizeof(descriptors_buffer); */
/* 	    if (VGC_PEC_SESSION_STATUS_OK !=  VGC_PEC_PreEnc_GetStatus(p_req->vgc_abr_vod_handle, */
/* 									descriptors_buffer, */
/* 									(uint32_t*)&status_descriptors_length)) */
/* 	    { */
/* 		MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK); */
/* 	    }	    */
	    /* parsing the status descriptor */
	    /* afisher: @todo !!!!!!!!! defined in document: VERN3-API-1021-VideoGuard_Pre-Encrypted_Content_Clien*/


	    /* sending a message back to the event manager if CB is needed*/
	    if(p_req->is_CB_needed == XTRUE)
	    { 
		memset(&msg, 0, sizeof(msg));
		msg.type = E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION_DONE;
		msg.p_item = p_req->p_item;
		EVENTMGR::CallNfyFunc(MsVgcEventMgrCallback, NULL, &msg, sizeof(msg));
	    }

	    break;
	case E_MS_VGC_MSG_TYPE_ABR_VOD_DESTROY_SESSION:
#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
	    vgc_pec_status = VGC_PEC_PreEnc_StopSession (p_req->vgc_abr_vod_handle);
	    MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK);	    
	    
	    vgc_pec_status =VGC_PEC_PreEnc_DestroyObject(p_req->vgc_abr_vod_handle);		
	    MS_ASSERT(vgc_pec_status == VGC_PEC_STATUS_OK);
#endif
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_VOD_TERM:
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION_DONE:
#else /* no ENABLE_SCRAMBLE_ABR */

	case E_MS_VGC_MSG_TYPE_ABR_VOD_INIT:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_CONFIGURE_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_DESTROY_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_TERM:

#endif /* ENABLE_SCRAMBLE_ABR */
	case E_MS_VGC_MSG_TYPE_ABR_CREATE_SESSION_DONE:
	    MS_ASSERT("shouldn't reached here");
	    break;
	case E_MS_VGC_MSG_TYPE_INVALID:
	case E_MS_VGC_MSG_TYPE_LAST:
	    MS_ASSERT("invalid message");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void MS_VGC::MsVgcEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsVgcEventMgrCallback");

    MS_VGC_MSG  	*p_req = NULL;
    ITEM        	*p_item;	/* pointer to item is neeeded in order to save per connection data like VGS session handle */
    ITEM_VARIABLE 	 item_var;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(MS_VGC_MSG));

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
	case E_MS_VGC_MSG_TYPE_INVALID:
	case E_MS_VGC_MSG_TYPE_LAST:
	    MS_ASSERT("invalid message");
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_CREATE_SESSION_DONE:
	    p_item = ITEM_MGR::GetItemByXcon(p_req->xcon);
	    
	    item_var.type 		     = E_ITEM_VAR_TYPE_VGC_ABR_HANDLE;
	    item_var.u.vgc_abr_handle.handle = p_req->vgc_abr_handle;
	    p_item->SetVariable(&item_var);
	    break;

#ifdef ENABLE_SCRAMBLE_ABR
	case E_MS_VGC_MSG_TYPE_ABR_VOD_INIT:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_CONFIGURE_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_DESTROY_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_TERM:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION:
	    MS_ASSERT("shouldn't reached here");
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_SESSION_DONE:
	    p_item = p_req->p_item;
	    
	    item_var.type 		     	 = E_ITEM_VAR_TYPE_VGC_ABR_VOD_HANDLE;
	    item_var.u.vgc_abr_vod_handle.handle = p_req->vgc_abr_vod_handle;
	    p_item->SetVariable(&item_var);
	    
	    XDEBUG_TRACE1_1("item_var.u.vgc_abr_vod_handle.handle = %x", 
			    item_var.u.vgc_abr_vod_handle.handle);

	    if(InternalMsVgcNfyFunc != NULL)
	    {
		InternalMsVgcNfyFunc(p_item,
				     MS_VGC_ACTION_TYPE_CREATE_VOD_SESSION_DONE);
	    }
	    else
	    {
		MS_ASSERT_ZERO("no MS_vgc internal callback function set");
	    }
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION_DONE:
	    p_item = p_req->p_item;
	    if(InternalMsVgcNfyFunc != NULL)
	    {
		InternalMsVgcNfyFunc(p_item,
				     MS_VGC_ACTION_TYPE_START_VOD_SESSION_DONE);	    	  
	    }
	    else
	    {
		MS_ASSERT_ZERO("no MS_vgc internal callback function set");
	    }	    
	    break;
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION_DONE:
	    p_item = p_req->p_item;

	    if(InternalMsVgcNfyFunc != NULL)
	    {
		InternalMsVgcNfyFunc(p_item,
				 MS_VGC_ACTION_TYPE_SET_VOD_PLAY_POSITION_DONE);	    	  		
	    }
	    else
	    {
		MS_ASSERT_ZERO("no MS_vgc internal callback function set");
	    }
	    break;

#else /* no ENABLE_SCRAMBLE_ABR */

	case E_MS_VGC_MSG_TYPE_ABR_VOD_INIT:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_CONFIGURE_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_DESTROY_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_TERM:
	    MS_ASSERT("shouldn't reached here");
	    break;
#endif /* ENABLE_SCRAMBLE_ABR */
    }
    return;
}

#else /* no (defined(ENABLE_VGC) || defined(ENABLE_SCRAMBLE_ABR)) */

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
	case E_MS_VGC_MSG_TYPE_ABR_VOD_DESTROY_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_INIT:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_TERM:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION_DONE:
	    MS_ASSERT("shouldn't reached here");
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
	case E_MS_VGC_MSG_TYPE_ABR_CREATE_SESSION_DONE:
	    MS_ASSERT("shouldn't reached here");
	    break;
    }    
}

/*---------------------------------------------------------------------------*/
void MS_VGC::MsVgcEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsVgcEventMgrCallback");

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
	case E_MS_VGC_MSG_TYPE_ABR_CREATE_SESSION_DONE:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_INIT:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_CREATE_CONFIGURE_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_START_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_DESTROY_SESSION:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_TERM:
	case E_MS_VGC_MSG_TYPE_ABR_VOD_SET_PLAY_POSITION:
	    MS_ASSERT("shouldn't reached here");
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

	case E_MS_VGC_MSG_TYPE_INVALID:
	case E_MS_VGC_MSG_TYPE_LAST:
	    MS_ASSERT("invalid message");
	    break;
    }
    return;
}

#endif /* #if (defined(ENABLE_VGC) || defined(ENABLE_SCRAMBLE_ABR)) */



#ifdef ENABLE_SCRAMBLE_ABR

/*---------------------------------------------------------------------------*/
#if !(defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD))
VGC_PEC_STATUS MS_VGC::MsVgcPecCallback (VGC_PEC_HANDLE obj_handle)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MsVgcPecCallback");

    XDEBUG_TRACE1_0("in");
    
/*     /\* do we need this coockie here at all ?? *\/ */
/*     VGC_PEC_PreEnc_GetCookie (obj_handle, (void*)p_item); */
    
    if(MsVgcSemReleaseNeeded ==  XTRUE)
    {    
	XDEBUG_TRACE1_0("releaseing the MsVgcSynSem");
	MS_PORT_ReleaseSemaphore(MsVgcSynSem);
    }
    else
    {
	MsVgcSemReleaseNeeded = XTRUE;
    }
    
    return VGC_PEC_STATUS_OK;
    
}
#endif
#endif

/*---------------------------------------------------------------------------*/
void MS_VGC::UlongToFourBytes (unsigned char *bts,
			       unsigned long *val) 
{
    bts[0] = (unsigned char) ((*val & 0xFF000000) >> 24);
    bts[1] = (unsigned char) ((*val & 0x00FF0000) >> 16);
    bts[2] = (unsigned char) ((*val & 0x0000FF00) >> 8);
    bts[3] = (unsigned char)  (*val & 0x000000FF);

    return;
}

void MS_VGC::Generate5BytesLength (unsigned char *p_5_length_bytes,
				   unsigned long  actual_size) 
{
    p_5_length_bytes[0] = (unsigned char) (0);
    p_5_length_bytes[1] = (unsigned char) ((actual_size & 0xFF000000) >> 24);
    p_5_length_bytes[2] = (unsigned char) ((actual_size & 0x00FF0000) >> 16);
    p_5_length_bytes[3] = (unsigned char) ((actual_size & 0x0000FF00) >> 8);
    p_5_length_bytes[4] = (unsigned char)  (actual_size & 0x000000FF);

    return;
}

uint32_t MS_VGC::TranslateInjectionMode(VGC_ABR_INJECTION_MODE mode)
{
#if (defined(ENABLE_VGC) || defined(ENABLE_SCRAMBLE_ABR))

    XDEBUG_DEFINE_FUNC_INFO_STATIC("TranslateInjectionMode");
    uint32_t vgc_mode = VGC_ABR_CONTINOUS_INJECTION_MODE; /* default */

    switch (mode)
    {
	case E_VGC_ABR_INJECTION_MODE_INVALID:
	case E_VGC_ABR_INJECTION_MODE_LAST:
	    MS_ASSERT("invalid injection mode");
	    break;
	case E_VGC_ABR_INJECTION_MODE_CONTINUOUS:
	    vgc_mode = VGC_ABR_CONTINOUS_INJECTION_MODE;
	    break;
	case E_VGC_ABR_INJECTION_MODE_SINGLE_SHOT:
	    vgc_mode = VGC_ABR_SINGLE_SHOT_INJECTION_MODE;
	    break;
    }
    return vgc_mode;

#else
    return 0;
#endif /* (defined(ENABLE_VGC) || defined(ENABLE_SCRAMBLE_ABR)) */
}

/** @} end addtogroup ms_vgc
 */


