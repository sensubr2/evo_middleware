/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


/******************************************************************************\
  \Include files
\******************************************************************************/
#include <string.h>

#include "xi64_conversion.h"
#include "mfs_common.h"
#include "msm_mfs_internal.h"
#include "mfs_algebra.h"
#include "mfs_storage.h"
#include "mfs_util.h"

#include "meta_def.h"
#include "meta_def_nds.h"
#include "meta_mfs.h"
#include "msm_dli_mfs.h"

/******************************************************************************\
  \Constants
\******************************************************************************/
#define MFS_MAX_NUM_OVERLAPPING_VFILES  (10)

/* Do not put any includes after #include "MFS_cunit_switch.h" */
#ifdef MFS_ENABLE_MOCK
#include "MFS_cunit_switch.h"
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MFS_ALGEBRA_FILE_ID, "MFS_ALGEBRA");

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

static SYSTEM_STATUS MFSALG_ConvertBytesToAbsTime (MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                                   const MFS_STORAGE_SHREC_DATA *pShrecData,
                                                   XI64                          bytes,
                                                   XI64                         *pAbsTime);


static SYSTEM_STATUS MFSALG_CalculateUnionBytes(
                        const XI64                          *boundaryStartBytes,
                        const XI64                          *boundaryEndBytes,
                        const MFS_STORAGE_VFILE_BYTES_INFO  *pVfileInfo,
                        unsigned long                        numVfilesInArray,
                        XI64                                *unionResult);


static SYSTEM_STATUS MFSALG_InsertIntoAscendingArray(
                                    const XI64 *startBytes,
                                    const XI64 *endBytes,
                                    unsigned long  numIndexInArray,
                                    MFS_STORAGE_VFILE_BYTES_INFO    *pVfileInfo);

static SYSTEM_STATUS MFSALG_CalculateSum(
                        unsigned long                        numItemsInArray,
                        const MFS_STORAGE_VFILE_BYTES_INFO  *pVfileInfo,
                        XI64                                *sum
                        );

static SYSTEM_STATUS MFSALG_CalcOverlap(MFS_STORAGE_ENTITY_ID shrecId, const XI64 *boundaryStartBytes, const XI64 *boundaryEndBytes,
                                 const MFS_STORAGE_VFLIST_DATA *pVFListData, const uint32_t *srtIdx, XI64 *pSharedBytes);

static SYSTEM_STATUS MFSALG_SortVFListIndex(const MFS_STORAGE_VFLIST_DATA *pVFListData, uint32_t *srtIdx);

/*===========================================================================*/
SYSTEM_STATUS MFS_ALGEBRA_ConvertUtcTimeToAbsTime (MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                                   const MFS_STORAGE_SHREC_DATA *pEntityShrecData,
                                                   SYSTEMTIME_TIMEDATE           utcTimeOffset,
                                                   XI64                         *pAbsTime)
{
    SYSTEM_STATUS               status = MSM_MFS_STATUS_OK;
    META_STATUS                 metaStatus;
    MFS_LOW_FILE_PATH           dirPath;
    xint64_t                    absTime;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_ALGEBRA_ConvertUtcTimeToAbsTime");
    XDEBUG_TRACE1_2(" is starting: shrecId=%#x, utcTime=%d",
        pEntityShrecData->shrecId,
        utcTimeOffset);


    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetDirPathFromDBPath (dbConId, (const XCHAR  *)pEntityShrecData->pfilePath, (XCHAR*)dirPath);
        XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetDirPathFromDBPath failed for path=%s, dbConId=%d",
            pEntityShrecData->pfilePath, dbConId);

    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        metaStatus = MetaMfsGetShrecTimeByUtc((META_FILE_DIR)(void *)dirPath,
            utcTimeOffset,
            &absTime);

        if (   (metaStatus != META_SUCCESS)
            && (metaStatus != META_WARN_BEFORE_BEGIN)
            && (metaStatus != META_WARN_AFTER_END)
            && (metaStatus != META_WARN_IN_APPEND_GAP))
        {
            XDEBUG_ERR2_2("MetaMfsGetShrecTimeByUtc failed. metaStatus=%d, dirPath=%s",
                metaStatus, dirPath);
            if (metaStatus == META_INFO_NOT_AVAILABLE)
            {
                status = MSM_MFS_STATUS_RECORD_NOT_STARTED;
            } else
            {
                status = MSM_MFS_STATUS_ERROR;
            }
        }
        else
        {
            if (pAbsTime)
            {
                xint64_t_to_XI64(&absTime, pAbsTime);
            }
            XDEBUG_TRACE1_4("shrecID %#x: utc=%d converted to abs time = %s(msec), MDI status=%d ",
                pEntityShrecData->shrecId, utcTimeOffset, MFS_UTIL_XI64ToChar(pAbsTime, buff), metaStatus);
        }
    }

    return status;
}


