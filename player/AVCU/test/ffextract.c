#define ALL_FILE

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <errno.h>
#include <signal.h>
#include <limits.h>
#include <unistd.h>
#include <getopt.h>

#include <semaphore.h>
#include <fcntl.h>
#include <assert.h>
#include <sys/time.h>

#include "libavformat/avformat.h"

#include "avcu_api.h"
#include "avcu_common.h"
#include "avcu_server_common.h"
#include "avcu_http.h"
#include "ffextract.h"

#ifdef ANALYZE_MEMORY_USAGE
#define WRITE_RESULTS_TO_OUTPUT_FILE
#include "libavutil/mem.h"
#include "libavformat/avformat.h"
extern unsigned long m_memInUse;
extern unsigned long m_max_mem_used;



unsigned long peak_mem_use;
unsigned long peak_indexing_mem_use;

#ifdef ANALYZE_MEMORY_USAGE
char active_parser[64];
int64_t g_file_size;
#endif

static char es_params[128];
extern char duration_str[];



extern void PrintNodes(void);
extern uint32_t av_calc_indexing_memory_usage(AVFormatContext *s);
#endif

static AVCU_API_STREAM_ID video_stream_id;

#define NUM_OF_TIMESEARCH_INTERVALS		100
#define DESC_HEADER "position, size, PTS\n"

#define MAX_INPUT_FILE_NAME (100)
#define MAX_SUFFIX (10)

#define min(a, b) ((a<b)? a : b)


#define VC1_EXTRA_DATA_SIZE											0x04U
#define VC1_SPMP_PES_PACKET_PAYLOAD_FORMAT_HEADER_RBDU_SIZE			0x08U
#define VC1_SPMP_PES_PACKET_PAYLOAD_FORMAT_HEADER_EBDU_SIZE			0x0CU	/* 12 */
#define VC1_SPMP_PES_PACKET_PAYLOAD_FORMAT_HEADER_MAX_SIZE			0x10U	/* 16 */

#define MAX_CMD_LINE_LEN (1024U)
#define MAX_PATHNAME 1024

#define MAX_RESULT_SIZE 10

typedef struct _EXTRACTED_STREAM
{
	int media_type; /* one of CODEC_TYPE or equivalent AVMEDIA_TYPE defines (e.g. CODEC_TYPE_VIDEO or AVMEDIA_TYPE_VIDEO which are aliases) */
	int stream_fd; /* file descriptor for the extracted stream. -1 inidicates that stream should not be extracted */
	int packets_desc_fd; /* File descriptor for the packets description file. This is a CSV file containing dscription of each packet that was written.
						 The file contains the following fields for each record:
						 - byte position in extracted stream file.
						 - size in bytes
						 - pts (-1 for unkown). In 90 kHz units.
						 */
	int avcu_stream_id;

	int id_within_type; /* the stream id is identified by the location within the array of EXTRACTED_STREAMs. This id is per media type (e.g. 0 for video
						and 0 for audio are different streams). */

	AVCU_API_STREAM_ENCODING_TYPE	encoding_type;
	unsigned int					timestamp_counter;

	unsigned char	    vc1_extradata[VC1_EXTRA_DATA_SIZE];
	unsigned int		vc1_extradata_size;
	unsigned short		width;
	unsigned short		height;

	unsigned char	   VC1_SPMP_PesPacketPayloadFormatHeaderBuf[VC1_SPMP_PES_PACKET_PAYLOAD_FORMAT_HEADER_MAX_SIZE];
	unsigned char	   sizeof_VC1_SPMP_PesPacketPayloadFormatHeader;
	unsigned char	   b_PayloadInsertionFlag;
} EXTRACTED_STREAM;


typedef struct _PES_HEADER
{
	unsigned char prefix[3];                  /* 0x000001 */
	unsigned char stream_id;                  /* depending on type.  */
	unsigned char packet_len[2];              /* packet size - most significant bit first. */
	unsigned char flags_1;                    /* 0x80 for our purposes. TBD: should we set the data_alignment_indicator bit ? */
	unsigned char flags_2;                    /* 0x80 for our purposes if the header contains PTS, 0x00 if it doesn't. */
	unsigned char pes_header_data_length;     /* Under the assumption of 0x80 in both fields above - should always be 0x05 if the header
											  contains PTS, and 0x00 if it doesn't.*/
} PES_HEADER;

typedef struct _PES_HEADER_WITH_PTS
{
	PES_HEADER base_pes_header;
	unsigned char pts[5];
} PES_HEADER_WITH_PTS;

typedef struct _PES_HEADER_WITHOUT_PTS
{
	PES_HEADER base_pes_header;
} PES_HEADER_WITHOUT_PTS;

#define PES_HEADER_SIZE (9) /* sizeof would be problematic due to alignment */
#define PES_HEADER_WITHOUT_PTS_SIZE (PES_HEADER_SIZE) /* sizeof would be problematic due to alignment */
#define PES_HEADER_WITH_PTS_SIZE (PES_HEADER_SIZE + 5) /* sizeof would be problematic due to alignment */

#define VIDEO_STREAM_ID 	0xE0
#define AUDIO_STREAM_ID 	0xC0
#define VC1_STREAM_ID		0xFD
#define SUBTITLE_STREAM_ID	0x00 /* TBD */

#define PCM_PARAM_MAX_LENGTH		64
#define AD_INFO_PARAM_MAX_LENGTH 	1024

const char program_name[] = "ffextract";
const int program_birth_year = 2010;

static EXTRACTED_STREAM *ext_streams = 0;
static int num_streams = 0;
static int verbose = 0;
static int emulation = 0;
static int emu_severity = 0 ;
static int emu_verbose = 0 ;
static int add_pes_header = 0;
static int header_only = 0;
static int seek_mode = 0, seek_interval=0;
static int tmp_copy = 0;
static int nuldev = 0;
static int frames_out = 0;
static char* output_folder = NULL;
static int decode_output = 0;
static int init_hw = 0;
static int g_preload = 1;
static AVCU_API_CONTEXT_CAPS context_caps;
static char* seek_input_flag = NULL;
static AVCU_API_SEEK_DIRECTION seek_direction = AVCU_API_SEEK_DIRECTION_NEXT_KEY;


/* Param Bag */
static int  pcm_param_set = 0;
static char	pcm_param[PCM_PARAM_MAX_LENGTH] = "";
static int  ad_info_param_set = 0;
static char ad_info_param[AD_INFO_PARAM_MAX_LENGTH] = "";

static AVCU_API_PARAM_BAG avcu_param_bag;
static AVCU_API_PARAM_DLNA_PCM_MIME_TYPE	param_bag_mimetype 		 = "audio/L16;rate=48000;channels=2";																  
static AVCU_API_PARAM_DLNA_ADDITIONAL_INFO	param_bag_additionalinfo = "playsingle-rtsp-rtp-udp:*:video/mpeg:DLNA.ORG_PN=MPEG_PS_NTSC;DLNA.ORG_OP=11;DLNA.ORG_PS=-1,2/3,4;DLNA.ORG_FLAGS=03100000000000000000000000000000;DLNA.ORG_MAXSP=9.75";
AVCU_API_STREAM_INFO *g_pStreamInfo = NULL;


/*
static char* param_bag_mimetype 		= "audio/L16;rate=44100;channels=2";
static char* param_bag_additionalinfo 	= "playsingle-rtsp-rtp-udp:*:video/mpeg:DLNA.ORG_PN=MPEG_PS_NTSC;DLNA.ORG_OP=11;DLNA.ORG_PS=-1,2/3,4;DLNA.ORG_FLAGS=03100000000000000000000000000000;DLNA.ORG_MAXSP=9.75";
*/
static AVCU_API_FRAME	Frame;

uint32_t preload_indexing_usage = 0;


double GetTimeInMilli(void);


static uint64_t processed_bytes_counter = 0;
static unsigned long replacement_counter = 0;
double		 		 read_time_accumulator = (double)0.0;

static AVCU_API_STREAM_ENCODING_TYPE VEncType;
static AVCU_API_STREAM_ENCODING_TYPE AEncType;

static uint32_t get_encoding_format(AVCU_API_STREAM_ENCODING_TYPE encType);

int			fd_csv_all; /* fd of the csv file that describes all frames */


#define NULL_DEVICE	"/dev/null"
static void Usage(char *progName);
static void close_stream_fds(void);
static void initialize_default_pes_header(PES_HEADER *pes_header, int with_pts);
static int write_pes_header(int fd, int media_type, int raw_data_size, int64_t pts, unsigned char *out_buf, unsigned int *p_written_bytes);
static void set_stream_id(PES_HEADER *pes_header, int media_type);
static void set_length(PES_HEADER *pes_header, int length);
static char *get_enc_type_str(AVCU_API_STREAM_ENCODING_TYPE enc_type);
static AVCU_API_TIME_STAMP get_file_duration(AVCU_API_CONTEXT_HANDLE handle);


static void Usage(char *progName)
{
	fprintf(stderr, "Usage: %s filename [--nuldev] [--add-pes-header] [--tmp-copy] "	
					"[--frames-out] [--header-only] [s][--seek-mode] "
#ifdef ENABLE_TEST_DECODING
					"[--init-hw]"
					"[--decode-output] "
#endif
					"[--emulation] [--emu-severity] [--emu-verbose] [--verbose] [--exp-result]\n", progName);
}

#define MAX_EXTENTION_SIZE_STREAM (15)
#define MAX_EXTENTION_SIZE_DESC   (10)
#define MAX_PACKET_DESC           (256U)
#define MAX_PACKET_SIZE	655360

static unsigned char g_tmp_buf[MAX_PACKET_SIZE];


static void initialize_default_pes_header(PES_HEADER *pes_header, int with_pts)
{
	/* initialize prefix to 0x000001 */
	pes_header->prefix[0] = 0x00;
	pes_header->prefix[1] = 0x00;
	pes_header->prefix[2] = 0x01;

	/* stream id has no default */
	/* packet length has no default */
	pes_header->flags_1 = 0x80;
	if (with_pts == 1)
	{
		pes_header->flags_2 = 0x80;
		pes_header->pes_header_data_length = 0x05; /* PTS is 5 bytes long */
	}
	else
	{
		pes_header->flags_2 = 0x00;
		pes_header->pes_header_data_length = 0x00; /* no PTS, so length 0*/
		/* PTS has no default value */
	}
}

/**
* Write in the pes header the stream type.
* @param media_type expects AVMEDIA_TYPE_VIDEO or AVMEDIA_TYPE_AUDIO
*/
static void set_stream_id(PES_HEADER *pes_header, int media_type)
{
	if(media_type == VC1_STREAM_ID)
	{
		pes_header->stream_id = VC1_STREAM_ID;
	}
	else if (media_type == AVCU_API_STREAM_TYPE_VIDEO)
	{
		pes_header->stream_id = VIDEO_STREAM_ID; /* mpeg-2 video. At this stage we won't differenciate different 
										   streams. I don't expect	*/
	}
	else if (media_type == AVCU_API_STREAM_TYPE_AUDIO) /* AUDIO */
	{
		pes_header->stream_id = AUDIO_STREAM_ID;
	}  
	else
	{
		assert(media_type == AVCU_API_STREAM_TYPE_SUBTITLE); /* the function should only be called for VIDEO or AUDIO or SUBTITLES*/
		pes_header->stream_id = SUBTITLE_STREAM_ID;
	}
}

/**
* Write in the pes header the packet length.
* @param length the length of the packet
*/
static void set_length(PES_HEADER *pes_header, int length)
{
	/* set packet length */
	pes_header->packet_len[0] = ((length & 0xFF00) >> 8);
	pes_header->packet_len[1] = (length & 0xFF);
}


/* set PTS. iso13818-1 defines the following way to represent a PTS inside the PES header. 
Note that PTS has 33 bits and that the notions below (e.g. [32.30]) are 0-based.

'0010' 4 bslbf
PTS [32..30] 3 bslbf
marker_bit 1 bslbf
PTS [29..15] 15 bslbf
marker_bit 1 bslbf
PTS [14..0] 15 bslbf
marker_bit 1 bslbf

*/
/* PTS has 33 bits. */
#define BITS_30_TO_32 ((int64_t)0x1C0000000)
#define SHIFT_B32_TO_B3 (29)
#define BITS_15_TO_29 ((int64_t)0x3FFF8000)
#define SHIFT_B29_TO_B15 (14)
#define BITS_0_TO_14  ((int64_t)0x00007FFF)


