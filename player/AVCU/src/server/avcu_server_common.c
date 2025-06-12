/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the license that you have entered into with NDS Limited.
Use of this material without an express license from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*****************************************************************************\
\Include files
\*****************************************************************************/

/*CRT*/
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <strings.h>



/* SYSTEM */
#ifdef AVCU_STANDALONE
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "avcu_wrapper.h"
#endif
#else
#include "diag_log.h"
#endif

/* FFMPEG */
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "config.h"
#endif
#include "avformat.h"
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "internal.h"
#endif

#ifdef NDS_BUILD_SYSTEM_FUSION
// Required due to naming clash of "common.h" between ffmpeg and Fusion CDI
#define NDS_MAX_DEV_LENGTH 64
#include "pdm_fs.h"
#endif

/* AVCU */
#include "avcu_api.h"
#include "avcu_common.h"
#include "avcu_server_common.h"

#include "avcu_config.h"

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <assert.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <unistd.h>

#define AVCU_ABR_SESSION_DATA_STORAGE_FILENAME "avcu_abr_session.dat"


SYSTEM_STATUS AVCU_SERVER_COMMON_Init(void)
{
	return AVCU_API_STATUS_OK;
}


SYSTEM_STATUS AVCU_SERVER_COMMON_ExtractFormatFromMimeType(const AVCU_API_PARAM_DLNA_PCM_MIME_TYPE dlna_pcm_mime_type, AVInputFormat **pp_url_avformat, int *p_sample_size, int *p_sample_rate, int *p_num_channels)
{
	SYSTEM_STATUS 	stat = AVCU_API_STATUS_ILLEGAL_PARAMETER;
	char 		   *dlna_mime_buf = NULL;

	DIAG_DECLARE_FUNCTION("AVCU_SERVER_COMMON_ExtractFormatFromMimeType");

	DIAG_LOG_MIL(gAvcuSegmentId, ("dlna_pcm_mime_type arrived for parsing - <%s>", (dlna_pcm_mime_type != NULL) ? dlna_pcm_mime_type : "NULL"));

	(*pp_url_avformat) = NULL;

	if(dlna_pcm_mime_type != NULL)
	{
		dlna_mime_buf = (char*)dlna_pcm_mime_type;

		/* In this scope, we are trying to detect the avformat PCM demuxer
		     by parsing LPCM mime buffer

		     Here is the requirement taken from DLNA media formats Section 8.4
		     Requirement [8.4.1.1]: This audio format specification must follow profiling of [33], which
		     defines the MIME encapsulation for the LPCM DLNA media format and uses the "L16"
		     audio media format defined by [34]. "L16" denotes uncompressed audio data, using
		     16-bit signed representation in two's-complement notation and network byte order.

		     Here is an example section taken from DLNA media formats Section 8.4.3
		     Example MIME type for stereo LPCM content of 44.1 kHz sampling rate is:
		     audio/L16;rate=44100;channels=2
		*/

		/* verify "audio/" string existance */
		COND_CHECK_ABORT_REPORT_WRN((memcmp(dlna_mime_buf, "audio/", 6) == 0), ("missing audio/ string in DLNA PCM mime type<%s>", dlna_pcm_mime_type));
		dlna_mime_buf += 6;	/* skip "audio/" string  */

		/* verify endian setting - has to be L(-Lpcm) */
		COND_CHECK_ABORT_REPORT_WRN((dlna_mime_buf[0] == 'L'), ("incorrrect indian in DLNA PCM mime type<%s>", dlna_pcm_mime_type));
		dlna_mime_buf += 1;	/* skip endian */

		/* read and verify sample size setting - has to be 16 */
		*p_sample_size = atoi(dlna_mime_buf);
		COND_CHECK_ABORT_REPORT_WRN((*p_sample_size == 16), ("incorrrect sample size in DLNA PCM mime type<%s>", dlna_pcm_mime_type));
		dlna_mime_buf += 3;	/* skip sample size and following ';' character */

		/* verify "rate=" string existance */
		COND_CHECK_ABORT_REPORT_WRN((memcmp(dlna_mime_buf, "rate=", 5) == 0), ("missing rate= string in DLNA PCM mime type<%s>", dlna_pcm_mime_type));
		dlna_mime_buf += 5;	/* skip "rate=" string */

		/* read and verify sample rate setting - has to 44100 or 48000 */
		*p_sample_rate = atoi(dlna_mime_buf);
		COND_CHECK_ABORT_REPORT_WRN(((*p_sample_rate == 44100) || (*p_sample_rate == 48000)), ("incorrrect sample rate in DLNA PCM mime type<%s>", dlna_pcm_mime_type));
		dlna_mime_buf += 6;	/* skip sample rate and following ';' character */

		/* verify "channels=" string existance */
		COND_CHECK_ABORT_REPORT_WRN((memcmp(dlna_mime_buf, "channels=", 9) == 0), ("missing channels= string in DLNA PCM mime type<%s>", dlna_pcm_mime_type));
		dlna_mime_buf += 9;	/* skip "channels=" string */

		*p_num_channels = atoi(dlna_mime_buf);
		COND_CHECK_ABORT_REPORT_WRN(((*p_num_channels == 1) || (*p_num_channels == 2)), ("incorrrect chunnels num in DLNA PCM mime type<%s>", dlna_pcm_mime_type));

		*pp_url_avformat = av_find_input_format("s16be");
	}

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}