/*===========================================================================*/
SYSTEM_STATUS MFS_ALGEBRA_ConvertAbsTimeToUtcTime(MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                                  const MFS_STORAGE_SHREC_DATA  *pEntityShrecData,
                                                  XI64                           entityStartBound,
                                                  XI64                           entityEndBound,
                                                  XI64                           absTime,
                                                  SYSTEMTIME_TIMEDATE           *pUtcTimeOffset)
{
    SYSTEM_STATUS               status = MSM_MFS_STATUS_OK;
    META_STATUS                 metaStatus;
    MFS_LOW_FILE_PATH           dirPath;
    SYSTEMTIME_TIMEDATE         utcTimeOffset = 0U;
    xint64_t                    xint64AbsTime;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff, buff2, buff3;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_ALGEBRA_ConvertAbsTimeToUtcTime");
    XDEBUG_TRACE1_5(" is starting: dbConId=%d, entityShrecId=%#x, entityStart = %s, entityEnd=%s, absTime=%s",
        dbConId, pEntityShrecData->shrecId,
        MFS_UTIL_XI64ToChar(&entityStartBound, buff),
        MFS_UTIL_XI64ToChar(&entityEndBound, buff2),
        MFS_UTIL_XI64ToChar(&absTime, buff3));


    /* Patch for CQ LIVE200171847
       Check that the abstime is into the entity boundaries.
    */

    /* if the start of the vfile is greater than the given offset,
       this is an error.
     */
    if (XI64GR(&entityStartBound, &absTime))
    {
    /* currently the API doesn't define if MFS can
    adjust by itself the given time to the start boundary
        */
        XDEBUG_ERR2_2("time before start: entityStartBound=%s, absTime=%s",
            MFS_UTIL_XI64ToChar(&entityStartBound, buff),
            MFS_UTIL_XI64ToChar(&absTime, buff2));
        status = MSM_MFS_STATUS_ERROR;
    }

    if (XI64GR(&absTime, &entityEndBound))
    {
    /* currently the API doesn't define if MFS can
    adjust by itself the given time to the end boundary
        */
        XDEBUG_ERR2_2("time after end: entityEndBound=%s, absTime=%s",
            MFS_UTIL_XI64ToChar(&entityEndBound, buff),
            MFS_UTIL_XI64ToChar(&absTime, buff2));

        absTime = entityEndBound;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetDirPathFromDBPath (dbConId, (const XCHAR*)pEntityShrecData->pfilePath,
                                               (XCHAR *)dirPath);

        XDEBUG_IF_ERROR_2(status, " MFSUTIL_GetDirPathFromDBPath failed for path=%s, dbConId=%d",
            pEntityShrecData->pfilePath, dbConId);

    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        XI64_to_xint64_t(&absTime, &xint64AbsTime);

        metaStatus = MetaMfsGetUtcByShrecTime((META_FILE_DIR)dirPath,
            xint64AbsTime,
            &utcTimeOffset);

            /* Thiravia Pandiyan T - Hijacked Here for testing purpose and added the below case
        && ( metaStatus != META_WARN_AFTER_END )  ...*/
        if ( ( metaStatus != META_SUCCESS ) && \
            ( metaStatus != META_WARN_AFTER_END ) && \
            ( metaStatus != META_WARN_BEFORE_BEGIN) )
        {

            XDEBUG_ERR2_2("MetaMfsGetUtcByShrecTime failed for abs time=%s, status=%d",
                MFS_UTIL_XI64ToChar(&absTime, buff),  metaStatus);
            if (metaStatus == META_INFO_NOT_AVAILABLE)
            {
                status = MSM_MFS_STATUS_RECORD_NOT_STARTED;
            } else
            {
                status = MSM_MFS_STATUS_ERROR;
            }
        }
        else
        {
            XDEBUG_TRACE1_3("EntityShrecId %#x: abs time=%s converted to utc time = %d",
                pEntityShrecData->shrecId,
                MFS_UTIL_XI64ToChar(&absTime, buff),
                utcTimeOffset);

            if (pUtcTimeOffset)
            {
                *pUtcTimeOffset = utcTimeOffset;
            }
        }
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_ALGEBRA_VFile_Convert (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                         const MFS_STORAGE_VFILE_DATA      *pEntityVfileData,
                                         MSM_UNITS                          from_unit,
                                         MSM_REF_POINT                      fromRefPoint,
                                         MSM_UNITS                          to_units,
                                         MSM_REF_POINT                      toRefPoint,
                                         MSM_POSITION                      *pPosition)


{
    SYSTEM_STATUS           status = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA  shrecData;
    MSM_VFILE_POSITION      inputPos;
    XI64                    absTime;
    XI64                    bytes;
    XI64                    tmp64;
    XI64                    startBound;
    XI64                    endBound;
#ifdef MFS_XDEBUG
    MFS_HEX64               buff, buff2;
#endif
    XI64                    one64;

    XDEBUG_DEFINE_FUNC_INFO("MSM_ALGEBRA_VFile_Convert");
    XDEBUG_TRACE1_3(" is starting: vfileId=%#x, fromUnit=%d, toUnit=%d",
        pEntityVfileData->vfileId,
        from_unit,
        to_units);

    status = MFS_STORAGE_GetShrecData(dbConId, pEntityVfileData->vfileShrecId, &shrecData);
    XDEBUG_IF_ERROR_1(status, "MFS_STORAGE_GetShrecData failed for shrecId=%#x",
                pEntityVfileData->vfileShrecId);


    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Converting the given unit to absolute time */
        switch (from_unit)
        {
        case MSM_UNIT_V_OFFSET:
            {
                xint64_t_to_XI64(&(pPosition->vfile_offset_msec.offset), &tmp64);
                    XDEBUG_TRACE1_3(" vfileId=%#x, fromRefPoint=%d, vfileOffset=%s, ",
                        pEntityVfileData->vfileId,
                        fromRefPoint,
                        MFS_UTIL_XI64ToChar(&tmp64, buff));

                    inputPos.offset = pPosition->vfile_offset_msec.offset;
                    inputPos.relative_to = fromRefPoint;

                    status = MFSALG_ConvertVfileTimeToAbsTime(dbConId, pEntityVfileData,
                        inputPos,
                        &absTime);

                    XDEBUG_IF_ERROR_4(status, "MFSALG_ConvertVfileTimeToAbsTime failed for vfileId=%#x, dbConId=%d, fromRefPoint=%d, vfileOffset=%s, ",
                        pEntityVfileData->vfileId, dbConId,
                        fromRefPoint,
                        MFS_UTIL_XI64ToChar(&tmp64, buff));
                break;
            }
        case MSM_UNIT_ABS_POSITION:
            {
                xint64_t_to_XI64(&(pPosition->abs_position_msec), &absTime);

                XDEBUG_TRACE1_2(" vfileId=%#x, absTime=%s, ",
                    pEntityVfileData->vfileId,
                    MFS_UTIL_XI64ToChar(&absTime, buff));
                break;
            }
        case MSM_UNIT_UTC:
            {
                XDEBUG_TRACE1_2(" vfileId=%#x, utcTime=%d, ",
                    pEntityVfileData->vfileId,
                    pPosition->utc);

                status = MFS_ALGEBRA_ConvertUtcTimeToAbsTime(dbConId,&shrecData,
                    pPosition->utc,
                    &absTime);
                XDEBUG_IF_ERROR_4(status, "MFS_ALGEBRA_ConvertUtcTimeToAbsTime failed for dbConId=%d, shrecId=%#x (vfileId=%#x), utcTime=%d",
                    dbConId, shrecData.shrecId,
                    pEntityVfileData->vfileId,
                    pPosition->utc);
                break;
            }
        case MSM_UNIT_ABS_BYTES:
            {
                xint64_t_to_XI64(&(pPosition->abs_bytes), &bytes);

                XDEBUG_TRACE1_2(" vfileId=%#x, absBytes=%s, ",
                    pEntityVfileData->vfileId,
                    MFS_UTIL_XI64ToChar(&bytes, buff));

                status = MFSALG_ConvertBytesToAbsTime(dbConId, &shrecData,
                    bytes,
                    &absTime);

                XDEBUG_IF_ERROR_3(status, "MFSALG_ConvertBytesToAbsTime failed for dbConId=%d, vfileId=%#x, bytes=%s",
                    dbConId, pEntityVfileData->vfileId,
                    MFS_UTIL_XI64ToChar(&bytes, buff));

                break;
            }
        default:
            {
                XDEBUG_ERR2_1("Invalid unit %#x.", from_unit);
                status = MSM_MFS_STATUS_ERROR;
                break;
            }
        }
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Check if the absolute time is included within the vfile boundaries */
        status = MFSUTIL_GetVfileBoundaries(dbConId, pEntityVfileData, &startBound, &endBound);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            XDEBUG_TRACE1_4("MFSUTIL_GetVfileBoundaries for vfileId=%#x, dbConId=%d: vstart=%s, vend=%s",
                pEntityVfileData->vfileId, dbConId,
                MFS_UTIL_XI64ToChar(&startBound, buff),
                MFS_UTIL_XI64ToChar(&endBound, buff2));

            /* if the start of the vfile is greater than the given offset,
            this is an error.
            */
            if (XI64GR(&startBound, &absTime))
            {
                /* currently the API doesn't define if MFS can
                adjust by itself the given time to the start boundary
                */
                XDEBUG_ERR2_2("Requested time %s before start %s!",
                    MFS_UTIL_XI64ToChar(&absTime, buff),
                    MFS_UTIL_XI64ToChar(&startBound, buff2));
                status = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;
            }

            if (XI64GR(&absTime, &endBound))
            {
                /* currently the API doesn't define if MFS can
                adjust by itself the given time to the end boundary
                */
                XDEBUG_ERR2_0("time after end !");
                status = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;
            }
        }
    }

    /* Converting from absolute time to the given units (may be more than one) */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (to_units & MSM_UNIT_V_OFFSET)
        {
            status = MFSALG_ConvertAbsTimeToVfileTime(dbConId, pEntityVfileData,
                absTime,
                toRefPoint,
                &(pPosition->vfile_offset_msec));
            if (SYSTEM_STATUS_IS_OK(status))
            {
                xint64_t_to_XI64(&(pPosition->vfile_offset_msec.offset), &tmp64);
                    XDEBUG_TRACE1_5("MFSALG_ConvertAbsTimeToVfileTime for vfileId=%#x, dbConId=%d, absTime=%s, toRefPoint=%d returned  vfileOffset=%s, ",
                        pEntityVfileData->vfileId, dbConId,
                        MFS_UTIL_XI64ToChar(&absTime, buff),
                        toRefPoint,
                        MFS_UTIL_XI64ToChar(&tmp64, buff2));
                }
            else
            {
                XDEBUG_ERR2_3("MFSALG_ConvertAbsTimeToVfileTime failed for vfileId=%#x, absTime=%s, toRefPoint=%d.",
                    pEntityVfileData->vfileId,
                    MFS_UTIL_XI64ToChar(&absTime, buff),
                    toRefPoint);
            }
        }
        if (to_units & MSM_UNIT_ABS_POSITION)
        {
            XI64_to_xint64_t(&absTime, &(pPosition->abs_position_msec));

            XDEBUG_TRACE1_2("vfileID=%#x, offset converted to absTime=%s",
                pEntityVfileData->vfileId,
                MFS_UTIL_XI64ToChar(&absTime, buff));

        }
        if (to_units & MSM_UNIT_UTC)
        {
            switch (shrecData.shrecType)
            {
            case MFS_SHREC_TYPE_PDL:
            case MFS_SHREC_TYPE_BDL:
            case MFS_SHREC_TYPE_SSDL:
                pPosition->utc = 0U; /* UTC not available for PDL or BDL or SSDL – no error */
                break;

            default:
                {
                    /* MR - fix for a problem of UTC start of appended vfile */
                    if (XI64Equal(&startBound, &absTime))
                    {
                        if (XI64GR(&endBound, &startBound))
                        {
                            XI64SetLong(&one64, 0, 1U);
                            XI64Add(&absTime, &absTime, &one64);
                        }
                    }

                    status = MFS_ALGEBRA_ConvertAbsTimeToUtcTime(dbConId, &shrecData,
                                                        startBound,
                                                        endBound,
                                                        absTime,
                                                       &(pPosition->utc));

                    if (SYSTEM_STATUS_IS_OK(status))
                    {
                        XDEBUG_TRACE1_4("MFS_ALGEBRA_ConvertAbsTimeToUtcTime for dbConId=%d, vfileID=%#x, absTime=%s returned utcTime=%d, ",
                            dbConId, pEntityVfileData->vfileId,
                            MFS_UTIL_XI64ToChar(&absTime, buff),
                            pPosition->utc);
                    }
                    else
                    {
                        XDEBUG_ERR2_2("MFSALG_ConvertAbsTimeToVfileTime failed for vfileID=%#x, absTime=%s",
                            pEntityVfileData->vfileId,
                            MFS_UTIL_XI64ToChar(&absTime, buff));
                    }

                    break;
                }
            }
        }
        if (to_units & MSM_UNIT_ABS_BYTES)
        {
            XI64 offset;
            xint64_t_to_XI64(&pPosition->vfile_offset_msec.offset, &offset);

            if (XI64Equal0(&offset) && (from_unit == MSM_UNIT_V_OFFSET)
                && ((fromRefPoint == MSM_REF_POINT_VSTART) || (fromRefPoint == MSM_REF_POINT_VEND)))
            {
                if (fromRefPoint == MSM_REF_POINT_VSTART)
                {
                    bytes = pEntityVfileData->vfileMdiStartBytes;
                }
                else
                {
                    bytes = pEntityVfileData->vfileMdiEndBytes;
                }
            }
            else
            {
                status = MFSALG_ConvertAbsTimeToBytes(dbConId, &shrecData,
                    absTime,
                    &bytes);

                XDEBUG_IF_ERROR_4(status, "MFSALG_ConvertAbsTimeToBytes failed for dbConId=%d, vfileId=%#x (shrecId=%#x), absTime=%s",
                    dbConId, pEntityVfileData->vfileId,
                    shrecData.shrecId,
                    MFS_UTIL_XI64ToChar(&absTime, buff));

            }

            if (SYSTEM_STATUS_IS_OK(status))
            {
                XI64_to_xint64_t(&bytes, &(pPosition->abs_bytes));
            }
        }
    }

    return status;
}

SYSTEM_STATUS MSM_ALGEBRA_VFile_ConvertPosition(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                const MFS_STORAGE_VFILE_DATA        *pEntityVfileData,
                                                MSM_VFILE_POSITION                   fromPosition,
                                                MSM_REF_POINT                        toRefPoint,
                                                MSM_VFILE_POSITION                  *toPosition)
{
    SYSTEM_STATUS   status = MSM_MFS_STATUS_OK;
    XI64            absTime;
#ifdef MFS_XDEBUG
    MFS_HEX64       buff;
#endif
    XI64            tmp64;

    XDEBUG_DEFINE_FUNC_INFO("MSM_ALGEBRA_VFile_ConvertPosition");
    xint64_t_to_XI64(&(fromPosition.offset), &tmp64);
        XDEBUG_TRACE1_5(" is starting: vfileID=%#x, dbConId=%d, fromRefPoint=%d, fromVfileOffset=%s, toRefPoint=%d",
            pEntityVfileData->vfileId, dbConId,
            fromPosition.relative_to,
            MFS_UTIL_XI64ToChar(&tmp64, buff),
            toRefPoint);

    /* Converting the given unit to absolute time */
    status = MFSALG_ConvertVfileTimeToAbsTime(dbConId, pEntityVfileData, fromPosition, &absTime);
    xint64_t_to_XI64(&(fromPosition.offset), &tmp64);
        XDEBUG_IF_ERROR_4(status, "MFSALG_ConvertVfileTimeToAbsTime failed for vfileID=%#x, dbConId=%d, fromRefPoint=%d, fromVfileOffset=%s",
            pEntityVfileData->vfileId, dbConId,
            fromPosition.relative_to,
            MFS_UTIL_XI64ToChar(&tmp64, buff));

    /* Converting from absolute time to the given units */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSALG_ConvertAbsTimeToVfileTime(dbConId, pEntityVfileData, absTime, toRefPoint, toPosition);
        XDEBUG_IF_ERROR_4(status, "MFSALG_ConvertAbsTimeToVfileTime failed for vfileID=%#x, dbConId=%d, absTime=%s, toRefPoint=%d",
            pEntityVfileData->vfileId, dbConId,
            MFS_UTIL_XI64ToChar(&absTime, buff),
            toRefPoint);
    }

    return(status);
}


/*----------------------------------------------------------------------------*\
  mfs_storage.c local functions
\*----------------------------------------------------------------------------*/

SYSTEM_STATUS MFSALG_ConvertVfileTimeToAbsTime (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                const MFS_STORAGE_VFILE_DATA        *pVFileData,
                                                MSM_VFILE_POSITION                   fromPosition,
                                                XI64                                *pAbsTime)
{
    SYSTEM_STATUS       status = MSM_MFS_STATUS_OK;
    XI64                vfileMdiStartTime;
    XI64                vfileMdiEndTime;
    XI64                absTime;
    XI64                vfileOffset;
#ifdef MFS_XDEBUG
    MFS_HEX64           buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_ConvertVfileTimeToAbsTime");

    xint64_t_to_XI64(&(fromPosition.offset), &vfileOffset);

    XDEBUG_TRACE1_4(" is starting: vfileID=%#x, dbConId=%d, vfileOffset=%s, refPoint=%d",
        pVFileData->vfileId, dbConId,
        MFS_UTIL_XI64ToChar(&vfileOffset, buff),
        fromPosition.relative_to);

    /* get vfile boundaries only if needed for calculations below */
    switch (fromPosition.relative_to)
    {
    case MSM_REF_POINT_VSTART:
    case MSM_REF_POINT_VEND:
    case MSM_REF_POINT_LIVE:
    status = MFSUTIL_GetVfileBoundaries(dbConId, pVFileData,
        &vfileMdiStartTime,
        &vfileMdiEndTime);

    XDEBUG_IF_ERROR_2(status, " MFSUTIL_GetVfileBoundaries failed for vfileID=%#x, dbConId=%d",
        pVFileData->vfileId, dbConId);
        break;

    default:
        break;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        switch (fromPosition.relative_to)
        {
        case MSM_REF_POINT_VSTART:
            XI64Add(&absTime, &vfileMdiStartTime, &vfileOffset);
            *pAbsTime = absTime;
            break;

        case MSM_REF_POINT_VEND:
        case MSM_REF_POINT_LIVE:
            XI64Add(&absTime, &vfileMdiEndTime, &vfileOffset);
            *pAbsTime = absTime;
            break;

        case MSM_REF_POINT_VORIGIN:
        case MSM_REF_POINT_POSITION:
            *pAbsTime = vfileOffset;
            break;

        default:
            XDEBUG_ERR2_1("Wrong refPoint=%d.", fromPosition.relative_to);
            status = MSM_MFS_STATUS_ERROR;
            break;
        }
    }

    return status;
}