/**
* Write pes header to a file.
* @param fd file descriptor to write into
* @param media_type expects AVMEDIA_TYPE_VIDEO or AVMEDIA_TYPE_AUDIO
* @param packet_size size of raw data
* @param pts PTS to install into the PES header
* @return >= 0 on success otherwise an error code < 0
*/
static int write_pes_header(int fd, int media_type, int raw_data_size, int64_t pts, unsigned char *out_buf, unsigned int *p_written_bytes)
{
	static PES_HEADER_WITH_PTS pes_header_with_pts;
	static PES_HEADER_WITHOUT_PTS pes_header_without_pts;
	int length;
	int res;

	if (pts == AVCU_API_TIME_STAMP_ILLEGAL)
	{
		initialize_default_pes_header((PES_HEADER *)(&pes_header_without_pts), 0); /* do it every time - save lines not time */

		length = ((raw_data_size + PES_HEADER_WITHOUT_PTS_SIZE) - 6);

		set_stream_id((PES_HEADER *)&pes_header_without_pts, media_type);

		set_length((PES_HEADER *)&pes_header_without_pts, length);

		if(tmp_copy != 0)
		{
			memcpy(out_buf, &pes_header_without_pts, PES_HEADER_WITHOUT_PTS_SIZE);
			(*p_written_bytes) = PES_HEADER_WITHOUT_PTS_SIZE;
		}
		else
		{
			res = write(fd, &pes_header_without_pts, PES_HEADER_WITHOUT_PTS_SIZE);	
		}
	}
	else
	{
		printf("PES Header with PTS=%lld\n", pts);
		initialize_default_pes_header((PES_HEADER *)&pes_header_with_pts, 1); /* do it every time - save lines not time */

		length = ((raw_data_size + PES_HEADER_WITH_PTS_SIZE) - 6);

		set_stream_id((PES_HEADER *)&pes_header_with_pts, media_type);

		set_length((PES_HEADER *)&pes_header_with_pts, length);

		pes_header_with_pts.pts[0] = (0x20/*'0010'*/ | ((pts & BITS_30_TO_32) >> SHIFT_B32_TO_B3) | 0x01/*marker*/);
		pes_header_with_pts.pts[1] = (((pts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF00) >> 8;
		pes_header_with_pts.pts[2] = ((((pts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF) | 0x01/*marker*/);
		pes_header_with_pts.pts[3] = ((((pts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF00) >> 8);
		pes_header_with_pts.pts[4] = ((((pts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF) | 0x01/*marker*/);

		if(tmp_copy != 0)
		{
			memcpy(out_buf, &pes_header_with_pts, PES_HEADER_WITH_PTS_SIZE);
			(*p_written_bytes) = PES_HEADER_WITH_PTS_SIZE;	
		}
		else
		{
			res = write(fd, &pes_header_with_pts, PES_HEADER_WITH_PTS_SIZE);
		}

		if (verbose != 0)
		{
			printf("pes header added with pts=%lld, pts[0-4]: 0x%x 0x%x 0x%x 0x%x 0x%x\n", 
				(long long)pts,
				(unsigned int)pes_header_with_pts.pts[0],
				(unsigned int)pes_header_with_pts.pts[1],
				(unsigned int)pes_header_with_pts.pts[2],
				(unsigned int)pes_header_with_pts.pts[3],
				(unsigned int)pes_header_with_pts.pts[4]);
		}
	}

	return res;
}


/* 
@return number of streams to handle
*/
static int prepare_streams(AVCU_API_CONTEXT_HANDLE p_ctxt, char *filename)
{
	int i;
	int vid_id = 0;
	int aud_id = 0;
	int subs_id = 0;
	int total_valid_streams = 0;
	char *ptr1, *ptr2;
	char tmp_file_name[MAX_PATHNAME];
	char *extension_begin;
	int filename_len;
	int do_add_stream = 0; /* boolean for the iteration indicating whether to add the stream */
	AVCU_API_STREAM_INFO *pStreamInfo = NULL;
	AVCU_API_SELECTED_STREAM SelectedStreams;
	SYSTEM_STATUS stat = AVCU_API_STATUS_FAILURE;
	double		start_time, end_time;

#ifdef ANALYZE_MEMORY_USAGE
	 memset(es_params, 0, sizeof(es_params));
#endif

	filename_len = strlen(filename);

	assert(tmp_file_name != 0);
	ptr1 = ptr2 = filename;
	for(;;)
	{
		ptr1 = strchr(ptr2, '/');
		if(ptr1)
		{
			ptr2=ptr1+1;
		}
		else
		{
			break;
		}
	}

	if (output_folder)
	{
		sprintf(tmp_file_name, "%s/", output_folder);
	}
	filename_len = strlen(ptr2);
	strncpy(tmp_file_name, ptr2, filename_len);
	extension_begin = tmp_file_name + filename_len;

	start_time = GetTimeInMilli();

	stat = AVCU_API_ReadStreamInfo(p_ctxt, &pStreamInfo);
	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		printf("error");
		return;
	}

	context_caps = pStreamInfo->contextCaps;
		
	end_time = GetTimeInMilli(); 
	printf("****** av_find_stream_info takes --%lf--  --%lf--  --%lf--\n", start_time, end_time, (end_time-start_time));


	SelectedStreams.videoStreamId = AVCU_API_STREAM_ID_ILLEGAL;
	SelectedStreams.audioStreamId = AVCU_API_STREAM_ID_ILLEGAL;
	SelectedStreams.subtitleStreamId = AVCU_API_STREAM_ID_ILLEGAL;

	ext_streams = (EXTRACTED_STREAM*)calloc(pStreamInfo->esNumber, sizeof(EXTRACTED_STREAM));
	assert(ext_streams != 0);
	num_streams = pStreamInfo->esNumber;


/* Yehony - 1. Added audio to the all file
 	 	 	2. Filename is now based on the avi file name */
/* Ofer - open CSV files for video and sub frames */
	snprintf(extension_begin, MAX_EXTENTION_SIZE_STREAM-1, "%s", ".all.csv");
#ifdef ALL_FILE
	unlink(tmp_file_name);
	if (nuldev == 0)
	{
		fd_csv_all = open (tmp_file_name, O_CREAT | O_RDWR | O_SYNC, 0777);
		if (fd_csv_all < 0)
		{
			printf("Failed to open file for writing: %s", tmp_file_name);
			return -1;
		}
	}
#endif

	for (i=0;i<pStreamInfo->esNumber;i++)
	{
		/*if(verbose)
		{
		printf("stream[%d]: id=%d, time_base.num=%d, time_base.den=%d, r_frame_rate.num%d, r_frame_rate.den=%d, codec_type=%d\n", 
		i,
		p_ctxt->streams[i]->id,
		p_ctxt->streams[i]->time_base.num,
		p_ctxt->streams[i]->time_base.den,
		p_ctxt->streams[i]->r_frame_rate.num,
		p_ctxt->streams[i]->r_frame_rate.den,
		p_ctxt->streams[i]->codec->codec_type);
		}*/
		do_add_stream = 0;
		ext_streams[i].media_type = pStreamInfo->esArray[i].streamType;
		ext_streams[i].stream_fd = -1;
		ext_streams[i].packets_desc_fd = -1;
		ext_streams[i].id_within_type = 0;
		ext_streams[i].avcu_stream_id = pStreamInfo->esArray[i].streamId;
		ext_streams[i].encoding_type = pStreamInfo->esArray[i].encodingType;
		ext_streams[i].timestamp_counter = 0;

		switch (ext_streams[i].media_type)
		{  
		case AVCU_API_STREAM_TYPE_VIDEO:
			if(SelectedStreams.videoStreamId == AVCU_API_STREAM_ID_ILLEGAL)
			{
				SelectedStreams.videoStreamId = pStreamInfo->esArray[i].streamId;
				VEncType = ext_streams[i].encoding_type;
				video_stream_id = pStreamInfo->esArray[i].streamId;
			}
			ext_streams[i].id_within_type = vid_id;
			snprintf(extension_begin, MAX_EXTENTION_SIZE_STREAM-1, "%s%d", (add_pes_header == 1) ? ".pes.vid" : ".vid", vid_id);
			vid_id++;
			do_add_stream = 1;
			if(ext_streams[i].encoding_type == AVCU_API_STREAM_ENCODING_TYPE_V_VC1)
			{
				if(pStreamInfo->esArray[i].extraDataSize != VC1_EXTRA_DATA_SIZE)
				{
					printf("pStreamInfo->esArray[i].extraDataSize=%d isn't VC1_EXTRA_DATA_SIZE=%d\n",
						pStreamInfo->esArray[i].extraDataSize, VC1_EXTRA_DATA_SIZE);
				}
				memcpy(ext_streams[i].vc1_extradata, pStreamInfo->esArray[i].pExtraData, VC1_EXTRA_DATA_SIZE);
				ext_streams[i].vc1_extradata_size = VC1_EXTRA_DATA_SIZE;
				ext_streams[i].width = (pStreamInfo->esArray[i].width & 0xFFFF);
				ext_streams[i].height = (pStreamInfo->esArray[i].height & 0xFFFF);
			}
			break;
		case AVCU_API_STREAM_TYPE_AUDIO:
			if(SelectedStreams.audioStreamId == AVCU_API_STREAM_ID_ILLEGAL)
			{
				SelectedStreams.audioStreamId = pStreamInfo->esArray[i].streamId;
				AEncType = ext_streams[i].encoding_type;
			}
			ext_streams[i].id_within_type = aud_id;
			snprintf(extension_begin, MAX_EXTENTION_SIZE_STREAM-1, "%s%d", (add_pes_header == 1) ? ".pes.aud" : ".aud", aud_id);
			aud_id++;
			do_add_stream = 1;
			break;
		case AVCU_API_STREAM_TYPE_SUBTITLE:
			if(SelectedStreams.subtitleStreamId == AVCU_API_STREAM_ID_ILLEGAL)
			{
				SelectedStreams.subtitleStreamId = pStreamInfo->esArray[i].streamId;
			}
			ext_streams[i].id_within_type = subs_id;
			snprintf(extension_begin, MAX_EXTENTION_SIZE_STREAM-1, "%s%d", (add_pes_header == 1) ? ".pes.sub" : ".sub", subs_id);
			subs_id++;
			do_add_stream = 1;
			break;
		default:
			fprintf(stderr, "unknown stream id %d. Aborting\n", ext_streams[i].media_type);
			/* exit(1);  exist so that if we see that we will investigate. */
			break;
		} /* switch */
		if (do_add_stream)
		{
			unlink(tmp_file_name);
			if(nuldev == 0 && frames_out != 0)
			{
				ext_streams[i].stream_fd = open(tmp_file_name, O_CREAT | O_RDWR | O_SYNC, 0777);
				if (ext_streams[i].stream_fd < 0)
				{
					return -1;
				}
			}
			else
			{
				ext_streams[i].stream_fd = open(NULL_DEVICE, O_CREAT | O_RDWR | O_SYNC, 0777);
			}


			strncat(tmp_file_name, ".csv", MAX_EXTENTION_SIZE_DESC);
			unlink(tmp_file_name);
			if(nuldev == 0)
			{
				printf ("%s\n", tmp_file_name);
				ext_streams[i].packets_desc_fd = open(tmp_file_name, O_CREAT | O_RDWR, 0777);
				if(ext_streams[i].packets_desc_fd < 0)
				{
					close(ext_streams[i].stream_fd);
					return -1;
				}
				write(ext_streams[i].packets_desc_fd, DESC_HEADER, strlen(DESC_HEADER));
			}
			else
			{
				ext_streams[i].packets_desc_fd = open(NULL_DEVICE, O_CREAT | O_RDWR | O_SYNC, 0777);
			}


			total_valid_streams++;
		}
	} /* for */

	stat = AVCU_API_SelectStreamInfo(p_ctxt, &SelectedStreams);
	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		printf("error");
		return;
	}

	if(pStreamInfo != NULL)
	{
		stat = AVCU_API_FreeStreamInfo(p_ctxt, pStreamInfo);
		if (!SYSTEM_STATUS_IS_OK(stat))
		{
			printf("error");
			return;
		}
	}

	return total_valid_streams;
}

static void close_stream_fds(void)
{
	int i;
	for(i=0; i<num_streams;i++)
	{
		if(ext_streams[i].stream_fd != -1)
		{
			close(ext_streams[i].stream_fd);
			close(ext_streams[i].packets_desc_fd);
		}
	}
}

#define VC1_SPMP_EMU_PREV_ESCAPE_BYTE	0x03U
#define VC1_SPMP_STOP_BIT				0X80U
static unsigned long VC1_SPMP_encapsulate_rbdu(unsigned char *rbdu_buf, unsigned long rbdu_size, unsigned char *ebdu_buf, unsigned long ebdu_buf_size, int add_stop_bit)
{
	int	continuous_zero_val=0;
	unsigned long	rbdu_pos=0;
	unsigned long	ebdu_pos=0;

	processed_bytes_counter += rbdu_size;
	if(emu_severity != 0)
	{
		if((processed_bytes_counter > emu_severity) && rbdu_size > 10)
		{
			if(emu_verbose != 0)
			{
				printf("--> emu severity reached, insert pattern to replace \n");
			}
			rbdu_buf[0] = rbdu_buf[1] = rbdu_buf[2] = 0x00U;
			processed_bytes_counter = 0;
		}
	}


	for(rbdu_pos = 0; rbdu_pos < rbdu_size; rbdu_pos++)
	{
		if(		(continuous_zero_val == 2)
			&&	(rbdu_buf[rbdu_pos] <= 0x03U))
		{
			/* pattern to replace found, add escape byte */
			ebdu_buf[ebdu_pos++] = VC1_SPMP_EMU_PREV_ESCAPE_BYTE;
			continuous_zero_val = 0;
			replacement_counter++;
			if(emu_verbose != 0)
			{
				printf("-->emulation prevention segment detected[%#x %#x %#x %#x], replaced by[%#x %#x %#x %#x %#x] <-- replacement_counter=%d\n",
					rbdu_buf[rbdu_pos-2], rbdu_buf[rbdu_pos-1], rbdu_buf[rbdu_pos], rbdu_buf[rbdu_pos+1],
					ebdu_buf[ebdu_pos-3], ebdu_buf[ebdu_pos-2], ebdu_buf[ebdu_pos-1], rbdu_buf[rbdu_pos], rbdu_buf[rbdu_pos+1],
					replacement_counter);
			}
		}
		else
		{
			if(rbdu_buf[rbdu_pos] == 0U)
			{
				continuous_zero_val++;
			}
			else
			{
				continuous_zero_val = 0;
			}
		}

		ebdu_buf[ebdu_pos++] = rbdu_buf[rbdu_pos];
	}

	/* ass stop bit for non empty rbdu */
	if(add_stop_bit && (rbdu_size != 0))
	{
		ebdu_buf[ebdu_pos++] = VC1_SPMP_STOP_BIT;
	}

	return (ebdu_pos);
}


static unsigned int create_VC1_SPMP_PesPacketPayloadFormatHeader(EXTRACTED_STREAM *p_stream_info, unsigned char *p_VC1_SPMP_PesPacketPayloadFormatHeader)
{
	unsigned int  bytes_written;
	unsigned char sequence_header_rbdu[VC1_SPMP_PES_PACKET_PAYLOAD_FORMAT_HEADER_RBDU_SIZE];

	memset(p_VC1_SPMP_PesPacketPayloadFormatHeader, 0, VC1_SPMP_PES_PACKET_PAYLOAD_FORMAT_HEADER_MAX_SIZE);

	/* header start code 0x0000010F */
	p_VC1_SPMP_PesPacketPayloadFormatHeader[0] = p_VC1_SPMP_PesPacketPayloadFormatHeader[1] = 0x00U;
	p_VC1_SPMP_PesPacketPayloadFormatHeader[2] = 0x01U;
	p_VC1_SPMP_PesPacketPayloadFormatHeader[3] = 0x0FU;

	/* maxCode width and height */
	sequence_header_rbdu[0] = (p_stream_info->width >> 8) & 0xFFU;
	sequence_header_rbdu[1] = (p_stream_info->width >> 0) & 0xFFU;
	sequence_header_rbdu[2] = (p_stream_info->height >> 8) & 0xFFU;
	sequence_header_rbdu[3] = (p_stream_info->height >> 0) & 0xFFU;

	memcpy((void*)&sequence_header_rbdu[4], p_stream_info->vc1_extradata, VC1_EXTRA_DATA_SIZE);

	bytes_written = 4U;	/* sequence header size */
	bytes_written += VC1_SPMP_encapsulate_rbdu(sequence_header_rbdu, VC1_SPMP_PES_PACKET_PAYLOAD_FORMAT_HEADER_RBDU_SIZE, &p_VC1_SPMP_PesPacketPayloadFormatHeader[4], VC1_SPMP_PES_PACKET_PAYLOAD_FORMAT_HEADER_EBDU_SIZE, 0);

	return bytes_written;
}

static unsigned int handle_VC1_SPMP_Packet(EXTRACTED_STREAM *p_stream_info, AVCU_API_FRAME	*pFrame, unsigned char *raw_data, unsigned long data_length)
{
	unsigned long	written_bytes=0;
	unsigned long	sequence_headers_size = 0;
	unsigned long	VC1_SPMP_ebdu_size;
	unsigned char  *VC1_SPMP_ebdu_buf;
	static PES_HEADER_WITH_PTS pes_header_with_pts;
	static PES_HEADER_WITHOUT_PTS pes_header_without_pts;
	int64_t pts;

	/* calculate maximum ebdu buffer size */
	VC1_SPMP_ebdu_size = ((pFrame->bufferSize+3)/3)*4;

	/* create VC1 payload format unit */
	if(p_stream_info->sizeof_VC1_SPMP_PesPacketPayloadFormatHeader == 0)
	{
		p_stream_info->b_PayloadInsertionFlag = 1;
		p_stream_info->sizeof_VC1_SPMP_PesPacketPayloadFormatHeader = 
			create_VC1_SPMP_PesPacketPayloadFormatHeader(p_stream_info, p_stream_info->VC1_SPMP_PesPacketPayloadFormatHeaderBuf);
	}

	/* insert payload format if needed */
	if(p_stream_info->b_PayloadInsertionFlag == 1)
	{
		sequence_headers_size = p_stream_info->sizeof_VC1_SPMP_PesPacketPayloadFormatHeader;
	}

	/* initialize standart PES header */
	if(pFrame->timePosition == AVCU_API_TIME_STAMP_ILLEGAL)
	{
		initialize_default_pes_header((PES_HEADER *)(&pes_header_without_pts), 0); /* do it every time - save lines not time */
		set_stream_id((PES_HEADER *)&pes_header_without_pts, VC1_STREAM_ID);

		sequence_headers_size += PES_HEADER_WITHOUT_PTS_SIZE;
	}
	else
	{
		initialize_default_pes_header((PES_HEADER *)&pes_header_with_pts, 1); /* do it every time - save lines not time */
		set_stream_id((PES_HEADER *)&pes_header_with_pts, VC1_STREAM_ID);

		pts = (int64_t)pFrame->timePosition;
		pes_header_with_pts.pts[0] = (0x20/*'0010'*/ | ((pts & BITS_30_TO_32) >> SHIFT_B32_TO_B3) | 0x01/*marker*/);
		pes_header_with_pts.pts[1] = (((pts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF00) >> 8;
		pes_header_with_pts.pts[2] = ((((pts & BITS_15_TO_29) >> SHIFT_B29_TO_B15) & 0xFF) | 0x01/*marker*/);
		pes_header_with_pts.pts[3] = ((((pts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF00) >> 8);
		pes_header_with_pts.pts[4] = ((((pts & BITS_0_TO_14) << 1/*bit 14 goes to 15*/) & 0xFF) | 0x01/*marker*/);

		sequence_headers_size += PES_HEADER_WITH_PTS_SIZE;
	}

	/* increase ebdu size by headers size */
	VC1_SPMP_ebdu_size += sequence_headers_size;

	/* allocate ebdu buffer */
	VC1_SPMP_ebdu_buf = g_tmp_buf;
	if(VC1_SPMP_ebdu_buf)
	{	
		/* Wrirte frame start code 0x0000010D */
		VC1_SPMP_ebdu_buf[sequence_headers_size+0] = VC1_SPMP_ebdu_buf[sequence_headers_size+1] = 0U;
		VC1_SPMP_ebdu_buf[sequence_headers_size+2] = 0x01U;
		VC1_SPMP_ebdu_buf[sequence_headers_size+3] = 0x0DU;
		sequence_headers_size +=4;

		/* finally encapsulate rbdu */
		written_bytes = VC1_SPMP_encapsulate_rbdu(raw_data, data_length, &VC1_SPMP_ebdu_buf[sequence_headers_size], VC1_SPMP_ebdu_size - sequence_headers_size, 1);
	}

	if(pFrame->timePosition == AVCU_API_TIME_STAMP_ILLEGAL)
	{
		/* set pes length field */
		set_length((PES_HEADER *)&pes_header_without_pts, (written_bytes + sequence_headers_size) - 6);

		/* copy pes header */
		memcpy((void*)VC1_SPMP_ebdu_buf, (void*)&pes_header_without_pts, PES_HEADER_WITHOUT_PTS_SIZE);

		/* insert payload format if needed */
		if(p_stream_info->b_PayloadInsertionFlag == 1)
		{
			p_stream_info->b_PayloadInsertionFlag = 0;

			/* copy payload format */
			memcpy((void*)&VC1_SPMP_ebdu_buf[PES_HEADER_WITHOUT_PTS_SIZE],  (void*)p_stream_info->VC1_SPMP_PesPacketPayloadFormatHeaderBuf,  p_stream_info->sizeof_VC1_SPMP_PesPacketPayloadFormatHeader);		
		}
	}
	else
	{
		/* set pes length field */
		set_length((PES_HEADER *)&pes_header_with_pts, (written_bytes + sequence_headers_size) - 6);

		/* copy pes header */
		memcpy((void*)VC1_SPMP_ebdu_buf, (void*)&pes_header_with_pts, PES_HEADER_WITH_PTS_SIZE);

		/* insert payload format if needed */
		if(p_stream_info->b_PayloadInsertionFlag == 1)
		{
			p_stream_info->b_PayloadInsertionFlag = 0;

			/* copy payload format */
			memcpy((void*)&VC1_SPMP_ebdu_buf[PES_HEADER_WITH_PTS_SIZE],  (void*)p_stream_info->VC1_SPMP_PesPacketPayloadFormatHeaderBuf,  p_stream_info->sizeof_VC1_SPMP_PesPacketPayloadFormatHeader);
		}
	}

	if(nuldev == 0)
	{
		write(ext_streams[pFrame->streamId].stream_fd, VC1_SPMP_ebdu_buf, written_bytes + sequence_headers_size);
	}

#ifdef ENABLE_TEST_DECODING
	if(decode_output)
	{
		push_data(1, VC1_SPMP_ebdu_buf, written_bytes + sequence_headers_size);
	}
#endif /* ENABLE_TEST_DECODING */

	return (written_bytes + sequence_headers_size);
}


double GetTimeInMilli(void)
{
	double res_time;
	struct timeval tv;

	gettimeofday(&tv,NULL);
	res_time = (double)tv.tv_sec;
	res_time += ((double)0.000001*(double)tv.tv_usec);

	return (res_time);
}
static int g_decoder_inialized = 0;


int get_ext_stream_index(int avcu_stream_id)
{
	int i=0;
	
	for(i=0;i<num_streams;i++)
	{
		if(ext_streams[i].avcu_stream_id == avcu_stream_id)
		{
			return i;
		}
	}

	return -1;
}

int cmd_open_file(char* cmd_filename)
{
	char*				home_dir;

	if (cmd_filename[0] == '\0')
	{
		/* Generate cmd filename */
		if (!(home_dir = getenv("HOME")))
		{
			strcpy(cmd_filename, "/tmp");
		}
		else
		{
			strcpy(cmd_filename, home_dir);
		}
		strcat(cmd_filename, "/.ffextract");
	}

	printf("Attempt to open cmd_filename <%s>\n", cmd_filename);
	return open(cmd_filename, O_RDWR, 0777);
}

/* Returns the first place in src that does not contain any character listed in reject_chars */
/* If there's no such, returns a pointer to the end of src (the terminating '\0') */
char* strcpbrk(const char* src, const char* reject_chars)
{
	int rej_i;

	while (src && reject_chars && *src)
	{
		rej_i=0;
		while (*src != reject_chars[rej_i])
		{
			if (reject_chars[rej_i] == '\0')
				return src;
			rej_i++;
		}
		src++;
	}

	return src;
}

/* Precondition: cmd_line doesn't start with spaces or tabs */
AVCU_API_TIME_STAMP cmd_get_cmd_time(char* cmd_line)
{
	if (!cmd_line || !(*cmd_line))
		return 0U;
	else
		return (AVCU_API_TIME_STAMP)atoi(cmd_line);
}

AVCU_API_TIME_STAMP cmd_get_next_cmd(int cmd_file_fd, char* cmd_line, size_t max_len)
{
	char c;
	int  ret;
	int  i=0;

	if (cmd_file_fd == -1)
		return AVCU_API_TIME_STAMP_ILLEGAL;

	while (i < (max_len-1))
	{
		ret = read(cmd_file_fd, &c, 1);
		/* When line is ended, end the loop */
		if (ret<=0 ||
			(c=='\n' || c=='\r') && cmd_line[0] != '\0')
		{
			break;
		}
		/* Ignore leading newlines */
		if ((c=='\n' || c=='\r') && cmd_line[0] == '\0')
		{
			continue;
		}

		cmd_line[i] = c;
		i++;
	}

	cmd_line[i] = '\0';

	return cmd_get_cmd_time(strcpbrk(cmd_line, "\t "));
/*	return cmd_get_cmd_time(cmd_line);*/
}


#define CMD_STALL			"stall"			/* Syntax: stall  <0|1>				*/
#define CMD_HALT			"halt"			/* Syntax: halt  <0|1>				*/
#define CMD_GET_DURATION	"get_duration"	/* Syntax: get_duration				*/
#define CMD_SET_OFFSET 		"offset" 		/* Syntax: offset <ms> 				*/
#define CMD_SEEK			"seek"			/* Syntax: seek   <ms> 				*/
#define CMD_READ_STREAMS	"read_streams"	/* Syntax: read_streams				*/
#define CMD_FREE_STREAMS	"free_streams"	/* Syntax: free_streams				*/
#define CMD_SELECT_STREAM 	"select"		/* Syntax: select <vid> <aud> <sub> */
#define CMD_GET_FRAME 		"frame_get"		/* Syntax: frame_get 				*/
#define CMD_ADVANCE_FRAME 	"frame_advance"	/* Syntax: frame_advance 			*/
#define CMD_INIT			"init"			/* Syntax: init			 			*/
#define CMD_OPEN	 		"open" 			/* Syntax: open   <sample_filename> */
#define CMD_QUIT 			"quit"			/* Syntax: quit 					*/

#define CMD_CONFIG			"config"		/* Syntax: config					*/
#define CMD_VERSION			"version"		/* Syntax: version 					*/

#define CMD_MEM				"mem"			/* Syntax: mem						*/
#define CMD_HTTP_OPEN		"http_open"		/* Syntax: http_open				*/

#define CMD_PARAM_BAG_INIT			"param_bag_init"		/* Syntax: no parameters needed */
#define CMD_PARAM_BAG_MIME_TYPE		"pbag_mime_type"		/* Syntax: pbag_mime_type	 <mime type text>		*/
#define CMD_PARAM_BAG_ADD_INFO		"pbag_additional_info"	/* Syntax: pbag_additional_info <additional info text>	*/
#define CMD_PARAM_BAG_USER_DATA		"pbag_user_data"		/* Syntax: pbag_user_data	*/
#define CMD_PARAM_BAG_NOTIFY_FUNC	"pbag_notify_func"		/* Syntax: pbag_notify_func	*/
#define CMD_PARAM_BAG_FILE_SIZE		"pbag_file_size"		/* Syntax: pbag_file_size <file size in bytes>	*/
#define CMD_PARAM_BAG_FILE_DURATION	"pbag_file_duration"	/* Syntax: pbag_file_duration <file duration in ms>	*/





#define STRNCMP(  str1, str2)  strncmp(str1, str2, strlen(str2))
#define IS_STR_EQ(str1, str2) (STRNCMP(str1, str2) == 0)

#define CMD_NEXT_TEXT_PARAM(curr_loc)	curr_loc = strcpbrk(curr_loc, "0123456789 \t")

#define CMD_NEXT_PARAM(curr_loc)		COND_CHECK_ABORT_SET_ERR_REPORT_ERR((curr_loc != NULL),							\
																			stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, 	\
																	 ("CMD failed to process line: <%s>", cmd_line)); 	\
										curr_loc = strpbrk (curr_loc, " \t"); 	/* Find first delimiter */				\
										curr_loc = strcpbrk(curr_loc, " \t");	/* Find first not delimiter */			\
										COND_CHECK_ABORT_SET_ERR_REPORT_ERR((curr_loc != NULL),						  	\
																			stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, 	\
																			("CMD failed to process line: <%s>", cmd_line));

void avcu_test_notify_func(void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, SYSTEM_STATUS status)
{
	printf("avcu_test_notify_func has been callded: user_data[%#x], avcu_context[%#x], status[%#x] \n", user_data, avcu_context, status);
}


static char input_format_ps[] 	= {'m', 'p', 'e', 'g', '\0'};
static char input_format_ts[] 	= {'m', 'p', 'e', 'g', 't', 's', '\0'};
static char input_format_asf[] 	= {'a', 's', 'f', '\0'};
static char input_format_avi[] 	= {'a', 'v', 'i', '\0'};

/* This function validates that the 
    input_format_ps,
    input_format_ts, 
    input_format_asf, 
    input_format_avi variables are updated with the demuxers names. 
    These variables are copied from the avcu_api.c in case the validation fails, means that the avcu_api.c variables that hold the demux names are not update 
    and should be verified and updated immediately.
*/
SYSTEM_STATUS validate_ffmpeg_demuxer_names()
{
	SYSTEM_STATUS	stat = AVCU_API_STATUS_FAILURE;
	DIAG_DECLARE_FUNCTION("validate_ffmpeg_demuxer_names");

	AVInputFormat *ps_demuxer = av_find_input_format(input_format_ps);	
	COND_CHECK_ABORT_REPORT_ERR(ps_demuxer != NULL, ("ps demuxer name <%s> is wrong! make sure to change it also in the avcu_api.c source. ", input_format_ps));
	AVInputFormat *ts_demuxer = av_find_input_format(input_format_ts);
	COND_CHECK_ABORT_REPORT_ERR(ps_demuxer != NULL, ("ts demuxer name <%s> is wrong! make sure to change it also in the avcu_api.c source. ", input_format_ps));
	AVInputFormat *asf_demuxer = av_find_input_format(input_format_asf);
	COND_CHECK_ABORT_REPORT_ERR(ps_demuxer != NULL, ("asf demuxer name <%s> is wrong! make sure to change it also in the avcu_api.c source. ", input_format_ps));
	AVInputFormat *avi_demuxer = av_find_input_format(input_format_avi);
	COND_CHECK_ABORT_REPORT_ERR(ps_demuxer != NULL, ("avi demuxer name <%s> is wrong! make sure to change it also in the avcu_api.c source. ", input_format_ps));

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}


/* cmd syntax: <time> <command> [params] */
SYSTEM_STATUS cmd_process(char* cmd_line, AVCU_API_CONTEXT_HANDLE p_ctxt)
{
	SYSTEM_STATUS 				stat = AVCU_API_STATUS_OK;
	char* 						curr = cmd_line;
	AVCU_API_SELECTED_STREAM 	SelectedStreams;
	AVCU_API_SELECTED_STREAM 	DummySelectedStreams;
	AVCU_API_STREAM_ID 		 	StreamId;
	AVCU_API_TIME_OFFSET 	 	offset;
	AVCU_API_TIME_OFFSET 	 	duration;
	AVFormatContext* 		 	p_ffmpeg_ctx;
	AVCU_HTTP_CONTEXT_HANDLE*	p_handle;

	uint32_t           		 	flags                 = 0U;
	uint32_t					poolSize			  = 0U;
    char*						poolName = NULL;

    uint32_t 					tmp;

    AVCU_COMMON_HTTP_SERVER_CAPS	server_caps = AVCU_COMMON_HTTP_SERVER_CAPS_NONE;
	AVInputFormat*					p_url_avformat = NULL;
	int								sample_size = 0;
	int								sample_rate = 0;
	int								channel_num = 0;

	DIAG_DECLARE_FUNCTION("cmd_process");

	printf("CMD: <%s>\n", cmd_line);
	/* Run to the beginning of the cmd (skip the time field) */
	CMD_NEXT_TEXT_PARAM(curr);

	/************* SetStreamOffset ***************/
	if 	(IS_STR_EQ(curr, CMD_SET_OFFSET))
	{
		CMD_NEXT_PARAM(curr);
		StreamId = atoi(curr);
		CMD_NEXT_PARAM(curr);
		offset   = atoi(curr);

		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_API_SetStreamOffset(0, StreamId, offset);
		stat = AVCU_API_SetStreamOffset(p_ctxt, 0, offset);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_SetStreamOffset(p_ctxt, StreamId, offset);
	}
	/******************* Seek ********************/
	else if (IS_STR_EQ(curr, CMD_SEEK))
	{
		CMD_NEXT_PARAM(curr);

		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_API_Seek(0, atoi(curr), AVCU_API_SEEK_DIRECTION_NEXT_KEY);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_Seek(p_ctxt, atoi(curr), AVCU_API_SEEK_DIRECTION_NEXT_KEY);
	}
	/******************* Stall ********************/
	else if (IS_STR_EQ(curr, CMD_STALL))
	{
		CMD_NEXT_PARAM(curr);

		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_API_StallContext(0, atoi(curr));
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_StallContext(p_ctxt, atoi(curr));
	}
	/******************* Halt ********************/
	else if (IS_STR_EQ(curr, CMD_HALT))
	{
		CMD_NEXT_PARAM(curr);

		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_API_HaltContext(0, atoi(curr));
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_HaltContext(p_ctxt, atoi(curr));
	}
	/******************* Get Duration ********************/
	else if (IS_STR_EQ(curr, CMD_GET_DURATION))
	{
		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_API_GetDuration(0, &duration);
		stat = AVCU_API_GetDuration(p_ctxt, NULL);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_GetDuration(p_ctxt, &duration);
	}
	/************* ReadStreamInfo **************/
	else if (IS_STR_EQ(curr, CMD_READ_STREAMS))
	{
		g_pStreamInfo = NULL;
		
		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		AVCU_API_ReadStreamInfo (0, &g_pStreamInfo);
		AVCU_API_ReadStreamInfo (p_ctxt, NULL);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		AVCU_API_ReadStreamInfo (p_ctxt, &g_pStreamInfo);
	}
	/************* FreeStreamInfo **************/
	else if (IS_STR_EQ(curr, CMD_FREE_STREAMS))
	{
		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		AVCU_API_FreeStreamInfo (0, NULL);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		AVCU_API_FreeStreamInfo (p_ctxt, &g_pStreamInfo);
	}
	/************* SelectStreamInfo **************/
	else if (IS_STR_EQ(curr, CMD_SELECT_STREAM))
	{
		CMD_NEXT_PARAM(curr);
		SelectedStreams.videoStreamId = atoi(curr);
		CMD_NEXT_PARAM(curr);
		SelectedStreams.audioStreamId = atoi(curr);
		CMD_NEXT_PARAM(curr);
		SelectedStreams.subtitleStreamId = atoi(curr);

		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		DummySelectedStreams.videoStreamId = AVCU_API_STREAM_ID_ILLEGAL;
		DummySelectedStreams.audioStreamId = AVCU_API_STREAM_ID_ILLEGAL;
		DummySelectedStreams.subtitleStreamId = AVCU_API_STREAM_ID_ILLEGAL;
		stat = AVCU_API_SelectStreamInfo(0, &DummySelectedStreams);
		stat = AVCU_API_SelectStreamInfo(p_ctxt, NULL);
		stat = AVCU_API_SelectStreamInfo(p_ctxt, &DummySelectedStreams);
		stat = AVCU_API_AdvanceFrame(p_ctxt);	/* simulating no stream seleted error case */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_SelectStreamInfo(p_ctxt, &SelectedStreams);
	}
	/******* AVCU_API_GetCurrentFrame ************/
	else if (IS_STR_EQ(curr, CMD_GET_FRAME))
	{
		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_API_GetCurrentFrame(0, &Frame);
		stat = AVCU_API_GetCurrentFrame(p_ctxt,   NULL);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_GetCurrentFrame(p_ctxt, &Frame);
	}
	/********** AVCU_API_AdvanceFrame ************/
	else if (IS_STR_EQ(curr, CMD_ADVANCE_FRAME))
	{
		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_API_AdvanceFrame(0);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_AdvanceFrame(p_ctxt);
	}
	/**************** AVCU_API_Init **************/
	else if (IS_STR_EQ(curr, CMD_INIT))
	{
		stat = AVCU_API_Init();
	}
	/*********** AVCU_API_CreateContext **********/
	else if (IS_STR_EQ(curr, CMD_OPEN))
	{
		CMD_NEXT_PARAM(curr);

		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_API_CreateContext(NULL,  &avcu_param_bag, &p_ctxt);
		stat = AVCU_API_CreateContext(curr,  NULL, &p_ctxt);		
		stat = AVCU_API_CreateContext(curr, &avcu_param_bag, NULL);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));
	}
	/******************* Quit ********************/
	else if (IS_STR_EQ(curr, CMD_QUIT))
	{
		/*exit(0);*/
		stat = AVCU_API_STATUS_OPERATION_HALTED ;
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("Command has exit"));
	}
	/**************** AVCU_CONFIG_**** ***********/
	else if (IS_STR_EQ(curr, CMD_CONFIG))
	{
		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_CONFIG_GetEOFThreshold(&tmp);
		stat = AVCU_CONFIG_GetHTTPChunkSize(&tmp, AVCU_HTTP_CONTEXT_TYPE_MAIN);
		stat = AVCU_CONFIG_GetHTTPChunkSize(&tmp, AVCU_HTTP_CONTEXT_TYPE_SECONDARY);
		stat = AVCU_CONFIG_GetMemPoolParams(&poolName, &flags, &poolSize);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_CONFIG_Init();
		stat = AVCU_CONFIG_GetEOFThreshold(&tmp);
		stat = AVCU_CONFIG_GetHTTPChunkSize(&tmp, AVCU_HTTP_CONTEXT_TYPE_MAIN);
		stat = AVCU_CONFIG_GetHTTPChunkSize(&tmp, AVCU_HTTP_CONTEXT_TYPE_SECONDARY);
		stat = AVCU_CONFIG_GetMemPoolParams(&poolName, &flags, &poolSize);
	}
	/**************** AVCU_VERSION ***************/
	else if (IS_STR_EQ(curr, CMD_VERSION))
	{
		char avcu_version_string_buf[256] = {0};

		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_GetVersionString(NULL);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_GetVersionString(avcu_version_string_buf);
	}
	/**************** AVCU_MEM   *****************/
	else if (IS_STR_EQ(curr, CMD_MEM))
	{
		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_MEM_Term();
		/* expacting failure since avcu config didn't initialized yet */
		stat = AVCU_MEM_Init();	
		stat = AVCU_CONFIG_Init();
		stat = AVCU_MEM_Init();
		AVCU_MEM_malloc(0);
		AVCU_MEM_free(NULL);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_MEM_Term();
	}
	/**************** AVCU_HTTP   *****************/
#ifdef USE_NDS_HTTP
	else if (IS_STR_EQ(curr, CMD_HTTP_OPEN))
	{
		AVCU_HTTP_CreateContext(NULL,   p_handle, AVCU_HTTP_CONTEXT_MODE_STREAMING, &p_ffmpeg_ctx);
		AVCU_HTTP_CreateContext("lala", NULL, AVCU_HTTP_CONTEXT_MODE_STREAMING, &p_ffmpeg_ctx);
		AVCU_HTTP_CreateContext("lala", p_handle, AVCU_HTTP_CONTEXT_MODE_STREAMING, NULL);
	}
#endif

	/******* AVCU_API_...ParameterBag ************/
	else if (IS_STR_EQ(curr, CMD_PARAM_BAG_INIT))
	{
	
		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_API_InitParameterBag(NULL);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_InitParameterBag(&avcu_param_bag);
	}
	/******* Mime Type ************/
	else if (IS_STR_EQ(curr, CMD_PARAM_BAG_MIME_TYPE))
	{
		static char buf[512]={0};
		AVCU_API_PARAM_DLNA_PCM_MIME_TYPE	dlna_mimetype = buf;
		CMD_NEXT_PARAM(curr);
		memset(buf, 0, 512);
		strncpy(buf, curr, 512);


		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_API_SetParameterBagPcmMimeType(		NULL, NULL);
		stat = AVCU_API_SetParameterBagPcmMimeType(		&avcu_param_bag, NULL);
		stat = AVCU_SERVER_COMMON_ExtractFormatFromMimeType			(NULL, 	&p_url_avformat, &sample_size, &sample_rate, &channel_num);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_SetParameterBagPcmMimeType	(&avcu_param_bag, &dlna_mimetype);
		stat = AVCU_SERVER_COMMON_ExtractFormatFromMimeType( avcu_param_bag.dlna_pcm_mime_type, 	&p_url_avformat,
																							&sample_size,
																							&sample_rate,
																							&channel_num);
	}
	/******* Additional Information ************/
	else if (IS_STR_EQ(curr, CMD_PARAM_BAG_ADD_INFO))
	{
		static char buf[512]={0};
		AVCU_API_PARAM_DLNA_ADDITIONAL_INFO	dlna_additionalinfo = buf;
		CMD_NEXT_PARAM(curr);
		memset(buf, 0, 512);
		strncpy(buf, curr, 512);

		

		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));
		stat = AVCU_API_SetParameterBagAdditionalInfo(	NULL, NULL);
		stat = AVCU_API_SetParameterBagAdditionalInfo(	&avcu_param_bag, NULL);
		stat = AVCU_SERVER_COMMON_ExtractServerCapsFromAdditionalInfo	(avcu_param_bag.dlna_additional_info, 	NULL);
		stat = AVCU_SERVER_COMMON_ExtractServerCapsFromAdditionalInfo	("", 	&server_caps);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_SetParameterBagAdditionalInfo		  (&avcu_param_bag, &dlna_additionalinfo);
		/* stat = AVCU_API_SetParameterBagAdditionalInfo(	&avcu_param_bag, &param_bag_additionalinfo); */
		stat = AVCU_SERVER_COMMON_ExtractServerCapsFromAdditionalInfo( avcu_param_bag.dlna_additional_info, &server_caps);
	}
	else if (IS_STR_EQ(curr, CMD_PARAM_BAG_USER_DATA))
	{
		int user_data;
		CMD_NEXT_PARAM(curr);
		user_data = atoi(curr);

		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));		
		stat = AVCU_API_SetParameterBagUserData(	NULL, user_data);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_SetParameterBagUserData(	&avcu_param_bag, user_data);
	}
	else if (IS_STR_EQ(curr, CMD_PARAM_BAG_NOTIFY_FUNC))
	{
		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));		
		stat = AVCU_API_SetParameterBagErrNotifyFunc(	NULL, 0);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_SetParameterBagErrNotifyFunc(	&avcu_param_bag, avcu_test_notify_func);
	}
	else if (IS_STR_EQ(curr, CMD_PARAM_BAG_FILE_SIZE))
	{
		int file_size;
		CMD_NEXT_PARAM(curr);
		file_size = atoi(curr);
		
		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));		
		stat = AVCU_API_SetParameterBagFileSize(	NULL, 0);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_SetParameterBagFileSize(	&avcu_param_bag, file_size);
	}
	else if (IS_STR_EQ(curr, CMD_PARAM_BAG_FILE_DURATION))
	{
		/* API coverage test */
		DIAG_LOG_ERROR(gAvcuSegmentId, ("START API Coverage test - error messages expected..."));		
		stat = AVCU_API_SetParameterBagFileDuration(	NULL, 0);
		DIAG_LOG_ERROR(gAvcuSegmentId, ("END API Coverage test"));

		/* Functionality test */
		stat = AVCU_API_SetParameterBagFileDuration(	&avcu_param_bag, 50*1000);
	}

	stat = AVCU_API_STATUS_OK;

	EXCEPTION_HANDLER;
	/* Erase command to make sure it is not done again */
	cmd_line[0] = '\0';
	return stat;
}