/*
 DLNA.ORG_OP - operations parameter
	"00" (or "0") neither time seek nor byte range supported
	"01" byte range supported
	"10" time seek supported
	"11" both time seek and byte range supported
 */
#define DLNA_ORG_OP_NONE		0x00U
#define DLNA_ORG_OP_RANGE		0x01U
#define DLNA_ORG_OP_TIMESEEK	0x10U

/*
  DLNA.ORG_FLAGS, padded with 24 trailing 0s
	80000000	31	senderPaced
	40000000	30	lsopTimeBasedSeekSupported
	20000000	29	lsopByteBasedSeekSupported
	10000000	28	playcontainerSupported
	 8000000		27	s0IncreasingSupported
	 4000000		26	sNIncreasingSupported
	 2000000		25	rtspPauseSupported
	 1000000		24	streamingTransferModeSupported
	  800000		23	interactiveTransferModeSupported
	  400000		22	backgroundTransferModeSupported
	  200000		21	connectionStallingSupported
	  100000		20	dlnaVersion15Supported
  Example: (1 << 24) | (1 << 22) | (1 << 21) | (1 << 20)
  DLNA.ORG_FLAGS=01700000[000000000000000000000000] // [] show padding
*/
#define DLNA_ORG_FLAG_SENDER_PACED					(1U << 31U)
#define DLNA_ORG_FLAG_TIME_BASED_SEEK				(1U << 30U)
#define DLNA_ORG_FLAG_BYTE_BASED_SEEK				(1U << 29U)
#define DLNA_ORG_FLAG_PLAY_CONTAINER				(1U << 28U)
#define DLNA_ORG_FLAG_S0_INCREASE					(1U << 27U)
#define DLNA_ORG_FLAG_SN_INCREASE					(1U << 26U)
#define DLNA_ORG_FLAG_RTSP_PAUSE					(1U << 25U)
#define DLNA_ORG_FLAG_STREAMING_TRANSFER_MODE		(1U << 24U)
#define DLNA_ORG_FLAG_INTERACTIVE_TRANSFERT_MODE	(1U << 23U)
#define DLNA_ORG_FLAG_BACKGROUND_TRANSFERT_MODE		(1U << 22U)
#define DLNA_ORG_FLAG_CONNECTION_STALL				(1U << 21U)
#define DLNA_ORG_FLAG_DLNA_V15						(1U << 20U)


#define DLNA_OP_SIZE	2U
#define DLNA_FLAGS_SIZE	8U


static char dlna_op_prefix[] 	= {'D', 'L', 'N', 'A', '.', 'O', 'R', 'G', '_', 'O', 'P', '=', '\0'};
static char dlna_flags_prefix[] = {'D', 'L', 'N', 'A', '.', 'O', 'R', 'G', '_', 'F', 'L', 'A', 'G', 'S', '=', '\0'};