SYSTEM_STATUS MFSALG_ConvertAbsTimeToVfileTime(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                               const MFS_STORAGE_VFILE_DATA         *pVfileData,
                                               XI64                                  absTime,
                                               MSM_REF_POINT                         toRefPoint,
                                               MSM_VFILE_POSITION                   *pToPosition)
{
    SYSTEM_STATUS   status = MSM_MFS_STATUS_OK;
    XI64            vfileMdiStartTime;
    XI64            vfileMdiEndTime;
#ifdef MFS_XDEBUG
    MFS_HEX64       buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_ConvertAbsTimeToVfileTime");
    XDEBUG_TRACE1_4("is starting: vfileID=%#x, dbConId=%d, absTime=%s, toRefPoint=%d",
        pVfileData->vfileId, dbConId,
        MFS_UTIL_XI64ToChar(&absTime, buff),
        toRefPoint);

    /* get vfile boundaries only if needed for calculations below */
    switch (toRefPoint)
    {
    case MSM_REF_POINT_VSTART:
    case MSM_REF_POINT_VEND:
    case MSM_REF_POINT_LIVE:
    status = MFSUTIL_GetVfileBoundaries(dbConId, pVfileData,
        &vfileMdiStartTime,
        &vfileMdiEndTime);

    XDEBUG_IF_ERROR_2(status, " MFSUTIL_GetVfileBoundaries failed for vfileID=%#x, dbConId=%d",
        pVfileData->vfileId, dbConId);
        break;

    default:
        break;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        pToPosition->relative_to = toRefPoint;

        switch (toRefPoint)
        {
        case MSM_REF_POINT_VSTART:
            XI64Sub(&absTime,  &absTime, &vfileMdiStartTime);
            break;

        case MSM_REF_POINT_VEND:
        case MSM_REF_POINT_LIVE:
            XI64Sub(&absTime, &absTime, &vfileMdiEndTime);
            break;

        case MSM_REF_POINT_VORIGIN:
        case MSM_REF_POINT_POSITION:
            break;

        default:
            XDEBUG_ERR2_1("Wrong toRefPoint=%d.", toRefPoint);
            status = MSM_MFS_STATUS_ERROR;
            break;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        XI64_to_xint64_t(&absTime, &(pToPosition->offset));
    }

    return(status);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSALG_ConvertBytesToAbsTime (MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                                   const MFS_STORAGE_SHREC_DATA  *pShrecData,
                                                   XI64                           bytes,
                                                   XI64                          *pAbsTime)
{
    SYSTEM_STATUS                   status = MSM_MFS_STATUS_OK;
    META_STATUS                     metaStatus;
    MFS_LOW_FILE_PATH               dirPath;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buf;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_ConvertBytesToAbsTime");
    XDEBUG_TRACE1_3("is starting: dbConId=%d, shrecId=%#x, bytes=%s",
        dbConId, pShrecData->shrecId, MFS_UTIL_XI64ToChar(&bytes, buf));

    status = MFSUTIL_GetDirPathFromDBPath (dbConId, (const XCHAR*)pShrecData->pfilePath, (XCHAR *)dirPath);
    XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetDirPathFromDBPath failed for path=%s, dbConId=%d",
        pShrecData->pfilePath, dbConId);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        switch (pShrecData->shrecType)
        {
        case MFS_SHREC_TYPE_SSDL:
            status = DliMfsConvertBytesToTime((char*)dirPath, bytes, pAbsTime);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = MSM_MFS_STATUS_OK;
            }
            else
            {
                XDEBUG_ERR2_3("DliMfsConvertBytesToTime failed for dirPath=%s, bytes=%s, status=%#x",
                    dirPath, MFS_UTIL_XI64ToChar(&bytes, buf), status);

                status = MSM_MFS_STATUS_ERROR;
            }
            break;

        case MFS_SHREC_TYPE_STREAM_ONLY:
            XDEBUG_ERR2_0("STREAM ONLY not supported");
            status = MSM_MFS_STATUS_NOT_SUPPORTED;
            break;

        default: /* other shrec types with MDI data */

            metaStatus = MetaMfsConvertBytesToTime ((META_FILE_DIR)dirPath, bytes, pAbsTime);

            if (metaStatus != META_SUCCESS)
            {
                XDEBUG_ERR2_3("MetaMfsConvertBytesToTime failed for dirPath=%s, bytes=%s, metaStatus=%d",
                    dirPath, MFS_UTIL_XI64ToChar(&bytes, buf), metaStatus);

                status = MSM_MFS_STATUS_ERROR;
            }

            break;
        }
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS MFSALG_ConvertAbsTimeToBytes (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                            const MFS_STORAGE_SHREC_DATA        *pShrecData,
                                            XI64                                 absTime,
                                            XI64                                *pBytes)
{
    SYSTEM_STATUS                   status = MSM_MFS_STATUS_OK;
    META_STATUS                     metaStatus;
    MFS_LOW_FILE_PATH               dirPath;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buf;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_ConvertAbsTimeToBytes");
    XDEBUG_TRACE1_3("is starting: dbConID=%d, shrecId=%#x, time = %s",
        dbConId, pShrecData->shrecId, MFS_UTIL_XI64ToChar(&absTime, buf));

   status = MFSUTIL_GetDirPathFromDBPath (dbConId, (const XCHAR*)pShrecData->pfilePath, (XCHAR *)dirPath);
   XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetDirPathFromDBPath failed for path=%s, dbConId=%d",
       pShrecData->pfilePath, dbConId);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        switch (pShrecData->shrecType)
        {
        case MFS_SHREC_TYPE_SSDL:
            status = DliMfsConvertTimeToBytes((char*)dirPath, absTime, pBytes);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = MSM_MFS_STATUS_OK;
            }
            else
            {
                XDEBUG_ERR2_3("DliMfsConvertTimeToBytes failed for dirPath=%s, absTime=%s, status=%#x",
                    dirPath, MFS_UTIL_XI64ToChar(&absTime, buf), status);

                status = MSM_MFS_STATUS_ERROR;
            }
            break;

        case MFS_SHREC_TYPE_STREAM_ONLY:
            XDEBUG_ERR2_0("STREAM ONLY not supported");
            status = MSM_MFS_STATUS_NOT_SUPPORTED;
            break;

        default: /* other shrec types with MDI data */

            metaStatus = MetaMfsConvertTimeToBytes ((META_FILE_DIR)dirPath, absTime, pBytes);

            if (metaStatus != META_SUCCESS)
            {
                XDEBUG_ERR2_3("MetaMfsConvertTimeToBytes failed for dirPath=%s, absTime=%s, metaStatus=%d",
                    dirPath, MFS_UTIL_XI64ToChar(&absTime, buf), metaStatus);

                status = MSM_MFS_STATUS_ERROR;
            }
            break;
        }
    }

    return (status);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_ALGEBRA_GetVfileVolumeBytes (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                               const MFS_STORAGE_VFILE_DATA         *pVfileData,
                                               MSM_MFS_SIZE_OPERATIONS               op_size,
                                               XI64                                 *pTotalBytes,
                                               XI64                                 *pSharedBytes)
{
    SYSTEM_STATUS                   status = MSM_MFS_STATUS_OK;
    int                             numOverlappingVfiles;
    XI64                            totalBytes;
    XI64                            boundaryStartBytes;
    XI64                            boundaryEndBytes;
    XBOOL                           bIsAllocated;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buf, buf2, buf3;
#endif
    MFS_STORAGE_VFILE_BYTES_INFO    aVfileBytesInfo[MFS_MAX_NUM_OVERLAPPING_VFILES];
    MFS_STORAGE_VFILE_BYTES_INFO    *pVfileBytesInfo;

    XDEBUG_DEFINE_FUNC_INFO("MFS_ALGEBRA_GetVfileVolumeBytes");
    XDEBUG_TRACE1_2("is starting: vfileID=%#x, dbConId=%d" ,pVfileData->vfileId, dbConId);

    bIsAllocated = XFALSE;

    /* check that parameters are not null */
    if(    ((op_size == E_MSM_MFS_SIZE_OPERATIONS_TOTAL) || (op_size == E_MSM_MFS_SIZE_OPERATIONS_ALL))
        && (pTotalBytes == NULL))
    {
        XDEBUG_ERR2_0("Got NULL parameter pTotalBytes");
        status = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if(    ((op_size == E_MSM_MFS_SIZE_OPERATIONS_SHARED) || (op_size == E_MSM_MFS_SIZE_OPERATIONS_ALL))
            && (pSharedBytes == NULL))
        {
            XDEBUG_ERR2_0("Got NULL parameter pSharedBytes");
            status = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetVfileBytesBoundaries(dbConId, pVfileData,
            &boundaryStartBytes,
            &boundaryEndBytes);
        XDEBUG_IF_ERROR_2(status, " MFSUTIL_GetVfileBytesBoundaries failed for vfileID=%#x, dbConId=%d",
            pVfileData->vfileId, dbConId);
    }

    /* First get TotalBytes if it was requested */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        if(((op_size == E_MSM_MFS_SIZE_OPERATIONS_TOTAL) || (op_size == E_MSM_MFS_SIZE_OPERATIONS_ALL))
            && (pTotalBytes != NULL))
        {
            /* calculate total bytes: EndBytes - StartBytes + 1 */
            XI64Sub(&totalBytes,&boundaryEndBytes,&boundaryStartBytes);
            XI64Set(pTotalBytes,&totalBytes);

            XDEBUG_TRACE1_3("TotalBytes = %s, (from overlap range %s, %s)" ,
                MFS_UTIL_XI64ToChar(pTotalBytes, buf),
                MFS_UTIL_XI64ToChar(&boundaryStartBytes, buf2),
                MFS_UTIL_XI64ToChar(&boundaryEndBytes, buf3));
        }
    }


    /* Now get shared bytes if it was requested */
    if(((op_size == E_MSM_MFS_SIZE_OPERATIONS_SHARED) || (op_size == E_MSM_MFS_SIZE_OPERATIONS_ALL))
        && (pSharedBytes != NULL))
    {
        /* First get ordered list in array of overlapping vfiles info*/
        /* find out how many overlapping vfiles there are in order to */
        /* know how much memory to allocate */
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = MFS_STORAGE_GetNumForRequestById(dbConId, pVfileData->vfileId,
                MFS_STORAGE_REQUEST_TYPE_OVERLAP_VFILES,
                &numOverlappingVfiles);

            XDEBUG_IF_ERROR_3(status, " MFS_STORAGE_GetNumForRequestById failed for vfileID=%#x, dbConId=%d, requestType=%d",
                pVfileData->vfileId, dbConId,
                MFS_STORAGE_REQUEST_TYPE_OVERLAP_VFILES);
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (numOverlappingVfiles > MFS_MAX_NUM_OVERLAPPING_VFILES)
            {
                /* alloc place for array for numOfVfiles */
                status = MFSMemAlloc(
                    ((XULONG)numOverlappingVfiles *
                    sizeof(MFS_STORAGE_VFILE_BYTES_INFO)),
                    (void**)(&pVfileBytesInfo)
                    );
                if(SYSTEM_STATUS_IS_OK(status))
                {
                /* remember that we allocated it so we will know to free it
                    afterwards */
                    bIsAllocated = XTRUE;
                }
                else
                {
                    XDEBUG_ERR2_1("MFSMemAlloc failed for MFS_STORAGE_VFILE_BYTES_INFO buff of len=%u",
                        numOverlappingVfiles);
                }
            }
            else
            {
                pVfileBytesInfo = aVfileBytesInfo;
            }
        }

        /*
        At this point, pVfileBytesInfo points to space allocated (either
        statically or dynamically) to get the overlapping vfiles' information
        */
        if (SYSTEM_STATUS_IS_OK(status))
        {
            /* Only get overlapping vfile info if there are overlapping vfiles */
            if (numOverlappingVfiles > 0)
            {
                status = MFS_STORAGE_GetOverlappingVfilesInfo(dbConId,
                                                              pVfileData->vfileId,
                                                              &numOverlappingVfiles,
                                                              pVfileBytesInfo);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    XDEBUG_ERR2_2(" MFS_STORAGE_GetOverlappingVfilesInfo failed for vfileID=%#x, dbConId=%d",
                        pVfileData->vfileId, dbConId);
                }
            }
            else
            {
                XDEBUG_TRACE1_2("There are no overlapping vfiles for vfileID=%#x, dbConId=%d",
                    pVfileData->vfileId, dbConId);
            }
        }

        /* now we have an array with startBytes/endBytes ordered ascending by
        startBytes */
        /* GetTotalVolumeBytes of array with boundaries of the vfile for
        comparison */
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = MFSALG_CalculateUnionBytes(
                &boundaryStartBytes,
                &boundaryEndBytes,
                pVfileBytesInfo,
                (unsigned long)numOverlappingVfiles,
                pSharedBytes);

            XDEBUG_IF_ERROR_3(status, " MFSALG_CalculateUnionBytes failed: boundStart=%s, boundEnd=%s, numOverlappingVfiles=%u",
                MFS_UTIL_XI64ToChar(&boundaryStartBytes, buf),
                MFS_UTIL_XI64ToChar(&boundaryEndBytes, buf2),
                numOverlappingVfiles);
        }
    }

    if (bIsAllocated==XTRUE)
    {
        /* Free allocated array */
        MFSMemFree ((void**)(&pVfileBytesInfo));
    }

    return status;
}


