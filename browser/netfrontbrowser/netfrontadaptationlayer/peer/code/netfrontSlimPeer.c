#include <stdio.h>
#include <stdarg.h>
#include<string.h>
#include <time.h>
#include "type.h"
#include "device.h"


#include "type.h"
/* Middleware specific includes */
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"


#include "apiinit.h"
#include "apirtc.h"
#include "apiscrmn.h"

#include "apigfx.h"
#include "api_cmm.h"

#include "apiofs.h"

#include "api_eve.h"

#include "api_dvci.h"
#include "apidbm.h"
#include "api_ieng.h"

#include "apiusrio.h"
#include "api_ffs.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"
#include "netappdef.h"
#include "netfrontmemory.h"

#include "netfrontdebug.h"
#include "nffile.h"

#ifdef STB_PATCHES_ALLOW_CORS_REQUESTS
#include <slim/peer_securitypolicy.h>
#endif /* STB_PATCHES_ALLOW_CORS_REQUESTS */

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_SLIMPEER_DBG(params)
#else
    #define NF_DBG(params)
#endif

#define MJD_01JAN1970            (40587)
#define TICKS_PER_SEC            (100)
#define END_OF_DAY               (86400)

#ifdef STB_PATCHES_ALLOW_CORS_REQUESTS
typedef struct {
    const char *source_url;
    const char *target_url;
    BOOLEAN allow_request;
} NF_CORS_URL_LIST;

/* Wild card(*) character is used to match ANY chars and chars after (*) will be ignored
   Note: Denied urls should come before wild card with same domain */
static NF_CORS_URL_LIST cors_url_list[] = {
    {"http*", "http://127.0.0.1*", TRUE},
    {"http*", "http://localhost*", TRUE}
};
#endif /* STB_PATCHES_ALLOW_CORS_REQUESTS */

/******************************************************************************
 *
 *
 *  slimSystemInitializePeer()
 *
 *
 *    This function initializes the whole SLIM Peer. \N
 *    This function should be called before using SLIM Peer when initializing the Browser Application.\N
 *    This function initializes the system time settings, etc. depending on the target system.
 *
 *    brief    Initializes system
 *
 *
 *   return    Nothing
 *
 *
 ******************************************************************************/
void slimSystemInitializePeer(void)
{

}


/******************************************************************************
 *
 *  slimFileOpenPeer()
 *
 *    This function opens the file specified for in_fname and returns its
 *    file descriptor.A file descriptor should be an arbitrary value in
 *    which type conversion is possible.
 *
 * \brief    Open Files
 *
 * \param[in]    in_fname
 *                    Path to file name to open (C string)
 * \param[in]   in_flag
 *                    Specify OR of access mode and open mode
 *					  Access mode must be specified
 * \return    slim_int
 *
 * \retval   >0
 *             file descriptor
 * \retval   -1
 *             Failed
 *
 ******************************************************************************/
slim_int slimFileOpenPeer(slim_char *in_fname, slim_int in_flag)
{
    slim_int ret_val = SLIM_E_GENERIC;
    NF_ENTRY_DBG(("slimFileOpenPeer"));
    ret_val = NFFILE_Open(in_fname, in_flag, NULL, NULL);
    if (ret_val == FILE_OPEN_ERROR_NOT_FOUND)
    {
        ret_val = FILE_OPEN_ERROR;
    }
    NF_DBG(("slimFileOpenPeer: return value - [%d]", ret_val));
    NF_EXIT_DBG(("slimFileOpenPeer"));
    return ret_val;
}


/******************************************************************************
 *
 *  slimFileReadPeer()
 *
 *    This function reads the data of \e in_len bytes from the current
 *    reading position of \e in_desc and outputs it to \e out_buf.
 *    It moves the reading position, for the number of bytes
 *    actually read, regardless of File Open mode.
 *
 * \brief    Reads file
 *
 * \param[in]    in_desc
 *                    File descriptor
 * \param[out]   out_buf
 *                    Pointer to output place
 * \param[in]    in_len
 *                    Number of bytes to output
 *
 * \return    slim_int
 *
 * \retval   >0
 *             Succeeded (number of bytes actually read)
 * \retval   0
 *             Reached end of file
 * \retval   -1
 *             Failed
 *
 ******************************************************************************/
