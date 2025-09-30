#include "cloud_sync_mock_internal.h"

#include "apihdtv.h"
#include "apidlddg.h"

#include "ucos.h"
#include "vws_test_util.h"

typedef ULONG TIME_STAMP;
#define END_OF_DAY              (86400)

static STATUS f_APIGetUtcNdsCurrentTime_status = OK;
static STATUS f_APINdsTimeToAnsiTimeType_status = OK;

 /*******************************************************************************
 * ConvertTimeStampToNdsTime
 *
 * This function converts a 32-bit TIME_STAMP value to an NDS_TIME structure.
 * Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
 * SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 *
 * Inputs:        time_stamp     a 32-bit TIME_STAMP
 *                p_ndsTime      points to an NDS_TIME structure in which
 *                               the converted time is returned
 * Returns:       none
 * Side effects:  none
 ******************************************************************************/
void ConvertTimeStampToNdsTime(const TIME_STAMP time_stamp, NDS_TIME *p_ndsTime)
{
  p_ndsTime->mjd = (USHORT)(time_stamp / SECONDS_PER_DAY) + MJD_01JAN1970;
  p_ndsTime->mutc = time_stamp % SECONDS_PER_DAY;
}

STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    nds_time->mjd = 40587;
    nds_time->mutc = 0;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : APIGetUtcNdsCurrentTime
 *  Description   : Gets Utc current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    GetUtcNdsCurrentTime(nds_time);

    return f_APIGetUtcNdsCurrentTime_status;
}

 /*******************************************************************************
 * ConvertNdsTimeToTimeStamp
 *
 * This function converts an NDS_TIME structure to a 32-bit TIME_STAMP value.
 * Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
 * SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 *
 * Inputs:        p_ndsTime      points to the NDS_TIME structure to be
 *                               converted
 * Returns:       32-bit TIME_STAMP
 * Side effects:  none
 ******************************************************************************/
TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
  /* Avoid overflow by basing dates on 01Jan1970 */
  return (p_ndsTime->mutc + (p_ndsTime->mjd - MJD_01JAN1970) * SECONDS_PER_DAY);
}

/*******************************************************************************
 *
 *  Function Name : APINdsTimeToAnsiTimeType
 *  Description   : This function will convert an NDS_TIME to an ANSI time
 *                : (seconds since 1/1/1970)
 *
 *  Parameters    : const NDS_TIME *nds_time
 *                : ULONG *ansi_time_t
 *
 *  Changes       : ansi_time_t
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
    if((ansi_time_t != NULL) && (nds_time != NULL))
    {
        *ansi_time_t = ConvertNdsTimeToTimeStamp(nds_time);
        return(f_APINdsTimeToAnsiTimeType_status);
    }
    return(ERROR);
}

#ifdef MEMORY_LEAK_ANALYSIS
STATUS CMIMemoryRequest_Debug(MEMORY_TAG *p_tag, UBYTE discard, size_t size, char* file_name, ULONG line_no)
{
    return OK;
}
#else
STATUS CMIMemoryRequest(MEMORY_TAG *p_tag, UBYTE discard, size_t size)
{
    return OK;
}
#endif


#ifdef CMI_SAFE_MEM_CHECK
    STATUS CMIMemoryRelease_Debug(MEMORY_TAG *tag_in, char* file_name, ULONG line_no)
    {
        return OK;
    }

    STATUS CMIMemoryLock_Debug(MEMORY_TAG tag, void **ptr, char* file_name, ULONG line_no)
    {
        return OK;
    }

    STATUS CMIMemoryUnlock_Debug(MEMORY_TAG tag, char* file_name, ULONG line_no)
    {
        return OK;
    }

#else

    STATUS CMIMemoryRelease(MEMORY_TAG *tag)
    {
        return OK;
    }

    STATUS CMIMemoryLock(MEMORY_TAG tag, void **ptr)
    {
        return OK;
    }

    STATUS CMIMemoryUnlock(MEMORY_TAG tag)
    {
        return OK;
    }

#endif

GCA_STATUS APICaGetCaSTBIDEx(CA_STB_IDENTITY_EX *ca_stb_identity_ex)
{
    GCA_STATUS status = OK;

    return status;
}

