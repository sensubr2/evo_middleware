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

/** @addtogroup file_params file_params
 * @{
 */
/**
 * 
 * @file   file_params.c
 * @author Gal Moshitch
 * @date   Sat Mar  7 23:46:10 2009
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include <string.h> /* for strcmp() */
#include <stdio.h> /* for printf() */
#include <assert.h>

/* project include files */						    
#include "xtvfsapi.h"
#include "rec_params.h"
#include "interactive.h"

#define RECORDING_FORMAT_ERROR_MESSAGE "File should be in format <DIR up to 8 charecters>\\<FILE in 8.3 format>\n"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

#define DB_NAME "DB.PMT"

typedef struct _FILE_PARAMS
{
    char file_name[MAX_FILE_NAME];
    XUSHORT num_pids;
    MS_TEST_PID pid_array[MAX_PIDS]; /* MAX_PIDS defined in ms_test.h */
    MS_TEST_STREAM_CONFIG stream_config;
    XULONG is_scrambled;    
} FILE_PARAMS;

static int NumRecordings;
static char RecordingDBs[MAX_RECORDINGS][MAX_FILE_NAME];

#define MAX_SIMPLE_PMT (1024)
static char SimplePmt[MAX_SIMPLE_PMT];

/*****************************************************************************\
\Globals								    
\*****************************************************************************/

static RECORDING_FOUND_CALLBACK RecordingFoundCallback;

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

static void SerializeParams(char *params_file_name, FILE_PARAMS *p_params);

static void DeserializeParams(char *params_file_name, FILE_PARAMS *p_params);

static int XtvDirEnumcb(char *path,xtvfsStatusObject *pstat);

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*****************************************************************************/
int REC_PARAMS_IsValidRecodingName(char* file_name)
{
    char dir_name[MAX_FILE_NAME];
    char *dir_end;
    int len;

    printf("File name is %s\n", file_name);

    if (strstr(file_name, "http://"))
    {
	return 1;
    }

    strcpy(dir_name, file_name);
    dir_end = strrchr(dir_name, '\\');
    if (dir_end == NULL)
    {
	printf("No dir name. " RECORDING_FORMAT_ERROR_MESSAGE);
	return 0;
    }
    
    len = strlen(dir_end+1);
    if (len < 1 || len > 11)
    {
	printf("Bad file length %d " RECORDING_FORMAT_ERROR_MESSAGE, len);
	return 0;
    }
    *dir_end = '\0';

    len = strlen(dir_name);
    if (len < 1 || len > 8)
    {
	printf("Bad dir length %d " RECORDING_FORMAT_ERROR_MESSAGE, len);
	return 0;
    }

    if (strrchr(dir_name, '\\') != NULL)
    {
	printf("There should only be one \\ after dir name " RECORDING_FORMAT_ERROR_MESSAGE);	
	return 0;
    }
    
    return 1;
}


/*****************************************************************************/
int REC_PARAMS_Serialize(char *file_name,
			 XUSHORT num_pids,
			 MS_TEST_PID *pid_array,
			 MS_TEST_STREAM_CONFIG stream_config,
			 XULONG is_scrambled)
{
    char params_file_name[MAX_FILE_NAME];
    char dir_name[MAX_FILE_NAME];
    char *dir_end;
    FILE_PARAMS params;

    strcpy(params.file_name, file_name);
    params.num_pids = num_pids;
    memcpy(params.pid_array, pid_array, sizeof(MS_TEST_PID)*MAX_PIDS);
    params.stream_config = stream_config;
    params.is_scrambled = is_scrambled;

    strcpy(dir_name, file_name);
    dir_end = strrchr(dir_name, '\\');
    *dir_end = '\0';
    XTVFS_MkDir(dir_name);
    
    strcpy(params_file_name, file_name);
    dir_end = strrchr(params_file_name, '\\');
    ++dir_end;
    *dir_end = '\0';
    strcat(params_file_name, DB_NAME);
    SerializeParams(params_file_name, &params);

    return 0;
}