slim_int slimFileReadPeer(slim_int in_desc, void *out_buf, slim_int in_len)
{
    slim_int ret_val = SLIM_E_GENERIC;
    NF_ENTRY_DBG(("slimFileReadPeer"));
    ret_val = NFFILE_Read(in_desc, out_buf, in_len);
    NF_DBG(("slimFileReadPeer: return value - [%d]", ret_val));
    NF_EXIT_DBG(("slimFileReadPeer"));
    return ret_val;
}


/******************************************************************************
 *
 *  slimFileWritePeer()
 *
 *    This function writes the data of \e in_len bytes from \e in_buf at the current
 *    writing position of \e in_desc.
 *    It moves the writing position, for the number of bytes actually written,
 *    after the process regardless of File Open mode.
 *
 * \brief    Writes to file
 *
 * \param[in]   in_desc
 *                    File descriptor
 * \param[in]   in_buf
 *                    Pointer to buffer to read
 * \param[in]   in_len
 *                    Number of input bytes
 *
 * \return    slim_int
 *
 * \retval   >=0
 *             Succeeded (number of bytes actually written).
 * \retval   -1
 *             Failed
 *
 ******************************************************************************/
slim_int slimFileWritePeer(slim_int in_desc, void *in_buf, slim_int in_len)
{
    slim_int ret_val = SLIM_E_GENERIC;
    NF_ENTRY_DBG(("slimFileWritePeer"));
    ret_val = NFFILE_Write(in_desc, in_buf, in_len);
    NF_DBG(("slimFileWritePeer: return value - [%d]", ret_val));
    NF_EXIT_DBG(("slimFileWritePeer"));
    return ret_val;
}

/******************************************************************************
 *
 *  slimFileClosePeer()
 *
 *    This function closes the file specified for \e in_desc.
 *
 * \brief    Closes file
 *
 * \param[in]   in_desc
 *                    File descriptor
 *
 * \return    Nothing
 *
 ******************************************************************************/
void slimFileClosePeer(slim_int in_desc)
{
    NF_ENTRY_DBG(("slimFileClosePeer"));
    NFFILE_Close(in_desc);
    NF_EXIT_DBG(("slimFileClosePeer"));
}

/******************************************************************************\
 *  slimFileSeekPeer()
 *    This function moves the file pointer of \e in_desc from the position specified by \e in_origin for \e in_offset bytes.
 *    If \e in_offset is a positive number, it will move the file pointer in the direction of the end of the file. If it is
 *    negative number, it will move the file pointer in the direction of the beginning of the file.
 *    If it is directed to move to a position beyond the end of the file or ahead of the beginning of the file, it
 *    returns an error code without changing the pointer's current position.
 *
 * \brief    Moves file pointer
 *
 * \param[in]   in_desc
 *                    File descriptor
 * \param[in]   in_offset
 *                    Amount of movement (bytes)
 * \param[in]   in_origin
 *                    Position of starting movement
 *                    - SLIM_SEEK_SET Beginning of file (0)
 *                    - SLIM_SEEK_CUR Current position of file pointer (1)
 *                    - SLIM_SEEK_END End of file (2)
 *
 * \return    slim_int
 *
 * \retval   >=0
 *             Offset from beginning of file to position of file pointer after movement (bytes)
 * \retval   <0
 *             Error occurrence (error code can be defined arbitrarily)
 *****************************************************************************/
slim_int slimFileSeekPeer(slim_int in_desc, slim_int in_offset, slim_int in_origin)
{
    slim_int ret_val = SLIM_E_GENERIC;
    NF_ENTRY_DBG(("slimFileSeekPeer"));
    ret_val = NFFILE_Seek(in_desc, in_offset, in_origin);
    NF_DBG(("slimFileSeekPeer: return value - [%d]", ret_val));
    NF_EXIT_DBG(("slimFileSeekPeer"));
    return ret_val;
}