#define TEST_PROCESS_NAME	"AVCU_Process"

int ffextract(int argc, char **argv)
{
	AVCU_API_CONTEXT_HANDLE p_ctxt;
	char*			input_file_name = NULL;
	char            packet_desc[MAX_PACKET_DESC];
	off_t           pos;
	int             opt = 0;
	int 			chunkSize, remainSize = 0;
	double			start_time, end_time;
	unsigned int	bytes_written = 0;
	int				errnum;
	int				err;
	uint32_t 		encoded_format;
	int64_t			pts;
	SYSTEM_STATUS 	stat = AVCU_API_STATUS_FAILURE;
	SYSTEM_STATUS 	tmp_stat = AVCU_API_STATUS_FAILURE;
	uint32_t		requested_time = (uint32_t)-1;
	int				frame_counter = 0;
	int				ext_stream_index = 0;
	g_decoder_inialized = 0;
	g_preload = 1;
	int         write_to_all_file;
	int			been_here = 0;

	char				cmd_filename[MAX_PATHNAME] = "";
	int					cmd_file_fd = -1;
	char				cmd_line[MAX_CMD_LINE_LEN] = "";
	char				exp_result[MAX_RESULT_SIZE] = "";
	char				result[MAX_RESULT_SIZE] = "";
	AVCU_API_TIME_STAMP cmd_time = 0U;
	pcm_param_set = 0;
	pcm_param[0] = '\0';
	ad_info_param_set = 0;
	ad_info_param[0] = '\0';
	AVCU_API_TIME_STAMP lst_pts = 0U;

	DIAG_DECLARE_FUNCTION("ffextract");

	/* read arguments */

	while (opt != -1)
	{
		static struct option long_options[] =
		{
			{"pcm-param", no_argument,	   	NULL, 'p'},
			{"ad-info-param", no_argument,	NULL, 'a'},
			{"nuldev", no_argument,	   		&nuldev, 1},
			{"emulation", no_argument,	   	&emulation, 1},
			{"add-pes-header", no_argument, &add_pes_header, 1},
			{"header-only", no_argument, 	&header_only, 1},
			{"seek-mode",	optional_argument, 	NULL, 'j'},
			{"seek-direction",	required_argument, 	NULL, 'd'},
			{"seek",			required_argument,	NULL,			's'},
			{"frames-out",		no_argument,		&frames_out,	1}, 	/* Outputs frames into seperate files. Default: Don't print */
			{"cmd-file",		required_argument,	NULL,			'c'},
			{"output-path", 	required_argument,	NULL,			'o'},
			{"tmp-copy", no_argument,		&tmp_copy, 1},
			{"emu-verbose", 	no_argument,		&emu_verbose,	1},
			{"emu-severity", no_argument,	&emu_severity, 1},
			{"verbose", 		no_argument,		&verbose,		1},
#ifdef ENABLE_TEST_DECODING
			{"decode-output", no_argument,		&decode_output, 1},
			{"init-hw", no_argument,		&init_hw, 1},
#endif /* ENABLE_TEST_DECODING */
			{"exp-result", required_argument, NULL, 'e'},
			{0, 0, 0, 0} /* NULL terminator */
	};
		/* getopt_long stores the option index here. */
		int option_index = 0;

		opterr = 0; /* Prevents getopt_long from printing error messages */
		opt = getopt_long (argc, argv, "d:s:c:o:p:j:e", long_options, &option_index);

		if (opt == -1)
             break;
     
		switch (opt)
		{
		case 0:
			/* no seek option */
			break;
			
		case 's':
        	printf ("option -s (seek position) with value '%s'\n", optarg);
			if(optarg)
			{
				requested_time = atoi(optarg);
				printf("time = %lu\n", requested_time);
			}
            break;

		case 'c':
        	printf ("option -c (cmd-file) with value '%s'\n", optarg);
			if(optarg)
			{
				strncpy(cmd_filename, optarg, MAX_PATHNAME);
			}
            break;

		case 'o':
        	printf ("option -o (output-path) with value '%s'\n", optarg);
			if (optarg)
			{
				output_folder = optarg;
			}
		case 'p':
			if(optarg)
			{
				/* PCM string usually contains (;) semicolon, a backslash (\) should be added before  */
				pcm_param_set = 1;
				strncpy(pcm_param, optarg, PCM_PARAM_MAX_LENGTH);
			}
			break;

		case 'a':
			if(optarg)
			{
				ad_info_param_set = 1;
				strncpy(ad_info_param, optarg, AD_INFO_PARAM_MAX_LENGTH);
			}
			break;
		case 'j':
			seek_mode = 1;
			if(optarg)
			{		
				seek_interval = atoi(optarg);
			}
			break;
		case 'd': 
			printf ("option -d (seek direction) with value '%s'\n", optarg);
			if(optarg)
			{
				seek_input_flag = optarg;
				if (*seek_input_flag == 'b') seek_direction = AVCU_API_SEEK_DIRECTION_PREVIOUS_KEY;
				else if (*seek_input_flag == 'c') seek_direction = AVCU_API_SEEK_DIRECTION_CURRENT;
			}
			break;
		case 'e':
			printf("option -e (exp-result) with value '%s'\n", optarg);
			if(optarg)
			{
				strncpy(exp_result, optarg, MAX_RESULT_SIZE);
			}
			break;
		default:
			Usage(argv[0]);
			exit(1);
		}
	}      

	/* When getopt returns -1 (no more option characters),
	 * optind is the index in argv of the first argv-element that is not an option.
	 */
	if (optind == argc)
	{
		Usage(argv[0]);
		exit(1);
	}
	else
	{
		input_file_name = argv[optind];
	}

	printf(">>>>>>>>>>>>>>>>>>>>ffextract has been called for <%s> with the following options: "
		   "nuldev=%d, add_pes_header=%d, tmp_copy=%d, decode_output=%d, init_hw=%d, emulation=%d, frames_out=%d\n",
		   input_file_name,
			nuldev, add_pes_header, tmp_copy, decode_output, init_hw, emulation, frames_out);

#ifdef ENABLE_TEST_DECODING
	if(		(add_pes_header != 0) &&
			(decode_output != 0) &&
			(tmp_copy == 0) &&
			(emulation == 0))
	{
		printf("add_pes_header and decode_output has force tmp_copy as well - change tmp_copy to 1\n");
		tmp_copy = 1;
	}

	if(init_hw)
	{
		init_hardware();
	}
#endif

	cmd_file_fd = cmd_open_file(cmd_filename);
	if (cmd_file_fd < 0)
	{
		printf("Failed to open cmd file\n");
	}
	else
	{
		printf("Opened %s cmd file\n", cmd_filename);
	}

	stat = AVCU_API_InitParameterBag(&avcu_param_bag);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed on AVCU_API_InitParameterBag"));

	
	/* If a cmd file is opened run immediate commands */
	if (cmd_file_fd >= 0)
	{
		cmd_time = cmd_get_next_cmd(cmd_file_fd, cmd_line, MAX_CMD_LINE_LEN);
		while ( (cmd_time    == 0) 	&& 	/* Run immediate only */
				(cmd_line[0] != '\0') )	/* As long as there are any commands left */
		{
			stat = cmd_process(cmd_line, p_ctxt);
			STAT_CHECK_ABORT_REPORT_ERR(stat, ("Command has failed to continue"));
			cmd_time = cmd_get_next_cmd(cmd_file_fd, cmd_line, MAX_CMD_LINE_LEN);
		}
	}

	stat = SYSTEMUTIL_THR_Init();
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed on SYSTEMUTIL_THR_Init"));

	stat = SYSTEMUTIL_THR_SetProcessName(TEST_PROCESS_NAME, strlen(TEST_PROCESS_NAME));
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed on SYSTEMUTIL_THR_SetProcessName"));

	stat = AVCU_API_Init();
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed on AVCU_API_Init"));

	stat = validate_ffmpeg_demuxer_names();
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to validate ffmpeg demuxer names"));

	if(pcm_param_set)
	{
		AVCU_API_PARAM_DLNA_PCM_MIME_TYPE	dlna_pcm_mime_type;

		/* Increase coverage using this API */
		dlna_pcm_mime_type = &pcm_param[0];
		stat = AVCU_API_SetParameterBagPcmMimeType(&avcu_param_bag, &dlna_pcm_mime_type);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed on AVCU_API_SetParameterBagPcmMimeType"));
	}

	if(ad_info_param_set)
	{
		AVCU_API_PARAM_DLNA_ADDITIONAL_INFO	dlna_ad_info;

		/* Increase coverage using this API */
		dlna_ad_info = &ad_info_param[0];
		stat = AVCU_API_SetParameterBagAdditionalInfo(&avcu_param_bag, &dlna_ad_info);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed on AVCU_API_SetParameterBagAdditionalInfo"));
		/* avcu_param_bag.dlna_additional_info = "playsingle-rtsp-rtp-udp:*:video/mpeg:DLNA.ORG_PN=MPEG_PS_NTSC;DLNA.ORG_OP=11;DLNA.ORG_PS=-1,2/3,4;DLNA.ORG_FLAGS=03100000000000000000000000000000;DLNA.ORG_MAXSP=9.75"; */
		/* avcu_param_bag.dlna_additional_info = NULL;*/
	}
	stat = AVCU_API_CreateContext(input_file_name, &avcu_param_bag, &p_ctxt);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed on AVCU_API_CreateContext"));

	/*CONDITION_CHECK_AB(prepare_streams(p_ctxt, input_file_name) != 0);*/

	if (prepare_streams(p_ctxt, input_file_name) <= 0)
	{
#ifdef WRITE_RESULTS_TO_OUTPUT_FILE
	{
		int fd=0;
		static char result_msg[1024];

		fd = open("/results_file.txt", O_CREAT|O_WRONLY|O_APPEND);
		if(fd < 0)
		{
			printf("failed to open results file\n");
		}
		else
		{
			lseek(fd, 0, SEEK_END);
			memset(result_msg, 0, sizeof(result_msg));
			sprintf(result_msg, "%s	%s				%d	%d	%d	%d	%d	%lf\n", input_file_name, "failed to probe input file", -1, -1, -1, -1, -1, -1);
			write(fd, result_msg, strlen(result_msg));
			close(fd);
		}

	}
#endif
		printf("Error in prepare_streams\n");
		stat = AVCU_API_STATUS_FAILURE;
		RAISE_ABORT;
	}

#ifdef ENABLE_TEST_DECODING
	if(decode_output)
	{
		encoded_format = get_encoding_format(VEncType);
	
		if(encoded_format != (uint32_t)(-1))
		{
			err = init_decoding(add_pes_header|emulation, encoded_format);
			if(err != 0)
			{
				printf("init_decoding failure !!!");
			}
			else
			{
				g_decoder_inialized = 1;
			}
		}
	}
#endif /* ENABLE_TEST_DECODING */


#ifdef ANALYZE_MEMORY_USAGE	
	/* this call performed in order to validate that peak_indexing_mem_use will be initialized */
	notiy_memory_peak();

	preload_indexing_usage = av_calc_indexing_memory_usage(get_ffmpeg_context());	

	ffextract_print_mem_diagnostics("--- AVCU PRELOAD MEMORY USAGE ---");

	g_preload = 0;

	
	/* Chgreen: temp adding avi index debugging... 
	av_dump_index_table(get_ffmpeg_context());*/

#endif

	if(header_only != 0)
	{	
		RAISE_REPORT_ABORT;
	}

	if (seek_mode != 0)
	{
		ffextract_print_seek_diagnostics(p_ctxt, seek_interval, input_file_name,seek_direction);
		RAISE_REPORT_ABORT;
	}

	if (requested_time != (uint32_t)-1)
	{
		stat = AVCU_API_Seek(p_ctxt, 1000*requested_time, seek_direction);
		if (stat == AVCU_API_STATUS_EOF_REACHED)
		{
			STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed AVCU_API_Seek. EOF was reached."));
		}
		else 
		{
			STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed AVCU_API_Seek"));
		}
	}

#define MAX_CHUNK_SIZE	(MAX_PACKET_SIZE-512)

	read_time_accumulator = 0;
	start_time = GetTimeInMilli();

	
	while( (stat = AVCU_API_AdvanceFrame(p_ctxt)) == AVCU_API_STATUS_OK)
	{
		stat = AVCU_API_GetCurrentFrame(p_ctxt, &Frame);
		if (!SYSTEM_STATUS_IS_OK(stat))
		{
			printf("error\n");
			stat = AVCU_API_STATUS_FAILURE;
			RAISE_ABORT;
		}

		ext_stream_index = get_ext_stream_index(Frame.streamId);
		if(ext_stream_index == -1)
		{
			continue;
		}

		if (cmd_file_fd >= 0)
		{
			/* If command is not yet ready (not read yet) */
			if (cmd_line[0] == '\0')
			{
				cmd_time = cmd_get_next_cmd(cmd_file_fd, cmd_line, MAX_CMD_LINE_LEN);
			}

			/* Now Command is ready */
			if (cmd_line[0] != '\0')				 					/* if command ready */
			{
				if ((cmd_time == 0) ||									    /* Immidiate cmd */
					((Frame.timePosition != AVCU_API_TIME_STAMP_ILLEGAL) &&	/* or it's time! */
					 (Frame.timePosition >= cmd_time) 	 				 &&
					 (Frame.streamId == video_stream_id)))
				{
					/* Run the current time specified CMD and all immediate CMDs comes after it */
					do
					{
						stat = cmd_process(cmd_line, p_ctxt);
						STAT_CHECK_ABORT_REPORT_ERR(stat, ("Command has failed to continue"));
						cmd_time = cmd_get_next_cmd(cmd_file_fd, cmd_line, MAX_CMD_LINE_LEN);
					}while ( (cmd_time    == 0) 	&& 	/* Run immediate only */
							 (cmd_line[0] != '\0') );	/* As long as there are any commands left */
				}
			}
		}

		/*if (verbose != 0)
		{
		printf("packet: pts=%lld, dts=%lld, dts*av_q2d=%lf, stream_index=%d, pos=%lld, duration=%d, size=%d\n", 
		(long long)pkt.pts, (long long)pkt.dts, (double)(pkt.dts*1000)*av_q2d(p_ctxt->streams[pkt.stream_index]->time_base), pkt.stream_index, (long long)pkt.pos, pkt.duration, pkt.size);
		}*/

		remainSize = Frame.bufferSize;
		/* if (ext_streams[ext_stream_index].stream_fd != -1) */
		{
			while(remainSize > 0)
			{
#ifdef ANALYZE_MEMORY_USAGE
				if(Frame.timePosition != AVCU_API_TIME_STAMP_ILLEGAL)
				{
					ext_streams[ext_stream_index].timestamp_counter++;
				}
#endif
				
				chunkSize = min(MAX_CHUNK_SIZE, remainSize);
				pos = lseek(ext_streams[ext_stream_index].stream_fd, 0, SEEK_CUR); /* get position in extracted stream file */  
				lst_pts = (Frame.timePosition == AVCU_API_TIME_STAMP_ILLEGAL) ? lst_pts : (long long)Frame.timePosition;
				
				/*snprintf(packet_desc, MAX_PACKET_DESC, "%llu, %d, %lld\n", pos, chunkSize, (pkt.pts == AV_NOPTS_VALUE) ? (long long)-1 : (long long)pkt.pts);*/
				snprintf(packet_desc, MAX_PACKET_DESC, "%d, %lld, %s\n", chunkSize, (Frame.timePosition == AVCU_API_TIME_STAMP_ILLEGAL) ? (long long)-1 : (long long)Frame.timePosition, (Frame.is_timeposition_accurate == 0) ? "N\A" : "ACCURATE" );
				if(Frame.timePosition != AVCU_API_TIME_STAMP_ILLEGAL)
				{
					Frame.timePosition*=90u;
				}

				if( (ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_VIDEO ) &&
					(ext_streams[ext_stream_index].encoding_type == AVCU_API_STREAM_ENCODING_TYPE_V_VC1) &&
					(emulation != 0))
				{
					handle_VC1_SPMP_Packet(&ext_streams[ext_stream_index], &Frame, Frame.pBuffer + (Frame.bufferSize - remainSize), chunkSize);
					if(nuldev == 0)
					{
						write(ext_streams[ext_stream_index].packets_desc_fd, packet_desc, strlen(packet_desc));
					}
					Frame.timePosition = AVCU_API_TIME_STAMP_ILLEGAL;
				}
				else
				{
					bytes_written = 0;

					if(add_pes_header &&
						(	(ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_VIDEO) ||
							(ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_AUDIO) ||
							(ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_SUBTITLE)))
					{
						pts = (int64_t)Frame.timePosition;
						write_pes_header(ext_streams[ext_stream_index].stream_fd, ext_streams[ext_stream_index].media_type, chunkSize, pts, g_tmp_buf, &bytes_written);
						Frame.timePosition = AVCU_API_TIME_STAMP_ILLEGAL;
					}

					if(	(ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_VIDEO) ||
						(ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_AUDIO) ||
						(ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_SUBTITLE))
					{
						if(tmp_copy != 0)
						{
							processed_bytes_counter += chunkSize;
							if((frame_counter++) & 0x200)
							{
								printf("------- processed_bytes_counter = %lld -------\n", processed_bytes_counter);
								frame_counter = 0;
							}
							memcpy(&g_tmp_buf[bytes_written], Frame.pBuffer + (Frame.bufferSize - remainSize), chunkSize);
							if(nuldev == 0)
							{
								write(ext_streams[ext_stream_index].stream_fd, Frame.pBuffer + (Frame.bufferSize - remainSize), (bytes_written + chunkSize));
								write(ext_streams[ext_stream_index].packets_desc_fd, packet_desc, strlen(packet_desc));
							}
#ifdef ENABLE_TEST_DECODING
							if(decode_output)
							{
								push_data((ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_VIDEO), g_tmp_buf, bytes_written + chunkSize);
							}
#endif /* ENABLE_TEST_DECODING */

						}
						else
						{
							processed_bytes_counter += chunkSize;
							if((frame_counter++) & 0x200)
							{
								printf("------- processed_bytes_counter = %lld -------\n", processed_bytes_counter);
								frame_counter = 0;
							}
							if(nuldev == 0)
							{
								write(ext_streams[ext_stream_index].stream_fd, Frame.pBuffer + (Frame.bufferSize - remainSize), chunkSize);
							 	write(ext_streams[ext_stream_index].packets_desc_fd, packet_desc, strlen(packet_desc));	

#ifdef ALL_FILE
								/* Ofer - write to all file - currently only video and subtitle */
								write_to_all_file = 0;
								if (ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_VIDEO)
								{
									write(fd_csv_all, "VID, ", strlen("VID, "));
									write_to_all_file = 1;
								}
								else if (ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_AUDIO)
								{
									write(fd_csv_all, "AUD, ", strlen("AUD, "));
									write_to_all_file = 1;
								}
								else if (ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_SUBTITLE)
								{
									write(fd_csv_all, "SUB, ", strlen("SUB, "));
									write_to_all_file = 1;
									/* Add the subtitle text to the output. (-1 to prevent a buffer overflow by placing a null at the end) */
									strncat(packet_desc, Frame.pBuffer, (MAX_PACKET_DESC - strlen(packet_desc) - 1));
									//snprintf(packet_desc, MAX_PACKET_DESC, "%s %s\n", packet_desc, Frame.pBuffer);
								}
								if (write_to_all_file == 1)
								{
									write(fd_csv_all, packet_desc, strlen(packet_desc));
								}
#endif
							}

#ifdef ENABLE_TEST_DECODING
							if(decode_output)
							{
								push_data((ext_streams[ext_stream_index].media_type == AVCU_API_STREAM_TYPE_VIDEO), Frame.pBuffer + (Frame.bufferSize - remainSize), chunkSize);
							}
#endif /* ENABLE_TEST_DECODING */
						}
						Frame.timePosition = AVCU_API_TIME_STAMP_ILLEGAL;
					}
				}
				
				remainSize -= chunkSize;
			}
		}
	} /* while */


	/*chgreen: for debug, print out the last valid pts. */
	printf("file <%s> last pts=[%d]\n", input_file_name, lst_pts);


	if(decode_output != 0)
	{
		printf("wait for buffers to be empty\n");
		sleep(4);
	}

#ifdef ALL_FILE
	/* Ofer - close all file */
	close (fd_csv_all);
#endif

	end_time = GetTimeInMilli();

	REPORT_HANDLER;

	/*chgreen : add the last pts printout */
	ffextract_print_extraction_summary(p_ctxt, input_file_name, end_time-start_time, lst_pts);

	EXCEPTION_HANDLER;

#ifdef ANALYZE_MEMORY_USAGE
	ffextract_print_mem_diagnostics("--- DEMULTIPLEX COMPLETED ---");
#endif
	if(emulation != 0)
	{
		printf("time to extract stream --%lf--, read_time--%lf--, processing_time--%lf--, processed_bytes[%lld] replacement_counter[%d]\n",
			end_time-start_time, read_time_accumulator, ((end_time-start_time) - read_time_accumulator), processed_bytes_counter, replacement_counter);
	}
	else
	{
		printf("time to extract stream --%lf--, read_time--%lf--, processing_time--%lf--, processed_bytes[%lld]\n", end_time-start_time, read_time_accumulator, ((end_time-start_time) - read_time_accumulator), processed_bytes_counter);
	}

	printf("read loop exists due to errnum --%s--\n", strerror(-errnum));
	printf("errno --%s--\n", strerror(errno));

#ifdef ENABLE_TEST_DECODING
	if(decode_output && (g_decoder_inialized != 0))
	{
		de_init_decoding();
	}
#endif /* ENABLE_TEST_DECODING */

	tmp_stat = AVCU_API_DestroyContext(p_ctxt);
	if (!SYSTEM_STATUS_IS_OK(tmp_stat))
	{
		printf("error\n");
		stat = tmp_stat;
	}

	if(stat == AVCU_API_STATUS_EOF_REACHED)
	{
		printf("TEST RESULT - SUCCESS\n");
		strcpy(result,  "SUCCESS");
	}
	else if (stat == AVCU_API_STATUS_OPERATION_HALTED)
	{
		printf("TEST RESULT - ABORTED\n");
		strcpy(result, "ABORTED");
	}
	else 
	{	
		printf("TEST RESULT - FAILURE\n");
		strcpy(result, "FAILURE");
	}
	/*STAT_CHECK_ABORT_REPORT_ERR(stat);*/

	close_stream_fds();

#ifdef ANALYZE_MEMORY_USAGE
	PrintNodes();
#endif

	tmp_stat = AVCU_API_Term();

	if((strlen(exp_result) > 0) && (strcmp(result, exp_result) != 0))
	{
		printf("Result = %s, exp_result = %s\n", result, exp_result);
		return -1;
	}
	else
	{
		return 0;
	}
}