SYSTEM_STATUS AVCU_SERVER_COMMON_ExtractServerCapsFromAdditionalInfo(AVCU_API_PARAM_DLNA_ADDITIONAL_INFO_C dlna_additional_info, AVCU_COMMON_HTTP_SERVER_CAPS *p_server_caps)
{
	char *endptr = NULL;
	char *p_dlna_op = NULL;
	char *p_dlna_flags = NULL;
	char dlna_op_str[DLNA_OP_SIZE + 1U] = {0}; /* +1 for NULL terminator */
	char dlna_flags_str[DLNA_FLAGS_SIZE + 1U] = {0}; /* +1 for NULL terminator */
	uint8_t	  dlna_op_value = 0U;
	uint32_t  dlna_flags_value = 0U;
	SYSTEM_STATUS	stat = AVCU_API_STATUS_ILLEGAL_PARAMETER;
	DIAG_DECLARE_FUNCTION("AVCU_SERVER_COMMON_ExtractServerCapsFromAdditionalInfo");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_server_caps != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL p_server_caps pointer has been arrived, stat=%#x", stat));

	DIAG_LOG_MIL(gAvcuSegmentId, ("dlna_additional_info arrived for parsing - <%s>", (dlna_additional_info != NULL) ? dlna_additional_info : "NULL"));

	/*
	  Criteria for enabling server capabilities:
	  	By default the capabilities are disable
	  		If additional info is missing, we assuming that the server is not DLNA certified
	  		Thus we are assuming that it support range request.

	  		If additionali info exist, we assume that if the server support something, it will appear in the additional infro
	  		Thus only if the flags exists and indicates that the capability supported, we are enabling it
	*/
	(*p_server_caps) = AVCU_COMMON_HTTP_SERVER_CAPS_NONE;

	/*lint -esym(960,12.4) Suppressing Misra warning 12.4 as strlen has no side-effects. */							\
	if(		(dlna_additional_info == NULL) ||
			(strlen(dlna_additional_info) == 0U)) /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */
	{
		/* passing NULL pointer/empty string  is valid case, and handled as case of server support range request */
		(*p_server_caps) |= AVCU_COMMON_HTTP_SERVER_CAPS_RANGE_SUPPORTED;
	}
	else
	{
		p_dlna_op = (char *)strstr(dlna_additional_info, dlna_op_prefix);
		if(p_dlna_op)
		{
			/* copy only the relevant fields, and validate NULL termination */
			memcpy(dlna_op_str, p_dlna_op+strlen(dlna_op_prefix), DLNA_OP_SIZE);
			dlna_op_str[DLNA_OP_SIZE] = '\0';

			/* extract value from local copy */
			dlna_op_value = (uint8_t)strtol(dlna_op_str, &endptr, 2);
			if(dlna_op_value & DLNA_ORG_OP_RANGE)
			{
				(*p_server_caps) |= AVCU_COMMON_HTTP_SERVER_CAPS_RANGE_SUPPORTED;
			}
		}

		p_dlna_flags = (char *)strstr(dlna_additional_info, dlna_flags_prefix);
		if(p_dlna_flags)
		{
			/* copy only the relevant fields, and validate NULL termination */
			memcpy(dlna_flags_str, p_dlna_flags+strlen(dlna_flags_prefix), DLNA_FLAGS_SIZE);
			dlna_flags_str[DLNA_FLAGS_SIZE] = '\0';

			/* extract value from local copy */
			dlna_flags_value = (uint32_t)strtol(dlna_flags_str, &endptr, 16);
			/*lint -esym(960,10.5) , left shift in DLNA_ORG_FLAG_CONNECTION_STALL macro is OK */
			if(dlna_flags_value & DLNA_ORG_FLAG_CONNECTION_STALL) /*lint -esym(960,10.5) */
			{
				(*p_server_caps) |= AVCU_COMMON_HTTP_SERVER_CAPS_STALLING_SUPPORTED;
			}
		}
	}

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}
/*
 Get the path to store the ABR session.
*/
static SYSTEM_STATUS AVCU_GetAbrSessionStoragePath(char *storage_path, uint32_t storage_path_maxlen)
{
    uint32_t storage_path_len;
    SYSTEM_STATUS status;
    SYSTEM_STATUS pdm_status;
    char *p_partition_name;

    DIAG_DECLARE_FUNCTION("AVCU_GetAbrSessionStoragePath");
#ifdef NDS_BUILD_SYSTEM_FUSION
    status = AVCU_CONFIG_GetPartitionName(&p_partition_name);
    if (SYSTEM_STATUS_IS_OK(status))
    {

        /* Get the partition mount point from PDM_FS */
        pdm_status = PDM_FS_GetMountPoint((uint8_t*)p_partition_name, (uint8_t*)storage_path, storage_path_maxlen);

        if (SYSTEM_STATUS_IS_OK(pdm_status))
        {
            storage_path_len = strlen(storage_path);

            if (storage_path_len + strlen(AVCU_ABR_SESSION_DATA_STORAGE_FILENAME) + 1 <= storage_path_maxlen)
            {
                if (sprintf(storage_path + storage_path_len, "/%s", AVCU_ABR_SESSION_DATA_STORAGE_FILENAME) < 0)
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("sprintf failed"));
                    status = AVCU_API_STATUS_FAILURE;
                }
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Not enough space for building storage path! (max: %u, path: %u, file: %u)", storage_path_maxlen, storage_path_len, strlen(AVCU_ABR_SESSION_DATA_STORAGE_FILENAME)));
                status = AVCU_API_STATUS_FAILURE;
            }
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("PDM_FS_GetMountPoint failed for partition=%s (status 0x%x) !", p_partition_name, status));
        }
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to read the partition name from config file 0x%X", status));
    }
