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

/** @addtogroup channels channels
 * @{
 *  !!!!!!!!!!!!!!!!!!!!!!! this file should be re-write for fusion channels !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
 */
/**
 * 
 * @file   channels.c
 * @author Gal Moshitch
 * @date   Sat Mar  7 23:46:10 2009
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include <string.h> /* for strcmp() */

/* project include files */						    
#include "channels.h"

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
		0x907, /* pid */
		0 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_AUDIO, /* pidType */
		0x908, /* pid */ 
		0 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x907, /* pid */
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_MPEG2_SD, /* videoCoding */
	    MS_TEST_ENCODING_MPEG2_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1000000, /* frequency */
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
		0x910, /* pid */
		0x506 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_AUDIO, /* pidType */
		0x911, /* pid */ 
		0x506 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x910, /* pid */
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_MPEG2_SD, /* videoCoding */
	    MS_TEST_ENCODING_MPEG2_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1000000, /* frequency */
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
		0x200, /* pid */
		0x500 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_AUDIO, /* pidType */
		0x28a, /* pid */ 
		0x500 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x80, /* pid */
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_AVC_HD, /* videoCoding */
	    MS_TEST_ENCODING_MPEG2_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1200000, /* frequency */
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
		0x908, /* pid */
		0 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x907, /* pid */ 
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_MPEG2_SD, /* videoCoding */
	    MS_TEST_ENCODING_MPEG2_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1000000, /* frequency */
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
		0x911, /* pid */
		0x506 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x910, /* pid */ 
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_MPEG2_SD, /* videoCoding */
	    MS_TEST_ENCODING_MPEG2_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1000000, /* frequency */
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
		0x200, /* pid */
		0 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_AUDIO, /* pidType */
		0x28a, /* pid */ 
		0 /* ecmPid */
	    },
	    {
		MS_TEST_PID_TYPE_PCR, /* pidType */
		0x80, /* pid */
		0 /* ecmPid */
	    }
	},
	{ /* stream_config */
	    MS_TEST_ENCODING_AVC_HD, /* videoCoding */
	    MS_TEST_ENCODING_MPEG2_SD, /* audioCoding */
	    MS_TEST_TRANSPORT_MPEG2, /* transport */
	    { /* tuningConfig */
		1000000, /* frequency */
		MS_TEST_POLARITY_VERTICAL, /* polarity */
		MS_TEST_FEC_2_3, /* FEC */
		2750000, /* symbol_rate */
	    }
	},
	0, /* is_scrambled */
    }
};

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/



/*****************************************************************************/
int CHANNELS_GetNumChannels(void)
{
    return NumChannels;;
}

/*****************************************************************************/
char* CHANNELS_GetChannelName(int channel_index)
{
    if (channel_index < 0 || channel_index > NumChannels)
	return NULL;

    return ChannelPropertiesArray[channel_index].channel_name;
}

/*****************************************************************************/
int CHANNELS_ResolveChannelParamsByType(
    MS_TEST_CHANNEL_TYPE channel_type,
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

/*****************************************************************************/
int CHANNELS_ResolveChannelParamsByName(
    char *channel_name,
    XUSHORT *p_num_pids,
    MS_TEST_PID *p_pid_array,
    MS_TEST_STREAM_CONFIG *p_stream_config,
    XULONG *p_is_scrambled)
{
    int i;
    for (i=0 ; i<NumChannels ; ++i)
    {
	if (strcmp(channel_name, ChannelPropertiesArray[i].channel_name) == 0)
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

/** @} end addtogroup channels
 */

