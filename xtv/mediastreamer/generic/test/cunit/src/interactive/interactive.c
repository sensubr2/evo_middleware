/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/* sim_deviceman_mock.c
 * Author: Ziv Lifshits
 * Date :  18-11-2007
 *
 */


/*****************************************************************************\
  Include files
\*****************************************************************************/
#include <pthread.h>
#include <assert.h>

#include "soapH.h"
#include "msl.nsmap"
#include "interactive.h"

#include "ms_test.h"
#include "helpers.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

#define LIVE_XCON 1
#define LIVE_TUNER 1
#define LIVE_DEMUX 2
#define LIVE_DECODER 0

#define FIRST_RECORDING_XCON 2
#define FIRST_RECORDING_TUNER 0
#define FIRST_RECORDING_DEMUX 0

#define SECOND_RECORDING_XCON 3
#define SECOND_RECORDING_TUNER 1
#define SECOND_RECORDING_DEMUX 1

#define PLAYBACK_XCON 4
#define PLAYBACK_DEMUX 2
#define PLAYBACK_DECODER 0


#define STEAM_FROM_NET_PREFIX "stream_from_net"
#define UDP_CLIENT_AV_PREFIX  "udp_client_av"
#define UDP_CLIENT_SI_PREFIX  "udp_client_si"
#define PLAY_TO_NET_PREFIX                                 "play_to_net"
#define SHARED_PLANNER_SERVER_PREFIX                           "SP_SERVER: "
#define SHARED_PLANNER_CLIENT_PREFIX                           "SP_CLIENT: "


#define DUMMY_REC_FILE "dummy\\str.str"


/*****************************************************************************\
  Variables
\*****************************************************************************/
static long master;
static long slave;
static struct soap soap;
static int  SessionID = 0;

static int InteractiveRunning;

static pthread_t thread_id;

static MS_TEST_SESSION g_live_session = MS_TEST_SESSION_ILLEGAL; 
static MS_TEST_SESSION g_first_record_session = MS_TEST_SESSION_ILLEGAL;
static MS_TEST_SESSION g_second_record_session = MS_TEST_SESSION_ILLEGAL;
static MS_TEST_SESSION g_playback_session = MS_TEST_SESSION_ILLEGAL;
static char first_recording_file_name[MAX_FILE_NAME];
static char second_recording_file_name[MAX_FILE_NAME];
static char playback_file_name[MAX_FILE_NAME];

static char ValidEntries[MAX_FILE_NAME*MAX_RECORDINGS];

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/

static void* InteractiveMainThread(void* arg);

static void RecordingFoundCallback(char* file_name);

static char *GetSessionTypeAndFileNameWithoutPrefix(char *file_name, MS_TEST_SESSION_TYPE *p_session_type);


/*****************************************************************************\
  Functions implementation
\*****************************************************************************/
/*===========================================================================*/
int INTERACTIVE_Init()
{ 
    soap_init(&soap);

    srand(time(NULL));
    SessionID = rand();
  
    soap.bind_flags |= SO_REUSEADDR;
    master = soap_bind(&soap, NULL, 8080, 100); /* port 80 */    
    if (master < 0){ 
	soap_print_fault(&soap, stderr);
	return -1;
    }
#ifdef DEBUG
    fprintf(stderr, "Socket connection successful: master socket = %ld\n", master);
#endif
    InteractiveRunning = 1;

    ms_force_no_drm();
    /* Create thread */
    pthread_create(&thread_id, NULL, InteractiveMainThread, NULL);

    return 0;
}
	

/*===========================================================================*/
int INTERACTIVE_Terminate()
{
    InteractiveRunning = 0;

    return 0;
}