void ffextract_print_seek_diagnostics(AVCU_API_CONTEXT_HANDLE p_ctxt, uint32_t interval, char *input_file_name, AVCU_API_SEEK_DIRECTION direction)
{
	// maybe change this with retrieve_context_from_handle..... 
	char tmp_file_name[1024];
	char line_buf[256];
	char stream_type_str[10] = "UNKNOWN";
	int filename_len;
	char *ptr1, *ptr2;
	int fd=-1, i, ext_stream_index = 0;
	AVCU_API_TIME_STAMP file_duration;
	uint32_t target_time,target_time_ms;
	SYSTEM_STATUS 	stat = AVCU_API_STATUS_FAILURE;
    AVCU_API_FRAME	pFrame;

		DIAG_DECLARE_FUNCTION("ffextract_print_seek_diagnostics");

	/* The extraction of the file name should be handled globally  */
	memset(tmp_file_name, 0, sizeof(tmp_file_name));
	filename_len = strlen(input_file_name);

	ptr1 = ptr2 = input_file_name;
	for(;;)
	{
		ptr1 = strchr(ptr2, '/');
		if(ptr1)
		{
			ptr2=ptr1+1;
		}
		else
		{
			break;
		}
	}

	filename_len = strlen(ptr2);
	snprintf(tmp_file_name, sizeof(tmp_file_name), "/%s.seek.txt", ptr2);

	fd = open (tmp_file_name, O_CREAT | O_RDWR | O_SYNC, 0777);
	if(fd < 0)
		return -1;

	snprintf(line_buf, sizeof(line_buf), "------------------------------------------------------------------------------------\n");	
	write(fd, line_buf, strlen(line_buf));
	snprintf(line_buf, sizeof(line_buf), "%s\n", tmp_file_name);	
	write(fd, line_buf, strlen(line_buf));
	snprintf(line_buf, sizeof(line_buf), "------------------------------------------------------------------------------------\n");	
	write(fd, line_buf, strlen(line_buf));
	snprintf(line_buf, sizeof(line_buf), "|        seek pos         |    stream    |     pts      |	    size  |    pts diff \n");	
	write(fd, line_buf, strlen(line_buf));
	snprintf(line_buf, sizeof(line_buf), "------------------------------------------------------------------------------------\n");	
	write(fd, line_buf, strlen(line_buf));


	AVCU_API_GetDuration(p_ctxt, &file_duration);
	file_duration /= 1000;
	if (file_duration > 0)
	{
		interval = (interval == 0) ? (file_duration)/(NUM_OF_TIMESEARCH_INTERVALS+2) : interval;
		target_time = 0;	
		/*In a short file, the seek will be every second*/
		if (interval == 0) 
			interval = 1;

		while (1)
		{
			if (target_time != (uint32_t)-1)
			{
				/* seek */
				target_time_ms = target_time*1000;
				stat = AVCU_API_Seek(p_ctxt, target_time_ms, direction);
				if (stat == AVCU_API_STATUS_EOF_REACHED)
				{
					STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed AVCU_API_Seek. EOF was reached."));
				}
				else 
				{
					STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed AVCU_API_Seek"));
				}
				/* read frame */
				stat = AVCU_API_AdvanceFrame(p_ctxt);
				STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed AVCU_API_AdvanceFrame"));
				stat = AVCU_API_GetCurrentFrame(p_ctxt, &pFrame);
				STAT_CHECK_ABORT_REPORT_ERR(stat, ("Failed to receive a frame in AVCU_API_GetCurrentFrame"));

				ext_stream_index = get_ext_stream_index(pFrame.streamId);

				switch (ext_streams[ext_stream_index].media_type)
				{
					case AVCU_API_STREAM_TYPE_VIDEO: 
						memcpy(stream_type_str, "VID", sizeof("VID"));
						break;
					case AVCU_API_STREAM_TYPE_AUDIO: 
						memcpy(stream_type_str, "AUD", sizeof("AUD"));
						break;
					case AVCU_API_STREAM_TYPE_SUBTITLE:
						memcpy(stream_type_str, "SUB", sizeof("SUB"));
						break;
				}
				
				// write to file 
				snprintf(line_buf, sizeof(line_buf), "requested time [%8d] |    %s       |  %10d  | %11d | %11d \n", 
							target_time_ms, 
							stream_type_str,
							pFrame.timePosition, 
							pFrame.bufferSize, 
							(pFrame.timePosition < target_time_ms) ? 9999999999 : (pFrame.timePosition - target_time_ms));
				write(fd, line_buf, strlen(line_buf));
				
			}

			target_time += interval;
		}
		
	}




	
	EXCEPTION_HANDLER;

	if(fd >= 0)
		close(fd);


	/*
		1. Get the file duration 
		2. Decide about the proper interval 
		3. seek to that interval and read a frame 
		4. printout the requested interval and the frame received. 
	*/

	
		
}