#else
    strcpy((char *)storage_path, "/mnt/flash/abr/FrameInjection");
    storage_path_len = strlen(storage_path);
    sprintf(storage_path + storage_path_len, "/%s", AVCU_ABR_SESSION_DATA_STORAGE_FILENAME);
    storage_path_len = strlen(storage_path);
    storage_path[storage_path_len] = '\0' ;
    status = AVCU_API_STATUS_OK;
#endif
    return status;
}

/*
 Store the ABR session in a file.
*/
static SYSTEM_STATUS AVCU_StoreAbrSession(const char* p_data, int len)
{
    char          storage_path[MAX_LEN_ABR_SESSION_DATA_STORAGE_PATH];
    ssize_t       written;
    int           fd;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_StoreAbrSession");

    memset(storage_path, 0, sizeof(storage_path));
    status = AVCU_GetAbrSessionStoragePath(storage_path, MAX_LEN_ABR_SESSION_DATA_STORAGE_PATH);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        fd = open(storage_path, O_WRONLY | O_CREAT | O_TRUNC,
                  S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);

        if (fd >= 0)
        {
            do
            {
                written = write(fd, p_data, len);
                if (written == -1)
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("write() failed; errno %d", errno));
                    status = AVCU_API_STATUS_FAILURE;
                    break;
                }
                len -= written;
                p_data += written;
            } while (len > 0);

            if (close(fd) != 0)
            {
                DIAG_LOG_ERROR(gAvcuSegmentId,("close() returned error; errno %d", errno));
                status = AVCU_API_STATUS_FAILURE;
            }
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("open() on path '%s' failed; errno %d", storage_path, errno));
            status = AVCU_API_STATUS_FAILURE;
        }
    }
    return status;
}