/*---------------------------------------------------------------------------*/
static void* InteractiveMainThread(void* arg)
{
    while (InteractiveRunning){ 
	slave = soap_accept(&soap);
#ifdef DEBUG
	fprintf(stderr, "Socket connection successful: slave socket = %ld\n", slave);
#endif
	if (slave < 0)
	{ 
	    soap_print_fault(&soap, stderr);
	    return NULL;
	} 
	soap_serve(&soap);
	soap_end(&soap);
    }

    return NULL;
}

/*---------------------------------------------------------------------------*/
int ns__LiveStart(struct soap *p_soag, char *channel_name, long *p_result)
{    
    MS_TEST_STATUS status;
    MS_TEST_CHANNEL_TYPE channel_type = MS_TEST_GetChannelTypeByName(channel_name);
    
    status = MS_TEST_LiveBegin(channel_type, &g_live_session);
    *p_result = (status == MS_TEST_OK) ? 0 : -1;
    return SOAP_OK;
}

/*---------------------------------------------------------------------------*/
int ns__LiveStop(struct soap *p_soag, char *channel_name, long *p_result)
{
    MS_TEST_STATUS status;
    if (g_live_session != MS_TEST_SESSION_ILLEGAL)
    {
	status = MS_TEST_LiveEnd(g_live_session);
	*p_result = (status == MS_TEST_OK) ? 0 : -1;
	g_live_session = MS_TEST_SESSION_ILLEGAL;
    }
    else
    {
	*p_result = -1;
#ifdef DEBUG
	fprintf(stderr, "LiveStop requested but there is no live session running\n");
#endif
    }
    
    return SOAP_OK;
}


/*---------------------------------------------------------------------------*/
int ns__RecordStart(struct soap *p_soag, char *channel_name, char *file_name, long *p_result)
{
    MS_TEST_STATUS status;
    int num_tuners_in_use;
    MS_TEST_SESSION *p_record_session = 0;
    MS_TEST_CHANNEL_TYPE channel_type = MS_TEST_GetChannelTypeByName(channel_name);

    num_tuners_in_use = 
	((g_first_record_session == MS_TEST_SESSION_ILLEGAL) ? 0 : 1) +
	((g_second_record_session == MS_TEST_SESSION_ILLEGAL) ? 0 : 1) +
	((g_live_session == MS_TEST_SESSION_ILLEGAL) ? 0 : 1);	

    if (num_tuners_in_use < 2)
    {
	if (g_first_record_session == MS_TEST_SESSION_ILLEGAL)
	{
	    p_record_session=&g_first_record_session;
	    strncpy(first_recording_file_name, file_name, MAX_FILE_NAME);
	    assert(first_recording_file_name[MAX_FILE_NAME-1] == 0);
	}
	else
	{
	    p_record_session=&g_second_record_session;
	    strncpy(second_recording_file_name, file_name, MAX_FILE_NAME);
	    assert(second_recording_file_name[MAX_FILE_NAME-1] == 0);
	}
	
	status = MS_TEST_RecordBegin(channel_type, file_name, 0 /* is append*/, p_record_session);
	*p_result = (status == MS_TEST_OK) ? 0 : -1;	

    }
    else {
	*p_result = -1;
    }
        
    return SOAP_OK;
}


/*---------------------------------------------------------------------------*/
int ns__RecordStop(struct soap *p_soag, char *file_name, long *p_result)
{
    MS_TEST_STATUS status;
    
    if (strcmp(file_name, first_recording_file_name) == 0)
    {
	status = MS_TEST_RecordEnd(g_first_record_session);
	g_first_record_session = MS_TEST_SESSION_ILLEGAL;
        *p_result = (status == MS_TEST_OK) ? 0 : -1;	
    }
    else if (strcmp(file_name, second_recording_file_name) == 0)
    {
	status = MS_TEST_RecordEnd(g_second_record_session);
        g_second_record_session = MS_TEST_SESSION_ILLEGAL;
        *p_result = (status == MS_TEST_OK) ? 0 : -1;
    }
    else
    {
	*p_result = -1;
    }      
	
    return SOAP_OK;
}