#ifdef ANALYZE_MEMORY_USAGE
void ffextract_print_mem_diagnostics(char *message)
{
	uint32_t indexing_mem_usage = av_calc_indexing_memory_usage(get_ffmpeg_context());	
	
	printf("%s\n", message);
	printf("|-------------|-------------|-------------|\n");
	printf("|  total      |  framework  |   indexing  |\n");
	printf("|-------------|-------------|-------------|\n");
	printf("|%13d|%13d|%13d|\n", m_memInUse, m_memInUse-indexing_mem_usage, indexing_mem_usage);
	printf("|-------------|-------------|-------------|\n");
}

void notiy_memory_peak(void)
{	
	uint32_t indexing_mem_usage = av_calc_indexing_memory_usage(get_ffmpeg_context());
	if(g_preload == 0)
	{
		
		ffextract_print_mem_diagnostics("---- MEMORY PEAK ----");
	}

	peak_mem_use = m_max_mem_used;
	peak_indexing_mem_use = indexing_mem_usage;
}

void ffextract_print_extraction_summary(AVCU_API_CONTEXT_HANDLE p_ctxt, char *sample_name, double extract_duration, long lst_pts)
{
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
	uint32_t i;
	static char tmp_es_params[128];
	uint32_t indexing_mem_usage = av_calc_indexing_memory_usage(get_ffmpeg_context());

	DIAG_DECLARE_FUNCTION("ffextract_print_extraction_summary");

	for(i=0; i<num_streams; i++)
	{
		switch (ext_streams[i].media_type)
		{
		case AVCU_API_STREAM_TYPE_VIDEO:
			memcpy(tmp_es_params, es_params, sizeof(tmp_es_params));
			memset(es_params, 0, sizeof(es_params));
			if(header_only == 0)
			{
				sprintf(es_params, "%s-tc%d%s	", get_enc_type_str(ext_streams[i].encoding_type), ext_streams[i].timestamp_counter, tmp_es_params);
			}
			else
			{
				sprintf(es_params, "%s%s	", get_enc_type_str(ext_streams[i].encoding_type), tmp_es_params);
			}
			
		break;

		case AVCU_API_STREAM_TYPE_AUDIO:
			memset(tmp_es_params, 0, sizeof(tmp_es_params));
			if(header_only == 0)
			{
				sprintf(tmp_es_params, "%s-tc%d	", get_enc_type_str(ext_streams[i].encoding_type), ext_streams[i].timestamp_counter);
			}
			else
			{
				sprintf(tmp_es_params, "%s	", get_enc_type_str(ext_streams[i].encoding_type));
			}
			strcat(es_params, tmp_es_params);
		break;

		case AVCU_API_STREAM_TYPE_SUBTITLE:
			memset(tmp_es_params, 0, sizeof(tmp_es_params));
			if(header_only == 0)
			{
				sprintf(tmp_es_params, "%s-tc%d	", get_enc_type_str(ext_streams[i].encoding_type), ext_streams[i].timestamp_counter);
			}
			else
			{
				sprintf(tmp_es_params, "%s	", get_enc_type_str(ext_streams[i].encoding_type));
			}
			strcat(es_params, tmp_es_params);
		break;

		}
	}
	
	printf("|------------------------------------------------------------------------ EXTRACTION SUMMARY --------------------------------------------------------------------------|\n");
	printf("|-----------------------|-----------------------|-----------------------|----------------------|-----------------------|-----------------------|-----------------------|\n");
	printf("|      Total time       |      Read time        |    Processing time    |      Peak mem use    | Peak indexing mem use |    Indexing mem use   |    Replacement count. |\n");
	printf("|-----------------------|-----------------------|-----------------------|----------------------|-----------------------|-----------------------|-----------------------|\n");
	printf("|%23lf|%23lf|%23lf|%22d|%23d|%23d|%23d|\n",
			extract_duration,
			read_time_accumulator,
			(extract_duration - read_time_accumulator),
			peak_mem_use,
			peak_indexing_mem_use,
			indexing_mem_usage,
			replacement_counter);
	printf("|-----------------------|-----------------------|-----------------------|----------------------|-----------------------|-----------------------|-----------------------|\n");

#ifdef WRITE_RESULTS_TO_OUTPUT_FILE
	{
		int fd=0;
		static char result_msg[2048];
		AVFormatContext *ffmpeg_context =get_ffmpeg_context();

		memset(active_parser, 0, sizeof(active_parser));
		strcpy(active_parser, ffmpeg_context->iformat->name);
		g_file_size = FFMPEG_GET_FSIZE(ffmpeg_context->pb);


		fd = open("/results_file.txt", O_CREAT|O_WRONLY|O_APPEND);
		if(fd < 0)
		{
			printf("failed to open results file\n");
		}
		else
		{
			lseek(fd, 0, SEEK_END);
			memset(result_msg, 0, sizeof(result_msg));
			if(header_only != 0)
			{
				sprintf(result_msg, "%s	%s		%lf	%lld	%d	%d	%d	%d	%d					%s %s	0x.%x	%s\n",
									sample_name,
									active_parser,
									(double)((double)get_file_duration(p_ctxt)/(double)1000.0),
									g_file_size,
									peak_mem_use,
									peak_indexing_mem_use,
									preload_indexing_usage,
									(peak_mem_use-peak_indexing_mem_use),
									indexing_mem_usage,
									duration_str,
									((context_caps & AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK) ? "TRUE" : "FALSE"),
									context_caps,
									es_params);
			
			}
			else
			{
				sprintf(result_msg, "%s	%s	%d	%lf	%lld	%d	%d	%d	%d	%d	%lf	%lf			%s	0x.%x	%s\n",
									sample_name,
									active_parser,
									lst_pts,
									(double)((double)get_file_duration(p_ctxt)/(double)1000.0),
									g_file_size,
									peak_mem_use,
									peak_indexing_mem_use,
									preload_indexing_usage,
									(peak_mem_use-peak_indexing_mem_use),
									indexing_mem_usage,
									read_time_accumulator,
									(extract_duration - read_time_accumulator),
									((context_caps & AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK) ? "TRUE" : "FALSE"),
									context_caps,
									es_params);
			}
			write(fd, result_msg, strlen(result_msg));
			close(fd);
		}

	}
#endif
}
#else
#ifdef ANALYZE_TIMING
void ffextract_print_extraction_summary(AVCU_API_CONTEXT_HANDLE p_ctxt, char *sample_name, double extract_duration, long lst_pts)
{	
	printf("|------------------------------------- EXTRACTION SUMMARY --------------------------------------|\n");
	printf("|-----------------------|-----------------------|-----------------------|-----------------------|\n");
	printf("|      Total time       |      Read time        |    Processing time    |    Replacement count. |\n");
	printf("|-----------------------|-----------------------|-----------------------|-----------------------|\n");
	printf("|%23lf|%23lf|%23lf|%23d|\n",
			extract_duration,
			read_time_accumulator,
			(extract_duration - read_time_accumulator),
			replacement_counter);
	printf("|-----------------------|-----------------------|-----------------------|-----------------------|\n");
	
	int fd=0;
	static char result_msg[2048];
	double duration_in_sec;

	AVCU_API_TIME_STAMP file_duration;
	AVCU_API_GetDuration(p_ctxt, &file_duration);
	duration_in_sec = (double)file_duration / 1000.0; /*TBD*/

	double ptime_per_sec = (extract_duration - read_time_accumulator)/duration_in_sec;

	fd = open("/results_file.txt", O_CREAT|O_WRONLY|O_APPEND);
	if(fd < 0)
	{
		printf("failed to open results file\n");
	}
	else
	{
		memset(result_msg, 0, sizeof(result_msg));
		sprintf(result_msg, "%s	 %d	%23lf	%23lf	%23lf\n",
									sample_name,
 								    file_duration,
									extract_duration,
									(double)(extract_duration - read_time_accumulator),
									ptime_per_sec);
		write(fd, result_msg, strlen(result_msg));
		close(fd);
	}
}
#else
void ffextract_print_extraction_summary(AVCU_API_CONTEXT_HANDLE p_ctxt, char *sample_name, double extract_duration, long lst_pts)
{
	printf("|-- EXTRACTION SUMMARY -|\n");
	printf("|-----------------------|\n");
	printf("|      Total time       |\n");
	printf("|-----------------------|\n");
	printf("|%23lf|\n",
			extract_duration);
	printf("|-----------------------|\n");
}
#endif /* ANALYZE_TIMING */
#endif /* ANALYZE_MEMORY_USAGE */