/*
 Retrieve the stored ABR session.
*/
static SYSTEM_STATUS AVCU_RetrieveStoredAbrSession(uint8_t *data, int *len)
{
    char             storage_path[MAX_LEN_ABR_SESSION_DATA_STORAGE_PATH];
    ssize_t          n_read = 0;
    uint32_t         tot_read = 0u;
    uint8_t          temp_buf[1];
    int              fd;
    SYSTEM_STATUS    status;

    DIAG_DECLARE_FUNCTION("AVCU_RetrieveStoredAbrSession");

    memset(storage_path, 0, sizeof(storage_path));
    status = AVCU_GetAbrSessionStoragePath(storage_path, MAX_LEN_ABR_SESSION_DATA_STORAGE_PATH);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        fd = open(storage_path, O_RDONLY);
        if (fd >= 0)
        {
            do
            {
                n_read = read(fd, data, *len - tot_read);
                if (n_read == -1)
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("read() failed; errno %d", errno));
                    status = AVCU_API_STATUS_FAILURE;
                    break;
                }
                else if(n_read == 0)
                {
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Reached end of file"));
                    *len = tot_read;
                    break;
                }
                else
                {

                    tot_read += n_read;
                    data += n_read;
                }
            } while ((n_read > 0) && (tot_read < *len));

            if (tot_read == *len)
            {
                n_read = read(fd, temp_buf, 1);
                if (n_read > 0)
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId,("unretrieved data, provided buffer too small!"));
                    status = AVCU_API_STATUS_FAILURE;
                }
                else if (n_read == -1)
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("read() failed; errno %d", errno));
                    status = AVCU_API_STATUS_FAILURE;
                }
                else
                {
                    /* no more data to read */
                }
            }

            if (close(fd) != 0)
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("close() returned error; errno %d", errno));
            }
        }
        else
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("open() on path '%s' failed; errno %d", storage_path, errno));
            status = AVCU_API_STATUS_FAILURE;
        }

        *len = tot_read;
    }
    return status;
}


SYSTEM_STATUS AVCU_SERVER_COMMON_StoreAbrSession(AVCU_ABR_WRAPPER_Handle handle)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    char          avcu_abr_serialised_session_buffer[MAX_ABR_SESSION_LENGTH];
    int           avcu_abr_serialised_session_length = MAX_ABR_SESSION_LENGTH;

    DIAG_DECLARE_FUNCTION("AVCU_SERVER_COMMON_StoreAbrSession");

    if (NULL != handle)
    {
        memset(avcu_abr_serialised_session_buffer, 0, sizeof(avcu_abr_serialised_session_buffer));
        /* Retrieve the current ABR session data */
        status = AVCU_ABR_WRAPPER_API_SerialiseSession(handle,
                                                       avcu_abr_serialised_session_buffer,
                                                       &avcu_abr_serialised_session_length);
        if(status == AVCU_API_STATUS_OK)
        {
            DIAG_LOG_INFO(gAvcuSegmentId,("Successfully retrieved the ABR session data"));
            /* Store the session info into the file for reuse.*/
            status = AVCU_StoreAbrSession(avcu_abr_serialised_session_buffer, avcu_abr_serialised_session_length);
            if (SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("Successfully stored serialised ABR session data into a file"));
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Could not store serialised ABR session data, status: 0x%x", status));
            }
        }
        else if(status == AVCU_API_STATUS_NO_AVAIL_MEM)
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Not enough memory to store the serialised ABR session data, status: 0x%x, session len:%d", status, avcu_abr_serialised_session_length));
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Could not serialise ABR session data, status: 0x%x", status));
        }
    }
    return status;
}


SYSTEM_STATUS AVCU_SERVER_COMMON_RestoreStoredAbrSession(AVCU_ABR_WRAPPER_Handle handle)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    char          avcu_abr_serialised_session_buffer[MAX_ABR_SESSION_LENGTH];
    int           avcu_abr_serialised_session_length = MAX_ABR_SESSION_LENGTH;

    DIAG_DECLARE_FUNCTION("AVCU_SERVER_COMMON_RestoreStoredAbrSession");

    if (NULL != handle)
    {
        /* Retrieve stored ABR session data */
        memset(avcu_abr_serialised_session_buffer, 0, sizeof(avcu_abr_serialised_session_buffer));
        status = AVCU_RetrieveStoredAbrSession((uint8_t *)avcu_abr_serialised_session_buffer, &avcu_abr_serialised_session_length);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = AVCU_ABR_WRAPPER_API_RestoreSession(handle, avcu_abr_serialised_session_buffer, &avcu_abr_serialised_session_length);

            if (AVCU_API_STATUS_OK == status)
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("Successfully restored ABR session data"));
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to restore serialised ABR session, status: 0x%x", status));
            }
        }
        else
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("Could not retrieve serialised ABR session data, status: 0x%x", status));
        }
    }
    return status;
}