/******************************************************************************
 *  slimFileDeletePeer()
 *
 *    This function deletes the file specified for \e in_fname.
 *    If it cannot delete because the specified file does not exist, etc., it returns -1.
 *
 * \brief    Deletes file
 *
 * \param[in]   in_fname
 *                    Path of file name to delete (C string)
 *
 * \return    slim_int
 *
 * \retval   SLIM_E_OK
 *             Succeeded
 * \retval   -1
 *             Failed
 *
 ******************************************************************************/
slim_int slimFileDeletePeer(slim_char *in_fname)
{
    slim_int ret_val = SLIM_E_GENERIC;
    NF_ENTRY_DBG(("slimFileDeletePeer"));
    ret_val = NFFILE_Delete(in_fname);
    NF_DBG(("slimFileDeletePeer: return value - [%d]", ret_val));
    NF_EXIT_DBG(("slimFileDeletePeer"));
    return ret_val;
}

/******************************************************************************
 *
 *  slimGetCurrentDatePeer()
 *
 *    This function returns the current date and time. \n
 *    The date and time returned by this function should be the local standard date, and the time and year
 *    should be in years AD. \n
 *    It returns \ref SLIM_E_GENERIC if system time setting is not done.
 *
 * \brief    Gets current date and time
 *
 * \param[out]   out_year
 *                    Year
 * \param[out]   out_mon
 *                    Month (0-11)
 * \param[out]   out_mday
 *                    Day (Days in a month, 1-31)
 * \param[out]   out_hour
 *                    Hour
 * \param[out]   out_min
 *                    Minute
 * \param[out]   out_sec
 *                    Second
 * \param[out]   out_msec
 *                    Millisecond
 *
 * \return    slim_int
 *
 * \retval   SLIM_E_OK
 *             System time setting is done on systems with real time clock
 * \retval   SLIM_E_GENERIC
 *             System other than real time clock \n
 *             System time has not been set
 *
 ******************************************************************************/
slim_int slimGetCurrentDatePeer(slim_int *out_year,
                       slim_int *out_mon,
                       slim_int *out_mday,
                       slim_int *out_hour,
                       slim_int *out_min,
                       slim_int *out_sec,
                       slim_int *out_msec)
{
    NDS_TIME    nds_time        = {0};
    struct tm   ansi_time       = {0};
    STATUS      status          = ERROR;
    ULONG       current_time    = 0;
    slim_int    ret             = SLIM_E_GENERIC;
    USHORT      cur_date        = 0;

    NF_ENTRY_DBG(("slimGetCurrentDatePeer"));

    if((slim_nil != out_year) && (slim_nil != out_mon) && (slim_nil != out_mday) &&
       (slim_nil != out_hour) && (slim_nil != out_min) && (slim_nil != out_sec) &&
       (slim_nil != out_msec))
    {
        status = APIGetLocalNdsCurrentTimeInMs(&cur_date, &current_time);

        NF_DBG(("slimGetCurrentDatePeer: APIGetLocalNdsCurrentTimeInMs: status %d", status));

        if(status == OK)
        {
        	*out_msec     = (current_time % 1000);
			current_time /= 1000;

			nds_time.mjd += (USHORT)(cur_date);
        }
        else
        {
            /* APIGetLocalNdsCurrentTimeInMs returns ERROR if the RF is disconnected
            So the default date 1-1-1970 and the time since the boot up needs to
            be sent to the application */

            APIGetOSTime(&current_time);

            *out_msec = (current_time % TICKS_PER_SEC) * 10;

            current_time /= TICKS_PER_SEC;
            nds_time.mjd  = MJD_01JAN1970;
		}

		nds_time.mutc = (ULONG)(current_time);

		/* If current_time exceeds total seconds in 1 day, add the seconds to day */
        if(current_time >= END_OF_DAY)
        {
            nds_time.mjd += current_time/END_OF_DAY;
            nds_time.mutc = current_time % END_OF_DAY;
        }

        status = APIConvertNdsTimeToAnsiTime(&nds_time, &ansi_time);

        NF_DBG(("slimGetCurrentDatePeer: APIConvertNdsTimeToAnsiTime: status %d",status));

        if(status == OK)
        {
            *out_year = ansi_time.tm_year + 1900;
            *out_mon  = ansi_time.tm_mon;
            *out_mday = ansi_time.tm_mday;
            *out_hour = ansi_time.tm_hour;
            *out_min  = ansi_time.tm_min;
            *out_sec  = ansi_time.tm_sec;

            ret = SLIM_E_OK;
        }
#ifdef NF_VERSION_MAJOR_THREE /* NF_VERSION_MAJOR_THREE */
        /* Temporary fix for CQ ULive01500494, actual fix will be provided from ACCESS */
        *out_msec = 0;
#endif /* NF_VERSION_MAJOR_THREE */
        NF_DBG(("slimGetCurrentDatePeer: APIConvertNdsTimeToAnsiTime: out_year: %d, out_mon: %d, out_mday: %d, out_hour: %d, out_min: %d, out_sec: %d\n",
        *out_year, *out_mon, *out_mday, *out_hour, *out_min, *out_sec));

        NF_DBG(("slimGetCurrentDatePeer: return value - [%d]", ret));
    }

    NF_EXIT_DBG(("slimGetCurrentDatePeer"));

    return ret;
}