/*---------------------------------------------------------------------------*/
int ns__RecordDelete(struct soap *p_soag, char *file_name, long *p_result)
{
    return SOAP_OK;
}


/*---------------------------------------------------------------------------*/
int ns__PlaybackStart(struct soap *p_soag, char *file_name, long *p_result)
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION_TYPE session_type;

    fprintf(stderr, "PlaybackStart, file name is '%s'\n", file_name);

    if (strncmp(file_name, STEAM_FROM_NET_PREFIX, strlen(STEAM_FROM_NET_PREFIX)) == 0)
    {
	/* file name string will look like : 
	   stream_from_net_prefix;channel_type;cm_id;url;
	*/

	MS_TEST_CHANNEL_TYPE channel_type;
	char *channel_enum_str;
	int cm_id;
	char *cm_id_str;
	int drm_sim_num_op;
	char *drm_sim_num_op_str;
	char *url;
		
	strtok(file_name, ";"); 

	/* parse channel */
	channel_enum_str = strtok(NULL, ";");
	if (channel_enum_str == NULL)
	{
	    fprintf(stderr, "Error parsing channel type\n");
	    *p_result = -1;
	    return SOAP_ERR;
	}
	channel_type = atoi(channel_enum_str);
	if (channel_type < MS_TEST_CHANNEL_TYPE_INVALID || 
	    channel_type > MS_TEST_CHANNEL_TYPE_LAST)
	{
	    fprintf(stderr, "Error parsing channel num. string=%s\n", channel_enum_str);
	    *p_result = -1;
	    return SOAP_ERR;
	}

	/* parse cm id */
	cm_id_str = strtok(NULL, ";");
	if (cm_id_str == NULL)
	{
	    fprintf(stderr, "Error parsing CM ID\n");
	    *p_result = -1;
	    return SOAP_ERR;
	}
	cm_id = atoi(cm_id_str);
	if (cm_id_str <= 0)
	{
	    fprintf(stderr, "Error parsing CM ID. string=%s\n", cm_id_str);
	    *p_result = -1;
	    return SOAP_ERR;
	}

	/* parse drm sim num operation */
        drm_sim_num_op_str = strtok(NULL, ";");
        if (drm_sim_num_op_str == NULL)
        {
            fprintf(stderr, "Error parsing DRM_SIM_NUM_OP\n");
            *p_result = -1;
            return SOAP_ERR;
        }
        drm_sim_num_op = atoi(drm_sim_num_op_str);
        if (drm_sim_num_op < 0)
        {
            fprintf(stderr, "Error parsing DRM_SIM_NUM_OP. string=%s\n", drm_sim_num_op_str);
            *p_result = -1;
            return SOAP_ERR;
        }

	
	/* parse server ip */
	url = strtok(NULL, ";");
	if (url == NULL)
	{
	    fprintf(stderr, "Error parsing server ip address\n");
	    *p_result = -1;
	    return SOAP_ERR;
	}

	/* override playback - no need to change PIDs as we are playing
	   the same recording as on the server */
	ms_stream_from_net_begin(url, cm_id, channel_type, 0, -1, -1, -1, -1, &g_playback_session,drm_sim_num_op); 
	*p_result = 0; 
    
	return SOAP_OK;
    }
    else if (strncmp(file_name, PLAY_TO_NET_PREFIX, strlen(PLAY_TO_NET_PREFIX)) == 0)
    {
	/* file name string will look like : 
	   play_to_net_prefix; file_name; cm_id;
	*/
	int cm_id;
	char *cm_id_str;
	char *file_name_tmp;
		
	/* pass the prefix part*/
	strtok(file_name, ";"); 

	/* parse file name */
	file_name_tmp = strtok(NULL, ";");
	if (file_name_tmp == NULL)
	{
	    fprintf(stderr, "Error parsing file name\n");
	    *p_result = -1;
	    return SOAP_ERR;
	}

	strcpy(playback_file_name, file_name_tmp);
	fprintf(stderr, MS_TEST_PRINT_HEADER "parsed file name '%s'\n",playback_file_name);


	/* parse cm id */
	cm_id_str = strtok(NULL, ";");
	if (cm_id_str == NULL)
	{
	    fprintf(stderr, "Error parsing CM ID\n");
	    *p_result = -1;
	    return SOAP_ERR;
	}
	cm_id = atoi(cm_id_str);
	if (cm_id_str <= 0)
	{
	    fprintf(stderr, "Error parsing CM ID. string=%s\n", cm_id_str);
	    *p_result = -1;
	    return SOAP_ERR;
	}
	

	/* override playback */
	ms_play_to_net_begin(NULL, cm_id, playback_file_name, 0, &g_playback_session); 
	*p_result = 0; 
    
	return SOAP_OK;
    }


    if (strncmp(file_name, UDP_CLIENT_AV_PREFIX, strlen(UDP_CLIENT_AV_PREFIX)) == 0)
    {
	ms_udp_client_enable_override_playback("multicast://233.10.47.11:8090", 1, 
					       69, 
					       68,
					       MS_COMPONENT_ENC_VIDEO_MPEG2,
					       MS_COMPONENT_ENC_AUDIO_MPEG_ISO);
    }
 
    if (strncmp(file_name, UDP_CLIENT_SI_PREFIX, strlen(UDP_CLIENT_SI_PREFIX)) == 0)
    {
	ms_udp_client_enable_override_playback("multicast://233.10.47.11:8090", 0, -1, -1, -1, -1);
    }

    /* HACK (for play to net). Will be removed when interactive GUI provides option. */
    file_name = GetSessionTypeAndFileNameWithoutPrefix(file_name, &session_type);

    status = MS_TEST_PlaybackBegin(session_type,
				 file_name,
				 1000, /* speed */
				 MS_TEST_SEEK_START,
				 0, /* position */
				 &g_playback_session);
    
    strcpy(playback_file_name, file_name);
    
    *p_result = (status == MS_TEST_OK) ? 0 : -1;
    
    return SOAP_OK;
}


