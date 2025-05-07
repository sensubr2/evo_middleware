/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD over IP
*  Task/Module Name    :  PLAYER
*  File Name           :  vcal_bb.c
*  Author              :  Felix J
*  Originated          :  April 29, 2006
*
*  Description         :  VOD Client Abstraction Layer 
*                         The VCAL implementation for BitBand COD Client.
*   
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.1  $$Author:   natarajanb  $$Date:   Aug 14 2007 13:39:56  $  
*
******************************************************************************/
#include <stdio.h>
#ifdef BB_VOD_CLIENT_USED
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdiipstr.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "hdiscart.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "Apiofs.h"
#include "api_cmm.h"
#include "apiplay.h"
#include "apicagen.h"
#include "apixdbg.h"
#include "apiprov.h"

/* Intermodule includes */
#include "socket.h"
#include "ca_core.h"
#include "svmevent.h"
#include "coretask.h"
#include "play.h"
#include "plevent.h"
#include "pfm.h"
#include "coredbg.h"
#include "dvb.h"
#include "Ofs.h"
#include "vcal.h"

/* Intramodule includes */
#include "v_ip.h"
#include "bb_if.h"

#define MB (1024 * 1024)
#define DISCONTINUITY_TMEOUT_CHUNKS  (3)


/* BB SDK buffer */
unsigned char bbsdk_ring_buffer[2 * MB];
static UBYTE chunks_read = 0;

static STATUS ConvertBBToPlayerError(ULONG bb_error, USHORT *player_error);
static void CheckDiscontinuityTimeOut(UBYTE timeout_chunks);

/*******************************************************************************
 *
 *  Function Name : VCALInit
 *  Description   : Initialises the VOD client.
 *
 *  Parameters    : void
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALInit(void)
{
    /* BB client - task creation & data structures 
       initialisation */
    bbsdk_init(); 

    return (OK); 
}