SYSTEM_STATUS MFS_ALGEBRA_GetVfileTotalVolumeBytes (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                    const MFS_STORAGE_ENTITY_ID         *pVfileIdsArray,
                                                    unsigned int                         numLocators,
                                                    MSM_MFS_LIST_SIZE_OPERATIONS         operation,
                                                    XI64                                *pTotalBytes)
{
    SYSTEM_STATUS                   status = MSM_MFS_STATUS_OK;
    unsigned long                   i;
    XBOOL                           bIsAllocated = XFALSE;
    XI64                            startBytes;
    XI64                            endBytes;
    XI64                            sum;
    XI64                            minStartBytes;
    XI64                            maxEndBytes;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buf, buf2;
#endif
    MFS_STORAGE_VFILE_BYTES_INFO    *pVfileBytesInfo;
    MFS_STORAGE_VFILE_DATA          vfileData;

    XDEBUG_DEFINE_FUNC_INFO("MFS_ALGEBRA_GetVfileTotalVolumeBytes");
    XDEBUG_TRACE1_0("is starting");

    XI64SetLong(&maxEndBytes,0,0U);
    XI64SetLong(&minStartBytes,0x7fffffff,0xffffffffU);

    /* check that parameters are not null */
    if (pVfileIdsArray == NULL)
    {
        XDEBUG_ERR2_0("Got NULL parameter pVfileIdsArray");
        status = MSM_MFS_STATUS_ERROR;
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (pTotalBytes == NULL)
        {
            XDEBUG_ERR2_0("Got NULL parameter pTotalBytes");
            status = MSM_MFS_STATUS_ERROR;
        }
    }

    /* allocate array to store the startBytes and endBytes of each ordered ascending */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSMemAlloc(((XULONG)numLocators * sizeof(MFS_STORAGE_VFILE_BYTES_INFO)),
            (void**)(&pVfileBytesInfo));

        if(SYSTEM_STATUS_IS_OK(status))
        {
            bIsAllocated = XTRUE;
        }
        else
        {
            XDEBUG_ERR2_1(" MFSMemAlloc failed to allocate a MFS_STORAGE_VFILE_BYTES_INFO buffer of len=%u", numLocators);
        }
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
    /* go one by one through the vfiles, get their properties,
        and store in array in proper location */
        for (i=0U; (i<numLocators) && SYSTEM_STATUS_IS_OK(status); i++)
        {

            status = MFS_STORAGE_GetVfileData(dbConId, pVfileIdsArray[i], &vfileData);
            XDEBUG_IF_ERROR_1(status, " MFS_STORAGE_GetVfileData failed for vfileID=%#x", pVfileIdsArray[i]);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                /* get the StartBytes and EndBytes properties */
                status = MFSUTIL_GetVfileBytesBoundaries(dbConId, &vfileData, &startBytes, &endBytes);
                XDEBUG_IF_ERROR_2(status, " MFSUTIL_GetVfileBytesBoundaries failed for vfileID=%#x dbConId=%d",
                    vfileData.vfileId, dbConId);
            }


            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = MFSALG_InsertIntoAscendingArray(&startBytes,
                    &endBytes,
                    i,
                    pVfileBytesInfo);

                XDEBUG_IF_ERROR_3(status, " MFSALG_InsertIntoAscendingArray failed: i=%d, startBytes=%s, endBytes=%s",
                    i,
                    MFS_UTIL_XI64ToChar(&startBytes, buf),
                    MFS_UTIL_XI64ToChar(&endBytes, buf2));

                /* update minStartBytes and maxEndBytes if necessary      */
                /* this info is necessary for call to MFSALG_CalculateUnionBytes */
                if (XI64GR(&minStartBytes,&startBytes))
                {
                    XI64Set(&minStartBytes, &startBytes);
                }
                if (XI64GR(&endBytes,&maxEndBytes))
                {
                    XI64Set(&maxEndBytes, &endBytes);
                }
            }
        }/* for */
    }

    /* at this point, all the startBytes and endBytes info is in array
    in order */
    /* continuation of function depends on operation */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (operation == E_MSM_MFS_LIST_SIZE_OPERATIONS_SUM)
        {
            status = MFSALG_CalculateSum((XULONG)numLocators,pVfileBytesInfo, &sum);
            if (SYSTEM_STATUS_IS_OK(status))
            {
                XI64Set(pTotalBytes, &sum);
                XDEBUG_TRACE1_1("TotalBytes SUM = %s", MFS_UTIL_XI64ToChar(pTotalBytes, buf));
            }
            else
            {
                XDEBUG_ERR2_1(" MFSALG_CalculateSum failed: numLocators=%d", numLocators);
            }
        }
        if (operation == E_MSM_MFS_LIST_SIZE_OPERATIONS_UNION)
        {
            status = MFSALG_CalculateUnionBytes(
                &minStartBytes,
                &maxEndBytes,
                pVfileBytesInfo,
                (XULONG)numLocators,
                &sum);
            if (SYSTEM_STATUS_IS_OK(status))
            {
                XI64Set(pTotalBytes, &sum);
                XDEBUG_TRACE1_1("TotalBytes UNION = %s", MFS_UTIL_XI64ToChar(pTotalBytes, buf));
            }
            else
            {
                XDEBUG_ERR2_3(" MFSALG_CalculateUnionBytes failed: numLocators=%d, minStartBytes=%s, maxEndBytes=%s",
                    numLocators,
                    MFS_UTIL_XI64ToChar(&minStartBytes, buf),
                    MFS_UTIL_XI64ToChar(&maxEndBytes, buf2));
            }
        }
    }


    if (bIsAllocated==XTRUE)
    {
        /* Free allocated array */
        MFSMemFree ((void**)(&pVfileBytesInfo));
    }

    return status;
}

/*===========================================================================*/
/* The implementation of this function is enough until GC. For GC we should check
   the end ofthe last vfile in comparison to the end shrec.
*/
SYSTEM_STATUS MFS_ALGEBRA_GetEndContent (MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                         MFS_STORAGE_ENTITY_ID               shrecId,
                                         XBOOL                              *pShrec_changed,
                                         XI64                               *pTime,
                                         XI64                               *pOffset)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA      shrecData;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff1, buff2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_ALGEBRA_GetEndContent");
    XDEBUG_TRACE2_1(" is starting for shrecId=%#x", shrecId);

    if(pShrec_changed != NULL)
    {
        *pShrec_changed = XFALSE;
    }

    sysStatus = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
    XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%d !",
        shrecId, dbConId);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_3("succeeded: endTime=%s, endOffset=%s for shrecId=%#x",
            MFS_UTIL_XI64ToChar(&(shrecData.shrecMdiEndTime), buff1),
            MFS_UTIL_XI64ToChar(&(shrecData.shrecMdiEndBytes), buff2),
            shrecId);

        if(pTime != NULL)
        {
            *pTime = shrecData.shrecMdiEndTime;
        }
        if(pOffset != NULL)
        {
            *pOffset = shrecData.shrecMdiEndBytes;
        }
    }

    return(sysStatus);
}

