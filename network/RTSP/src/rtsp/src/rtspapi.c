/*****************************************************************************
*  Copyright (c) 1996-2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  METRO
*  Task/Module Name    : RTSP CLIENT
*  File Name           : rtspapi.c
*  Author              :  Mohammed Nazeel
*  Originated          :  
*
*  Description         : RTSP API's
*                               
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  
*
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"
#include "rtspos.h"
#include "rtspapi.h"
#include "rtspmain.h"
#include "rtspdef.h"
#include "rtspasx.h"


extern uint32_t RTSP_MESSAGE_QUEUE_TAG;
//#define RTSP_MOCKED
/* Add the mocked define as reqd */
/* RTSP Session Handling API's */

/*******************************************************************************
 *
 *  Function Name : RtspCreateHandle
 *  Description      : This functions creates the session_handle 
 *
 *  Parameters      : uint32_t  *session_handle: will contain reference to the session
 *                         
 *  Changes          :
 *  Returns            : uint16_t    0 if ok.
 *                           RTSP_ERR_MAX_SESSIONS in case of session handle creation failure
 *
 ******************************************************************************/

uint16_t RTSPCreateHandle(uint32_t *session_handle)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    
    *session_handle=RtspSessionCreate();
    if( NULL != session_handle)
    {
        if(!*session_handle)
        {
            status =(uint16_t)RTSP_ERR_MAX_SESSIONS;
            RTSP_DEBUG_ERROR(("\n RTSP Create Handle error  RTSP_ERR_MAX_SESSIONS\n "));
        }
        else
        {
            RTSP_DEBUG_TRACE(("\nIn RTSPCreateHandle : session handle = %d \n",*session_handle));
            SetSessionTable(*session_handle);
        }
    }
    else
    {
        status = (uint16_t)RTSP_ERR_INVALID_SESSION;
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : RtspSessionCreate
 *  Description   : This functions initiates the client server communication and a session with server
 *                       will be setup.
 *
 *  Parameters    : uint32_t  session_handle: contains previously created session_handle
 *                         RTSP_CONFG_PARAMS * configuration : the configuration params.
 *                         RTSP_RESPONSE_CB  Call back function for notifications.
 *  Changes       :
 *  Returns       : uint16_t    0 if ok.
 *
 ******************************************************************************/

uint16_t RTSPCreateSession (uint32_t session_handle, RTSP_CONFG_PARAMS * configuration, RTSP_RESPONSE_CB cb_fn_ptr)
{

	uint16_t status=RTSP_ERR_OK;
	RTSP_PAYLOAD payload;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Create Session : session handle = %d \n",session_handle));
	
	if(IsSessionHandleValid(session_handle))
		{

			status=RegisterResponseCallback(session_handle, cb_fn_ptr);
			if( configuration->asx_file!=NULL&& configuration->asx_file_size!=0)
				{
					void * asx_file_ptr;
					asx_file_ptr=RTSPMalloc(configuration->asx_file_size);
					memcpy(asx_file_ptr,configuration->asx_file,configuration->asx_file_size);
					status=RtspUpdateASXFileBuffer(session_handle,configuration->asx_file,configuration->asx_file_size);
					if(status==RTSP_ERR_OK)
						{
							uint8_t init_entry=1;
							PLST_ENTRY playlist;
							status= RtspASXPlaylistFileParser(configuration->asx_file,&init_entry, &playlist);
							if(status==RTSP_ERR_OK)
								{
				                                    uint8_t i;
									if(playlist.no_entries>=MAX_NUMBER_OF_SERVERS)
										{
											playlist.no_entries=MAX_NUMBER_OF_SERVERS;
										}
									for(i=0;i<playlist.no_entries;i++)
										{
											status=RtspUpdateAsxContentUrls(session_handle,playlist.url[i],playlist.priority[i]);
										}
								}
							else
								{
									RTSP_DEBUG_ERROR(("\n RTSP Create Session RtspASXPlaylistFileParser error  %d\n ",status));
									return status;
								}
						
						}
					else
						{
							RTSP_DEBUG_ERROR(("\n RTSP Create Session RtspUpdateASXFileBuffer error  %d\n ",status));
							return status;
						}
				}
			else
				{
					status=RtspSetContentUrl(session_handle, configuration->urls, configuration->url_count);
					if(status!=RTSP_ERR_OK)
						{
							RTSP_DEBUG_ERROR(("\n RTSP Create Session RtspSetContentUrl error  %d\n ",status));
							return status;
						}
				}
			status=RtspCopyConfigurationParameters(session_handle, configuration);
			if(status==RTSP_ERR_OK)
				{
					payload.event=EV_RTSP_CREATE_SESSION;
					payload.pld.create_session.session_handle=session_handle;
					if(configuration->is_synchronous)
						{
							RtspSetSynch(session_handle,_TRUE);
						}
							status=RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG,  (const char *)&payload, sizeof(RTSP_PAYLOAD), 0);
							if(status==RTSP_ERR_OK)
								{
									if(configuration->is_synchronous)
										{
											RtspWaitOnSemaphore(session_handle);
											status=RtspGetStatus(session_handle);
											if(status!=RTSP_ERR_OK) /* if Session creation failed , destroy the session here itself */
												{
													RtspDestroySession(session_handle,_TRUE);
													ResetSessionTable(session_handle);
													RTSP_DEBUG_ERROR(("\n RTSP Create Session  error  %d\n ",status));
												}
										}
								}
							else
								{
									RTSP_DEBUG_ERROR(("\n RTSP Create Session RTSPMessageQueuePost error  %d\n ",status));
									return status;
								}
				}
			else
				{
					RTSP_DEBUG_ERROR(("\n RTSP Create Session RtspCopyConfigurationParameters error  %d\n ",status));
					return status;
				}
		}
	else
		{
			status =RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSP Create Session error  RTSP_ERR_INVALID_SESSION\n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP Create Session  status = %d\n   ",status));
	return status;

}

/*******************************************************************************
 *
 *  Function Name : RTSPSetSessionURL
 *  Description   : This function sets the list of content (video/audio) URL, using which
 *                       the RTSP client connects to the URL which has the highest priority,
 *                       and goes in the decreasing order of the priority.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        Content_URL *cont_url_list : list of urls
 *                        uint8_t  cont_url_list_len : the no of urls
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RTSPUpdateSessionURLList (uint32_t session_handle, URL_ACTION mode,Content_URL *cont_url_list, uint8_t  cont_url_list_len )
{

	uint16_t status=RTSP_ERR_OK;
	uint32_t i;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Set Session Url : session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			switch(mode)
				{
					case RTSP_URL_REMOVE:
					for(i=0;i<cont_url_list_len;i++)
						{
							cont_url_list->rtsp_url=NULL;
							cont_url_list++;
						}
					break;

					case RTSP_URL_REMOVE_ALL:
					cont_url_list=NULL;
					break;
					default:
						RTSP_DEBUG_ERROR(("\n RTSPUpdateSessionURLList error  Unhandled Mode : %d\n",mode));
					break ;

				}
			status =  RtspSetContentUrl(session_handle, cont_url_list,cont_url_list_len);
			if(status!=RTSP_ERR_OK)
				{
					RTSP_DEBUG_ERROR(("\n RTSPUpdateSessionURLList RtspSetContentUrl error %d\n ",status));
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPUpdateSessionURLList error  RTSP_ERR_MAX_SESSIONS\n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP Set Session URL   status = %d\n ",status));
	return status;

}

/*******************************************************************************
 *
 *  Function Name : RTSPSetSessionConfigurationParameter
 *  Description   : This API is used to update the session parameter after initial configuration
 *                        has happened. This provides the mechanism for updating the individual
 *                        configuration parameter, which will overwrite the existing configuration information.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        PARAM_TYPE parameter : Configuration param type
 *                        void * value : The value to be set.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RTSPSetSessionConfigurationParameter (uint32_t  session_handle, PARAM_TYPE parameter, void * value)
{

	uint16_t status=RTSP_ERR_OK;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Session_Configuration_Parameter : session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			if(parameter==SYNC_ASYNC_FLAG)
				{
				       uint8_t *val;
					val=(uint8_t *)value;
					RtspSetSynch(session_handle, *val);
				}
			else
				{
					status= RtspSetSessionConfigurationParameter( session_handle, parameter,  value);
					if(status!=RTSP_ERR_OK)
						{
							RTSP_DEBUG_ERROR(("\n RTSPSetSessionConfigurationParameter RtspSetSessionConfigurationParameter error %d\n ",status));
						}
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPSetSessionConfigurationParameter RTSP_ERR_INVALID_SESSION \n "));
		
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP Session_Configuration_Parameter   status = %d\n ",status));
	return status;

}

/*******************************************************************************
 *
 *  Function Name : RTSPDestroySession
 *  Description   : This function will destroy the particular session with server and
 *                       session handle is made invalid.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RTSPDestroySession (uint32_t  session_handle)
{

	uint16_t status=RTSP_ERR_OK;
	RTSP_PAYLOAD payload;
	/* CQ587507 */
	uint8_t is_synch=0; 
	
	RTSP_DEBUG_TRACE(("\nEntering RTSP Destroy_Session: session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			payload.event=EV_RTSP_STOP_SESSION;
			payload.pld.stop_session.session_handle=session_handle;
			/* CQ587507: check for synch before doing post, RTSP task is of higher priority than Player
			     there is a less chance that RTSP resets the session handle before player proceeds after posting
			     STOP_SESSION, hence get is_synch before posting a message*/
			is_synch = RtspIsSynch(session_handle);
			status=RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG,(const char *)&payload, sizeof(RTSP_PAYLOAD), 0);
			if(status==RTSP_ERR_OK)
				{
					if( (uint8_t)_TRUE == is_synch )
						{
							RtspWaitOnSemaphore(session_handle);
							status=RtspGetStatus(session_handle);
							if(status!=RTSP_ERR_OK)
								{
									RTSP_DEBUG_ERROR(("\n RTSPDestroySession error %d\n ",status));
								}
							ResetSessionTable(session_handle);
						}
				}
			else
				{
					RTSP_DEBUG_ERROR(("\n RTSPDestroySession RTSPMessageQueuePost error %d\n ",status));
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPDestroySession RTSP_ERR_INVALID_SESSION \n "));

		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP Destroy_Session   status = %d\n",status));
	return status;

}


/*RTSP Stream Controlling API's */

/*******************************************************************************
 *
 *  Function Name : RTSPPlayEx
 *  Description   : This function starts the playback by sending the PLAY request to the server .
 *                        It can perform all kinds of trickmodes and accepts position also as input.
 *
 *  Parameters    :uint32_t  session_handle: reference to the session.
 *                        uint32_t  position : position in the stream.
 *                        int32_t offset  :  offset from the position.
 *                        uint32_t  duration :  duration of playback
 *                        int32_t  scale_num  : numerator of scale parameter. ( + for FF, - for FB)
 *                        uint32_t  scale_denom  :  denominator of scale parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RTSPPlayEx(uint32_t session_handle, PLAY_EX play)
{

	uint16_t status=RTSP_ERR_OK;
	RTSP_PAYLOAD payload;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Play Ex: session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			payload.event=EV_RTSP_PLAY_EX;
			payload.pld.play_ex.session_handle=session_handle;
			payload.pld.play_ex.play=play;

			status=RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG, (const char *)&payload, sizeof(RTSP_PAYLOAD), 0);
			if(status==RTSP_ERR_OK)
				{
					if(RtspIsSynch(session_handle))
						{
							RtspWaitOnSemaphore(session_handle);
							status=RtspGetStatus(session_handle);
							if(status!=RTSP_ERR_OK)
								{
									RTSP_DEBUG_ERROR(("\n RTSPPlayEx error %d\n ",status));
								}
						}
				}
			else
				{
					RTSP_DEBUG_ERROR(("\n RTSPPlayEx RTSPMessageQueuePost error %d\n ",status));
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPPlayEx RTSP_ERR_INVALID_SESSION \n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP Play Ex  status = %d\n",status));
	return status;

}

/*******************************************************************************
 *
 *  Function Name : RTSPStartPlay
 *  Description   : This function starts the playback by sending the PLAY request to the server .
 *
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RTSPStartPlay (uint32_t session_handle)
{

	uint16_t status=RTSP_ERR_OK;
	RTSP_PAYLOAD payload;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Start Play: session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			payload.event=EV_RTSP_START_PLAY;
			payload.pld.start_play.session_handle=session_handle;
			status=RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG, (const char *)&payload, sizeof(RTSP_PAYLOAD), 0);
			if(status==RTSP_ERR_OK)
				{
					if(RtspIsSynch(session_handle))
						{
							RtspWaitOnSemaphore(session_handle);
							status=RtspGetStatus(session_handle);
							if(status!=RTSP_ERR_OK)
								{
									RTSP_DEBUG_ERROR(("\n RTSPStartPlay error %d\n ",status));
								}
						}
				}
			else
				{
					RTSP_DEBUG_ERROR(("\n RTSPStartPlay RTSPMessageQueuePost error %d\n ",status));
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPStartPlay RTSP_ERR_INVALID_SESSION \n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP Start Play  status = %d\n",status));
	return status;

}

/*******************************************************************************
 *
 *  Function Name : RTSPPause
 *  Description   : This function will freeze the current playback by sending the PAUSE
 *                        request to the server .
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RTSPPause (uint32_t  session_handle)
{

	uint16_t status=RTSP_ERR_OK;
	RTSP_PAYLOAD payload;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Pause: session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			payload.event=EV_RTSP_PAUSE;
			payload.pld.pause.session_handle=session_handle;
			status=RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG,(const char *)&payload, sizeof(RTSP_PAYLOAD), 0);
			if(status==RTSP_ERR_OK)
				{
					if(RtspIsSynch(session_handle))
						{
							RtspWaitOnSemaphore(session_handle);
							status=RtspGetStatus(session_handle);
							if(status!=RTSP_ERR_OK)
								{
									RTSP_DEBUG_ERROR(("\n RTSPPause error %d\n ",status));
								}
						}
				}
			else
				{
					RTSP_DEBUG_ERROR(("\n RTSPPause RTSPMessageQueuePost error %d\n ",status));
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPPause RTSP_ERR_INVALID_SESSION \n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP Pause  status = %d\n",status));
	return status;

}

/*******************************************************************************
 *
 *  Function Name : RTSPSetScale
 *  Description   : TThis function will request the fast forwarding of the Playback media
 *                        by sending the PLAY request to the server.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        int32_t  scale_num  : numerator of scale parameter.
 *                        uint32_t  scale_denom  :  denominator of scale parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RTSPSetScale (uint32_t  session_handle,int32_t scale_num,uint32_t scale_denom)
{

	uint16_t status=RTSP_ERR_OK;
	RTSP_PAYLOAD payload;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Set Scale: session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			payload.event=EV_RTSP_SET_SCALE;
			payload.pld.set_scale.session_handle=session_handle;
			payload.pld.set_scale.scale_num=scale_num;
			payload.pld.set_scale.scale_denom=scale_denom;
			status=RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG, (const char *)&payload, sizeof(RTSP_PAYLOAD), 0);
			if(status==RTSP_ERR_OK)
				{
					if(RtspIsSynch(session_handle))
						{
							RtspWaitOnSemaphore(session_handle);
							status=RtspGetStatus(session_handle);
							if(status!=RTSP_ERR_OK)
								{
									RTSP_DEBUG_ERROR(("\n RTSPSetScale error %d\n ",status));
								}
						}
				}
			else
				{
					RTSP_DEBUG_ERROR(("\n RTSPSetScale RTSPMessageQueuePost error %d\n ",status));
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPSetScale RTSP_ERR_INVALID_SESSION \n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP Set Scale status = %d\n",status));
	return status;

}


/*******************************************************************************
 *
 *  Function Name : RTSPResumePlay
 *  Description   : This function will resume the playback by sending the PLAY
 *                        request to the server.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RTSPResumePlay (uint32_t  session_handle)
{

	uint16_t status=RTSP_ERR_OK;
	RTSP_PAYLOAD payload;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Resume Play: session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			payload.event= EV_RTSP_RESUME_PLAY;
			payload.pld.resume_play.session_handle=session_handle;
			status=RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG, (const char *)&payload, sizeof(RTSP_PAYLOAD), 0);
			if(status==RTSP_ERR_OK)
				{
					if(RtspIsSynch(session_handle))
						{
							RtspWaitOnSemaphore(session_handle);
							status=RtspGetStatus(session_handle);
							if(status!=RTSP_ERR_OK)
								{
									RTSP_DEBUG_ERROR(("\n RTSPResumePlay error %d\n ",status));
								}
						}
				}
			else
				{
					RTSP_DEBUG_ERROR(("\n RTSPResumePlay RTSPMessageQueuePost error %d\n ",status));
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPResumePlay RTSP_ERR_INVALID_SESSION \n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP Resume Play status = %d\n",status));
	return status;

}

/*******************************************************************************
 *
 *  Function Name : RTSPSetSpeed
 *  Description   : This function will speed up / down the stream ( Bitrate )
 *                        by sending the PLAY request to the server.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint8_t speed_num  : numerator of speed parameter.
 *                        uint8_t speed_denom  :  denominator of speed parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t  RTSPSetSpeed (uint32_t  session_handle, uint8_t speed_num, uint8_t speed_denom)
{

	uint16_t status=RTSP_ERR_OK;
	RTSP_PAYLOAD payload;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Set Speed: session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			payload.event=EV_RTSP_SET_SPEED;
			payload.pld.set_speed.session_handle=session_handle;
			payload.pld.set_speed.speed_num=speed_num;
			payload.pld.set_speed.speed_denom=speed_denom;
			status=RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG, (const char * )&payload, sizeof(RTSP_PAYLOAD), 0);
			if(status==RTSP_ERR_OK)
				{
					if(RtspIsSynch(session_handle))
						{
							RtspWaitOnSemaphore(session_handle);
							status=RtspGetStatus(session_handle);
							if(status!=RTSP_ERR_OK)
								{
									RTSP_DEBUG_ERROR(("\n RTSPSetSpeed error %d\n ",status));
								}
						}
				}
			else
				{
					RTSP_DEBUG_ERROR(("\n RTSPSetSpeed RTSPMessageQueuePost error %d\n ",status));
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPSetSpeed RTSP_ERR_INVALID_SESSION \n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP Set Speed status = %d\n",status));
	return status;

}


/*******************************************************************************
 *
 *  Function Name : RTSPSetPosition
 *  Description   : This function will set the play position as per user need.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        bool absolute_flag  : flag shows whether position value is absolute or relative
 *                        uint32_t position :  position value. for abs value in milli secs.. for relative refer rtsp icd.
 *			      int32_t offset : offset from position
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t  RTSPSetPosition(uint32_t  session_handle, bool absolute_flag,uint32_t position,int32_t offset)
{

	uint16_t status=RTSP_ERR_OK;
	RTSP_PAYLOAD payload;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Set Position: session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			payload.event=EV_RTSP_SET_POSITION;
			payload.pld.set_position.session_handle=session_handle;
			payload.pld.set_position.abs_flag=absolute_flag;
			payload.pld.set_position.position=position;
			payload.pld.set_position.offset=offset;
			status=RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG, (const char * )&payload, sizeof(RTSP_PAYLOAD), 0);
			if(status==RTSP_ERR_OK)
				{
					if(RtspIsSynch(session_handle))
						{
							RtspWaitOnSemaphore(session_handle);
							status=RtspGetStatus(session_handle);
							if(status!=RTSP_ERR_OK)
								{
									RTSP_DEBUG_ERROR(("\n RTSPSetPosition error %d\n ",status));
								}
						}
				}
			else
				{
					RTSP_DEBUG_ERROR(("\n RTSPSetPosition RTSPMessageQueuePost error %d\n ",status));
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPSetPosition RTSP_ERR_INVALID_SESSION \n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting  RTSP Set Position status = %d\n",status));
	return status;

}



/*******************************************************************************
 *
 *  Function Name : RTSPGetPositionUpdate
 *  Description   : This function will query the server for current position.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RTSPGetPositionUpdate (uint32_t  session_handle,uint32_t * position)
{

	uint16_t status=RTSP_ERR_OK;
	RTSP_PAYLOAD payload;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Get Position Update: session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			payload.event=EV_RTSP_POSITION_UPDATE;
			payload.pld.position_update.session_handle=session_handle;
			status=RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG, (const char *)&payload, sizeof(RTSP_PAYLOAD), 0);
			if(status==RTSP_ERR_OK)
				{
					if(RtspIsSynch(session_handle))
						{
							RtspWaitOnSemaphore(session_handle);
							status=RtspGetStatus(session_handle);
							if(status!=RTSP_ERR_OK)
								{
									RTSP_DEBUG_ERROR(("\n RTSPGetPositionUpdate error %d\n ",status));
								}
						}
				}
			else
				{
					RTSP_DEBUG_ERROR(("\n RTSPGetPositionUpdate RTSPMessageQueuePost error %d\n ",status));
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPGetPositionUpdate RTSP_ERR_INVALID_SESSION \n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP  Get Position Update  status = %d\n    ",status));
	return status;

}


/*******************************************************************************
 *
 *  Function Name : RTSPGetPlayBackWindowUpdate
 *  Description   : This function will get the current PlayBack Window update.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RTSPGetPlayBackWindowUpdate (uint32_t  session_handle)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_PAYLOAD payload;
    
    RTSP_DEBUG_TRACE(("\nEntering RTSPGetPlayBackWindowUpdate: session handle = %d \n",session_handle));
    if(IsSessionHandleValid(session_handle))
    {
        payload.event=EV_RTSP_WINDOW_UPDATE;
        payload.pld.window_update.session_handle=session_handle;
        status=RTSPMessageQueuePost(RTSP_MESSAGE_QUEUE_TAG, (const char *)&payload, sizeof(RTSP_PAYLOAD), 0);
        if(RTSP_ERR_OK == status)
        {
            if(RtspIsSynch(session_handle))
            {
                RtspWaitOnSemaphore(session_handle);
                status=RtspGetStatus(session_handle);
                if(status != (uint16_t)RTSP_ERR_OK)
                {
                    RTSP_DEBUG_ERROR(("\n RTSPGetPlayBackWindowUpdate error %d\n ",status));
                }
            }
        }
        else
        {
            RTSP_DEBUG_ERROR(("\n RTSPGetPlayBackWindowUpdate RTSPMessageQueuePost error %d\n ",status));
        }
    }
    else
    {
        status= (uint16_t)RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\n RTSPGetPlayBackWindowUpdate RTSP_ERR_INVALID_SESSION \n "));
    }
    RTSP_DEBUG_TRACE(("\nExiting RTSP  Get Window Update  status = %d\n    ",status));
    return status;

}



/*******************************************************************************
 *
 *  Function Name : RtspRegisterResponseCallback
 *  Description   : This function registers a callback, which will be called for each of the event
 *                       and response that are received by the RTSP client to notify the application.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        RTSP_RESPONSE_CB function_ptr : the function to be called
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RTSPRegisterResponseCallBack(uint32_t session_handle,RTSP_RESPONSE_CB function_ptr)
{

	uint16_t status= (uint16_t)RTSP_ERR_OK;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Register Response CallBack : session handle = %d \n",session_handle));
	if(IsSessionHandleValid(session_handle))
		{
			status=RegisterResponseCallback(session_handle,function_ptr);
			if(status!=RTSP_ERR_OK)
				{
					RTSP_DEBUG_ERROR(("\n RTSPRegisterResponseCallBack RegisterResponseCallback error %d\n ",status));
				}
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPRegisterResponseCallBack RTSP_ERR_INVALID_SESSION \n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP  Register Response CallBack status = %d\n  ",status));
	return status;

}

/*******************************************************************************
 *
 *  Function Name : RTSPGetSessionInformation
 *  Description   : This function retrieve session information listed in the INFOTYPE
 *
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        INFO_TYPE session_info_type
 *                        void *session_info
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RTSPGetSessionInformation (uint32_t session_handle,INFO_TYPE session_info_type, void *session_info)
{

	uint16_t status= (uint16_t)RTSP_ERR_OK;
	RTSP_DEBUG_TRACE(("\nEntering RTSP Get Session information : session handle = %d , INFOTYPE = %d\n",session_handle,session_info_type));
	if(IsSessionHandleValid(session_handle))
		{
#ifndef RTSP_MOCKED
			switch(session_info_type)
				{
					case RTSP_STATE:
					status=RtspGetStreamState(session_handle,  (STREAM_STATE *) session_info);
					break;

					case RTSP_SCALE:
					status=RtspGetStreamScale(session_handle, (int32_t *)session_info,(int32_t *)(((int32_t *)session_info)+1));
					break;

					case RTSP_SPEED:
					status=RtspGetStreamSpeed(session_handle, (uint8_t *)session_info,(uint8_t *)(((uint8_t *)session_info)+1));
					break;

					case CONTENT_DURATION:
					status=RtspGetContentDuration(session_handle,  (uint32_t *)session_info);
					break;

					case SESSION_ID:
					status=RtspGetSessionId(session_handle, (char_t *) session_info);
					break;

					case SESSION_TIMEOUT:
					status=RtspGetSessionTimeout(session_handle, (uint16_t *) session_info);
					break;

					case VENDOR_SPECIFIC_PARAMETERS:
					status=RtspGetVendorSpecificParameters(session_handle,(VENDOR_SPECIFIC_DATA *) session_info);
					break;

					case SERVER_IP:
					status=RTSP_ERR_NOT_SUPPORTED;
					break;

					case SSRC:
					status=RtspGetCurrentSSRCValue(session_handle,  (uint32_t *)session_info);
					break;

                    case SERVER_ERROR_CODE:
                    status=RtspGetLastServerErrorCode(session_handle,(uint32_t *)session_info);
                    break;
				}
			if(status!=RTSP_ERR_OK)
				{
					RTSP_DEBUG_ERROR(("\n RTSPGetSessionInformation error %d\n ",status));
				}
#endif
		}
	else
		{
			status=RTSP_ERR_INVALID_SESSION;
			RTSP_DEBUG_ERROR(("\n RTSPGetSessionInformation RTSP_ERR_INVALID_SESSION \n "));
		}
	RTSP_DEBUG_TRACE(("\nExiting RTSP  Get Session information status = %d\n ",status));
	return status;

}