static AVCU_API_TIME_STAMP get_file_duration(AVCU_API_CONTEXT_HANDLE handle)
{
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
	AVCU_API_TIME_STAMP asset_duration = AVCU_API_TIME_STAMP_ILLEGAL;

	DIAG_DECLARE_FUNCTION("get_file_duration");

	stat = AVCU_API_GetDuration(handle, &asset_duration);
	STAT_CHECK_REPORT_ERR(stat, ("Failed to receive file duration stat=%#x", stat));

	return asset_duration;
}

static char *get_enc_type_str(AVCU_API_STREAM_ENCODING_TYPE enc_type)
{
	switch(enc_type)
	{
	case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG1:
		return "V_MPEG1";
	break;

	case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2:
		return "V_MPEG2";
	break;

	case AVCU_API_STREAM_ENCODING_TYPE_V_AVC:
		return "V_AVC";
	break;

	case AVCU_API_STREAM_ENCODING_TYPE_V_VC1:
		return "V_VC1";
	break;

	case AVCU_API_STREAM_ENCODING_TYPE_V_VC1_AP:
		return "V_VC1_AP";
	break;

	case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2:
		return "V_MPEG4P2";
	break;

	case AVCU_API_STREAM_ENCODING_TYPE_A_MP2:
		return "A_MP2";
	break;

	case AVCU_API_STREAM_ENCODING_TYPE_A_MP3:
		return "A_MP3";
	break;
	
	case AVCU_API_STREAM_ENCODING_TYPE_A_AAC:
		return "A_AAC";
	break;

	case AVCU_API_STREAM_ENCODING_TYPE_A_AC3:
		return "A_AC3";
		
	case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V1:
		return "A_WMAV1";
	break;

	case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V2:
		return "A_WMAV2";
	break;

	case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_PRO:
		return "A_WMAPRO";
	break;

	case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_LOSSLESS:
		return "A_WMALOSSLESS";
	break;

	default:
		return "---UKNOWN---";
	}
}
 