/*===========================================================================*/
/* for each loop, overlapBytesStart will hold the startBytes of the */
/* first byte in the current vfile that has not yet been counted in */
/* the overlap */
static SYSTEM_STATUS MFSALG_CalculateUnionBytes(
                        const XI64                          *boundaryStartBytes,
                        const XI64                          *boundaryEndBytes,
                        const MFS_STORAGE_VFILE_BYTES_INFO  *pVfileInfo,
                        unsigned long                        numVfilesInArray,
                        XI64                                *unionResult )
{
    SYSTEM_STATUS                   status = MSM_MFS_STATUS_OK;
    XI64                            overlapBytesStart;
    XI64                            overlapBytesEnd;
    XI64                            sum;
    XI64                            unionBytesOfVfile;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buff, buff2;
#endif
    unsigned int                    i;

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_CalculateUnionBytes");

    if (boundaryStartBytes == NULL)
    {
        XDEBUG_ERR2_0("boundaryStartBytes is NULL");
        status = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (boundaryEndBytes == NULL)
        {
            XDEBUG_ERR2_0("boundaryEndBytes is NULL");
            status = MSM_MFS_STATUS_ERROR;
        }
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (pVfileInfo == NULL)
        {
            XDEBUG_ERR2_0("pVfileInfo is NULL");
            status = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (unionResult == NULL)
        {
            XDEBUG_ERR2_0("unionResult is NULL");
            status = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        XDEBUG_TRACE1_3(" is starting: boundStart=%s, boundEnd=%s, numVfilesInArray=%u",
            MFS_UTIL_XI64ToChar(boundaryStartBytes, buff),
            MFS_UTIL_XI64ToChar(boundaryEndBytes, buff2),
            numVfilesInArray);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* init: overlapBytesStart = boundaryStartBytes */
        XI64Set(&overlapBytesStart,boundaryStartBytes);
        /* init: overlapBytesEnd = boundaryStartBytes */
        XI64Set(&overlapBytesEnd,boundaryStartBytes);
        /* init: sum=0 */
        XI64SetLong(&sum, 0, 0U);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* go thru array entries one by one */
        for (i=0U;(i<numVfilesInArray) && (SYSTEM_STATUS_IS_OK(status)); i++)
        {
            /* check if startBytes of this vFile in array is */
            /* greater than overlapBytesStart, and if so,    */
            /* set overlapBytesStart to the startBytes of    */
            /* the vile in the array.                        */
            /* otherwise, startBytes currently points to the */
            /* first byte in this vFile that has not yet     */
            /* been counted in the union                     */
            /* if (pVfileInfo[i].vFileMdiStartBytes > overlapBytesStart) */
            if (XI64GR(&(pVfileInfo[i].vFileMdiStartBytes),&overlapBytesStart))
            {
                /*set: overlapBytesStart = pVfileInfo[i].vFileMdiStartBytes */
                XI64Set(
                    &overlapBytesStart,
                    &(pVfileInfo[i].vFileMdiStartBytes)
                    );
            }

            /* check if endBytes of this vFile in array is   */
            /* greater than overlapBytesEnd, and if so,      */
            /* set overlapBytesEnd to the lesser of          */
            /* endBytes of this vfile and boundaryEndBytes   */
            /* since that is the end of the overlap of the   */
            /* current vfile to be counted in the union      */
            /* if (pVfileInfo[i].vFileMdiEndBytes > overlapBytesEnd) */
            if (XI64GR(&(pVfileInfo[i].vFileMdiEndBytes),&overlapBytesEnd))
            {
                XI64Set(&overlapBytesEnd,
                    MIN64(boundaryEndBytes, &(pVfileInfo[i].vFileMdiEndBytes)));
            }

            /* At this point, overlapBytesStart is the       */
            /* beginning of the overlapping portion of this  */
            /* vfile that has not yet been counted, and      */
            /* overlapBytesEnd is the end of the overlapping */
            /* portion of this vfile to be counted in the    */
            /* union.  Note that if this vfile has nothing   */
            /* to contribute to the union (ie it is a subset */
            /* of a previous vfile), then overlapBytesStart  */
            /* and overlapBytesEnd will not have changed     */
            /* from the beginning of this "for" loop, and    */
            /* they will remain as:                          */
            /* overlapBytesEnd == overlapBytesStart -1       */

            /* calculate the number of bytes that this vfile */
            /* adds to the union, and add it to the sum so   */
            /* far.                                          */

            /*if (overlapBytesEnd >= overlapBytesStart) */
            if (XI64GR(&overlapBytesEnd,&overlapBytesStart))
            {
                /* set: sum += (overlapBytesEnd - overlapBytesStart) */
                XI64Sub(&unionBytesOfVfile,&overlapBytesEnd,&overlapBytesStart);
                XI64Add(&sum,&sum,&unionBytesOfVfile);
            }

            /* This vfiles contribution to union has been    */
            /* added to sum.  initialize variables for next  */
            /* loop.  overlapBytesStart will be one byte     */
            /* after the current overlapBytesEnd since       */
            /* overlapBytesEnd has already been included in  */
            /* the union calculation, so the byte after that */
            /* is the first one that may be included in the  */
            /* union since it has not yet been included.     */

            /* set: overlapBytesStart = overlapBytesEnd  */
            XI64Set(&overlapBytesStart,&overlapBytesEnd);
        }/* for */

        /* finished going through all vfiles in array */
        /* set: *unionResult = sum */
        XI64Set(unionResult,&sum);
    }

    return status;
}



static SYSTEM_STATUS MFSALG_InsertIntoAscendingArray(
                            const XI64                      *startBytes,
                            const XI64                      *endBytes,
                            unsigned long                    numIndexInArray,
                            MFS_STORAGE_VFILE_BYTES_INFO    *pVfileInfo)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
#ifdef MFS_XDEBUG
    MFS_HEX64                buff, buff2;
#endif
    unsigned int             lastUsedPlaceInArray;
    unsigned int             currentPlaceInArray;

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_InsertIntoAscendingArray");

    if (startBytes == NULL)
    {
        XDEBUG_ERR2_0("startBytes is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (endBytes == NULL)
        {
            XDEBUG_ERR2_0("endBytes is NULL");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_3(" is starting: startBytes=%s, endBytes=%s, numIndexInArray=%u",
            MFS_UTIL_XI64ToChar(startBytes, buff),
            MFS_UTIL_XI64ToChar(endBytes, buff2),
            numIndexInArray);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* if it is the first one, just insert it */
        if (numIndexInArray == 0U)
        {
            XI64Set(&(pVfileInfo[0].vFileMdiStartBytes), startBytes);
            XI64Set(&(pVfileInfo[0].vFileMdiEndBytes), endBytes);
        }
        else
        {
            lastUsedPlaceInArray = (unsigned int)numIndexInArray - 1U;
            currentPlaceInArray = lastUsedPlaceInArray;

            /* we want the array ordered by startBytes */

            /* start from the end of array, and move items over
            until it is the proper place */
            /*while(    (startBytes <
            pVfileInfo[currentPlaceInArray].vFileMdiStartBytes)
            &&  (currentPlaceInArray>0)
            )*/
            while ((XI64GR(&(pVfileInfo[currentPlaceInArray].vFileMdiStartBytes) ,startBytes))
                &&  (currentPlaceInArray>0U))
            {
                /* move the contents of this currentPlaceInArray
                in array to currentPlaceInArray+1*/
                XI64Set(&(pVfileInfo[currentPlaceInArray+1U].vFileMdiStartBytes),
                    &(pVfileInfo[currentPlaceInArray].vFileMdiStartBytes));
                XI64Set(&(pVfileInfo[currentPlaceInArray+1U].vFileMdiEndBytes),
                    &(pVfileInfo[currentPlaceInArray].vFileMdiEndBytes));

                currentPlaceInArray--;
            }
            /* now currentPlaceInArray is the index that has
            vFileMdiStartBytes smaller than startBytes*/
            /* so insert startBytes, endBytes at currentPlaceInArray+1 */
            XI64Set(&(pVfileInfo[currentPlaceInArray+1U].vFileMdiStartBytes), startBytes);
            XI64Set(&(pVfileInfo[currentPlaceInArray+1U].vFileMdiEndBytes), endBytes);
        }
    }

    return sysStatus;
}


static SYSTEM_STATUS MFSALG_CalculateSum(
                        unsigned long                        numItemsInArray,
                        const MFS_STORAGE_VFILE_BYTES_INFO  *pVfileInfo,
                        XI64                                *sum
                        )
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    XI64 vfileBytes;
    XI64 tempSum;
    unsigned int i;

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_InsertIntoAscendingArray");

    if (pVfileInfo == NULL)
    {
        XDEBUG_ERR2_0("pVfileInfo is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (sum == NULL)
        {
            XDEBUG_ERR2_0("sum is NULL");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_1("Starting: numItemsInArray=%u", numItemsInArray);

        /* sum=0 */
        XI64SetLong(&tempSum, 0, 0U);

        for (i=0U;i<numItemsInArray; i++)
        {
            /* get the bytes of this vfile */
            /* set: vfileBytes = (vFileMdiEndBytes - vFileMdiStartBytes) + 1; */
            XI64Sub(
                &vfileBytes,
                &(pVfileInfo[i].vFileMdiEndBytes),
                &(pVfileInfo[i].vFileMdiStartBytes)
                );

            /* add vfileBytes to sum */
            XI64Add(&tempSum,&tempSum,&vfileBytes);
        }

        XI64Set(sum, &tempSum);
    }

    return sysStatus;
}



SYSTEM_STATUS MFSALG_ConvertVFListOffsetToVFListAbsPos(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                       MFS_STORAGE_ENTITY_ID VFListId,
                                                       const MSM_VFILE_POSITION *pVfilePos,
                                                       XI64 *listAbsTime)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA vfileData;
    MFS_STORAGE_VFLIST_VFILE_DATA VFListVFData;
    XI64 temp64, trim, offset;
    XI64 start, end, duration;
    uint32_t vfile_index = 0U;

#ifdef MFS_XDEBUG
    MFS_HEX64 buf1, buf2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_ConvertVFListOffsetToVFListAbsPos");

    xint64_t_to_XI64(&pVfilePos->offset, &offset);

    XDEBUG_TRACE1_3("VFListId=%#x, relative_to=%d, VFListOffset=%s",
        VFListId, pVfilePos->relative_to, MFS_UTIL_XI64ToChar(&offset, buf1));

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        switch (pVfilePos->relative_to)
        {
        case MSM_REF_POINT_VFLIST_START:
            {
                vfile_index = 0U; /* get data of first vfile index */

                sysStatus = MFS_STORAGE_VFListGetVFData(VFListId, vfile_index, &VFListVFData);
                XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVFData failed for VFListId=%#x vfile_index=%d",
                    VFListId, vfile_index);

                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    sysStatus = MFS_STORAGE_GetVfileData(VFListVFData.dbConId, VFListVFData.vfileId, &vfileData);
                    XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x", VFListVFData.vfileId);
                }

                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    /* calc trim difference = vfileData.vfileMdiStartTime - VFListVFData.origMdiStartTime */
                    XI64Sub(&trim, &vfileData.vfileMdiStartTime, &VFListVFData.origMdiStartTime);

                    XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, vfileMdiStartTime=%s, origMdiStartTime=%s",
                        VFListId, vfile_index, MFS_UTIL_XI64ToChar(&vfileData.vfileMdiStartTime, buf1),
                        MFS_UTIL_XI64ToChar(&VFListVFData.origMdiStartTime, buf2));

                    /* Add absolute of first vfile */
                    XI64Add(&temp64, &trim, &VFListVFData.absTime);

                    XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, trim=%s, absTime=%s",
                        VFListId, vfile_index, MFS_UTIL_XI64ToChar(&trim, buf1),
                        MFS_UTIL_XI64ToChar(&VFListVFData.absTime, buf2));

                    /* add on offset */
                    XI64Add(listAbsTime, &temp64, &offset);
                }

                break;
            }

        case MSM_REF_POINT_VFLIST_END:
            {
                /* as not all vfiles may have started - get index and VFData of last started vfile */
                sysStatus = MFS_STORAGE_VFListFindVfileMatchForAbsolutePosition(VFListId, NULL, NULL, &vfile_index, &VFListVFData);
                XDEBUG_IF_WARN_1(sysStatus, "no vfile found in list VFListId=%#x", VFListId);

                if (SYSTEM_STATUS_IS_OK(sysStatus)) /* get last vfile data */
                {
                    sysStatus = MFS_STORAGE_GetVfileData(VFListVFData.dbConId, VFListVFData.vfileId, &vfileData);
                    XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x", VFListVFData.vfileId);
                }

                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    sysStatus = MFSUTIL_GetVfileBoundaries(VFListVFData.dbConId, &vfileData, &start, &end);
                }

                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    /* calculate duration = end - VFListVFData.origMdiStartTime */
                    XI64Sub(&duration, &end, &VFListVFData.origMdiStartTime);

                    XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, end=%s, start=%s",
                        VFListId, vfile_index, MFS_UTIL_XI64ToChar(&end, buf1),
                        MFS_UTIL_XI64ToChar(&VFListVFData.origMdiStartTime, buf2));

                    /* add duration to absolute start time of last file */
                    XI64Add(&temp64, &VFListVFData.absTime, &duration);

                    XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, duration=%s, absTime=%s",
                        VFListId, vfile_index, MFS_UTIL_XI64ToChar(&duration, buf1),
                        MFS_UTIL_XI64ToChar(&VFListVFData.absTime, buf2));

                    /* add offset from absolute end time */
                    XI64Add(listAbsTime, &temp64, &offset);
                }

                break;
            }

        default:
            XDEBUG_ERR2_1("Wrong ref point=%d", pVfilePos->relative_to);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }
    }


    return sysStatus;
}



