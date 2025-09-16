#include "ms.h"
#include "ms_test.h"
#include "helpers.h"
#include "CUnit.h"

#include <unistd.h>

/*****************************************************************************\
\Prototypes
\*****************************************************************************/

void ms_record(void);
void ms_record_mpeg2_clear_explicit(void);

void ms_record_mpeg2_clear_2_minutes(void);
void ms_record_mpeg2_scrambled_2_minutes(void);
void ms_record_mpeg4_clear_2_minutes(void);
void ms_record_mpeg4_scramlbed_2_minutes(void);
void ms_record_mpeg2_scrambled_audio_only_2_minutes(void);
void ms_record_mpeg2_scrambled_append_same_polarity_2_minutes(void);
void ms_record_mpeg4_scrambled_append_same_polarity_2_minutes(void);
void ms_record_mpeg4_clear_append_2_minutes(void);
void ms_record_mpeg2_scrambled_audio_only_append_same_polarity_2_minutes(void);

void ms_record_2_sr_30_seconds(void);
void ms_record_2_sr_HD_30_seconds(void);


#if TBD
/** 
 * @brief Dummy test to check recording works on Dek-Tek mpeg2 clear stream with pids 0x907 and 0x908
 * Cam be used to check the environment is working
 */
void ms_record_mpeg2_clear_explicit()
{
    MS_TEST_STATUS stat = 0;
    MS_TEST_PID pids[3] = /*xlPidList=*/{
    /*xlPidList0=*/{/*pidType=*/MS_TEST_PID_TYPE_VIDEO, /*pid=*/0x907, /*ecmPid=*/0} ,
    /*xlPidList1=*/{/*pidType=*/MS_TEST_PID_TYPE_AUDIO, /*pid=*/0x908, /* ecmPid= */0} ,
    /*xlPidList2=*/{/*pidType=*/MS_TEST_PID_TYPE_PCR, /* pid= */0x907, /* ecmPid= */0} };
    MS_TEST_STREAM_CONFIG stream_config = /* stream_config= */
	{/* videoCoding= */MS_TEST_ENCODING_MPEG2_SD,
	 /* audioCoding= */MS_TEST_ENCODING_MPEG2_SD,
	 /* transport= */MS_TEST_TRANSPORT_MPEG2,
	 /* tuningConfig= */   {/* frequency= */1000000,
				/* polarity= */MS_TEST_POLARITY_VERTICAL,
				/* FEC= */MS_TEST_FEC_2_3,
				/* symbol_rate= */2750000}};

    stat = MS_TEST_RecordOpenExplicit(
	0 , /* tuner*/
	1 , /* demux */
	(unsigned char*)"A:\\R5\\STREAM.STR",
	2, /* connection*/
	3, /* num pids */
	pids,
	stream_config,
	/* isScrambled= */0,
	/* isAppend= */0);

    MS_CUNIT_ASSERT(stat == 0,
		    "ms_record_mpeg2_clear_explicit",
		    "Open record explicit failed");

    stat = MS_TEST_RecordRun(2);
    MS_CUNIT_ASSERT(stat == 0,
		    "ms_record_mpeg2_clear_explicit",
		    "Run record explicit failed");

    usleep(10*1000*1000);

    stat = MS_TEST_RecordStop(2);
    MS_CUNIT_ASSERT(stat == 0,
		    "ms_record_mpeg2_clear_explicit",
		    "Stop record explicit failed");

    stat = MS_TEST_RecordClose(2);
    MS_CUNIT_ASSERT(stat == 0,
		    "ms_record_mpeg2_clear_explicit",
		    "Close record explicit failed");
}

#endif /* TBD */


/*****************************************************************************\
\Tests
\*****************************************************************************/


void ms_record_mpeg2_clear_2_minutes(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, "mp2c_2\\str.str", 60*2, XFALSE);
}

void ms_record_mpeg2_scrambled_2_minutes(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, "mp2s_2\\str.str", 60*2, XFALSE);
}

void ms_record_mpeg4_clear_2_minutes(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG4_CLEAR, "mp4c_2\\str.str", 60*2, XFALSE);
}

void ms_record_mpeg4_scramlbed_2_minutes(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED, "mp4s_2\\str.str", 60*2, XFALSE);
}

void ms_record_mpeg2_scrambled_audio_only_2_minutes(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_AUDIO_ONLY_SCRAMBLED, "mp2sa_2\\str.str", 60*2, XFALSE);
}

void ms_record_mpeg2_scrambled_append_same_polarity_2_minutes(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, "mp2s_2as\\str.str", 60, XFALSE);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, "mp2s_2as\\str.str", 60, XTRUE);
}

void ms_record_mpeg4_scrambled_append_same_polarity_2_minutes(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, "mp4s_2as\\str.str", 60, XFALSE);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, "mp4s_2as\\str.str", 60, XTRUE);
}

void ms_record_mpeg4_clear_append_2_minutes(void)
{
    ms_force_no_drm();
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG4_CLEAR, "mp4ca_2\\str.str", 60, XFALSE);
    sleep(30);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG4_CLEAR, "mp4ca_2\\str.str", 60, XTRUE);
}


void ms_record_mpeg2_scrambled_audio_only_append_same_polarity_2_minutes(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_AUDIO_ONLY_SCRAMBLED, "mp2sa2as\\str.str", 60, XFALSE);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_AUDIO_ONLY_SCRAMBLED, "mp2sa2as\\str.str", 60, XTRUE);
}

void ms_record_2_sr_30_seconds(void)
{
    MS_TEST_SESSION rec1_session;
    MS_TEST_SESSION rec2_session;
    MS_TEST_STATUS stat;

    stat = ms_record_begin(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, "rb1\\str.str", XFALSE /* is_append */, &rec1_session);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_record_2_sr_HD_30_seconds",
		    "ms_record_begin failed on first recording");

    stat = ms_record_begin(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, "rb2\\str.str", XFALSE /* is_append */, &rec2_session);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_record_2_sr_HD_30_seconds",
		    "ms_record_begin failed on second recording");


    sleep(30);

    stat = ms_record_end(rec1_session);	
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_record_2_sr_HD_30_seconds",
		    "ms_record_end failed on first recording");
    stat = ms_record_end(rec2_session);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_record_2_sr_HD_30_seconds",
		    "ms_record_end failed on second recording");

}

void ms_record_2_sr_HD_30_seconds(void)
{
    MS_TEST_SESSION rec1_session;
    MS_TEST_SESSION rec2_session;
    MS_TEST_STATUS stat;

    stat = ms_record_begin(MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED, "rb1\\str.str", XFALSE /* is_append */, &rec1_session);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_record_2_sr_HD_30_seconds",
		    "ms_record_begin failed on first recording");

    stat = ms_record_begin(MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED, "rb2\\str.str", XFALSE /* is_append */, &rec2_session);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_record_2_sr_HD_30_seconds",
		    "ms_record_begin failed on second recording");


    sleep(30);

    stat = ms_record_end(rec1_session);	
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_record_2_sr_HD_30_seconds",
		    "ms_record_end failed on first recording");
    stat = ms_record_end(rec2_session);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_record_2_sr_HD_30_seconds",
		    "ms_record_end failed on second recording");
}
