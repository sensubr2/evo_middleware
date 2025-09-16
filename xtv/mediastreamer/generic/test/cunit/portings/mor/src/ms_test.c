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

/** @addtogroup ms_test ms_test
 * @{
 */
/**
 * 
 * @file   ms_test.c
 * @author Gal Moshitch
 * @date   Tue Jul 20 14:40:46 2010
 * 
 * @brief  Porting of ms_test.h to MOR environment
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include <string.h> /* for memcpy() */
#include <stdio.h> /* for sprintf() */
#include <stdlib.h> 
#include <pthread.h> /* for pthread_mutex calls */
#include <unistd.h> /* sleep() */
#include <assert.h>

/* project include files */						    
#include "ms_test.h"
#include "ms_test_hooks.h"
#include "rec_params.h"
#include "xtvliteh.h"
#include "xtvlite.h"
#include "xdebug.h"
#include "xtvfsapi.h"

/* for download testing which is done by directly calling ms api */
#include "ms.h"
#include "ms_splicing.h"
#include "ms_pdl.h"
#include "lowleveltests.h"

/* forward declaration from xdebug */
XSTATUS RUNTIME_SetLowestCompLevel(XUCHAR group_id, XUCHAR level);


/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

typedef struct _CHANNEL_PROPERTIES
{
    MS_TEST_CHANNEL_TYPE channel_type;
    char *channel_name;
    XUSHORT num_pids;
    MS_TEST_PID pid_list[MAX_PIDS]; /* MAX_PIDS defined in ms_test.h */
    MS_TEST_STREAM_CONFIG stream_config;
    XULONG is_scrambled;    
} CHANNEL_PROPERTIES;

#define MAX_PIDS 5
#define NUM_RECORDINGS 2
#define LIVE_INDEX 0
#define PLAYBACK_INDEX 0

/*****************************************************************************\
\Globals								    
\*****************************************************************************/

#define NumChannels (sizeof(ChannelPropertiesArray)/sizeof(CHANNEL_PROPERTIES))

static CHANNEL_PROPERTIES ChannelPropertiesArray[] =
{
    {
	MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR,
	"mpeg2 clear travel", /* channel_name */
	3, /* num_pids */	
	{ /* pid_list */
	    {
		MS_TEST_PID_TYPE_VIDEO, /* pidType */
		0x906, /* pid */
		0 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_AUDIO, /* pidType */
		0x907, /* pid */ 
		0 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x906, /* pid */
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_MPEG2_SD, /* videoCoding */
	    MS_TEST_ENCODING_MPEG2_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1141000, /* frequency */
		MS_TEST_POLARITY_VERTICAL, /* polarity */
		MS_TEST_FEC_2_3, /* FEC */
		2750000, /* symbol_rate */
	    }
	},
	0, /* is_scrambled */
    },
    {
	MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED,
	"mpeg2 scrambled monsters", /* channel_name */
	3, /* num_pids */	
	{ /* pid_list */
	    {
		MS_TEST_PID_TYPE_VIDEO, /* pidType */
		0x904, /* pid */
		0x509 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_AUDIO, /* pidType */
		0x905, /* pid */ 
		0x509 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x901, /* pid */
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_MPEG2_SD, /* videoCoding */
	    MS_TEST_ENCODING_MPEG2_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1141000, /* frequency */
		MS_TEST_POLARITY_VERTICAL, /* polarity */
		MS_TEST_FEC_2_3, /* FEC */
		2750000, /* symbol_rate */
	    }
	},
	1, /* is_scrambled */
    },
    {
	MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED,
	"mpeg4 scrambled canal+", /* channel_name */
	3, /* num_pids */	
	{ /* pid_list */
	    {
		MS_TEST_PID_TYPE_VIDEO, /* pidType */
		0x90A, /* pid */
		0x501 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_AUDIO, /* pidType */
		0x917, /* pid */ 
		0x501 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x90A, /* pid */
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_AVC_SD, /* videoCoding */
	    MS_TEST_ENCODING_AVC_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1141000, /* frequency */
		MS_TEST_POLARITY_VERTICAL, /* polarity */
		MS_TEST_FEC_2_3, /* FEC */
		2750000, /* symbol_rate */
	    }
	},
	1, /* is_scrambled */
    },
    {
	MS_TEST_CHANNEL_TYPE_AUDIO_ONLY_CLEAR,
	"mpeg2 clear audio only", /* channel_name */
	2, /* num_pids */	
	{ /* pid_list */
	    {
		MS_TEST_PID_TYPE_AUDIO, /* pidType */
		0x907, /* pid */
		0 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x906, /* pid */ 
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_MPEG2_SD, /* videoCoding */
	    MS_TEST_ENCODING_MPEG2_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1141000, /* frequency */
		MS_TEST_POLARITY_VERTICAL, /* polarity */
		MS_TEST_FEC_2_3, /* FEC */
		2750000, /* symbol_rate */
	    }
	},
	0, /* is_scrambled */
    },
    {
	MS_TEST_CHANNEL_TYPE_AUDIO_ONLY_SCRAMBLED,
	"mpeg2 scrambled audio only", /* channel_name */
	2, /* num_pids */	
	{ /* pid_list */
	    {
		MS_TEST_PID_TYPE_AUDIO, /* pidType */
		0x905, /* pid */
		0x509 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x906, /* pid */ 
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_MPEG2_SD, /* videoCoding */
	    MS_TEST_ENCODING_MPEG2_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1141000, /* frequency */
		MS_TEST_POLARITY_VERTICAL, /* polarity */
		MS_TEST_FEC_2_3, /* FEC */
		2750000, /* symbol_rate */
	    }
	},
	1, /* is_scrambled */
    },
    {
	MS_TEST_CHANNEL_TYPE_MPEG4_CLEAR,
	"mpeg4 clear canal+ (not default on dek-tek)", /* channel_name */
	3, /* num_pids */	
	{ /* pid_list */
	    {
		MS_TEST_PID_TYPE_VIDEO, /* pidType */
		0x90B, /* pid */
		0 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_AUDIO, /* pidType */
		0x903, /* pid */ 
		0 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x902, /* pid */
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_AVC_SD, /* videoCoding */
	    MS_TEST_ENCODING_AVC_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1141000, /* frequency */
		MS_TEST_POLARITY_VERTICAL, /* polarity */
		MS_TEST_FEC_2_3, /* FEC */
		2750000, /* symbol_rate */
	    }
	},
	0, /* is_scrambled */
    }
};


#ifdef ENABLE_DYNAMIC
/* the callback function for switch notification */
static MS_TEST_SPLICE_EVENT_MESSAGES s_switch_def_callback = NULL ;  
extern void ESP_SIMULATOR_SetPTSNotificationDelay(XULONG pts_timeout);
#endif /* ENABLE_DYNAMIC */

static MS_TEST_SESSION_TYPE  sessions[10];

static int PlaybackXcon = -1;
static int LiveXcon = -1;