SYSTEM_STATUS MFSALG_ConvertVFListAbsPosToVfileAbsPos(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                      MFS_STORAGE_ENTITY_ID VFListId,
                                                      const XI64 *listAbsTime,
                                                      XI64 *vfileAbsTime,
                                                      uint32_t *pVfile_index)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA vfileData;
    MFS_STORAGE_VFLIST_VFILE_DATA VFListVFData;
    uint32_t vfile_index = 0U;
    XI64 start, end, offset, temp64;

#ifdef MFS_XDEBUG
    MFS_HEX64 buf1, buf2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_ConvertVFListAbsPosToVfileAbsPos");

    /* get index and VFData of last started vfile past listAbsTime */
    sysStatus = MFS_STORAGE_VFListFindVfileMatchForAbsolutePosition(VFListId, listAbsTime, NULL, &vfile_index, &VFListVFData);
    XDEBUG_IF_WARN_1(sysStatus, "no vfile found in list VFListId=%#x", VFListId);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(VFListVFData.dbConId, VFListVFData.vfileId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x", VFListVFData.vfileId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileBoundaries(VFListVFData.dbConId, &vfileData, &start, &end);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* calc offset into vfile from original absolute */
        XI64Sub(&offset, listAbsTime, &VFListVFData.absTime);

        XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, listAbsTime=%s, absTime=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(listAbsTime, buf1),
            MFS_UTIL_XI64ToChar(&VFListVFData.absTime, buf2));

        /* add offset to original start to get vfile absolute time */
        XI64Add(&temp64, &offset, &VFListVFData.origMdiStartTime);

        XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, offset=%s, origMdiStartTime=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(&offset, buf1),
            MFS_UTIL_XI64ToChar(&VFListVFData.origMdiStartTime, buf2));

        if (XI64GR(&start, &temp64)) /* if before vfile start not within vfile */
        {
            XDEBUG_ERR2_2("time before start=%s temp=%s",
                MFS_UTIL_XI64ToChar(&start, buf1), MFS_UTIL_XI64ToChar(&temp64, buf2));
            sysStatus = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;
        }

        if (XI64GR(&temp64, &end)) /* if after vfile end not within vfile */
        {
            XDEBUG_ERR2_2("time after end=%s temp=%s",
                MFS_UTIL_XI64ToChar(&end, buf1), MFS_UTIL_XI64ToChar(&temp64, buf2));
            sysStatus = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XI64Set(vfileAbsTime, &temp64);
        *pVfile_index = vfile_index;

        XDEBUG_TRACE1_3("VFListId=%#x, index=%d, vfileAbsTime=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(vfileAbsTime, buf1));
    }

    return sysStatus;
}




SYSTEM_STATUS MFSALG_ConvertVFListAbsBytesToVFListAbsPos(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                      MFS_STORAGE_ENTITY_ID VFListId,
                                                      const XI64 *listAbsBytes,
                                                      XI64 *listAbsTime)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA shrecData;
    MFS_STORAGE_VFLIST_VFILE_DATA VFListVFData;
    uint32_t vfile_index = 0U;
    XI64 bytes, absTime, tmp64;

#ifdef MFS_XDEBUG
    MFS_HEX64 buf1, buf2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_ConvertVFListAbsBytesToVFListAbsPos");

    /* get index and VFData of last started vfile past listAbsBytes */
    sysStatus = MFS_STORAGE_VFListFindVfileMatchForAbsolutePosition(VFListId, NULL, listAbsBytes, &vfile_index, &VFListVFData);
    XDEBUG_IF_WARN_1(sysStatus, "no vfile found in list VFListId=%#x", VFListId);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(VFListVFData.dbConId, VFListVFData.vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetShrecData failed for shrecId=%#x", VFListVFData.vfileShrecId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XI64Sub(&bytes, listAbsBytes, &VFListVFData.absBytes);

        XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, listAbsBytes=%s, absBytes=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(listAbsBytes, buf1),
            MFS_UTIL_XI64ToChar(&VFListVFData.absBytes, buf2));

        XI64Add(&bytes, &bytes, &VFListVFData.origMdiStartBytes);

        XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, bytes=%s, origMdiStartBytes=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(&bytes, buf1),
            MFS_UTIL_XI64ToChar(&VFListVFData.origMdiStartBytes, buf2));

        /* convert vfile bytes to vfile abs time */
        sysStatus = MFSALG_ConvertBytesToAbsTime(VFListVFData.dbConId, &shrecData, bytes, &absTime);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSALG_ConvertBytesToAbsTime failed for VFListId=%#x, vfile_index=%d", VFListId, vfile_index);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* convert vfile abs time to list abs time */
    {
        XI64Sub(&tmp64, &absTime, &VFListVFData.origMdiStartTime);

        XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, absTime=%s, origMdiStartTime=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(&absTime, buf1),
            MFS_UTIL_XI64ToChar(&VFListVFData.origMdiStartTime, buf2));

        XI64Add(listAbsTime, &VFListVFData.absTime, &tmp64);

        XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, tmp64=%s, absTime=%s",
                VFListId, vfile_index, MFS_UTIL_XI64ToChar(&tmp64, buf1),
                MFS_UTIL_XI64ToChar(&VFListVFData.absTime, buf2));

        XDEBUG_TRACE1_3("VFListId=%#x, vfile_index=%d, listAbsBytes=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(listAbsBytes, buf1));
    }

    return sysStatus;
}





SYSTEM_STATUS MFSALG_ConvertVFListAbsPosToVFListOffset(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                      MFS_STORAGE_ENTITY_ID VFListId,
                                                      const XI64 *listAbsTime,
                                                      MSM_REF_POINT toRefPoint,
                                                      MSM_VFILE_POSITION *pVfilePos)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFLIST_VFILE_DATA VFListVFData;
    MFS_STORAGE_VFILE_DATA vfileData;
    uint32_t vfile_index = 0U;
    XI64 temp64, trim, start, end, offset;

#ifdef MFS_XDEBUG
    MFS_HEX64 buf1, buf2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_ConvertVFListAbsPosToVFListOffset");

    if (MSM_REF_POINT_VFLIST_END == toRefPoint) /* if from end get last vfile */
    {
        /* get index and VFData of last started vfile */
        sysStatus = MFS_STORAGE_VFListFindVfileMatchForAbsolutePosition(VFListId, NULL, NULL, &vfile_index, &VFListVFData);
        XDEBUG_IF_WARN_1(sysStatus, "no vfile found in list VFListId=%#x", VFListId);
    }
    else /* get first */
    {
        sysStatus = MFS_STORAGE_VFListGetVFData(VFListId, vfile_index, &VFListVFData);
        XDEBUG_IF_WARN_1(sysStatus, "no vfile found in list VFListId=%#x", VFListId);
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(VFListVFData.dbConId, VFListVFData.vfileId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x", VFListVFData.vfileId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileBoundaries(VFListVFData.dbConId, &vfileData, &start, &end);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        switch (toRefPoint)
        {
        case MSM_REF_POINT_VFLIST_START:
            /* calc trim difference */
            XI64Sub(&trim, &start, &VFListVFData.origMdiStartTime);

            XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, start=%s, origMdiStartTime=%s",
                VFListId, vfile_index, MFS_UTIL_XI64ToChar(&start, buf1),
                MFS_UTIL_XI64ToChar(&VFListVFData.origMdiStartTime, buf2));

            XI64Sub(&temp64, listAbsTime, &VFListVFData.absTime);

            XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, listAbsTime=%s, absTime=%s",
                VFListId, vfile_index, MFS_UTIL_XI64ToChar(listAbsTime, buf1),
                MFS_UTIL_XI64ToChar(&VFListVFData.absTime, buf2));

            XI64Sub(&offset, &temp64, &trim);

            XI64_to_xint64_t(&offset, &pVfilePos->offset);
            pVfilePos->relative_to = toRefPoint;

            XDEBUG_TRACE1_3("VFListId=%#x, vfile_index=%d, offset=%s",
                VFListId, vfile_index, MFS_UTIL_XI64ToChar(&offset, buf1));

            break;

        case MSM_REF_POINT_VFLIST_END:

            XI64Sub(&offset, &VFListVFData.origMdiStartTime, &end);

            XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, end=%s, origMdiStartTime=%s",
                VFListId, vfile_index, MFS_UTIL_XI64ToChar(&end, buf1),
                MFS_UTIL_XI64ToChar(&VFListVFData.origMdiStartTime, buf2));


            XI64Sub(&temp64, listAbsTime, &VFListVFData.absTime);

            XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, listAbsTime=%s, absTime=%s",
                VFListId, vfile_index, MFS_UTIL_XI64ToChar(listAbsTime, buf1),
                MFS_UTIL_XI64ToChar(&VFListVFData.absTime, buf2));

            XI64Add(&offset, &temp64, &offset);

            XI64_to_xint64_t(&offset, &pVfilePos->offset);
            pVfilePos->relative_to = toRefPoint;

            XDEBUG_TRACE1_3("VFListId=%#x, vfile_index=%d, offset=%s",
                VFListId, vfile_index, MFS_UTIL_XI64ToChar(&offset, buf1));

            break;

        default:
            XDEBUG_ERR2_1("Wrong ref point=%d", toRefPoint);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }
    }

    return sysStatus;
}


SYSTEM_STATUS MFSALG_ConvertVfileAbsPosToVFListAbsPos(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                      MFS_STORAGE_ENTITY_ID VFListId,
                                                      const XI64 *vfile_absTime,
                                                      MFS_STORAGE_DB_CONTEXT_ID vfileDbConId,
                                                      MFS_STORAGE_ENTITY_ID vfileId,
                                                      uint32_t *pVfile_index,
                                                      XI64 *listAbsTime)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFLIST_VFILE_DATA VFListVFData;
#ifdef MFS_XDEBUG
    MFS_HEX64 buf1, buf2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_ConvertVfileAbsPosToVFListAbsPos");

    /* find the vfile in the list and get the data */
    sysStatus = MFS_STORAGE_VFListGetVFDataByVfileId(VFListId, vfileDbConId, vfileId, pVfile_index, &VFListVFData);
    XDEBUG_IF_WARN_2(sysStatus, "no vfile found in list VFListId=%#x, vfileId=%#x", VFListId, vfileId);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* convert from vfile unit to list absolute time */
        XI64Sub(listAbsTime, vfile_absTime, &VFListVFData.origMdiStartTime);

        XDEBUG_TRACE1_3("VFListId=%#x, vfile_absTime=%s, origMdiStartTime=%s",
            VFListId, MFS_UTIL_XI64ToChar(vfile_absTime, buf1),
            MFS_UTIL_XI64ToChar(&VFListVFData.origMdiStartTime, buf2));

        XI64Add(listAbsTime, &VFListVFData.absTime, listAbsTime);

        XDEBUG_TRACE1_2("VFListId=%#x, listAbsTime=%s",
            VFListId, MFS_UTIL_XI64ToChar(listAbsTime, buf1));
    }

    return sysStatus;
}




SYSTEM_STATUS MFSALG_ConvertVFListAbsPosToVFListBytes(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                      MFS_STORAGE_ENTITY_ID VFListId,
                                                      const XI64 *listAbsTime,
                                                      XI64 *listAbsBytes)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA vfileData;
    MFS_STORAGE_SHREC_DATA shrecData;
    MFS_STORAGE_VFLIST_VFILE_DATA VFListVFData;
    uint32_t vfile_index = 0U;
    XI64 absTime, absBytes, tmp64;