/*---------------------------------------------------------------------------*/
int ns__PlaybackStop(struct soap *p_soag, char *file_name, long *p_result)
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION_TYPE session_type;

    if (strncmp(file_name, STEAM_FROM_NET_PREFIX, strlen(STEAM_FROM_NET_PREFIX)) == 0)
    {
	ms_stream_from_net_end(g_playback_session); 
	return SOAP_OK;
    }
  
    /* HACK (for play to net). Will be removed when interactive GUI provides option. */
    file_name = GetSessionTypeAndFileNameWithoutPrefix(file_name, &session_type);

    if ((strcmp(playback_file_name, file_name) == 0) &&
	(g_playback_session != MS_TEST_SESSION_ILLEGAL))
    {
	status = MS_TEST_PlaybackEnd(g_playback_session);
	g_playback_session = MS_TEST_SESSION_ILLEGAL;
        *p_result = (status == MS_TEST_OK) ? 0 : -1;
    }
    else
    {
	*p_result=-1;
    }
    return SOAP_OK;
}


/*---------------------------------------------------------------------------*/
int ns__PlaybackSetSpeed(struct soap *p_soag, char *file_name, long speed, long *p_result)
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION_TYPE session_type;
  
    /* HACK (for play to net). Will be removed when interactive GUI provides option. */
    file_name = GetSessionTypeAndFileNameWithoutPrefix(file_name, &session_type);

    if ((strcmp(playback_file_name, file_name) == 0) &&
	(g_playback_session != MS_TEST_SESSION_ILLEGAL))
    {
	status = MS_TEST_SetSpeed(g_playback_session, speed);
        *p_result = (status == MS_TEST_OK) ? 0 : -1;
    }
    else
    {
	*p_result=-1;
    }
    return SOAP_OK;
}