static int RecordingsXcons[NUM_RECORDINGS] = {-1,-1};


ms_test_nfy_eof_cb g_eof_nfy_cb = 0;

int g_initialized = 0;

/* globals to handle the async calls to MS. This
   is OK since in MOR we only support just 1 client.
   We have a special xcon num for PDL 0xFFFFFFE and 
   having multiple downloads will require changes in MS as well */
/* mutex for blocking until the async call to MS completes - only used in download */ 
pthread_mutex_t g_download_api_mutex; 
MS_ITEM_STATE g_ms_download_item_state;
MS_STATUS g_ms_download_item_status;

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

void MS_TEST_SetProgramDescriptor(
    XL_PID                       xlPidList[],
    XUSHORT                      num_pids,
    XULONG                       is_scrambled,
    XULONG                       is_append,
    XH_PROGRAM_DESCRIPTOR       *p_programDescriptor);

static MS_TEST_STATUS MS_TEST_SetConfiguration(   
    XUSHORT			 num_pids,
    MS_TEST_PID			*p_pid_list,
    MS_TEST_STREAM_CONFIG	 stream_config,
    XULONG                       is_scrambled,
    XULONG                       is_append,
    XL_STREAM_CONFIG            *p_xlStreamConfig,
    XH_PROGRAM_DESCRIPTOR       *p_programDescriptor);

MS_TEST_STATUS LLT_Record(
    XH_PROGRAM_DESCRIPTOR       *p_programDescriptor, 
    XL_STREAM_CONFIG            *p_streamConfig, 
    char                        *p_fileName,    
    MS_TEST_SESSION             *p_p_ms_test_session);

MS_TEST_STATUS LLT_Playback(
    XH_PROGRAM_DESCRIPTOR      *p_programDescriptor, 
    XL_STREAM_CONFIG           *p_streamConfig, 
    char                       *p_fileName, 
    MS_TEST_SESSION_TYPE        session_type,
    int                         speed,
    MS_TEST_SEEK_MODE 	        seek_mode,
    int          	        position,
    MS_TEST_SESSION            *p_ms_test_session);

MS_TEST_STATUS LLT_Live(
    XH_PROGRAM_DESCRIPTOR      *p_programDescriptor, 
    XL_STREAM_CONFIG           *p_streamConfig, 
    MS_TEST_SESSION            *p_ms_test_session);


static void DownloadItemStateNfy(XCONNECTION	xcon,
				 MS_STATUS	       	error_state_status,
				 MS_ITEM_STATE      newState);

static void DownloadItemEOFNfy(XCONNECTION	xcon,
			       XBOOL		isEof);

static void DownloadFileTransferInfoNfy(XCONNECTION                  	 xcon,
					MS_STATUS	            	 status,				   
					const MS_FILE_TRANSFER_INFO 	*p_info);

static XH_SEEK_MODE MsSeekModeToXhSeekMode(MS_TEST_SEEK_MODE ms_seek_mode);

static int MsTestResolveChannelParamsByType(MS_TEST_CHANNEL_TYPE channel_type,
					    XUSHORT *p_num_pids,
					    MS_TEST_PID *p_pid_array,
					    MS_TEST_STREAM_CONFIG *p_stream_config,
					    XULONG *p_is_scrambled);

#ifdef ENABLE_DYNAMIC
static void MsTestSpliceEventCallback(XCONNECTION             main_asset_xcon,
				      MS_STATUS               status,
				      XLONG                   speed,
				      MS_SPLICE_EVENT_TYPE    event_type,
				      unsigned int            cur_displayed_playlist_entry_id,
				      XCONNECTION             cur_media_connection,
				      XI64                    position_in_cur_entry,
				      unsigned int            prev_displayed_playlist_entry_id,
				      XCONNECTION             prev_media_connection,
				      XI64                    position_in_prev_entry); 
#endif
/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup ms_test
 */

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_Init(void)
{
    /* MS_Init is called from SHIM */

    if (!g_initialized)
    {
	/* register for MS download notifications 
	   We use ms_pdl.h and therefore this does not interfere with shim reisterations */
#ifdef MULTI_CLIENT_PATCH
	MS_PDL_RegisterNfyState(DownloadItemStateNfy);
	MS_PDL_RegisterNfyEOF(DownloadItemEOFNfy);
	MS_PDL_RegisterNfyFileTransferInfo(DownloadFileTransferInfoNfy);
#endif	
	pthread_mutex_init(&g_download_api_mutex, NULL);
	/* have to lock so that the next lock will block the calling thread until the state callback is called */
	pthread_mutex_lock(&g_download_api_mutex); 
	g_initialized = 1;
    }

    return MS_TEST_OK;
}

void MS_TEST_RegisterEofNfyCb(ms_test_nfy_eof_cb eof_nfy_cb)
{
    g_eof_nfy_cb = eof_nfy_cb;
}

void MS_TEST_NotifyEOF(MS_TEST_SESSION  test_session,
		       XBOOL            is_eof)
{
    g_eof_nfy_cb(test_session, is_eof);
}