/*******************************************************************************
 *
 *  Function Name : VCALCreateClient
 *  Description   : Create an instance of the VOD client.
 *
 *  Parameters    : client_handle - pointer to be filled on return.
 *                  client_config - NULL for now.
 *
 *  Changes       : client_handle - Stores the handle here.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALCreateClient(ULONG *client_handle, VCAL_CLIENT_CONFIG *client_config, void *tag)
{
    STATUS status = NOT_OK;
    ULONG rx = 0;

    /* Create a BBSDK handle */
    *client_handle = (ULONG)bbsdk_create(0);

    if((void *)*client_handle != NULL)
    {
        status = OK;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALCreateClient", "BB Client handle = 0x%X", *client_handle));
   
        /* BB SDK Configuration */ 
        bbsdk_set_debug_level(0);		
     	/* bbsdk_set_log_file((FILE *)22);

        bbsdk_cfg_set_param((HBBSDK)client_handle, REMOTE_DEBUG_PARAM, "10.40.0.102", 12);*/
        /* Used for UDP debugging - Change IP address to UDP Client IP & debug_level to 0xFF   
        bbsdk_cfg_set_param(bbsdk_handle, REMOTE_DEBUG_PARAM, "10.36.90.20", 12); 
        */
        
        bbsdk_set_external_buf((HBBSDK)(*client_handle), bbsdk_ring_buffer, sizeof(bbsdk_ring_buffer));
        rx = 1;
        bbsdk_cfg_set_param((HBBSDK)(*client_handle), (int)RT_THREAD_PRIORITY_PARAM, &rx, sizeof(rx));
        rx = 1;
        bbsdk_cfg_set_param((HBBSDK)(*client_handle), (int)RTSP_CONTIN_BY_PTS_PARAM, &rx, sizeof(rx));
	 rx = 100;
        bbsdk_cfg_set_param((HBBSDK)(*client_handle), (int)RTSP_MAX_SPEED_X100_PARAM, &rx, sizeof(rx));
        rx = 30; /*For NAT CR*/
        bbsdk_cfg_set_param((HBBSDK)(*client_handle), (int)RTSP_UMAP_TIMEOUT_SEC_PARAM, &rx, sizeof(rx));
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALCreateClient","  BB Client Configuration done"));    
    }
    else
    {
         VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALCreateClient", "BB Client Configuration done"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALSetParameter
 *  Description   : Set the playlist in a specific file format or set the URL.
 *                  BBSDK understands ASX file format.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  plst_buffer & plst_len - PlayList Buffer & its length.
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALSetParameter(ULONG client_handle,
                        VCAL_PARAMETER_TYPE param_type,
                        void *param)
{
    STATUS status = NOT_OK;


    if((void *)client_handle != NULL)
    {
        switch(param_type)
        {
            case VCAL_PARAM_TYPE_VOD_PLAYLIST:
                if (bbsdk_plst_open_mem((HBBSDK)client_handle, (char*)(((VCAL_PARAM_VOD_PLAYLIST_DETAILS*) param)->plst_buffer), (int)(((VCAL_PARAM_VOD_PLAYLIST_DETAILS*) param)->plst_len)) == FALSE_T)
                {
                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALSetParameter", "VCAL_PARAM_TYPE_VOD_PLAYLIST failed \n"));
                    status = NOT_OK;
                }
                else
                {
                        status = OK;
                }
    
                break;

            case VCAL_PARAM_TYPE_VOD_CONTENT_URL:
                bbsdk_plst_add_entry((HBBSDK)client_handle, (char *)(((VCAL_PARAM_CONTENT_URL*) param)->content_url));
                /* Problem with BBSDK --- Play can be called only
                   1 second later than add-entry */
                OSTimeDly(100);
                status = OK;
                break;

            default:
                break;
        }
    }
    else
    {
         VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALSetParameter", " ERROR!! Invalid VCAL client handle"));
    }
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALStartPlay
 *  Description   : Start playing the VOD content.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  plst_entry_num - PlayList entry number in the ASX file.
 *                  position - Start up Position.
 *                  scale - Start scale.   
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALStartPlay(ULONG client_handle,
                     UBYTE plst_entry_num,
                     ULONG position,
                     LONG scale,   
                     USHORT *player_error_code,
                     UBYTE *extended_error_info,
                     void *tag)
{
    STATUS status = OK;

    if((void *)client_handle != NULL)
    {
        /* Tell BBSDK to start PLAY */
        if (FALSE_T == bbsdk_play_ex((HBBSDK)client_handle, (int)plst_entry_num, position, (int)scale))
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALStartPlay", "StartPlay failed Handle=0x%x Plst_num=%x Posn=%x Scale=%x\n", client_handle, plst_entry_num, position, scale));
            ConvertBBToPlayerError(bbsdk_get_error((HBBSDK)client_handle), player_error_code);
            status = NOT_OK;
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALStartPlay", "StartPlay failed, Handle=NULL \n"));
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        status = NOT_OK;
    }
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALPendOnBufferThreshold
 *  Description   : Wait until the specified amount of data is available in buffer.
 *                  Return if a critical error happens or if the end of playlist is 
 *                  reached.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  size - Amount of data to be filled in the buffer.
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALPendOnBufferThreshold(ULONG client_handle, 
                                 ULONG size,
                                 BOOLEAN check_eos_bos,	
                                 USHORT *player_error_code,
                                 UBYTE *extended_error_info,
                                 ULONG time_out)
{
    STATUS status = OK;
    HBBSDK bbsdk_handle = (HBBSDK) client_handle;

    ULONG error = (ULONG)FALSE;
    ULONG is_timed_out = (ULONG)FALSE;

    if(bbsdk_handle != NULL)
    {
      	     ULONG start_ticks;            
            
            start_ticks = OSTimeGet();     
        /* Wait until the BB buffer is filled with the 
           specified amount of data */
        do
        {
           OSTimeDly(10);
        }while ((bbsdk_get_buf_data_size(bbsdk_handle) < size) && 
                (error = !(bbsdk_get_error(bbsdk_handle) & BBSDK_CRITICAL_ERROR)) && 
                   ((TRUE == check_eos_bos) ? !(bbsdk_end_of_playlist(bbsdk_handle)) : TRUE) && 
                 (!(is_timed_out = (ULONG)Util_IsTimedOut(start_ticks, time_out)))); 

        if((error != (ULONG)TRUE) || 
           (bbsdk_end_of_playlist(bbsdk_handle)) || 
           (bbsdk_get_buf_data_size(bbsdk_handle) < size) ||
           (TRUE == is_timed_out)) 
        {
            *player_error_code = IP_PLAYER_CRITICAL_ERROR;
            status = NOT_OK;
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALWaitUntilDataInBuffer", "BBSDK Critical or EOS or Less Buffer Data"));
        }
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        status = NOT_OK;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALWaitUntilDataInBuffer", "NULL Client handle"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALWaitUntilStateChange
 *  Description   : Wait until the specified state change
 *                  Return if a critical error happens or if the end of playlist is
 *                  reached.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  stream_state - The state to which the player will be.
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  time_out - total ticks to wait for data.
 *
 *  Returns       : STATUS	
 *
 ******************************************************************************/
STATUS VCALPendOnState( ULONG client_handle,
                                 VCAL_CLIENT_STATE state_to_wait_for,
                                 USHORT *player_error_code,
                                 UBYTE *extended_error_info,
                                 ULONG time_out)
{
    STATUS status = OK;
    HBBSDK bbsdk_handle = (HBBSDK) client_handle;
    ULONG error = (ULONG)FALSE;

    if((void *)client_handle != NULL)
    {
	 ULONG start_ticks;

	 start_ticks = OSTimeGet();

        /* Wait until the VOD Client buffer is filled with the
           specified amount of data */
        do
        {
           OSTimeDly(10);
        }while((error = !(bbsdk_get_state(bbsdk_handle) == ERROR_BB_STATE)) &&
                !(bbsdk_get_state(bbsdk_handle) == STOP_BB_STATE) &&
                (error = !(bbsdk_get_error(bbsdk_handle) & BBSDK_CRITICAL_ERROR)) &&
                (error = !(Util_IsTimedOut(start_ticks, time_out))));
 
        if(FALSE == (BOOLEAN)error)
        {  
        
                *player_error_code = IP_PLAYER_ERROR;
        
                status = NOT_OK;
     		  VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALWaitUntilStateChange", "BBSDK_CRITICAL_ERROR"));
        }

    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        status = NOT_OK;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALWaitUntilStateChange", "NULL Client handle"));
    }

    return status;

}



/*******************************************************************************
 *
 *  Function Name : VCALPause
 *  Description   : Send Pause command to the VOD client.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALPause(ULONG client_handle, 
                 USHORT *player_error_code,
                 UBYTE *extended_error_info,
                 void *tag)
{
    BOOL_T ret;
    STATUS status = OK;

    if((void *)client_handle != NULL)
    {
        ret = bbsdk_pause((HBBSDK)client_handle);

        if(FALSE_T == ret)
        {
            status = NOT_OK;
            ConvertBBToPlayerError(bbsdk_get_error((HBBSDK)client_handle), player_error_code);
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALPause", "BBSDK Pause returned FALSE"));
        }
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;    
        status = NOT_OK;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALPause", "NULL Client Handle"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALContinue
 *  Description   : Send RESUME command to the VOD client.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  pts_32 - 32 bit PTS value.
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALContinue(ULONG client_handle, 
                    ULONG pts_32,
                    USHORT *player_error_code,
                    UBYTE *extended_error_info,
                    void *tag)
{
    BOOL_T ret;
    STATUS status = OK;

    if((void *)client_handle != NULL)
    {
        ret = bbsdk_continue((HBBSDK)client_handle, (uint64)pts_32);

        if(FALSE_T == ret)
        {
            status = NOT_OK;
            ConvertBBToPlayerError(bbsdk_get_error((HBBSDK)client_handle), player_error_code);
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALContinue", "BBSDK Continue returned FALSE"));
        }
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        status = NOT_OK;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALContinue", "NULL Client Handle"));
    }
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALFastForward
 *  Description   : Send FF command to the VOD client.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  pts_32 - 32 bit PTS value.
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALFastForward(ULONG client_handle, 
                       LONG scale, 
                       ULONG pts_32,
                       USHORT *player_error_code,
                       UBYTE *extended_error_info,
                       void *tag)
{
    BOOL_T ret;
    STATUS status = OK;

    if((void *)client_handle != NULL)
    {
        ret = bbsdk_fast_forward((HBBSDK)client_handle, (int)scale, (uint64)pts_32);

        if(FALSE_T == ret)
        {
            status = NOT_OK;
            ConvertBBToPlayerError(bbsdk_get_error((HBBSDK)client_handle), player_error_code);
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALFastForward", "BBSDK FastForward returned FASLE"));
        }
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;    
        status = NOT_OK;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALFastForward", "NULL Client Handle"));
    }
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALRewind
 *  Description   : Send RWD command to the VOD client.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  pts_32 - 32 bit PTS value.
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALFastBackward(ULONG client_handle, 
                        LONG scale, 
                        ULONG pts_32,
                        USHORT *player_error_code,
                        UBYTE *extended_error_info,
                        void *tag)
{
    BOOL_T ret;
    STATUS status = OK;

    if((void *)client_handle != NULL)
    {
        ret = bbsdk_fast_backward((HBBSDK)client_handle, (int)scale, (uint64)pts_32);

        if(FALSE_T == ret)
        {
            status = NOT_OK;
            ConvertBBToPlayerError(bbsdk_get_error((HBBSDK)client_handle), player_error_code);
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALFastBackward", "BBSDK FastBackward returned FALSE"));
        }
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        status = NOT_OK;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALFastBackward", "NULL Client Handle"));
    }
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALSetPlayPosition
 *  Description   : Set the play position or do a jump.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  	       position - Position in milliseconds.
 				use_speed - use the speed passed or not
                            speed_numerator -specified numerator value
                            speed_denominator -specified denominator value    
 *                         player_error_code - Filled up on return.
 *                         extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALSetPlayPosition(ULONG client_handle, 
                           ULONG position,
                           SHORT speed_numerator,
                           USHORT speed_denominator,                                  
                           USHORT *player_error_code,
                           UBYTE *extended_error_info,
                           void *tag)
{
    BOOL_T ret = (BOOL_T)FALSE;
    STATUS status = OK;
    
    if((void *)client_handle != NULL)
    {
        if((INVALID_VCAL_SPEED_VALUE == speed_numerator)&& (INVALID_VCAL_SPEED_VALUE == speed_denominator))
        {
           ret = bbsdk_seek_ex((HBBSDK)client_handle, (uint32)position, bbsdk_get_scale((HBBSDK)client_handle), FALSE_T);
        }
        else
        {
            ret = bbsdk_seek_ex((HBBSDK)client_handle, (uint32)position, (int)speed_numerator, FALSE_T);
        }

        if(FALSE_T == ret)
        {
            status = NOT_OK;
            ConvertBBToPlayerError(bbsdk_get_error((HBBSDK)client_handle), player_error_code);
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALSetPlayPosition", "BBSDK Seek returned FALSE"));
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALSetPlayPosition", "NULL Client Handle"));
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        status = NOT_OK;    
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALGetPlayPosition
 *  Description   : Get the current play position. 
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  position - Position returned in this.
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALGetPlayPosition(ULONG client_handle, 
                           ULONG *position,
                           ULONG pts_32,
                           BOOLEAN by_pts,
                           USHORT *player_error_code,
                           UBYTE *extended_error_info,
                           void *tag)
{
    STATUS status = OK;
    
    if ((void *)client_handle != NULL)
    {
        if(FALSE == by_pts)
        {
            *position = bbsdk_get_current_pos_msec((HBBSDK)client_handle, FALSE_T);
        }
        else
        {
            *position = bbsdk_get_cur_pos_msec_by_pts((HBBSDK)client_handle, (uint64)pts_32, FALSE_T);
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetPlayPosition", "NULL Client Handle"));
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALGetScale
 *  Description   : Get the current play scale. 
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  scale - VCAL.
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALGetScale(ULONG client_handle, 
                    LONG *scale, 
                    USHORT *player_error_code,
                    UBYTE *extended_error_info)
{
    STATUS status = OK;
    
    if((void *)client_handle != NULL)
    {
       *scale = bbsdk_get_scale((HBBSDK)client_handle);
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        status = NOT_OK;
    }

    return status;
}                    

/*******************************************************************************
 *
 *  Function Name : VCALGetContentDuration
 *  Description   : Get the current play duration.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  duration - VCAL.
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALGetContentDuration(ULONG client_handle,
                    		  ULONG *duration,
                    		  USHORT *player_error_code,
                    		  UBYTE *extended_error_info)
{
    STATUS status = NOT_OK;

    if((void *)client_handle != NULL)
    {
	   *duration = bbsdk_get_duration_msec((HBBSDK)client_handle, bbsdk_get_cur_entry((HBBSDK)client_handle));
          status = OK;

       VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetContentDuration", "ContentDuration = %d returned %s", *duration,
                                    ((OK == status) ? "OK" : "NOT_OK")));
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetContentDuration", "ERROR !!! Client Handle NULL "));	
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALIsEndOfPlayList
 *  Description   : Get the current play duration.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
BOOLEAN VCALIsEndOfPlayList(ULONG client_handle,
                    	   USHORT *player_error_code,
                    	   UBYTE *extended_error_info)
{
    BOOLEAN ret=FALSE;

    if((void *)client_handle != NULL)
    {
       ret = (BOOLEAN) bbsdk_end_of_playlist((HBBSDK)client_handle);
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALIsEndOfPlayList", "ERROR !!! Client Handle NULL "));
    }

    return ret;
}


/*******************************************************************************
 *
 *  Function Name : VCALGetClientState
 *  Description   : Get the client state. 
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  state - VCAL.
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALGetClientState(ULONG client_handle, 
                          VCAL_CLIENT_STATE *client_state,
                          USHORT *player_error_code,
                          UBYTE *extended_error_info)
{
    STATUS status = OK;
   
    if ((void *)client_handle != NULL)
    {
        *client_state = (VCAL_CLIENT_STATE)bbsdk_get_state((HBBSDK)client_handle);
    }
    else
    {
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        status = NOT_OK;
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALGetClientState", "NULL Client handle "));
    }

    return status;
}                          

/*******************************************************************************
 *  Function Name : VCALReadData
 *  Description   : Reads data from the VOD client buffer. This function waits  
 *                  until the specified size of data is available in the BB buffer
 *                  and copies the data into the buffer supplied, unless EOF or a
 *                  CRITICAL_ERROR is received from the VOD client.                  
 *
 *  Parameters    : Input : buffer - Pointer to buffer where data is to be copied. 
 *                          size   - Size of data to be copied.
 *                          handle - VOD client handle.
 *
 *  Returns       : The size of data copied into the buffer.
 ******************************************************************************/
LONG VCALReadData(ULONG client_handle, UBYTE *buffer, ULONG size)
{
    int rc;
    int read_size = 0;
    HBBSDK bbsdk_handle = 0;
    ULONG actual_size;


    bbsdk_handle = (HBBSDK)client_handle;
    actual_size = size;
	
	
    while(size > 0)
    {
        if(!IsIPStreamingOn() || (bbsdk_get_state(bbsdk_handle) == STOP_BB_STATE))
        {
            read_size = 0;
            break;    
        }

        if(((bbsdk_end_of_playlist(bbsdk_handle) && (bbsdk_get_buf_data_size(bbsdk_handle) == 0)))) 
        {
            if(read_size > 0)
            {
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALReadData", "Last Chunk of Data to Demux %d\n",read_size));
                break;
            }
            else
            {
                read_size = -1;
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALReadData", "End of playlist : %d\n", bbsdk_end_of_playlist(bbsdk_handle)));
                break;
            }
        }
        else if (((bbsdk_get_error(bbsdk_handle) & BBSDK_CRITICAL_ERROR)))
        {
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALReadData", "BBSDK Critical Error %d", bbsdk_get_buf_data_size(bbsdk_handle)));     
            read_size = -2;
            break;
        }

        rc = bbsdk_read_data(bbsdk_handle, &buffer[read_size], (int)size);
        if(rc <= 0)
        {
            if (bbsdk_is_discontinuity(bbsdk_handle))
            {
                bbsdk_reset_discontinuity(bbsdk_handle);
                VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALReadData", "Discontinuity\n"));
                
                if(GetPFMState() & PFM_STOPPED)
                {
                    rc = read_size = 0;            
                    size = actual_size;
                    VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALReadData", "Buffer flushed\n"));
                    SetPFMState(GetPFMState() | PFM_STREAM_DISCONTINUITY);
					if((GetPFMState() & PFM_STOP_SEND_TO_DEMUX))
					{
						SetPFMState(GetPFMState() & (~PFM_STOP_SEND_TO_DEMUX));
						VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALReadData", "SetPFMState(GetPFMState() & (~PFM_SEND_TO_DEMUX))\n"));
					}	
                    chunks_read = 0;
                }

            }
            else
            {
                OSTimeDly(2);
            }
            continue;
        }
        read_size += rc;
        size -= rc;
    }

    CheckDiscontinuityTimeOut(DISCONTINUITY_TMEOUT_CHUNKS);
    return read_size;    
}

/*******************************************************************************
 *
 *  Function Name : VCALStopPlay
 *  Description   : Stop playing VOD content 
 *                  
 *  Parameters    : client_handle - VOD Client Handle
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALStopPlay(ULONG client_handle, 
                    USHORT *player_error_code,
                    UBYTE *extended_error_info,
                    void *tag)
{
    BOOL_T ret;
    STATUS status;
    HBBSDK bbsdk_handle = (HBBSDK)client_handle;
    
    if (bbsdk_handle != NULL)
    {
        ret = bbsdk_stop(bbsdk_handle);

        if(TRUE_T == ret)
        {
            do
            {
                OSTimeDly(10);
            }while(!(bbsdk_get_state(bbsdk_handle) == ERROR_BB_STATE) && 
                   !(bbsdk_get_state(bbsdk_handle) == STOP_BB_STATE));
	    status = OK;		
        }
        else
        {
            status = NOT_OK;
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALStopPlay", "BBSDK Client Stop returned FALSE "));
        }
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALStopPlay", "NULL Client Handle"));
        *player_error_code = IP_PLAYER_INTERN_ERROR;
        status = NOT_OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALCloseClient
 *  Description   : Close the client Instance 
 *                  
 *  Parameters    : client_handle - VOD Client Handle
 *                  player_error_code - Filled up on return.
 *                  extended_error_info - Additional Error information.
 *                  
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALCloseClient(ULONG client_handle,
                       USHORT *player_error_code,
                       UBYTE *extended_error_info,
                       void *tag)
{
    STATUS status = OK;
    HBBSDK bbsdk_handle = (HBBSDK)client_handle;
    
    if(bbsdk_handle != NULL)
    {
        bbsdk_close(bbsdk_handle);                   
    }
    else
    {
        VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VCALCloseClient", "NULL Client Handle"));
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ConvertBBToPlayerError
 *  Description   : This function converts a BB SDK error value
 *                  to an IP player error value.                                
 *                  
 *
 *  Parameters    : Input : ULONG bb_error 
 *                          USHORT *player_error
 *                          
 *  Changes       :
 *  Returns       : OK - success
 *                  ILLEGAL_PARAMETER - NULL pointer passed.
 *                  NOT_OK - Illegal BB SDK error value.
 *                  
 ******************************************************************************/    
static STATUS ConvertBBToPlayerError(ULONG bb_error, USHORT *player_error)
{
    STATUS status = OK;
    
    if (player_error != NULL)
    {
        switch(bb_error)
        {
            case BBSDK_CRITICAL_ERROR :
                *player_error = IP_PLAYER_CRITICAL_ERROR;
                break;
            case BBSDK_MEMORY_ERROR :
                *player_error = IP_PLAYER_MEMORY_ERROR;
                break;
            case BBSDK_SOCKET_ERROR :
                *player_error = IP_PLAYER_SOCKET_ERROR;
                break;
            case BBSDK_SRV_RECONNECT :      
                *player_error = IP_PLAYER_SRV_RECONNECT;
                break;
            case BBSDK_SRV_FIND_RETRIES_ERROR :
                *player_error = IP_PLAYER_SRV_FIND_RETRIES_ERROR;
                break;
            case BBSDK_SRV_REP_UNKNOWN:
                *player_error = IP_PLAYER_SRV_REP_UNKNOWN;
                 break;
            case BBSDK_SRV_REP_TIMEOUT:
                *player_error = IP_PLAYER_SRV_REP_TIMEOUT;
                break;
            case BBSDK_SRV_REP_ERROR :
                *player_error = IP_PLAYER_SRV_REP_ERROR;
                break;
            case BBSDK_SRV_HEADER_ERROR :
                *player_error = IP_PLAYER_SRV_HEADER_ERROR;
                break;
            case BBSDK_RTP_HEADER_ERROR :
                *player_error = IP_PLAYER_RTP_HEADER_ERROR;
                break;
            case BBSDK_DATA_RECV_TIMEOUT :
                *player_error = IP_PLAYER_DATA_RECV_TIMEOUT;
                break;
            case BBSDK_SRV_REP_NOT_ENOUGH_BANDWIDTH :
                *player_error = IP_PLAYER_SRV_NO_BANDWIDTH_ERROR;
                break;
            case BBSDK_INTERN_ERROR :
                *player_error = IP_PLAYER_INTERN_ERROR;
                break;
            case BBSDK_PLAY_OVER_ERROR :
                *player_error = IP_PLAYER_PLAY_OVER_ERROR;
                break;
            case BBSDK_ERROR_OK :
                *player_error = OK;
                break;
            case BBSDK_CRYPTO_DISABLED :
            case BBSDK_CRYPTO_KEY_ERROR :
            case BBSDK_PLTV_TIMEOUT :
            case BBSDK_PLTV_WINDOW :
                *player_error = IP_PLAYER_ERROR;
                break;
            default :
                status = NOT_OK;
                break;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALGetError
 *  Description   : This function converts a VOD Client error value
 *                  to an IP player error value.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  player_error_code - Filled up on return.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS VCALGetError(ULONG client_handle, USHORT *play_error_code)
{
    STATUS status = OK;

    if (play_error_code != NULL)
    {
       status = ConvertBBToPlayerError(bbsdk_get_error((HBBSDK)client_handle), play_error_code);

    }
    else
       status = NOT_OK;

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VCALGetBufferDataSize
 *  Description   : This function converts a VOD Client error value
 *                  to an IP player error value.
 *
 *  Parameters    : client_handle - VOD Client Handle
 *                  player_error_code - .
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
ULONG VCALGetBufferDataSize(ULONG client_handle, USHORT *play_error_code)
{
    ULONG buffer_size;
	
	buffer_size = bbsdk_get_buf_data_size((HBBSDK)client_handle);
		
    return buffer_size;
}


/*******************************************************************************
 *  Function Name : CheckDiscontinuityTimeOut
 *
 *  Description   : Checks for discontinuity timeout and if so set
 *                  the discontinuity flag
 *  Parameters    :
 *
 *  Returns       : None
 ******************************************************************************/
static void CheckDiscontinuityTimeOut(UBYTE timeout_chunks)
{
    if((GetPFMState() & PFM_STOPPED) && (!(GetPFMState() & PFM_STREAM_DISCONTINUITY)))
    {
        chunks_read++;
        if(chunks_read > timeout_chunks)
        {
            SetPFMState(GetPFMState() | PFM_STREAM_DISCONTINUITY);
			if((GetPFMState() & PFM_STOP_SEND_TO_DEMUX))
			{
				SetPFMState(GetPFMState() & (~PFM_STOP_SEND_TO_DEMUX));
				VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckDiscontinuityTimeOut", "SetPFMState(GetPFMState() & (~PFM_SEND_TO_DEMUX))\n"));
			}	
            chunks_read = 0;
            VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckDiscontinuityTimeOut", "Discontinuity Timeout reached ..."));
        }
    }

}
#endif