/*---------------------------------------------------------------------------*/
int ns__PlaybackGetSpeed(struct soap *p_soag, char *file_name, struct ns__PlaybackGetSpeedResult *p_result)
{
    MS_TEST_SESSION_TYPE session_type;
  
    /* HACK (for play to net). Will be removed when interactive GUI provides option. */
    file_name = GetSessionTypeAndFileNameWithoutPrefix(file_name, &session_type);

    if ((strcmp(playback_file_name, file_name) == 0) &&
	(g_playback_session != MS_TEST_SESSION_ILLEGAL))
    {
	p_result->speed = 0;
        p_result->result = 0;
    }
    else
    {
	p_result->result=-1;
    }
    return SOAP_OK;

}


/*---------------------------------------------------------------------------*/
int ns__PlaybackSetPosition(struct soap *p_soap, char *file_name, LONG64 position, enum POSITION_REF ref, long *p_result)
{
    MS_TEST_STATUS status;
    MS_TEST_SEEK_MODE seek_mode;
    MS_TEST_SESSION_TYPE session_type;
  
    /* HACK (for play to net). Will be removed when interactive GUI provides option. */
    file_name = GetSessionTypeAndFileNameWithoutPrefix(file_name, &session_type);

    if ((strcmp(playback_file_name, file_name) == 0) &&
	(g_playback_session != MS_TEST_SESSION_ILLEGAL))
    {
	switch (ref)
	{
	    case E_POSITION_REF_BEGIN:
		seek_mode = MS_TEST_SEEK_START;
		break;
	    case E_POSITION_REF_CURRENT:
		seek_mode = MS_TEST_SEEK_CURRENT;
		break;
	    case E_POSITION_REF_END:
		seek_mode = MS_TEST_SEEK_END;
		break;
	    default:
		seek_mode = MS_TEST_SEEK_START;
		break;		
	}
	status = MS_TEST_Seek(g_playback_session, position, seek_mode);
        *p_result = (status == MS_TEST_OK) ? 0 : -1;
    }
    else
    {
	*p_result=-1;
    }
    return SOAP_OK;

}


/*---------------------------------------------------------------------------*/
int ns__PlaybackGetPosition(struct soap *p_soag, char *file_name,  struct ns__PlaybackGetPositionResult *p_result)
{
    XLONG position;
    MS_TEST_STATUS status;
    MS_TEST_SESSION_TYPE session_type;
  
    /* HACK (for play to net). Will be removed when interactive GUI provides option. */
    file_name = GetSessionTypeAndFileNameWithoutPrefix(file_name, &session_type);
    
    if ((strcmp(playback_file_name, file_name) == 0) &&
	(g_playback_session != MS_TEST_SESSION_ILLEGAL))
    {
	status = MS_TEST_GetPosition(g_playback_session, &position);
	p_result->position = position;
	p_result->result = (status == MS_TEST_OK) ? 0 : -1;
    }
    else
    {
	p_result->result=-1;
    }
    return SOAP_OK;

}


/*---------------------------------------------------------------------------*/
int ns__GetSessionID(struct soap *p_soap, struct ns__GetSessionIDResult *p_result)
{     
    p_result->id = SessionID;
    p_result->result = 1;
    return SOAP_OK;
}

/*---------------------------------------------------------------------------*/
int ns__GetServices(struct soap *p_soap, struct ns__GetServicesResult *p_result)
{
    unsigned int size = 0;
    int num_channels;
    int i;
    int buffer_offset;

    num_channels = MS_TEST_GetNumChannels();
    
    for (i=0 ; i<num_channels ; ++i)
    {
	size += strlen(MS_TEST_GetChannelName(i)) + 1; /* for channel + ; or /0 */
    }
    
    p_result->names = (char*)soap_malloc(p_soap, size);
    
    buffer_offset = 0;
    for (i=0 ; i<num_channels ; ++i)
    {
	strcpy(&p_result->names[buffer_offset], MS_TEST_GetChannelName(i));
	buffer_offset += strlen(MS_TEST_GetChannelName(i));
	if (i < num_channels - 1) /* not last one */
	    p_result->names[buffer_offset] = ';';
	else
	    p_result->names[buffer_offset] = '\0';
	++buffer_offset;
    }

    p_result->result = 0;
    return SOAP_OK;
}