/******************************************************************************
 *  slimGetTZOffsetPeer()
 *
 *    In the case of systems with a real time clock, this function returns the clockwise offset of UTC
 *    (Coordinated Universal Time) and local time. The daylight saving time should be applied to the local
 *    time. If the daylight saving time is utilized, this function returns the offset value of UTC and the daylight
 *    saving time of the local time.
 *    In the case of systems with other than a real time clock, it returns 0.
 *    \note UTC = Local time + slimGetTZOffsetPeer()
 *
 * \brief    Gets offset time
 *
 *
 * \return    Offset between UTC and local time (daylight saving time is applied) (minutes)
 *            for systems with real time clock
 * \retval   0
 *             for systems without real time clock
 *
 *****************************************************************************/
slim_int slimGetTZOffsetPeer(void)
{
#define SECONDS_IN_A_MINUTE (60)

	slim_int offset = 0;
	LONG seconds = 0;
	NF_ENTRY_DBG(("slimGetTZOffsetPeer"));

	APIGetLocalTimeOffsetSeconds(&seconds);

	/* UTC = Local time + slimGetTZOffsetPeer() */
	seconds = seconds * (-1);
	offset = (slim_int)(seconds/SECONDS_IN_A_MINUTE);

	NF_DBG(("slimGetTZOffsetPeer offset = %d",offset));

	NF_EXIT_DBG(("slimGetTZOffsetPeer"));
	NF_DBG(("slimGetTZOffsetPeer: return value - [%d]", offset));
	return offset;
}

/******************************************************************************
 *  slimSystemFinalizePeer()
 *
 *    This function finalizes the whole SLIM Peer.\N
 *    This function is called when finalizing the Browser Application.
 *
 * \brief    Finalizes system
 *
 *
 * \return    Nothing
 *
 ******************************************************************************/
void slimSystemFinalizePeer(void)
{

}


/******************************************************************************
 *  slimGetTickCountPeer()
 *
 *    This function returns the time elapsed from some moment such as system start in milliseconds.\N
 *    This function is used to check the elapsed time from some point to another point.\N
 *    To check the elapsed time from point A to point B, for example, call this function at the points A and B,
 *    and do subtraction with the values returned by this function (B - A).
 *    Time returned by this function becomes a negative value if it exceeds \ref SLIM_INT_MAX, but the
 *    negative value can be returned as is.
 *
 * \brief    Gets Tick (elapsed time)
 *
 *
 * \return    Time elapsed from some moment (ms)
 *
 *****************************************************************************/
slim_int slimGetTickCountPeer(void)
{
    slim_int delay=0;
    ULONG ticks;

    NF_ENTRY_DBG(("slimGetTickCountPeer"));
    APIGetOSTime(&ticks);
    delay = (slim_int)ticks * 10;

    if (delay > SLIM_INT_MAX)
    {
        return (SLIM_INT_MAX - delay);
    }
    NF_DBG(("slimGetTickCountPeer: return value - [%d]", delay));
    NF_EXIT_DBG(("slimGetTickCountPeer"));
    return delay;
}