#ifdef ENABLE_TEST_DECODING
#include <string.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/poll.h>
#include <errno.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <pthread.h>
#include <sys/select.h>

#include "cdicommon.h"
#include "demuxtpidfilter.h"
#include "demuxelementaryfilter.h"
#include "demuxcommon.h"
#include "videodecoder.h"
#include "audiodecoder.h"
#include "audiooutput.h"
#include "avmixer.h"
#include "avoutlet.h"
#include "clocksync.h"
#include "decoderstreamformat.h"
#include "surface.h"
#include "blender.h"
#include "viewport.h"
#include "demuxclockfilter.h"
#include "remod.h"
#include "spdifformatter.h"
#include "digitaloutput.h"
#include "denc.h"
#include "tuner.h"
#include "lnb.h"
/* #include "xpnd_map.h" */
#include "graphics.h"
#include "blitter.h"
#include "hddac.h"
#include "fpsegmenteddisplay.h"
#include "resetcontrol.h"
#include "rtc.h"
#include "userinput.h"
#include "audiomixer.h"
#include "dvihdmi.h"
/* #include "jh_types.h" */
#include "demuxinput.h"
#include "scart.h"



#define DEV_SCART		"/dev/nds/avoutput0/scart0"
#define DEV_VIEWPORT0	"/dev/nds/viewport0"
#define DEV_VIEWPORT1	"/dev/nds/viewport1"
#define DEV_VIEWPORT2	"/dev/nds/viewport2"
#define DEV_VIEWPORT3	"/dev/nds/viewport3"
#define DEV_V_DECODER	"/dev/nds/videodecoder0"
#define DEV_I_DECODER	"/dev/nds/iframedecoder0"
#define DEV_SURFACE0	"/dev/nds/surface0"
#define DEV_SURFACE1	"/dev/nds/surface1"
#define DEV_SURFACE2	"/dev/nds/surface2"
#define DEV_SURFACE3	"/dev/nds/surface3"
#define DEV_SURFACE4	"/dev/nds/surface4"
#define DEV_SURFACE5	"/dev/nds/surface5"
#define DEV_BLENDER		"/dev/nds/blender0"
#define DEV_BLITTER 		"/dev/nds/blitter"
#define DEV_AV_MIXER	"/dev/nds/avoutput0/avmixer0"
#define DEV_CVBS_CINCH	"/dev/nds/avoutput0/cvbscinch0"
#define DEV_YUV_CINCH	"/dev/nds/avoutput0/yuvcinch0"
#define DEV_USHIDEN		"/dev/nds/avoutput0/ushiden0"
#define DEV_DENC		"/dev/nds/avoutput0/denc0"

#define DEV_HDDAC		"/dev/nds/avoutput0/hddac0"
#define DEV_BLENDER1	"/dev/nds/blender1"

#define DEV_AUDIOOUTPUT	"/dev/nds/avoutput0/audiooutput0"
#define DEV_AUDIOCINCH	"/dev/nds/avoutput0/stereoaudiocinch0"


const int DEFAULT_VIDEO_SCID = 0x78;


#define GFX_WIDTH	720
#define GFX_HEIGHT	480

#define GFX2_WIDTH	720
#define GFX2_HEIGHT 480

#define GFX_BUFFER_SIZE GFX_WIDTH * GFX_HEIGHT * 4
#define GFX2_BUFFER_SIZE	GFX2_WIDTH * GFX2_HEIGHT * 4