/*---------------------------------------------------------------------------*/
int ns__GetEntries(struct soap *p_soap, struct ns__GetEntriesResult *p_result)
{
    int len;
    memset(ValidEntries, 0, sizeof(ValidEntries));
    
    MS_TEST_EnumerateRecordings(RecordingFoundCallback);
       
    len = strlen(ValidEntries);
    if (len > 0)
    {
	ValidEntries[len-1] = '\0';
    }
    else
    {
	len = 1;
    }

    p_result->result = 0;
    p_result->names = (char*)soap_malloc(p_soap, len);
    strcpy(p_result->names, ValidEntries);
    return SOAP_OK;
}

int ns__UserContentPlaybackStart(struct soap *p_soag,char *url, long *p_result)
{
	ms_playback_begin(MS_TEST_SESSION_TYPE_NON_TS_PLAYBACK,
			  url,
			  1000,
			  MS_TEST_SEEK_START,
			  0,
			  &g_playback_session);

    return SOAP_OK;

}
int ns__UserContentPlaybackStop(struct soap *p_soag, char *url, long *p_result)
{
    ms_playback_end(g_playback_session);

    return SOAP_OK;
    
}

int ns__UserContentPlaybackSetSpeed(struct soap *p_soag, int new_speed, long *p_result)
{
	MS_TEST_SetSpeed(g_playback_session, new_speed);

	return SOAP_OK;
    
}

int ns__UserContentPlaybackSetPosition(struct soap *p_soag, long position, long *p_result)
{

    MS_TEST_Seek(g_playback_session,
		 position,
		 MS_TEST_SEEK_START);

    return SOAP_OK;
    
}

int ns__SubstLiveStart(struct soap* p_soap, char *channel_name, long scenario, long time_before_switch_to_set_splicedef, struct ns__MsTestSessionIdAllocatedResult *p_result)

{
    MS_TEST_STATUS status;
    MS_TEST_CHANNEL_TYPE channel_type = MS_TEST_GetChannelTypeByName(channel_name);
    int session_id ; 

    status = MS_TEST_LiveSubstBegin(channel_type , scenario, time_before_switch_to_set_splicedef, &session_id); 

    p_result->session_id = session_id ; 
    p_result->result = 0 ; 
    return SOAP_OK ; 
}
int ns__SubstLiveEnd(struct soap* p_soap, long session_id, long *p_result)
{
    MS_TEST_STATUS status;

    status = MS_TEST_SubstEnd(session_id) ;
    *p_result = 0 ; 

    return SOAP_OK ;
}


int ns__SubstPlaybackStart(struct soap* p_soap, char *file_name, long scenario, long time_before_switch_to_set_splicedef, long mode, struct ns__MsTestSessionIdAllocatedResult *p_result)
{
    MS_TEST_STATUS status;
    MS_TEST_SUBST_MODE subst_mode = MS_TEST_SUBST_MODE_TIMING; 
    int session_id ; 

    if (0 == mode) 
    {
	subst_mode = MS_TEST_SUBST_MODE_TIMING ; 
    } 
    else if (1 == mode)
    {
	subst_mode = MS_TEST_SUBST_MODE_WINDOW ; 
    }

    status = MS_TEST_PlaybackSubstBegin(file_name, scenario, time_before_switch_to_set_splicedef, subst_mode, &session_id); 

    p_result->session_id = session_id ; 
    p_result->result = 0 ; 
	
    return SOAP_OK ;

}