#ifdef SLIM_CONFIG_USE_IS_YIELDING_PEER
SLIM_API slim_bool slimIsYieldingPeer(void)
{
    return 0;
}
#endif /* SLIM_CONFIG_USE_IS_YIELDING_PEER */

#ifdef STB_PATCHES_ALLOW_CORS_REQUESTS
slim_bool slimCheckCrossOriginRequestPeer(slim_char *in_source_url, slim_char *in_target_url)
{
    slim_bool allow_request = slim_false;
#ifdef NF_ALLOW_PRE_DEFINED_CORS_REQUESTS
    const char *ptr_position = NULL;
    const char *src_url = NULL;
    const char *tgt_url = NULL;
    slim_int str_size = 0 ;
    slim_bool match_ref_url = slim_false;
    slim_bool match_src_url = slim_false;
    BOOLEAN is_allowed = FALSE;
    UBYTE count = 0;
    UBYTE cors_url_list_size = 0;
#endif /* NF_ALLOW_PRE_DEFINED_CORS_REQUESTS */

    NF_ENTRY_DBG(("slimCheckCrossOriginRequestPeer"));

#ifdef NF_ALLOW_PRE_DEFINED_CORS_REQUESTS
    NF_PARAM_DBG(("slimCheckCrossOriginRequestPeer: in_source_url[%s], in_target_url[%s]",
                   in_source_url, in_target_url));
    cors_url_list_size = sizeof(cors_url_list) / sizeof(NF_CORS_URL_LIST );

    for (count = 0; count < cors_url_list_size; ++count)
    {
        src_url = cors_url_list[count].source_url;
        tgt_url = cors_url_list[count].target_url;
        is_allowed = cors_url_list[count].allow_request;

        NF_DBG(("slimCheckCrossOriginRequestPeer: pre-defined cors rule[%d]: src_url=%s tgt_url=%s is_allowed=%d",
                                    count, src_url, tgt_url, is_allowed));

        if (NULL == src_url || NULL == tgt_url)
        {
            continue;
        }

        if ((ptr_position = strchr(src_url, '*')))
        {
            /* source url has wild card(*), calculate length of chars before wild card */
            str_size = (const char*)ptr_position - (const char*)src_url;
            match_src_url = slim_strncmp(in_source_url, (slim_char *) src_url, str_size) == 0? slim_true: slim_false;
        }
        else
        {
            match_src_url = slim_strcmp(in_source_url, (slim_char *) src_url) == 0? slim_true: slim_false;
        }

        if ((ptr_position = strchr(tgt_url, '*')))
        {
            /* target url has wild card(*), calculate length of chars before wild card */
            str_size =(const char*)ptr_position - (const char*)tgt_url;
            match_ref_url = slim_strncmp(in_target_url, (slim_char *) tgt_url, str_size) == 0? slim_true: slim_false;
        }
        else
        {
            match_ref_url = slim_strcmp(in_target_url, (slim_char *) tgt_url) == 0? slim_true: slim_false;
        }

        if (match_src_url == slim_true && match_ref_url == slim_true)
        {
            /* found matching item, return allowance value */
            allow_request = (is_allowed == TRUE)? slim_true: slim_false;
            NF_DBG(("slimCheckCrossOriginRequestPeer: cors rule[%d] matched, is_allowed=%d", count, allow_request));
            break;
        }
        else
        {
            NF_DBG(("slimCheckCrossOriginRequestPeer: cors rule[%d] not matched",count));
        }
    }
#endif /* NF_ALLOW_PRE_DEFINED_CORS_REQUESTS */

    NF_DBG(("slimCheckCrossOriginRequestPeer: return value [%d]", allow_request));
    NF_EXIT_DBG(("slimCheckCrossOriginRequestPeer"));

    return allow_request;
}
#endif /* STB_PATCHES_ALLOW_CORS_REQUESTS */