#define try_ioctl(fd, cmd, param)			\
	if (ioctl(fd, cmd, param) != 0)		\
	{										\
		int e = errno;						\
		printf("***ERROR - %s error (%d:%s)\n", #cmd, e, strerror(e));	\
		exit(0);return -1;					\
	}


#define try_ioctl_noparam(fd, cmd)			\
	if (ioctl(fd, cmd) != 0)				\
	{										\
		int e = errno;						\
		printf("***ERROR - %s error (%d:%s)\n", #cmd, e, strerror(e));	\
		return -1;							\
	}

#define MAX_EVENTS 32

/*SurfaceConfiguration surface_configuration1 ={PIXEL_FORMAT_CbYCrY, 0, { 720, 576 }}; shai

SurfaceConfiguration surface_configuration0 ={PIXEL_FORMAT_CbYCrY, 0, { 720, 576 }};
SurfaceConfiguration surface_configuration1 ={0x800, 0, { 720, 576 }};
SurfaceConfiguration surface_configuration2 ={0x4000, 0, { 720, 576 }};
SurfaceConfiguration surface_configuration3 ={0x4000, 0, { 720, 576 }};
SurfaceConfiguration surface_configuration4 ={PIXEL_FORMAT_ARGB_8888_PACKED, 0, { 720, 576 }};
SurfaceConfiguration surface_configuration5 ={PIXEL_FORMAT_ARGB_8888_PACKED, 0, { 720, 576 }};
SurfaceConfiguration configCLUT = {PIXEL_FORMAT_CLUT8, PIXEL_FORMAT_ARGB32_PACKED, { 720, 576}};
*/


Dimension HD_blender_dimensions = {1920, 1080};

static int			viewport_3_fd	= -1;
static int			viewport_2_fd	= -1;
static int			viewport_1_fd	= -1;
static int			viewport_0_fd	= -1;

uint8_t zlist[4][4] = 
{
	{ 0xFF, 0x01, 0x02, 0xFF },
	{ 0xFF, 0x01, 0x03, 0x02 },
	{ 0xFF, 0x01, 0x02, 0xFF },
	{ 0xFF, 0x01, 0xFF, 0x02 }
};

static char video_decoder[]		= DEV_V_DECODER;

// Global so it can be changed by user input
#define READ_BUFFER_SIZE	(20480*4)
static char readbuffer[READ_BUFFER_SIZE];

static const char audioMixerName[] = "/dev/nds/audiomixer0";

// make the file ids global so all functions have easy access
int	vd_fd			= 0;
int	scart_fd		= 0;
int	surface_0_fd	= 0;
int	surface_1_fd	= 0;
int	surface_2_fd	= 0;
int	surface_3_fd	= 0;
int	surface_4_fd	= 0;
int	surface_5_fd	= 0;
int	blender_fd		= 0;
int	av_mix_fd		= 0;
int	cvbs_cinch_fd	= 0;
int	yuv_cinch_fd	= 0;
int	ushiden_fd		= 0;
int	denc_fd			= 0;
int blitter_fd		= 0;

int hddac_fd 	= 0;
int blender1_fd		= 0;

int clocksync_fd = 0;

int f_audiocinch_driverFD = 0;
int f_avmixer_driverFD = 0;
int f_audiooutput_driverFD = 0;

static uint32_t g_vpid;

int clocksyncID_v[100];

char *init_hw_dev_list[] = {
	"/dev/nds/videodecoder0",
	"/dev/nds/videodecoder1",
	"/dev/nds/videodecoder2",
	"/dev/nds/iframedecoder0",
	"/dev/nds/iframedecoder1",
	"/dev/nds/audiodecoder0",
	"/dev/nds/audiodecoder1",
	"/dev/nds/audiodecoder2",
	"/dev/nds/pcmplayer0",
	"/dev/nds/pcmplayer1",
	"/dev/nds/audiomixer0",
	"/dev/nds/audiomixer1",
	"/dev/nds/audiopostprocessor0",
	"/dev/nds/clocksync0",
	"/dev/nds/clocksync1",
	"/dev/nds/clocksync2",
	"/dev/nds/masterclock0",
	"/dev/nds/screader0",
	"/dev/nds/screader1",
	"/dev/nds/blender0",
	"/dev/nds/blender1",
	"/dev/nds/blitter",
	"/dev/nds/surface0",
	"/dev/nds/surface1",
	"/dev/nds/surface2",
	"/dev/nds/surface3",
	"/dev/nds/viewport0",
	"/dev/nds/viewport1",
	"/dev/nds/viewport2",
	"/dev/nds/viewport3",
	"/dev/nds/avoutput0/denc0",
	"/dev/nds/avoutput0/denc1",
	"/dev/nds/avoutput1",
	"/dev/nds/avoutput1/denc0",
	"/dev/nds/avoutput2",
	"/dev/nds/avoutput0/audiooutput0",
	"/dev/nds/avoutput0/audiooutput1",
	"/dev/nds/avoutput1",
	"/dev/nds/avoutput1/audiooutput0",
	"/dev/nds/avoutput2",	
	"/dev/nds/avoutput0/avmixer0",
	"/dev/nds/avoutput0/avmixer1",	
	"/dev/nds/avoutput1",
	"/dev/nds/avoutput1/avmixer0",	
	"/dev/nds/avoutput2",
	"/dev/nds/avoutput0/scart0",	
	"/dev/nds/avoutput0/scart1",
	"/dev/nds/avoutput1",	
	"/dev/nds/avoutput1/scart0",
	"/dev/nds/avoutput2",	
	"/dev/nds/avoutput0/remod0",
	"/dev/nds/avoutput1",	
	"/dev/nds/avoutput0/stereoaudiocinch0",
	"/dev/nds/avoutput0/stereoaudiocinch1",	
	"/dev/nds/avoutput1",
	"/dev/nds/avoutput1/stereoaudiocinch0",	
	"/dev/nds/avoutput2",
	"/dev/nds/avoutput0/multichannelaudiocinch0",	
	"/dev/nds/avoutput1",
	"/dev/nds/avoutput0/cvbscinch0",	
	"/dev/nds/avoutput0/cvbscinch1",
	"/dev/nds/avoutput1",	
	"/dev/nds/avoutput1/cvbscinch0",
	"/dev/nds/avoutput2",	
	"/dev/nds/avoutput0/componentcinch0",
	"/dev/nds/avoutput1",	
	"/dev/nds/avoutput0/ushiden0",
	"/dev/nds/avoutput1",	
	"/dev/nds/avoutput0/vbi0",
	"/dev/nds/avoutput0/vbi1",	
	"/dev/nds/avoutput1",
	"/dev/nds/avoutput1/vbi0",	
	"/dev/nds/avoutput2",
	"/dev/nds/nvram0",	
	"/dev/nds/nvram1",
	"/dev/nds/nvram2",	
	"/dev/nds/gpdma0/channel0",
	"/dev/nds/gpdma0/channel1",
	"/dev/nds/gpdma0/channel2",
	"/dev/nds/gpdma0/channel3",
	"/dev/nds/gpdma0/channel4",
	"/dev/nds/gpdma0/channel5",
	"/dev/nds/gpdma0/channel6",
	"/dev/nds/gpdma0/channel7",
	"/dev/nds/gpdma0/channel8",
	"/dev/nds/gpdma1/channel0",
	"/dev/nds/gpdma2",	
	"/dev/nds/contiguousmemory0",
	"/dev/nds/contiguousmemory1",	
	"/dev/nds/userinputfp",
	"/dev/nds/userinputremote0",	
	"/dev/nds/userinputremote1",	
	"/dev/nds/userinputkeyboard0",
	"/dev/nds/switch0",	
	"/dev/nds/fpindicator",
	"/dev/nds/fpsegmenteddisplay0",	
	"/dev/nds/irblaster",	
	"/dev/nds/fptextdisplay0",
	"/dev/nds/fptextdisplay1",	
	"/dev/nds/temperaturesensors",
	"/dev/nds/relays",	
	"/dev/nds/versioninformation",	
	"/dev/nds/resetcontrol",
	"/dev/nds/rtc",	
	"/dev/nds/power",
	"/dev/nds/serial0",	
	"/dev/nds/modem0",	
	"/dev/nds/digitaloutput0/hdmi",
	"/dev/nds/digitaloutput1",	
	"/dev/nds/digitaloutput1/hdmi",
	"/dev/nds/digitaloutput2",	
	"/dev/nds/digitaloutput0/spdifformatter0",	
	"/dev/nds/digitaloutput0/spdifformatter1",
	"/dev/nds/digitaloutput0/spdifformatter2",	
	"/dev/nds/digitaloutput1",
	"/dev/nds/digitaloutput1/spdifformatter0",	
	"/dev/nds/digitaloutput2",	
	"/dev/nds/digitaloutput0/IEEE13940",
	"/dev/nds/digitaloutput1",	
	"/dev/nds/digitaloutput0/toslink0",
	"/dev/nds/digitaloutput0/toslink1",	
	"/dev/nds/digitaloutput1",	
	"/dev/nds/digitaloutput1/toslink0",
	"/dev/nds/digitaloutput2",	
	"/dev/nds/digitaloutput0/spdifcinch0",
	"/dev/nds/digitaloutput0/spdifcinch1",	
	"/dev/nds/digitaloutput1",	
	"/dev/nds/digitaloutput1/spdifcinch0",	
	"/dev/nds/digitaloutput2",	
	"/dev/nds/digitaloutput0/hdmioutlet",	
	"/dev/nds/digitaloutput1",	
	"/dev/nds/digitaloutput1/hdmioutlet",	
	"/dev/nds/digitaloutput2",	
	"/dev/nds/digitaloutput0/hdmi0",	
	"/dev/nds/digitaloutput1",	
	"/dev/nds/avinput0/stereoaudiocinch0",	
	"/dev/nds/avinput1",	
	"/dev/nds/avinput0/cvbscinch0",	
	"/dev/nds/avinput1",	
	"/dev/nds/avinput0/rgbcinch0",	
	"/dev/nds/avinput1",	
	"/dev/nds/avinput0/yuvcinch0",	
	"/dev/nds/avinput1",	
	"/dev/nds/avinput0/ushiden0",	
	"/dev/nds/avinput1",	
	"/dev/nds/avinput0/videoCCIR6560",	
	"/dev/nds/avinput1",	
	"/dev/nds/avinput0/audioI2S0",	
	"/dev/nds/avinput1",	
	"/dev/nds/secondaryscrambling0/control",	
	"/dev/nds/secondaryscrambling1",	
	"/dev/nds/secondaryscrambling1/control",	
	"/dev/nds/secondaryscrambling2",	
	"/dev/nds/secondaryscrambling0/channel0",	
	"/dev/nds/secondaryscrambling0/channel1",	
	"/dev/nds/secondaryscrambling0/channel2",	
	"/dev/nds/secondaryscrambling0/channel3",	
	"/dev/nds/secondaryscrambling0/channel4",	
	"/dev/nds/secondaryscrambling0/channel5",	
	"/dev/nds/secondaryscrambling0/channel6",	
	"/dev/nds/secondaryscrambling0/channel7",	
	"/dev/nds/secondaryscrambling0/channel8",	
	"/dev/nds/secondaryscrambling0/channel9",	
	"/dev/nds/secondaryscrambling0/channel10",	
	"/dev/nds/secondaryscrambling0/channel11",	
	"/dev/nds/secondaryscrambling0/channel12",	
	"/dev/nds/secondaryscrambling0/channel13",	
	"/dev/nds/secondaryscrambling0/channel14",	
	"/dev/nds/secondaryscrambling0/channel15",	
	"/dev/nds/secondaryscrambling1",	
	"/dev/nds/secondaryscrambling1/channel0",	
	"/dev/nds/secondaryscrambling2",	
	"/dev/nds/demux0/ecmcorruptor",	
	"/dev/nds/demux1",	
	"/dev/nds/demux0/icam0/control",	
	"/dev/nds/demux1",	
	"/dev/nds/demux0/icam0/icamemmfilter",	
	"/dev/nds/demux1",	
	"/dev/nds/demux0/icam0/icamecmfilter",	
	"/dev/nds/demux1",	
	"/dev/nds/demux0/icam0/descrambler",	
	"/dev/nds/demux1",	
	"/dev/nds/versioninformation",
	"endlist"};
	
void init_hardware(void)
{
	int i=0;
	int dumb_fd =0 ;

	for(i = 0; i < (sizeof(init_hw_dev_list)/sizeof(char*)); i++)
	{
		printf("opening  .....   %s\n", init_hw_dev_list[i]);
		
		dumb_fd = open(init_hw_dev_list[i], O_WRONLY);
		if(dumb_fd < 0)
		{
			printf("Failure opening .....   %s\n", init_hw_dev_list[i]);
		}
		else
		{
			printf("closing  .....   %s\n", init_hw_dev_list[i]);
			close(dumb_fd);
		}

		if(strcmp(init_hw_dev_list[i], "endlist"))
		{
			printf("end of device list - exiting loop\n\n");
		}

		printf("---> next device\n\n");
	}
}

int init_decoding (int with_pes, int encoded_format) 
{
  VideoDecoderConfigurationEx vidConf;
  DeviceName dev_name;
  char source_name[ NDS_MAX_DEV_LENGTH ];
  SurfaceConfiguration surfaceConf;
  ViewportAttach vpAttach;
  DencAttachment dencAttach;
  DencInputConfiguration input_config;
  Dimension blender_dimensions;
  uint8_t DACsconfigIndex = 0u;
  ViewportWindowsEx VPortWindowsEx;
  uint8_t zlistbuffer[3];
  uint8_t globalAlpha;
  uint32_t scart_videoFormat;

  denc_fd = open(  DEV_DENC, O_WRONLY);
  if (denc_fd < 0 )
  {
	  printf("failure by openning DEV_DENC=%s\n", DEV_DENC);
  }
  else
  {
	  try_ioctl(denc_fd, DENC_GET_BLENDER_CONNECTION_IDS, &dencAttach.blenderId);
	  close(denc_fd);
	  denc_fd = -1;
  }


  vd_fd  = open( DEV_V_DECODER, O_WRONLY);
  if(vd_fd < 0)
  {
  	printf("failure by openning DEV_V_DECODER=%s\n", DEV_V_DECODER);
	exit(1);
  }


  surface_1_fd = open( DEV_SURFACE0, O_RDWR); 
  if(surface_1_fd < 0)
  {
  	printf("failure by openning DEV_SURFACE0=%s\n", DEV_SURFACE0);
	exit(1);
  }


  viewport_2_fd = open(DEV_VIEWPORT0, O_RDWR);
  if (viewport_2_fd < 0 )
  {
	  printf("failure by openning DEV_VIEWPORT0=%s\n", DEV_VIEWPORT0);
  }

  
  blender_fd = open(DEV_BLENDER, O_WRONLY);
  if (blender_fd < 0 )
  {
    printf("failure by openning DEV_BLENDER=%s\n", DEV_BLENDER);
    exit (-1);
  }


  denc_fd = open(  DEV_DENC, O_WRONLY);
  if (denc_fd < 0 )
  {
	  printf("failure by openning DEV_DENC=%s\n", DEV_DENC);
  }

  try_ioctl(denc_fd, DENC_GET_BLENDER_CONNECTION_IDS, &dencAttach.blenderId);


  av_mix_fd = open(DEV_AV_MIXER, O_WRONLY);
  if (av_mix_fd < 0)
  {
	  printf("failure by openning DEV_AV_MIXER=%s\n", DEV_AV_MIXER);
	  return -1;
  }


  scart_fd = open( DEV_SCART, O_WRONLY);
  if(scart_fd < 0)
  {
  	printf("failure by openning DEV_SCART=%s\n", DEV_SCART);
	exit(1);
  }

  
  /* configure decoder */  
  vidConf.streamId = 0;
  vidConf.source = VIDEO_DECODER_INPUT_MEMORY;
  vidConf.encodedFormat = encoded_format;
  if(with_pes)
  	vidConf.streamFormat = STREAM_FORMAT_MPEG_PES; //or ES
  else
  	vidConf.streamFormat = STREAM_FORMAT_MPEG_ES; //or PES
  try_ioctl (vd_fd, VIDEO_DECODER_CONFIGURE_EX, &vidConf );


  /* surface attache decoder */  
  memset (source_name, 0x00, NDS_MAX_DEV_LENGTH);
  dev_name.length = strlen(DEV_V_DECODER) + 1;
  memcpy (source_name, DEV_V_DECODER, strlen (DEV_V_DECODER));
  dev_name.name = source_name;
  try_ioctl (surface_1_fd, SURFACE_ATTACH_DECODER,&dev_name );


  /* surface configure */
  surfaceConf.pixelFormat = PIXEL_FORMAT_YUV420_MB;
  surfaceConf.dimension.width = 0;
  surfaceConf.dimension.height = 0;
  try_ioctl (surface_1_fd, SURFACE_CONFIGURE, &surfaceConf );


  /* viewport attache surface */
  vpAttach.surfaceId = 0;
  vpAttach.flipFlag = VIEWPORT_FLIP_NONE;
  try_ioctl( viewport_2_fd, VIEWPORT_ATTACH_SURFACE, &vpAttach); 


  /* denc attache blender */
  dencAttach.inputIndex = 0;
  dencAttach.blenderId = 0;
  try_ioctl(denc_fd, DENC_ATTACH_BLENDER, &dencAttach);


  /* denc configure input */
  input_config.inputIndex 		= 0;
  input_config.videoFormat      = DENC_VIDEO_FORMAT_SD;
  input_config.cvbsStandard     = DENC_STANDARD_PAL_BDGHI; //DENC_STANDARD_NONE ;//DENC_STANDARD_PAL_BDGHI ;//DENC_VT_720x480_P_60; //DENC_STANDARD_PAL_N;
  input_config.videoTiming      = DENC_VT_720x576_I_50; //DENC_VT_720x576_I_50;//DENC_VT_720x480_I_60;
  try_ioctl(denc_fd, DENC_CONFIGURE_INPUT, &input_config);


  /* set canvas demenstions */
  blender_dimensions.width = 720;
  blender_dimensions.height = 576;
  try_ioctl (blender_fd, BLENDER_SET_CANVAS_DIMENSIONS, &blender_dimensions);


  /* set dacs configuration */
  DACsconfigIndex = 0u;
  try_ioctl(denc_fd, DENC_SET_DACS_CONFIGURATION, &DACsconfigIndex);


  /* start video decoder */
  try_ioctl_noparam(vd_fd, VIDEO_DECODER_START);


  VPortWindowsEx.id = (VIEWPORT_WINDOW_ID_INPUT + VIEWPORT_WINDOW_ID_OUTPUT);
  VPortWindowsEx.input.type = VIEWPORT_WINDOW_COORDINATE_TYPE_SCALAR;
  VPortWindowsEx.input.position.x = 0;
  VPortWindowsEx.input.position.y = 0;
  VPortWindowsEx.input.dimension.width = 32768u;
  VPortWindowsEx.input.dimension.height = 32768u;
  VPortWindowsEx.output.type = VIEWPORT_WINDOW_COORDINATE_TYPE_PIXEL;
  VPortWindowsEx.output.position.x = 0;
  VPortWindowsEx.output.position.y = 0;
  VPortWindowsEx.output.dimension.width = 720;
  VPortWindowsEx.output.dimension.height = 576;
  try_ioctl (viewport_2_fd, VIEWPORT_SET_WINDOWS_EX, &VPortWindowsEx );

  
  globalAlpha = 255u;
  try_ioctl (viewport_2_fd, VIEWPORT_SET_GLOBAL_ALPHA, &globalAlpha);

  
  zlistbuffer[0] = 0; //video /iframe viewport
  zlistbuffer[1] = 0xFF; //graphics viewport;
  zlistbuffer[2] = 0xFF; //graphics viewport; 
  try_ioctl (blender_fd, BLENDER_SET_ZLIST_EX, zlistbuffer);

  
  scart_videoFormat = SCART_VIDEO_FORMAT_CVBS;
  try_ioctl (scart_fd, SCART_CONFIGURE, &scart_videoFormat);

  return 0;
}

int push_data(int is_video, unsigned char *buf, unsigned int buf_size)
{
	int length = 0;
	static int injected_sum=0;
	unsigned int count = 0;
	static unsigned int bytes_processed = 0;
	
	while(buf_size && (g_decoder_inialized != 0))
	{
		if(is_video)
		{
			length = write(vd_fd, &buf[count], buf_size);
		}
		else
		{
			/*ignore audio !!!*/
			break;
		}
		
		/* printf ("injected  %d bytes \n" , length); */
		if(length <= 0)
		{
			printf("write %d, %d\n", length, buf_size);
			break;
		}
		
		count += length;				
		buf_size -= length;
		injected_sum += length;
		bytes_processed += length;
	}

	if(bytes_processed > (40960*4))
	{
		int sleep_n = 10;
		printf("bytes_processed %d, sleep %d\n",bytes_processed, sleep_n);
		usleep(sleep_n);
		bytes_processed = 0;
	}

	/* printf ("injected_sum=%d\n", injected_sum); */

	return count;
}

int de_init_decoding()
{
	printf("***INFO - Stop Video Decoder\n");
	try_ioctl_noparam(vd_fd, VIDEO_DECODER_STOP);
		

	printf("***INFO - Close Blender...\n");
	if (blender1_fd)
	{
		close(blender1_fd);
		blender1_fd = 0;
	}
	if (blender_fd)
	{
		close(blender_fd);
		blender_fd = 0;
	}
	
	printf("***INFO - Close Biltter...\n");
	if (blitter_fd)
	{
		close(blitter_fd);
		blitter_fd = 0;
	}

	printf("***INFO - Close Surface 3...\n");
	if (surface_3_fd)
	{
		close(surface_3_fd);
		surface_3_fd = 0;
	}
	
	printf("***INFO - Close Surface 2...\n");
	if (surface_2_fd)
	{
		close(surface_2_fd);
		surface_2_fd = 0;
	}
	
	printf("***INFO - Close Surface 1...\n");
	if (surface_1_fd)
	{
		close(surface_1_fd);
		surface_1_fd = 0;
	}

	printf("***INFO - Close Surface 0...\n");
	if (surface_0_fd)
	{
		close(surface_0_fd);
		surface_0_fd = 0;
	}

	printf("***INFO - Close clock-sync...\n");
	if (clocksync_fd)
	{
		close(clocksync_fd);
		clocksync_fd = 0;
	}

	printf("***INFO - Close Video Decoder...\n");
	if (vd_fd)
	{
		close(vd_fd);
		vd_fd = 0;
	}

	printf("***INFO - Close AV Mixer\n");
	if (av_mix_fd)
	{
		close(av_mix_fd);
		av_mix_fd = 0;
	}

	if (cvbs_cinch_fd)
	{
		printf("***INFO - Close CVBS\n");
		close(cvbs_cinch_fd);
		cvbs_cinch_fd = 0;
	}

	if (ushiden_fd)
	{
		printf("***INFO - Close ushiden\n");
		close(ushiden_fd);
		ushiden_fd = 0;
	}
	
	if (hddac_fd)
	{
		close(hddac_fd);	
		hddac_fd = 0;
	}
	
	printf("***INFO - Close Denc\n");
	if (denc_fd)
	{
		close(denc_fd);
		denc_fd = 0;
	}

	if(scart_fd)
	{
		close(scart_fd);
		scart_fd = 0;
	}
	return 0;
}


static uint32_t get_encoding_format(AVCU_API_STREAM_ENCODING_TYPE encType)
{
	uint32_t encoded_format = (uint32_t)-1;
	
	switch(encType)
	{
		case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG1	:
			encoded_format = VIDEO_DECODER_ENCODED_FORMAT_MPEG1;
			printf("VIDEO_DECODER_ENCODED_FORMAT_MPEG1 detected\n");
		break;
		
		case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2	:
			encoded_format = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
			printf("AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2 detected\n");
		break;
		
		case AVCU_API_STREAM_ENCODING_TYPE_V_AVC	:
			encoded_format = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC;
			printf("AVCU_API_STREAM_ENCODING_TYPE_V_AVC detected\n");
		break;
		
		case AVCU_API_STREAM_ENCODING_TYPE_V_VC1	:
			encoded_format = VIDEO_DECODER_ENCODED_FORMAT_VC1;
			printf("AVCU_API_STREAM_ENCODING_TYPE_V_VC1 detected\n");
		break;

		case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2:
			encoded_format = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_P2;
			printf("AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2 detected\n");
		break;
		
		default :
			printf("invalid encoding type %d\n", VEncType);
		break;
	}

	return encoded_format;
}


#endif /* ENABLE_TEST_DECODING */