int ns__SubstPlaybackEnd(struct soap* p_soap, long session_id, long *p_result)
{
    MS_TEST_STATUS status;

    status = MS_TEST_SubstEnd(session_id) ;
    *p_result = 0 ; 

    return SOAP_OK ;
}

int ns__SubstPlaybackSetSpeed(struct soap* p_soap, long session_id, long speed, long *p_result)
{
    MS_TEST_STATUS status;

    status = MS_TEST_PlaybackSubstSetSpeed(session_id, speed) ;
    *p_result = 0 ; 

    return SOAP_OK ;
}

int ns__SubstPlaybackSetPosition(struct soap* p_soap, long session_id, LONG64 position, enum POSITION_REF ref, long *p_result)
{
    MS_TEST_STATUS status;

    status = MS_TEST_PlaybackSubstSetPosition(session_id, position) ;
    *p_result = 0 ; 

    return SOAP_OK ;
}

int ns__SubstPlaybackGetSpeed(struct soap* p_soap, long session_id, struct ns__PlaybackGetSpeedResult *p_result)
{
    
    p_result->speed = -1;
    p_result->result = 0;

    return SOAP_OK ;
}

int ns__SubstPlaybackGetPosition(struct soap* p_soap, long session_id, struct ns__PlaybackGetPositionResult *p_result)
{
    MS_TEST_STATUS status;
    XLONG position;

    status = MS_TEST_GetPosition(session_id, &position);
    p_result->position = position;
    p_result->result = 0;

    return SOAP_OK ;
}


/*---------------------------------------------------------------------------*/
static void RecordingFoundCallback(char* file_name)
{
    strcat(ValidEntries, file_name);
    strcat(ValidEntries, ";");
}




static char * GetSessionTypeAndFileNameWithoutPrefix(char *file_name, MS_TEST_SESSION_TYPE *p_session_type)
{
    char *fileWithoutPrefix = file_name;
    char *p_file_name_end;
    
    fprintf(stderr, "GetSessionTypeAndFileNameWithoutPrefix got file name '%s'\n",file_name);
    if((strncmp(file_name,PLAY_TO_NET_PREFIX,strlen(PLAY_TO_NET_PREFIX)) == 0))
    {
	*p_session_type = MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK;
	fileWithoutPrefix += strlen(PLAY_TO_NET_PREFIX)+1; /* +1 for the ';' sespertor */
	fprintf(stderr, MS_TEST_PRINT_HEADER "remove prefix this is play_to_net '%s'\n",fileWithoutPrefix);

	p_file_name_end = strstr(fileWithoutPrefix,";");
	fprintf(stderr, MS_TEST_PRINT_HEADER "p_file_name_end is at '%s'\n",p_file_name_end);

	p_file_name_end[0] = '\0'; /* add null bytes */
	fprintf(stderr, MS_TEST_PRINT_HEADER "remove the suffix this is play_to_net '%s'\n",fileWithoutPrefix);

    }
    else if ((strncmp(file_name,SHARED_PLANNER_SERVER_PREFIX,strlen(SHARED_PLANNER_SERVER_PREFIX)) == 0))
    {
        *p_session_type = MS_TEST_SESSION_TYPE_SHARED_PLANNER_SERVER;
        fileWithoutPrefix += strlen(SHARED_PLANNER_SERVER_PREFIX);    
    }
    else if ((strncmp(file_name,SHARED_PLANNER_CLIENT_PREFIX,strlen(SHARED_PLANNER_CLIENT_PREFIX)) == 0))
    {
        *p_session_type = MS_TEST_SESSION_TYPE_SHARED_PLANNER_CLIENT;
        fileWithoutPrefix += strlen(SHARED_PLANNER_CLIENT_PREFIX);        
    }    
    else
    {
	*p_session_type = MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK;
    }
    return fileWithoutPrefix;
}