#ifdef MFS_XDEBUG
    MFS_HEX64 buf1, buf2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_ConvertVFListAbsPosToVFListBytes");

    /* get index and VFData of last started vfile past listAbsTime */
    sysStatus = MFS_STORAGE_VFListFindVfileMatchForAbsolutePosition(VFListId, listAbsTime, NULL, &vfile_index, &VFListVFData);
    XDEBUG_IF_WARN_1(sysStatus, "no vfile found in list VFListId=%#x", VFListId);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(VFListVFData.dbConId, VFListVFData.vfileId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x", VFListVFData.vfileId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(VFListVFData.dbConId, vfileData.vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetShrecData failed for shrecId=%#x", vfileData.vfileShrecId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XI64Sub(&absTime, listAbsTime, &VFListVFData.absTime);

        XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, listAbsTime=%s, absTime=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(listAbsTime, buf1),
            MFS_UTIL_XI64ToChar(&VFListVFData.absTime, buf2));

        XI64Add(&absTime, &absTime, &VFListVFData.origMdiStartTime); /* vfile abs time */

        XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, absTime=%s, origMdiStartTime=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(&absTime, buf1),
            MFS_UTIL_XI64ToChar(&VFListVFData.origMdiStartTime, buf2));

       /* convert vfile abs time to vfile abs bytes */
       sysStatus = MFSALG_ConvertAbsTimeToBytes(VFListVFData.dbConId, &shrecData, absTime, &absBytes);
       XDEBUG_IF_ERROR_2(sysStatus, "MFSALG_ConvertAbsTimeToBytes failed for VFListId=%#x, vfile_index=%d", VFListId, vfile_index);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* vfile abs bytes to vfile offset bytes */
        XI64Sub(&tmp64, &absBytes, &VFListVFData.origMdiStartBytes);

        XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, absBytes=%s, origMdiStartBytes=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(&absBytes, buf1),
            MFS_UTIL_XI64ToChar(&VFListVFData.origMdiStartBytes, buf2));

        /* to list abs bytes */
        XI64Add(listAbsBytes, &tmp64, &VFListVFData.absBytes);

        XDEBUG_TRACE1_4("VFListId=%#x, vfile_index=%d, tmp64=%s, absBytes=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(&tmp64, buf1),
            MFS_UTIL_XI64ToChar(&VFListVFData.absBytes, buf2));

        XDEBUG_TRACE1_3("VFListId=%#x, vfile_index=%d, listAbsBytes=%s",
            VFListId, vfile_index, MFS_UTIL_XI64ToChar(listAbsBytes, buf1));
    }

    return sysStatus;
}

/* Conversion assumes the only the first vfile in the list is trimmed and
   only the last is recording.  Vfiles in a list cannot be extended unless it is the
   only vfile in the list.  vfile recording can start before and after it is added to the
   list.  If a vfile in the list has not started recording that is assumed to be the
   end of the list.  Also vfiles should also not be removed from the middle of the list.
   vfiles in list are also assumed not to overlap with others in the same list. */
SYSTEM_STATUS MSM_ALGEBRA_VFList_Convert(MFS_STORAGE_DB_CONTEXT_ID          VFListDbConId,
                                         MFS_STORAGE_ENTITY_ID              VFListId,
                                         MSM_UNITS                          from_unit,
                                         MSM_REF_POINT                      fromRefPoint,
                                         MFS_STORAGE_DB_CONTEXT_ID          vfileDbConId,
                                         MFS_STORAGE_ENTITY_ID              vfileId,
                                         MSM_UNITS                          to_units,
                                         MSM_REF_POINT                      toRefPoint,
                                         MSM_POSITION                       *pPosition,
                                         uint32_t                           *pVfile_index)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA vfileData;
    MFS_STORAGE_VFLIST_VFILE_DATA VFListVFData;
    uint32_t vfile_index = 0U;
    uint32_t vfile_count = 0U;
    MSM_VFILE_POSITION vfile_pos;
    XI64 listAbsTime, listAbsBytes, vfile_absTime;
    MSM_POSITION msm_pos;
    MSM_UNITS msm_pos_to_units;

#ifdef MFS_XDEBUG
    MFS_HEX64 buf1;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MSM_ALGEBRA_VFList_Convert");

    XI64SetLong(&listAbsTime, 0, 0U);
    XI64SetLong(&listAbsBytes, 0, 0U);
    XI64SetLong(&vfile_absTime, 0, 0U);


    sysStatus = MFS_STORAGE_VFListGetVfileCount (VFListId, &vfile_count);
    XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_VFListGetVfileCount failed for VFListId=%d", VFListId);

    XDEBUG_TRACE1_7("VFListId=%#x, from_unit=%#x, fromRefPoint=%d, vfileId=%#x, to_units=%#x, toRefPoint=%d vfile_count=%d",
        VFListId, from_unit, fromRefPoint, vfileId, to_units, toRefPoint, vfile_count);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (0U == vfile_count) /* if empty */
        {
            XDEBUG_ERR2_0("Empty VFList");
            sysStatus = MSM_MFS_STATUS_RECORD_NOT_STARTED;
        }
        else
        {
            sysStatus = MFS_STORAGE_VFListGetVFData(VFListId, 0U, &VFListVFData);
            XDEBUG_IF_WARN_1(sysStatus, "no vfile found in list VFListId=%#x", VFListId);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* check first vfile has started - error if it has not */
                if (MFSUTIL_IsInvalid64(VFListVFData.origMdiStartTime))
                {
                    XDEBUG_WARN1_0("Record not started.");
                    sysStatus = MSM_MFS_STATUS_RECORD_NOT_STARTED;
                }
            }
        }
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        switch (from_unit)
        {
        case MSM_UNIT_VFLIST_OFFSET:

            vfile_pos.relative_to = fromRefPoint;
            vfile_pos.offset = pPosition->vfile_offset_msec.offset;

            /* convert to list absolute time */
            sysStatus = MFSALG_ConvertVFListOffsetToVFListAbsPos(VFListDbConId, VFListId,
                            &vfile_pos, &listAbsTime);

            XDEBUG_TRACE1_2("VFLIST_OFFSET VFListId=%#x, listAbsTime=%s",
                VFListId, MFS_UTIL_XI64ToChar(&listAbsTime, buf1));
            break;

        case MSM_UNIT_VFLIST_ABS_POSITION:
            xint64_t_to_XI64(&pPosition->abs_position_msec, &listAbsTime);

            XDEBUG_TRACE1_2("VFLIST_ABS_POS VFListId=%#x, listAbsTime=%s",
                VFListId, MFS_UTIL_XI64ToChar(&listAbsTime, buf1));
            break;

        case MSM_UNIT_VFLIST_ABS_BYTES:
            xint64_t_to_XI64(&pPosition->abs_bytes, &listAbsBytes);

            sysStatus = MFSALG_ConvertVFListAbsBytesToVFListAbsPos(VFListDbConId, VFListId,
                            &listAbsBytes, &listAbsTime);

            XDEBUG_TRACE1_2("VFLIST_ABS_BYTES VFListId=%#x, listAbsTime=%s",
                VFListId, MFS_UTIL_XI64ToChar(&listAbsTime, buf1));
            break;

        /* vfile units */
        case MSM_UNIT_V_OFFSET:
        case MSM_UNIT_ABS_POSITION:
        case MSM_UNIT_ABS_BYTES:
        case MSM_UNIT_UTC:
            {
                memcpy(&msm_pos, pPosition, sizeof(MSM_POSITION));

                sysStatus = MFS_STORAGE_GetVfileData(vfileDbConId, vfileId, &vfileData);
                XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x", vfileId);

                if (SYSTEM_STATUS_IS_OK(sysStatus)) /* from any vfile unit to vfile abs pos */
                {
                    sysStatus = MSM_ALGEBRA_VFile_Convert(vfileDbConId, &vfileData,
                                                    from_unit, fromRefPoint,
                                                    MSM_UNIT_ABS_POSITION, MSM_REF_POINT_POSITION,
                                                    &msm_pos);
                }

                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    /* store vfile absolute time */
                    xint64_t_to_XI64(&msm_pos.abs_position_msec, &vfile_absTime);

                    /* convert vfile abs time to list abs time */
                    sysStatus = MFSALG_ConvertVfileAbsPosToVFListAbsPos(VFListDbConId, VFListId,
                        &vfile_absTime, vfileDbConId, vfileId, &vfile_index, &listAbsTime);
                }

                break;
            }

        default:
            XDEBUG_ERR2_1("Invalid/unsupported unit %#x.", from_unit);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }
    }


    /* any vfile units requested */
    msm_pos_to_units = ((MSM_UNIT_V_OFFSET | MSM_UNIT_ABS_POSITION | MSM_UNIT_UTC | MSM_UNIT_ABS_BYTES) & to_units);

    /* if vfile units requested - get them from a vfile absolute position */
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (0U != msm_pos_to_units))
    {
        switch (from_unit)
        {
        case MSM_UNIT_VFLIST_OFFSET:
        case MSM_UNIT_VFLIST_ABS_POSITION:
        case MSM_UNIT_VFLIST_ABS_BYTES:
            /* convert vflist absolute time to vfile abs time and get vfile index */
            sysStatus = MFSALG_ConvertVFListAbsPosToVfileAbsPos(VFListDbConId, VFListId,
                             &listAbsTime, &vfile_absTime, &vfile_index);

            if (SYSTEM_STATUS_IS_OK(sysStatus))/* get vfile id  */
            {
                sysStatus = MFS_STORAGE_VFListGetVfileIdByIndex (VFListId, vfile_index, &vfileDbConId, &vfileId);
                XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVfileByIndex failed for VFListId=%d vfile_index=%d",
                    VFListId, vfile_index);
            }

            break;

        default: /* vfile unit - already have vfile id, vfile index and vfile abs time. */
            break;
        }

        /* set vfile absolute */
        XI64_to_xint64_t(&vfile_absTime, &msm_pos.abs_position_msec);

        XDEBUG_TRACE1_2("VFListId=%#x, vfile_absTime=%s",
            VFListId, MFS_UTIL_XI64ToChar(&vfile_absTime, buf1));

        /* get current vfile data */
        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_STORAGE_GetVfileData(vfileDbConId, vfileId, &vfileData);
            XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x", vfileId);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_ALGEBRA_VFile_Convert(vfileDbConId, &vfileData,
                                            MSM_UNIT_ABS_POSITION, MSM_REF_POINT_POSITION,
                                            msm_pos_to_units, toRefPoint,
                                            &msm_pos);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            *pVfile_index = vfile_index;

            if (MSM_UNIT_ABS_POSITION & msm_pos_to_units)
            {
                pPosition->abs_position_msec = msm_pos.abs_position_msec;
            }

            if (MSM_UNIT_V_OFFSET & msm_pos_to_units)
            {
                pPosition->vfile_offset_msec = msm_pos.vfile_offset_msec;
            }

            if (MSM_UNIT_ABS_BYTES & msm_pos_to_units)
            {
                pPosition->abs_bytes = msm_pos.abs_bytes;
            }

            if (MSM_UNIT_UTC & msm_pos_to_units)
            {
                pPosition->utc = msm_pos.utc;
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MSM_UNIT_VFLIST_ABS_POSITION & to_units))
    {
        /* store list absolute time in MSM_POSITION struct */
        XI64_to_xint64_t(&listAbsTime, &pPosition->abs_position_msec);

        XDEBUG_TRACE1_2("VFListId=%#x, listAbsTime=%s",
            VFListId, MFS_UTIL_XI64ToChar(&listAbsTime, buf1));
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MSM_UNIT_VFLIST_OFFSET & to_units))
    {
        /* convert to VFList offset */
        sysStatus = MFSALG_ConvertVFListAbsPosToVFListOffset(VFListDbConId,
                                                              VFListId,
                                                              &listAbsTime,
                                                              toRefPoint,
                                                              &pPosition->vfile_offset_msec);
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MSM_UNIT_VFLIST_ABS_BYTES & to_units))
    {
        /* convert to VFList absolute bytes */
        sysStatus = MFSALG_ConvertVFListAbsPosToVFListBytes(VFListDbConId,
                                                              VFListId,
                                                              &listAbsTime,
                                                              &listAbsBytes);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            /* store list absolute bytes in MSM_POSITION struct */
            XI64_to_xint64_t(&listAbsBytes, &pPosition->abs_bytes);

            XDEBUG_TRACE1_2("VFListId=%#x, listAbsBytes=%s",
                VFListId, MFS_UTIL_XI64ToChar(&listAbsBytes, buf1));
        }
    }

    return sysStatus;
}