/*****************************************************************************/
int REC_PARAMS_Deserialize(char *file_name,
			   XUSHORT *p_num_pids,
			   MS_TEST_PID *pid_array,
			   MS_TEST_STREAM_CONFIG *p_stream_config,
			   XULONG *p_is_scrambled)
{
    char params_file_name[MAX_FILE_NAME];
    char *dir_end;
    FILE_PARAMS params;
    
    /* if it's a http url, used fixed pmt file http_pmt\\DB_NAME */
    if (strstr(file_name, "http://"))
    {
	strcpy(params_file_name, "http_pmt\\");
    }
    else /* regular file, use actual directory */
    {
	strcpy(params_file_name, file_name);
	dir_end = strrchr(params_file_name, '\\');
	++dir_end;
	*dir_end = '\0';    
    }
    strcat(params_file_name, DB_NAME);
    DeserializeParams(params_file_name, &params);
    *p_num_pids = params.num_pids;
    memcpy(pid_array, params.pid_array, sizeof(params.pid_array));
    *p_stream_config = params.stream_config;
    *p_is_scrambled = params.is_scrambled;
    
    return 0;
}

/*****************************************************************************/
void REC_PARAMS_FindRecordings(RECORDING_FOUND_CALLBACK callback)
{
    int i;
    FILE_PARAMS params;

    RecordingFoundCallback = callback;
    NumRecordings = 0;

    XTVFS_Enumerate("\\", XTVFS_MATCH_FILES, DB_NAME, 1, XtvDirEnumcb);

    for (i=0 ; i<NumRecordings; ++i)
    {
	DeserializeParams(RecordingDBs[i], &params);
	RecordingFoundCallback(params.file_name);
    }
}

/*****************************************************************************/
static void SerializeParams(char *params_file_name, FILE_PARAMS *p_params)
{
    xtvfsFile xtvfs_handle;
    int bytes_written;

    XTVFS_Open(params_file_name, 
	       (XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE | XFS_MODE_CREATE | XFS_MODE_TRUNCATE),
	       0, 
	       &xtvfs_handle);
    XTVFS_WriteEx(xtvfs_handle, (char*)p_params, sizeof(FILE_PARAMS), &bytes_written);
    XTVFS_Close(xtvfs_handle);
}


/*****************************************************************************/
static void DeserializeParams(char *params_file_name, FILE_PARAMS *p_params)
{
    xtvfsFile xtvfs_handle;
    int bytes_read;
    XI64 file_size64;
    XLONG high;
    XULONG low;
    
    XTVFS_Open(params_file_name, 
	       XFS_MODE_DFS | XFS_MODE_READ, 
	       0, 
	       &xtvfs_handle);
    
    XTVFS_GetSize(xtvfs_handle, &file_size64);
    XI64GetLong(&file_size64, &high, &low);
    
    if (low == sizeof(FILE_PARAMS))
    {
	printf("file is size of FILE_PARAMS, assume it's this structure\n");
	XTVFS_ReadEx(xtvfs_handle, (char*)p_params, sizeof(FILE_PARAMS), &bytes_read);
    }
    else
    {	
	p_params->num_pids = 2;
	p_params->pid_array[0].pidType = 0;
	p_params->pid_array[1].pidType = 1;
	p_params->is_scrambled = 0;

	XTVFS_ReadEx(xtvfs_handle, SimplePmt, low, &bytes_read);
	assert(sscanf(SimplePmt, "video_pid=(%hd),audio_pid=(%hd),video_enc=(%d),audio_enc=(%d),transport=(%d)",
		      &p_params->pid_array[0].pid, &p_params->pid_array[1].pid, 
		      (int*)&p_params->stream_config.videoCoding, (int*)&p_params->stream_config.audioCoding, 
		      (int*)&p_params->stream_config.transport) == 5);
    }
    XTVFS_Close(xtvfs_handle);
}


/*****************************************************************************/
static int XtvDirEnumcb(char *path, xtvfsStatusObject *pstat)
{
    strcpy(RecordingDBs[NumRecordings], path);
    ++NumRecordings;

    return 0;
}







/** @} end addtogroup file_params
 */