MS_TEST_STATUS MS_TEST_DecreaseDebugLevel(void)
{
/*
#if defined(DEBUG)
    RUNTIME_SetLowestCompLevel(XDEBUG_G_DBG, XDEBUG_LEVEL_WARNING);
    RUNTIME_SetLowestCompLevel(XDEBUG_G_XFS, XDEBUG_LEVEL_WARNING);
    RUNTIME_SetLowestCompLevel(XDEBUG_G_XUTL, XDEBUG_LEVEL_WARNING);
    RUNTIME_SetLowestCompLevel(XDEBUG_G_MDI, XDEBUG_LEVEL_WARNING);
    RUNTIME_SetLowestCompLevel(XDEBUG_G_STB, XDEBUG_LEVEL_WARNING);
    RUNTIME_SetLowestCompLevel(XDEBUG_G_MS, XDEBUG_LEVEL_WARNING);
#endif
*/  
    return MS_TEST_OK;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_IncreaseDebugLevel(void)
{
/*
#if defined(DEBUG)
    RUNTIME_SetLowestCompLevel(XDEBUG_G_DBG, XDEBUG_LEVEL_HIGH_REPORT);
    RUNTIME_SetLowestCompLevel(XDEBUG_G_XFS, XDEBUG_LEVEL_HIGH_REPORT);
    RUNTIME_SetLowestCompLevel(XDEBUG_G_XUTL, XDEBUG_LEVEL_HIGH_REPORT);
    RUNTIME_SetLowestCompLevel(XDEBUG_G_MDI, XDEBUG_LEVEL_HIGH_REPORT);
    RUNTIME_SetLowestCompLevel(XDEBUG_G_STB, XDEBUG_LEVEL_HIGH_REPORT);
    RUNTIME_SetLowestCompLevel(XDEBUG_G_MS, XDEBUG_LEVEL_HIGH_REPORT);
#endif
*/
    return MS_TEST_OK;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_GetOutputFileName(_out_ char* p_file_name)
{
    strcpy (p_file_name, "mscunit");
    return MS_TEST_OK;

}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_ValidateRecordedFileSize(char* file_name)
{
    XTVFSSTATUS       	fs_stat_status = XTVFS_SUCCEED;
    XTVFSFileStatus   	file_info;
    XULONG 		low;
    XLONG 		high;
    XULONG 		file_size;

    printf(MS_TEST_PRINT_HEADER "-MS_TEST- MS_TEST_ValidateRecordedFileSize\n");

    fs_stat_status = XTVFS_stat((char*)file_name,   /* in, The name of the file */
				&file_info);   /* out, file attribute info */

    if (fs_stat_status == XTVFS_SUCCEED)
    {
	XI64GetLong(&file_info.st_size, &high, &low);
	file_size = low;
    }
    else
    {
	file_size = -1;
    }

    if (file_size > 0 )
    {
	return MS_TEST_OK;
    }

    return MS_TEST_ERROR;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_RecordBegin(
    MS_TEST_CHANNEL_TYPE     channel_type,
    char                    *file_name,
    XULONG                   is_append,
    MS_TEST_SESSION          *p_ms_test_session)
{
    MS_TEST_STATUS 		ms_test_status = MS_STATUS_OK;
    XUSHORT			num_pids;
    MS_TEST_PID			pid_list[MAX_PIDS];
    MS_TEST_STREAM_CONFIG	stream_config;
    XULONG			is_scrambled;
    XL_STREAM_CONFIG            xlStreamConfig;
    XH_PROGRAM_DESCRIPTOR       programDescriptor;


    MsTestResolveChannelParamsByType(channel_type, &num_pids, pid_list, &stream_config, &is_scrambled);

    REC_PARAMS_Serialize(file_name, num_pids, pid_list, stream_config, is_scrambled);
        
    ms_test_status = MS_TEST_SetConfiguration(
	num_pids,
	pid_list,
	stream_config,
	is_scrambled, 
	is_append, 
	&xlStreamConfig,
	&programDescriptor);

    if (ms_test_status == MS_TEST_OK)
    {
	ms_test_status = LLT_Record(&programDescriptor, &xlStreamConfig, file_name, p_ms_test_session);
    }
    return ms_test_status;
}

MS_TEST_STATUS LLT_Record(XH_PROGRAM_DESCRIPTOR *p_programDescriptor, XL_STREAM_CONFIG *p_streamConfig, char *p_fileName, MS_TEST_SESSION *p_ms_test_session)
{
    int                        i;
    XCONNECTION                LLT_xcon;
    XULONG                     tuner;
    XULONG                     demux;
    XULONG                     decoder;
    XSTATUS                    status;

    for (i=0 ; i<NUM_RECORDINGS ; i++)
    {
	if (RecordingsXcons[i] == -1)
	{
	    break;
	}
    }
    status = LLT_GetDevices(LLT_CONNECTION_TYPE_RECORD, i, &LLT_xcon, &tuner, &demux, &decoder);
    if (status != XSTATUS_OK)
    {
	printf("ERROR MS_TEST_RecordBegin Failed to get devices");
	return(MS_TEST_ERROR);
    }
	    
    status = LLT_StartRecord(LLT_xcon, p_programDescriptor, demux, tuner, p_streamConfig, p_fileName);

    *p_ms_test_session=(MS_TEST_SESSION)LLT_xcon;
    RecordingsXcons[i] = *p_ms_test_session;

    return (status == XSTATUS_OK) ? MS_TEST_OK : MS_TEST_ERROR;

}


/*===========================================================================*/
static MS_TEST_STATUS MS_TEST_SetConfiguration(   
    XUSHORT			 num_pids,
    MS_TEST_PID			*p_pid_list,
    MS_TEST_STREAM_CONFIG	 stream_config,
    XULONG                       is_scrambled,
    XULONG                       is_append,
    XL_STREAM_CONFIG            *p_xlStreamConfig,
    XH_PROGRAM_DESCRIPTOR       *p_programDescriptor)
{
    int 		        i;
    XL_PID                      xlPidList[MAX_PIDS];


    for (i=0; i< num_pids; i++)
    {
	switch (p_pid_list[i].pidType)
	{
	    case MS_TEST_PID_TYPE_VIDEO:
		xlPidList[i].pidType = XL_PID_TYPE_VIDEO;
		break;

	    case MS_TEST_PID_TYPE_AUDIO:
		xlPidList[i].pidType = XL_PID_TYPE_AUDIO;
		break;

	    case MS_TEST_PID_TYPE_PCR:
		xlPidList[i].pidType = XL_PID_TYPE_PCR;
		break;

	    case MS_TEST_PID_TYPE_DATA:
		xlPidList[i].pidType = XL_PID_TYPE_DATA;
		break;

	    default:
	        printf("ERROR MS_TEST_SetConfiguration pid_list[%d].pidType = %d\n", i, p_pid_list[i].pidType);
		return(MS_TEST_ERROR);
	}

	xlPidList[i].pid= p_pid_list[i].pid;
	xlPidList[i].ecmPid= p_pid_list[i].ecmPid;
    }

    MS_TEST_SetProgramDescriptor(xlPidList, num_pids, is_scrambled, is_append, p_programDescriptor);

    switch (stream_config.videoCoding)
    {
	case MS_TEST_ENCODING_MPEG2_SD:
	    p_xlStreamConfig->coding = XL_ENCODING_MPEG2_SD;
	    break;

	case MS_TEST_ENCODING_MPEG2_HD:
	    p_xlStreamConfig->coding = XL_ENCODING_MPEG2_HD;
	    break;

	case MS_TEST_ENCODING_AVC_SD:
	    p_xlStreamConfig->coding = XL_ENCODING_AVC_SD;
	    break;

	case MS_TEST_ENCODING_AVC_HD:
	    p_xlStreamConfig->coding = XL_ENCODING_AVC_HD;
	    break;

	default:
	    printf("ERROR MS_TEST_SetConfiguration stream_config.videoCoding = %d\n", stream_config.videoCoding);
	    return(MS_TEST_ERROR);
    }

    switch (stream_config.audioCoding)
    {
	case MS_TEST_ENCODING_MPEG2_SD:
	    p_xlStreamConfig->audioType = XL_AUDIO_MPEG1_2;
	    break;

	case MS_TEST_ENCODING_MPEG2_HD:
	    p_xlStreamConfig->audioType = XL_AUDIO_MPEG2;
	    break;

	case MS_TEST_ENCODING_AVC_SD:
	    p_xlStreamConfig->audioType = XL_AUDIO_MPEG4_AAC;
	    break;

	case MS_TEST_ENCODING_AVC_HD:
	    p_xlStreamConfig->audioType = XL_AUDIO_MPEG4_AAC;
	    break;

	default:
	    printf("ERROR MS_TEST_SetConfiguration stream_config.audioCoding = %d\n", stream_config.audioCoding);
	    return(MS_TEST_ERROR);
    }

    switch (stream_config.transport)
    {
	case MS_TEST_TRANSPORT_DSS:
	    p_xlStreamConfig->transport = XL_TRANSPORT_DSS;
	    break;

	case MS_TEST_TRANSPORT_ATSC:
	    p_xlStreamConfig->transport = XL_TRANSPORT_ATSC;
	    break;

	case MS_TEST_TRANSPORT_MPEG2:
	    p_xlStreamConfig->transport = XL_TRANSPORT_MPEG2;
	    break;

	default:
	    printf("ERROR MS_TEST_SetConfiguration stream_config.transport = %d\n", stream_config.transport);
	    return(MS_TEST_ERROR);
    }

    switch (stream_config.tuningConfig.polarity)
    {
	case MS_TEST_POLARITY_VERTICAL:
	    p_xlStreamConfig->tuningConfig.polarity = XL_POLARITY_VERTICAL;
	    break;

	case MS_TEST_POLARITY_HORIZONTAL:
	    p_xlStreamConfig->tuningConfig.polarity = XL_POLARITY_HORIZONTAL;
	    break;

	case MS_TEST_POLARITY_LHCP:
	    p_xlStreamConfig->tuningConfig.polarity = XL_POLARITY_LHCP;
	    break;

	case MS_TEST_POLARITY_RHCP:
	    p_xlStreamConfig->tuningConfig.polarity = XL_POLARITY_RHCP;
	    break;

	default:
	    printf("ERROR MS_TEST_SetConfiguration stream_config.polarity = %d\n", stream_config.tuningConfig.polarity);
	    return(MS_TEST_ERROR);
    }

    switch (stream_config.tuningConfig.FEC)
    {
	case MS_TEST_FEC_1_2:
	    p_xlStreamConfig->tuningConfig.FEC = XL_FEC_1_2;
	    break;

	case MS_TEST_FEC_2_3:
	    p_xlStreamConfig->tuningConfig.FEC = XL_FEC_2_3;
	    break;

	case MS_TEST_FEC_3_4:
	    p_xlStreamConfig->tuningConfig.FEC = XL_FEC_3_4;
	    break;

	case MS_TEST_FEC_5_6:
	    p_xlStreamConfig->tuningConfig.FEC = XL_FEC_5_6;
	    break;

	case MS_TEST_FEC_7_8:
	    p_xlStreamConfig->tuningConfig.FEC = XL_FEC_7_8;
	    break;

	case MS_TEST_FEC_6_7:
	    p_xlStreamConfig->tuningConfig.FEC = XL_FEC_6_7;
	    break;

	case MS_TEST_FEC_NONE:
	    p_xlStreamConfig->tuningConfig.FEC = XL_FEC_NONE;
	    break;
	default:
	    printf("ERROR MS_TEST_SetConfiguration stream_config.tuningConfig.FEC = %d\n", stream_config.tuningConfig.FEC);
	    return(MS_TEST_ERROR);
    }

    p_xlStreamConfig->tuningConfig.frequency = stream_config.tuningConfig.frequency;
    p_xlStreamConfig->tuningConfig.symbol_rate = stream_config.tuningConfig.symbol_rate;
	
    return MS_TEST_OK;	
}


MS_TEST_STATUS MS_TEST_RecordEnd(MS_TEST_SESSION          ms_test_session)
{
    XSTATUS status;
    XCONNECTION xconnection = (XCONNECTION)ms_test_session;
    int i;
    
    status = LLT_StopRecord(xconnection);
    for (i=0 ; i<NUM_RECORDINGS ; i++)
    {
	if (RecordingsXcons[i] == xconnection)
	{
	    RecordingsXcons[i] = -1;
	    break;
	}
    }      
    return (status == XSTATUS_OK) ? MS_TEST_OK : MS_TEST_ERROR;    
}

MS_TEST_STATUS MS_TEST_PlaybackBegin(MS_TEST_SESSION_TYPE 	 session_type,
				     char	    		*file_name,
				     int          		 speed,
				     MS_TEST_SEEK_MODE 	 	 seek_mode,
				     int          		 position,
				     MS_TEST_SESSION 		*p_ms_test_session)
{
    
    MS_TEST_STATUS 		 ms_test_status = MS_STATUS_OK;
    XUSHORT			 num_pids;
    MS_TEST_PID			 pid_list[MAX_PIDS];
    MS_TEST_STREAM_CONFIG	 stream_config;
    XULONG			 is_scrambled;
    MS_TEST_SESSION              live_session; /* used for audio only hack */

    XL_STREAM_CONFIG             xlStreamConfig;
    XH_PROGRAM_DESCRIPTOR        programDescriptor;
    XULONG                       is_append=XTRUE;
    XH_SEEK_MODE                 xh_seek_mode;

    
    if (PlaybackXcon != -1)
    {
	printf("-MS_TEST- MS_TEST_PlaybackOpen playback is already in progress. "
	       "Please first close it");
	return MS_TEST_XCONNECTION_SLOT_NOT_FOUND;
    }    

    if (LiveXcon != -1)
    {
	printf("-MS_TEST- MS_TEST_PlaybackOpen live is in progress. "
	       "Please first close live before openning playback");
	return MS_TEST_XCONNECTION_SLOT_NOT_FOUND;
    }

    if (REC_PARAMS_Deserialize(file_name, &num_pids, pid_list, &stream_config, &is_scrambled) == 0) /* valid file */
    {
	/* @hack SHIM does not play audio only streams if live audio only is not running first */
	int i;
	for (i=0 ; i<num_pids; ++i)
	    if (pid_list[i].pidType == MS_TEST_PID_TYPE_VIDEO)
		break;
	if (i == num_pids) /* only audio found */
	{
	    MS_TEST_STATUS stat;
	    stat = MS_TEST_LiveBegin(MS_TEST_CHANNEL_TYPE_AUDIO_ONLY_SCRAMBLED, &live_session);
	    if (stat == MS_STATUS_OK)
	    {
		sleep(1);
		MS_TEST_LiveEnd(live_session);
	    }
	    else
	    {
		return stat;
	    }
	}
	/* end of hack */
	

	/* allow override the PIDs by the test app 
	   Note that in Fusion this is done by generating a fake SCI from MS.
	   In MOR we don't have a control over the PMT.
	   Also we are able to set the PIDs here, so we take advantage of this.
	   
	   NOTE that if we don't have AV, we still need SHIM to configure PIDs
	   otherwise SHIM won't run the connection... (maybe this is based
	   on old SHIM).
	*/
	int ms_test_enable_av;
	
	MS_TEST_HOOKS_UpdateValue(E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV,
				  (int*)&ms_test_enable_av);
	if (ms_test_enable_av)
	{
	    /* should be improved to get video and audio encoding
	       and also to support audio only - requirest updating helpers first */
	    num_pids = 2;
	    pid_list[0].pidType = MS_TEST_PID_TYPE_VIDEO;
	    MS_TEST_HOOKS_UpdateValue(E_MS_TEST_HOOKS_VAR_NAME_VIDEO_PID,
				      (int*)&pid_list[0].pid);		
	    pid_list[1].pidType = MS_TEST_PID_TYPE_AUDIO; 
	    MS_TEST_HOOKS_UpdateValue(E_MS_TEST_HOOKS_VAR_NAME_AUDIO_PID,
				      (int*)&pid_list[1].pid);	       		

	    printf("-MS_TEST- MS_TEST_PlaybackBegin overriding pids to video=%d audio=%d\n", 
		   pid_list[0].pid,
		   pid_list[1].pid);
	}
	/* end of override PIDs */

		
	ms_test_status = MS_TEST_SetConfiguration(num_pids,
						  pid_list,
						  stream_config,
						  is_scrambled, 
						  is_append, 
						  &xlStreamConfig,
						  &programDescriptor);

	if (ms_test_status == MS_TEST_OK)
	{
	    xh_seek_mode = MsSeekModeToXhSeekMode(seek_mode);
	    ms_test_status = LLT_Playback(&programDescriptor, &xlStreamConfig, file_name, session_type, speed, xh_seek_mode, position, p_ms_test_session);
	}
    }
    return ms_test_status;
}

MS_TEST_STATUS LLT_Playback(
    XH_PROGRAM_DESCRIPTOR      *p_programDescriptor, 
    XL_STREAM_CONFIG           *p_streamConfig, 
    char                       *p_fileName, 
    MS_TEST_SESSION_TYPE        session_type,
    int                         speed,
    MS_TEST_SEEK_MODE 	        seek_mode,
    int          	        position,
    MS_TEST_SESSION            *p_ms_test_session)
{
    XCONNECTION                LLT_xcon;
    XULONG                     tuner;
    XULONG                     demux;
    XULONG                     decoder;
    XSTATUS                    status = XSTATUS_ERROR;
    char                       fileNameCopy[50];  

    strcpy(fileNameCopy,p_fileName);
    switch (session_type)
    {
	case MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK:
	    status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, PLAYBACK_INDEX, &LLT_xcon, &tuner, &demux, &decoder);
	    if (status != XSTATUS_OK)
	    {
		printf("ERROR MS_TEST_PlaybackBegin Failed to get devices");
		return(MS_TEST_ERROR);
	    }
	    status = LLT_StartPlay(LLT_xcon, p_programDescriptor, demux, decoder, p_streamConfig, fileNameCopy, position, seek_mode, speed);
	    break;
	case MS_TEST_SESSION_TYPE_NON_TS_PLAYBACK:
	    status = LLT_GetDevices(LLT_CONNECTION_TYPE_NON_TS, PLAYBACK_INDEX, &LLT_xcon, &tuner, &demux, &decoder);
	    if (status != XSTATUS_OK)
	    {
		printf("ERROR MS_TEST_PlaybackBegin Failed to get devices");
		return(MS_TEST_ERROR);
	    }
	    status = LLT_Start_NON_TS(LLT_xcon, p_programDescriptor, demux, decoder, p_streamConfig, fileNameCopy, position, seek_mode, speed);
	    break;
	default:
	    assert(0);
	    break;
    }

    
    *p_ms_test_session = (MS_TEST_SESSION)LLT_xcon;
    sessions[*p_ms_test_session] = session_type;
    PlaybackXcon = *p_ms_test_session;
    
    return (status == XSTATUS_OK) ? MS_TEST_OK : MS_TEST_ERROR;

}

MS_TEST_STATUS MS_TEST_PlaybackEnd(MS_TEST_SESSION     ms_test_session)
{
    XSTATUS status = MS_TEST_ERROR;
    switch (sessions[ms_test_session])
    {
	case MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK:
	    status = LLT_StopPlay((XCONNECTION)ms_test_session);
	    break;
	case MS_TEST_SESSION_TYPE_NON_TS_PLAYBACK:
	    break;
	default:
	    assert(0);
	    break;
    }
    if(status == XSTATUS_OK)
    {
	PlaybackXcon = -1;
    }

    return (status == XSTATUS_OK) ? MS_TEST_OK : MS_TEST_ERROR;
}


/*===========================================================================*/
MS_TEST_STATUS MS_TEST_Seek(MS_TEST_SESSION   ms_test_session,
			    XLONG           position,
			    MS_TEST_SEEK_MODE  	seekMode)
{
    XSTATUS status;
    status = LLT_Seek((XCONNECTION)ms_test_session, position, MsSeekModeToXhSeekMode(seekMode));
    return (status == XSTATUS_OK) ? MS_TEST_OK : MS_TEST_ERROR;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_AbrSetAndGetPosition(MS_TEST_SESSION       ms_test_session,
					 XLONG           	position_to_set,
					 MS_TEST_SEEK_MODE  	seekMode,
					 XLONG                 *p_actual_new_position)
{
    printf("-MS_TEST- NOT IMPLEMENTED FOR MOR YET");
    return MS_TEST_ERROR;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_SetSpeed(MS_TEST_SESSION   ms_test_session,
				XLONG			speed)
{
    XSTATUS status;
    status = LLT_SetSpeed((XCONNECTION)ms_test_session, speed);
    return (status == XSTATUS_OK) ? MS_TEST_OK : MS_TEST_ERROR;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_GetPosition(MS_TEST_SESSION  ms_test_session,
				   XLONG		*position)
{
    XSTATUS status;
    status = LLT_GetPosition((XCONNECTION)ms_test_session, (XULONG *)position);
    return (status == XSTATUS_OK) ? MS_TEST_OK : MS_TEST_ERROR;
}


MS_TEST_STATUS MS_TEST_LiveBegin(
    MS_TEST_CHANNEL_TYPE channel_type,
    MS_TEST_SESSION *p_ms_test_session)
{
    MS_TEST_STATUS              ms_test_status = MS_TEST_OK;
    XUSHORT			num_pids;
    MS_TEST_PID			pid_list[MAX_PIDS];
    MS_TEST_STREAM_CONFIG	stream_config;
    XULONG			is_scrambled;
    XL_STREAM_CONFIG            xlStreamConfig;
    XH_PROGRAM_DESCRIPTOR       programDescriptor;


    if (LiveXcon != -1)
    {
	printf("-MS_TEST- MS_TEST_LiveOpen live is in progress. "
	       "Please first close it");
	return MS_TEST_XCONNECTION_SLOT_NOT_FOUND;
    }
    if (PlaybackXcon != -1)
    {
	printf("-MS_TEST- MS_TEST_LiveOpen playback is already in progress. "
	       "Please first close playback before openning live");
	return MS_TEST_XCONNECTION_SLOT_NOT_FOUND;
    }    
    if (RecordingsXcons[LIVE_INDEX] != -1)
    {
       printf("-MS_TEST- MS_TEST_LiveOpen tuner is taken by a recording. "
	       "Please first close that recording before openning live");
	return MS_TEST_XCONNECTION_SLOT_NOT_FOUND;
    }

    MsTestResolveChannelParamsByType(channel_type, &num_pids, pid_list, &stream_config, &is_scrambled);


    ms_test_status = MS_TEST_SetConfiguration(
	num_pids,
	pid_list,
	stream_config,
	is_scrambled, 
	XFALSE, 
	&xlStreamConfig,
	&programDescriptor);

    if (ms_test_status == MS_TEST_OK)
    {
	ms_test_status = LLT_Live(&programDescriptor, &xlStreamConfig, p_ms_test_session);
    }
    return ms_test_status;
}

MS_TEST_STATUS LLT_Live(
    XH_PROGRAM_DESCRIPTOR      *p_programDescriptor, 
    XL_STREAM_CONFIG           *p_streamConfig, 
    MS_TEST_SESSION            *p_ms_test_session)
{
    XCONNECTION                LLT_xcon;
    XULONG                     tuner;
    XULONG                     demux;
    XULONG                     decoder;
    XSTATUS                    status;

    status = LLT_GetDevices(LLT_CONNECTION_TYPE_LIVE, LIVE_INDEX, &LLT_xcon, &tuner, &demux, &decoder);
    if (status != XSTATUS_OK)
    {
	printf("ERROR MS_TEST_LiveBegin Failed to get devices");
	    return(MS_TEST_ERROR);
    }
    status = LLT_StartLive(LLT_xcon, p_programDescriptor, demux, decoder, tuner, p_streamConfig);
    
    *p_ms_test_session = (MS_TEST_SESSION)LLT_xcon;
    LiveXcon = *p_ms_test_session;

    return (status == XSTATUS_OK) ? MS_TEST_OK : MS_TEST_ERROR;
    
}

MS_TEST_STATUS MS_TEST_LiveEnd(MS_TEST_SESSION ms_test_session)
{
    XSTATUS status;

    status = LLT_StopLive((XCONNECTION)ms_test_session);
    if (status == XSTATUS_OK)
    {
	LiveXcon = -1;
    }

    return (status == XSTATUS_OK) ? MS_TEST_OK : MS_TEST_ERROR;
}


/*===========================================================================*/
MS_TEST_STATUS MS_TEST_DownloadOpen(
    XUCHAR      *url,
    XULONG       downloadOffset,
    XULONG       downloadLength,
    XBOOL        is_stream,
    XUCHAR      *file_name,
    XCONNECTION	 xconnection)
{
    static char params[1024]; /* static is ok since we only support 1 client */
    
    printf("-MS_TEST- MS_TEST_DownloadOpen  xcon=%ld url=%s downloadOffset=%lu downloadLength=%lu file_name=%s\n", 
	   xconnection,
	   url,
	   downloadOffset,
	   downloadLength,
	   file_name);

    MS_TEST_Init();

    if (is_stream)
    {
	sprintf(params,
		"dest_file=\"%s\" packet_size=\"188\" data_file=\"false\" download_src_url=\"%s\" "
		"download_source_offset=\"%lx\" download_source_length=\"%lx\"",
		file_name, 
		url,
		downloadOffset,
		downloadLength);	    
    }
    else
    {
	sprintf(params,
		"dest_file=\"%s\" packet_size=\"1\" data_file=\"true\" download_src_url=\"%s\" "
		"download_source_offset=\"%lx\"", /* download_source_length=\"%lx\" */
		file_name, 
		url,
		downloadOffset);	    
    }
    printf("-MS_TEST- params=%s\n", params);

    MS_OpenItem(PDL_XCONN, 
		MS_XCON_TYPE_FILE_TRANSFER, 
		params);

    pthread_mutex_lock(&g_download_api_mutex);    

    if (g_ms_download_item_status != MS_STATUS_OK || g_ms_download_item_state != MS_ITEM_OPENED)
    {
	return MS_TEST_ERROR;
    }
    
    MS_PrepareItem(PDL_XCONN, "");

    pthread_mutex_lock(&g_download_api_mutex);    

    if (g_ms_download_item_status != MS_STATUS_OK || g_ms_download_item_state != MS_ITEM_PREPARED)
    {
	MS_CloseItem(PDL_XCONN);
	pthread_mutex_lock(&g_download_api_mutex);
	return MS_TEST_ERROR;
    }

    return MS_TEST_OK;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_DownloadSetParams(
    XULONG           max_bit_per_sec,
    XULONG           granularity_bytes)
{
    printf("-MS_TEST- max_bit_per_sec=%lu, granularity_bytes=%lu\n", 
	   max_bit_per_sec, 
	   granularity_bytes);
    
   
    return MS_TEST_OK;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_DownloadRun(XCONNECTION xconnection)
{
    printf("-MS_TEST- MS_TEST_DownloadRun  xcon=%ld\n", xconnection);

    MS_RunItem(PDL_XCONN);
    
    pthread_mutex_lock(&g_download_api_mutex);    

    if (g_ms_download_item_status != MS_STATUS_OK || g_ms_download_item_state != MS_ITEM_RUNNING)
    {
	MS_CloseItem(PDL_XCONN);
	pthread_mutex_lock(&g_download_api_mutex);
	return MS_TEST_ERROR;
    }

    return MS_TEST_OK;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_DownloadStop(XCONNECTION xconnection)
{
    printf("-MS_TEST- MS_TEST_DownloadStop  xcon=%ld\n", xconnection);
    
    MS_StopItem(PDL_XCONN);
    
    pthread_mutex_lock(&g_download_api_mutex);    

    if (g_ms_download_item_status != MS_STATUS_OK || g_ms_download_item_state != MS_ITEM_STOPPED)
    {
	MS_CloseItem(PDL_XCONN);
	pthread_mutex_lock(&g_download_api_mutex);
	return MS_TEST_ERROR;
    }

    return MS_TEST_OK;
 
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_DownloadClose(XCONNECTION xconnection)
{
    printf("-MS_TEST- MS_TEST_DownloadClose  xcon=%ld\n", xconnection);

    MS_CloseItem(PDL_XCONN);
    
    pthread_mutex_lock(&g_download_api_mutex);    

    return MS_TEST_OK;
}

/*===========================================================================*/
void DownloadItemStateNfy(XCONNECTION	xcon,
			  MS_STATUS	       	error_state_status,
			  MS_ITEM_STATE      newState)
{
    printf("-MS_TEST- DownloadItemStateNfy xcon=%ld status=%d state=%d\n", 
	   xcon,
	   error_state_status,
	   newState);

    g_ms_download_item_status = error_state_status;
    g_ms_download_item_state = newState;
    pthread_mutex_unlock(&g_download_api_mutex);
}

/*===========================================================================*/
void DownloadItemEOFNfy(XCONNECTION	xcon,
			XBOOL		isEof)
{
    printf("-MS_TEST- DownloadItemEOFNfy xcon=%ld isEof=%d\n", 
	   xcon,
	   isEof);

    /* invoke the passive eof API - this will trigger a notification in labrat */
    g_eof_nfy_cb((MS_TEST_SESSION)xcon, isEof);
}

/*===========================================================================*/
void DownloadFileTransferInfoNfy(XCONNECTION                  	 xcon,
				 MS_STATUS	            	 status,				   
				 const MS_FILE_TRANSFER_INFO 	*p_info)
{
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_LiveSubstBegin(
    MS_TEST_CHANNEL_TYPE     channel_type,
    int                      scenario_number,
    int                      switch_def_timeout_sec,
    int          	     *p_ms_test_session) 
{
    return MS_TEST_ERROR; 
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_PlaybackSubstBegin(
    char*                    filename,
    int                      scenario_number,
    int                      switch_def_timeout_sec,
    MS_TEST_SUBST_MODE       strategy, 
    int         	     *p_ms_test_session)
{
    return MS_TEST_ERROR; 
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_PlaybackSubstSetPosition(int ms_test_session, XLONG position) 
{
    return MS_TEST_ERROR; 
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_PlaybackSubstSetSpeed(int ms_test_session, int speed)
{
    return MS_TEST_ERROR; 
}



/*===========================================================================*/
MS_TEST_STATUS MS_TEST_SubstEnd(int ms_test_session)
{
    return MS_TEST_ERROR; 
}

/*===========================================================================*/
void MS_TEST_WaitForEndLiveScenario(int ms_test_session, uint32_t timeout, MS_TEST_STATUS* status)
{
    return ; 
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_RegisterSpliceEventCallback(MS_TEST_SPLICE_EVENT_MESSAGES func)
{
    #ifdef ENABLE_DYNAMIC
    s_switch_def_callback = func; 
    MS_RegisterSpliceEventsNfy(MsTestSpliceEventCallback); 
    #endif
    return MS_TEST_OK ; 
}


MS_TEST_STATUS MS_TEST_LiveDummyBegin(MS_TEST_SESSION *p_ms_test_session)
{
    MS_OpenItem(1000, MS_XCON_TYPE_LOCAL_LIVE,""); 
    *p_ms_test_session=MS_TEST_SESSION_DUMMY_LIVE;
    return MS_TEST_OK ; 
}



MS_TEST_STATUS MS_TEST_LiveDummyEnd(MS_TEST_SESSION ms_test_session)
{
    MS_CloseItem(1000); 
    return MS_TEST_OK ;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_LiveToNetBegin(
    MS_TEST_CHANNEL_TYPE  	 channel_type,
    int 			 cm_id,
    int 			 uri_tag,
    MS_TEST_SESSION         *p_ms_test_session)
{
    return MS_TEST_ERROR; 
}


/*===========================================================================*/
MS_TEST_STATUS MS_TEST_LiveToNetEnd(MS_TEST_SESSION          ms_test_session)
{
    return MS_TEST_ERROR; 
}


/*===========================================================================*/

MS_TEST_STATUS MS_TEST_SwitchDef(MS_TEST_SESSION main_asset_session,
				 MS_TEST_SESSION ms_from_session,
				 MS_TEST_SESSION ms_to_session,
				 unsigned int from_playlist_entry_id,
				 unsigned int to_playlist_entry_id,
				 MS_TEST_TRANSITION_POINT_DEFINITION from_transition_point,
				 MS_TEST_TRANSITION_POINT_DEFINITION to_transition_point,
				 MS_TEST_TRANSITION_POINT_DEFINITION main_transition_point)
{
#ifdef ENABLE_DYNAMIC
    XCONNECTION main_asset_xcon = 1000 ;
    XCONNECTION from_xcon; 
    XCONNECTION to_xcon; 
    MS_TEST_STATUS ret_val; 
    MS_STATUS status ; 
    MS_TRANSITION_POINT_DEFINITION ms_from_transition_point ; 
    MS_TRANSITION_POINT_DEFINITION ms_to_transition_point ; 
    MS_TRANSITION_POINT_DEFINITION ms_main_transition_point ; 


    if ( MS_TEST_SESSION_DUMMY_LIVE == ms_from_session )
    {
	from_xcon = 1000; 
    }
    else 
    {
	from_xcon = ms_from_session; 
    }

    if ( MS_TEST_SESSION_DUMMY_LIVE == ms_to_session )
    {
	to_xcon = 1000; 
    }
    else 
    {
	to_xcon = ms_to_session; 
    }

    printf("-MS_TEST- MS_TEST_SwitchDef main_asset_xcon=%d,from_playlist_entry_id=%d,to_playlist_entry_id=%d,from_xcon=%d,to_xcon=%d\n", 
	   (int)main_asset_xcon,
	   from_playlist_entry_id,
	   to_playlist_entry_id,
	   (int)from_xcon,
	   (int)to_xcon
	);
    printf("-MS_TEST- MS_TEST_SwitchDef from_transition_point.pts=%s,from_transition_point.pos_time=%s,from_transition_point.packet_number=%s\n",
	   XI64ToChar(&from_transition_point.pts),
	   XI64ToChar(&from_transition_point.pos_time),
	   XI64ToChar(&from_transition_point.packet_number)
	   );

    printf("-MS_TEST- MS_TEST_SwitchDef to_transition_point.pts=%s,to_transition_point.pos_time=%s,to_transition_point.packet_number=%s\n",
	   XI64ToChar(&to_transition_point.pts),
	   XI64ToChar(&to_transition_point.pos_time),
	   XI64ToChar(&to_transition_point.packet_number)
	   );

    printf("-MS_TEST- MS_TEST_SwitchDef main_transition_point.pts=%s,main_transition_point.pos_time=%s,main_transition_point.packet_number=%s\n",
	   XI64ToChar(&main_transition_point.pts),
	   XI64ToChar(&main_transition_point.pos_time),
	   XI64ToChar(&main_transition_point.packet_number)
	   );
   
  
    XI64Set(&ms_from_transition_point.pts, &from_transition_point.pts); 
    XI64Set(&ms_from_transition_point.pos_time, &from_transition_point.pos_time); 
    XI64Set(&ms_from_transition_point.packet_number, &from_transition_point.packet_number); 
    ms_from_transition_point.is_pts_valid = from_transition_point.is_pts_valid; 
    ms_from_transition_point.is_pos_time_valid = from_transition_point.is_pos_time_valid; 
    ms_from_transition_point.is_packet_number_valid = from_transition_point.is_packet_number_valid; 


    XI64Set(&ms_to_transition_point.pts, &to_transition_point.pts); 
    XI64Set(&ms_to_transition_point.pos_time, &to_transition_point.pos_time); 
    XI64Set(&ms_to_transition_point.packet_number, &to_transition_point.packet_number); 
    ms_to_transition_point.is_pts_valid = to_transition_point.is_pts_valid; 
    ms_to_transition_point.is_pos_time_valid = to_transition_point.is_pos_time_valid; 
    ms_to_transition_point.is_packet_number_valid = to_transition_point.is_packet_number_valid; 
 
    
    XI64Set(&ms_main_transition_point.pts, &main_transition_point.pts); 
    XI64Set(&ms_main_transition_point.pos_time, &main_transition_point.pos_time); 
    XI64Set(&ms_main_transition_point.packet_number, &main_transition_point.packet_number); 
    ms_main_transition_point.is_pts_valid = main_transition_point.is_pts_valid; 
    ms_main_transition_point.is_pos_time_valid = main_transition_point.is_pos_time_valid; 
    ms_main_transition_point.is_packet_number_valid = main_transition_point.is_packet_number_valid; 

    status = MS_SPLICING_SwitchPointDef(main_asset_xcon,
					from_playlist_entry_id,
					to_playlist_entry_id,
					from_xcon,to_xcon, 
					ms_from_transition_point, 
					ms_to_transition_point, 
					ms_main_transition_point); 
    if (MS_STATUS_OK == status) 
    {
	ret_val = MS_TEST_OK ; 
    } else {
	ret_val = MS_TEST_ERROR ; 
    }
    return ret_val ; 
#else
    /* should not get here if not in dynamic*/
    return MS_TEST_ERROR;
#endif /* ENABLE_DYNAMIC */
}

int MS_TEST_GetNumChannels(void)
{
    return NumChannels;
}

const char* MS_TEST_GetChannelName(int channel_index)
{
    if (channel_index < 0 || channel_index > NumChannels)
	return NULL;
    
    return ChannelPropertiesArray[channel_index].channel_name;
}

MS_TEST_CHANNEL_TYPE MS_TEST_GetChannelTypeByName(char *channel_name)
{
    int i;
    MS_TEST_CHANNEL_TYPE channel_type = MS_TEST_CHANNEL_TYPE_INVALID;
    
    for (i=0 ; i<NumChannels ; ++i)
    {
        if (strcmp(channel_name, ChannelPropertiesArray[i].channel_name) == 0)
        {
	    channel_type = ChannelPropertiesArray[i].channel_type;
	    break;
	}
    }    
    
    return channel_type;
}

void MS_TEST_EnumerateRecordings(recording_enumeration_callback callback)
{
    REC_PARAMS_FindRecordings((RECORDING_FOUND_CALLBACK)callback);
}

/***************************************************************************** \
\ Private functions
\*****************************************************************************/

static XH_SEEK_MODE MsSeekModeToXhSeekMode(MS_TEST_SEEK_MODE ms_seek_mode)
{
    XH_SEEK_MODE ret = XH_SEEK_START;
    switch (ms_seek_mode)
    {
	case MS_TEST_SEEK_START:
	    ret = XH_SEEK_START;
	    break;
	case MS_TEST_SEEK_CURRENT:
	    ret = XH_SEEK_CURRENT;
	    break;
	case MS_TEST_SEEK_END:
	    ret = XH_SEEK_END;
	    break;
    }
    return ret;
}

static int MsTestResolveChannelParamsByType(MS_TEST_CHANNEL_TYPE channel_type,
					    XUSHORT *p_num_pids,
					    MS_TEST_PID *p_pid_array,
					    MS_TEST_STREAM_CONFIG *p_stream_config,
					    XULONG *p_is_scrambled)
{
    int i;
    for (i=0 ; i<NumChannels ; ++i)
    {
	if (ChannelPropertiesArray[i].channel_type == channel_type)
	{
	    *p_num_pids = ChannelPropertiesArray[i].num_pids;
	    *p_stream_config = ChannelPropertiesArray[i].stream_config;
	    memcpy(p_pid_array, 
		   ChannelPropertiesArray[i].pid_list, 
		   sizeof(ChannelPropertiesArray[i].pid_list));
	    *p_is_scrambled = ChannelPropertiesArray[i].is_scrambled;
	    return 0;
	}
    }
    
    /* not found */
    return -1;
}
#ifdef ENABLE_DYNAMIC
static void MsTestSpliceEventCallback(XCONNECTION             main_asset_xcon,
				      MS_STATUS               status,
				      XLONG                   speed,
				      MS_SPLICE_EVENT_TYPE    event_type,
				      unsigned int            cur_displayed_playlist_entry_id,
				      XCONNECTION             cur_media_connection,
				      XI64                    position_in_cur_entry,
				      unsigned int            prev_displayed_playlist_entry_id,
				      XCONNECTION             prev_media_connection,
				      XI64                    position_in_prev_entry)
{
    s_switch_def_callback(main_asset_xcon,
			  status,
			  speed,
			  (MS_TEST_SPLICE_EVENT_TYPE) event_type,
			  cur_displayed_playlist_entry_id,
			  cur_media_connection,
			  position_in_cur_entry,
			  prev_displayed_playlist_entry_id,
			  prev_media_connection,
			  position_in_prev_entry); 
}
#endif

/* 
   In case we plan to add OSD text ... 
   Currently did not go for it since it requires DaVinci (graphics) which requires core 
*/


/* #include "type.h" */
/* #include "apitype.h" */
/* #include "apigui.h" */
/* #include "api_dvci.h" */
 
/*     DavinciCanvas canvas; */
    
/*     APIDavinci_CreateCanvas((UBYTE *)"VISIBLE_SCREEN", */
/* 			    100, /\* x *\/ */
/* 			    100, /\* y *\/ */
/* 			    400, /\* width *\/ */
/* 			    200, /\* height *\/ */
/* 			    &canvas); */

/*     APIDavinci_DrawText(&canvas, "Record Open", 100, 100); */

void MS_TEST_SetESPNotificationDelay(XULONG pts_timeout)
{
    printf("-MS_TEST- MS_TEST_SetESPNotificationDelay pts_timeout=%d\n", (int) pts_timeout) ;

#ifdef ENABLE_DYNAMIC
    ESP_SIMULATOR_SetPTSNotificationDelay(pts_timeout); 
#endif
}

MS_TEST_STATUS MS_TEST_Setup_DB_for_Dynamic(MS_TEST_SESSION *ms_test_session)
{
    printf("-MS_TEST- MS_TEST_Setup_DB_for_Dynamic function stub for MOR\n");
#ifndef ENABLE_DYNAMIC
    printf("Not supported!\n");
    return -1;
#else
    return 0;
#endif
}

void MS_TEST_SetProgramDescriptor(
    XL_PID                        xlPidList[],
    XUSHORT                       num_pids,
    XULONG                        is_scrambled,
    XULONG                        is_append,
    XH_PROGRAM_DESCRIPTOR        *p_programDescriptor)
{
    int i;
    for (i=0; i< num_pids; i++)
    {
	p_programDescriptor->pidList[i].pidType = xlPidList[i].pidType;
	p_programDescriptor->pidList[i].pid= xlPidList[i].pid;
	p_programDescriptor->pidList[i].ecmPid= xlPidList[i].ecmPid;
    }
    
    p_programDescriptor->numPids = num_pids;
    p_programDescriptor->isScrambled = is_scrambled;
    p_programDescriptor->isAppend = is_append;
    p_programDescriptor->isValidCWNeeded = is_scrambled;
}