static SYSTEM_STATUS MFSALG_SortVFListIndex(const MFS_STORAGE_VFLIST_DATA *pVFListData, uint32_t *srtIdx)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    uint32_t i, j, tmp;
    uint32_t count = pVFListData->vfile_count;
    XBOOL    origMdiStartBytesLoopInvalid_I;
    XBOOL    origMdiStartBytesLoopInvalid_J;
    XBOOL    origMdiStartBytes_I_Greater_J;

    /* init the index */
    for (i = 0U; (i < count); i++)
    {
        srtIdx[i] = i;
    }

    for (i = 0U; i < count; i++)
    {
        for (j = i+1U; j < count; j++)
        {
            if (pVFListData->pVFData[srtIdx[i]].vfileShrecId > pVFListData->pVFData[srtIdx[j]].vfileShrecId)
            {
                /* swap */
                tmp = srtIdx[i];
                srtIdx[i] = srtIdx[j];
                srtIdx[j] = tmp;
            }
            else
            {
                origMdiStartBytesLoopInvalid_I = MFSUTIL_IsInvalid64(pVFListData->pVFData[srtIdx[i]].origMdiStartBytes);
                origMdiStartBytesLoopInvalid_J = MFSUTIL_IsInvalid64(pVFListData->pVFData[srtIdx[j]].origMdiStartBytes);
                origMdiStartBytes_I_Greater_J  = XI64GR(&pVFListData->pVFData[srtIdx[i]].origMdiStartBytes, &pVFListData->pVFData[srtIdx[j]].origMdiStartBytes);

                /* swap if same shrec and ((i=-1) or (j!=-1 and i > j)) */
                if ((pVFListData->pVFData[srtIdx[i]].vfileShrecId == pVFListData->pVFData[srtIdx[j]].vfileShrecId) &&
                    (origMdiStartBytesLoopInvalid_I || ((XFALSE == origMdiStartBytesLoopInvalid_J) && origMdiStartBytes_I_Greater_J)))
                {
                    /* swap */
                    tmp = srtIdx[i];
                    srtIdx[i] = srtIdx[j];
                    srtIdx[j] = tmp;
                }
            }
        }
    }

    return sysStatus;
}



static SYSTEM_STATUS MFSALG_CalcOverlap(MFS_STORAGE_ENTITY_ID shrecId, const XI64 *boundaryStartBytes, const XI64 *boundaryEndBytes,
                                 const MFS_STORAGE_VFLIST_DATA *pVFListData, const uint32_t *srtIdx, XI64 *pSharedBytes)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    uint32_t i;
    uint32_t count = pVFListData->vfile_count;
    XI64 startBytes, endBytes;
    XI64 overlapBytesStart, overlapBytesEnd;
    XI64 unionBytesOfVfile, sharedBytes;
    MFS_STORAGE_VFLIST_VFILE_DATA *pVFData = NULL;
    MFS_STORAGE_VFILE_DATA vfileData;
    bool overlap = false;
    XBOOL startBytesGreaterBoundaryStart;
    XBOOL boundaryEndBytesGreaterStart;
    XBOOL endBytesGreaterBoundaryStart;
    XBOOL boundaryEndBytesGreaterEnd;
    XBOOL boundaryStartBytesGreaterStart;
    XBOOL endBytesGreaterBoundaryEnd;
    XBOOL keepSearching = XTRUE;

    XDEBUG_DEFINE_FUNC_INFO("MFSALG_CalcOverlap");

    XI64SetLong(&sharedBytes, 0, 0U);
    XI64Set(&overlapBytesStart, boundaryStartBytes);
    XI64Set(&overlapBytesEnd, boundaryStartBytes);

    for (i = 0U; (i < count) && keepSearching; i++)
    {
        pVFData = &pVFListData->pVFData[srtIdx[i]];

        /* if on the same shrec */
        if (pVFData->vfileShrecId == shrecId)
        {
            sysStatus = MFS_STORAGE_GetVfileData(pVFData->dbConId, pVFData->vfileId, &vfileData);
            XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x", pVFData->vfileId);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFSUTIL_GetVfileBytesBoundaries(pVFData->dbConId, &vfileData, &startBytes, &endBytes);

                /* if the vfile has not started */
                if (MSM_MFS_STATUS_RECORD_NOT_STARTED == sysStatus)
                {
                    sysStatus = MSM_MFS_STATUS_OK;
                    break; /* exclude it and finish search due to sort order */
                }
            }

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                startBytesGreaterBoundaryStart = XI64GE(&startBytes, boundaryStartBytes);
                boundaryEndBytesGreaterStart   = XI64GE(boundaryEndBytes, &startBytes);
                endBytesGreaterBoundaryStart   = XI64GE(&endBytes, boundaryStartBytes);
                boundaryEndBytesGreaterEnd     = XI64GE(boundaryEndBytes, &endBytes);
                boundaryStartBytesGreaterStart = XI64GE(boundaryStartBytes, &startBytes);
                endBytesGreaterBoundaryEnd     = XI64GE(&endBytes, boundaryEndBytes);

                overlap = true;

                /* check if start >= boundaryStartBytes and start <= boundaryEndBytes (start between) */
                if (startBytesGreaterBoundaryStart && boundaryEndBytesGreaterStart)
                {
                    /* overlap */
                }
                /* check if end >= boundaryStartBytes and end2 <= boundaryEndBytes (end between) */
                else if (endBytesGreaterBoundaryStart && boundaryEndBytesGreaterEnd)
                {
                    /* overlap */
                }
                /* check if start <= boundaryStartBytes and end >= boundaryEndBytes (span) */
                else if (boundaryStartBytesGreaterStart && endBytesGreaterBoundaryEnd)
                {
                    /* overlap */
                }
                else /* no overlap */
                {
                    overlap = false;
                }

                if (true == overlap) /* if overlap calculate the amount (based on MFSALG_CalculateUnionBytes) */
                {
                    if (XI64GR(&startBytes, &overlapBytesStart))
                    {
                        XI64Set(&overlapBytesStart, &startBytes);
                    }

                    if (XI64GR(&endBytes, &overlapBytesEnd))
                    {
                         XI64Set(&overlapBytesEnd, MIN64(boundaryEndBytes, &endBytes));
                    }

                    if (XI64GR(&overlapBytesEnd, &overlapBytesStart))
                    {
                        XI64Sub(&unionBytesOfVfile, &overlapBytesEnd, &overlapBytesStart);
                        XI64Add(&sharedBytes, &sharedBytes, &unionBytesOfVfile);
                    }

                    XI64Set(&overlapBytesStart, &overlapBytesEnd);
                }
            }
        }
        else if (pVFData->vfileShrecId > shrecId)
        {
            keepSearching = XFALSE;
            /* finish searching if shrec id is greater since it is sorted by shrec id */
        }
        else
        {
            /* keep looking for a matching shrec id */
        }

        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            keepSearching = XFALSE;
        }
    } /* end of for */

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XI64Set(pSharedBytes, &sharedBytes);
    }

    return sysStatus;
}



SYSTEM_STATUS MFS_ALGEBRA_GetVFListVolumeBytes(MFS_STORAGE_DB_CONTEXT_ID            VFListDbConId,
                                               MFS_STORAGE_ENTITY_ID                VFListId1,
                                               MFS_STORAGE_ENTITY_ID                VFListId2,
                                               MSM_MFS_SIZE_OPERATIONS              op_size,
                                               XI64                                 *pTotalBytes,
                                               XI64                                 *pSharedBytes)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA         *pVFListData1 = NULL;
    MFS_STORAGE_VFLIST_DATA         *pVFListData2 = NULL;
    MFS_STORAGE_VFLIST_VFILE_DATA   *pVFData = NULL;
    MFS_STORAGE_VFILE_DATA          vfileData;
    uint32_t vfile_count1 = 0U, vfile_count2 = 0U;
    uint32_t i = 0U;
    XI64 tmp64, totalBytes, sharedBytes;
    XI64 startBytes;
    XI64 endBytes;
    uint32_t *pSortIndex = NULL;
    bool skip = false;

    XDEBUG_DEFINE_FUNC_INFO("MFS_ALGEBRA_GetVFListVolumeBytes");

    XI64SetLong(&totalBytes, 0, 0U);
    XI64SetLong(&sharedBytes, 0, 0U);

    /* get sort index mem */
    pSortIndex = MFS_STORAGE_VFListGetSortIndex();

    sysStatus = MFS_STORAGE_GetVFListData(VFListDbConId, VFListId1, &pVFListData1);
    XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVFListData failed for VFListId=%#x", VFListId1);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        vfile_count1 = pVFListData1->vfile_count;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (0U != vfile_count1) && (MFS_STORAGE_ENTITY_ID_INVALID != VFListId2))
    {
        sysStatus = MFS_STORAGE_GetVFListData(VFListDbConId, VFListId2, &pVFListData2);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVFListData failed for VFListId=%#x", VFListId2);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            vfile_count2 = pVFListData2->vfile_count;
        }
    }


    /* if there is a second list to calc overlap - create a sorted index */
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (0U != vfile_count2))
    {
        /* sort the index based on order (shrecId, startBytes) */
        sysStatus = MFSALG_SortVFListIndex(pVFListData2, pSortIndex);
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVFData = pVFListData1->pVFData;

        for (i = 0U; (i < vfile_count1) && SYSTEM_STATUS_IS_OK(sysStatus); i++)
        {
            skip = false;

            sysStatus = MFS_STORAGE_GetVfileData(pVFData->dbConId, pVFData->vfileId, &vfileData);
            XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x", pVFData->vfileId);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFSUTIL_GetVfileBytesBoundaries(pVFData->dbConId, &vfileData, &startBytes, &endBytes);

                if (MSM_MFS_STATUS_RECORD_NOT_STARTED == sysStatus)
                {
                    sysStatus = MSM_MFS_STATUS_OK;
                    skip = true; /* if not started skip it */
                }
            }

            /* if vfile has started then count it */
            if (SYSTEM_STATUS_IS_OK(sysStatus) && (false == skip))
            {
                /* get total bytes for the vfile */
                XI64Sub(&tmp64, &endBytes, &startBytes);
                XI64Add(&totalBytes, &totalBytes, &tmp64);

                if (0U != vfile_count2)
                {
                    /* get overlap amount - assumes vfiles do not overlap with others on the same list */
                    sysStatus = MFSALG_CalcOverlap(pVFData->vfileShrecId,
                        &startBytes, &endBytes, pVFListData2, pSortIndex, &tmp64);

                    if (SYSTEM_STATUS_IS_OK(sysStatus))
                    {
                        XI64Add(&sharedBytes, &sharedBytes, &tmp64);
                    }
                }
            }
            pVFData++;
        }

        XI64Set(pTotalBytes, &totalBytes);
        XI64Set(pSharedBytes, &sharedBytes);
    }

    return sysStatus;
}

