#include "mfs_gc.h"
#include "msm_mfs.h"
#include "mfs_util.h"
#include "mfs_common.h"
#include "mfs_algebra.h"
#include "mfs_low_internal.h"
#include "msm_mfs_internal.h"
#include "msm_pfm.h"
#include "mfs_reboot.h"
#include "xi64_conversion.h"

/* Do not put any includes after #include "MFS_cunit_switch.h" */
#ifdef MFS_ENABLE_MOCK
#include "MFS_cunit_switch.h"
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MFS_GC_FILE_ID, "MFS_GC");

static XBOOL MFSGC_GetIntersection(const MFS_GC_SEGMENT_INFO *seg1,
                                   const MFS_GC_SEGMENT_INFO *seg2,
                                   MFS_GC_SEGMENT_INFO *result);

static SYSTEM_STATUS MFSGC_GetNextHole(MFS_GC_SESSION *gcSession,
                                       MFS_GC_SEGMENT_INFO *nextHole,
                                       XBOOL *isFound);

static SYSTEM_STATUS MFSGC_ReportToPFM (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                        MFS_STORAGE_ENTITY_ID                shrecId,
                                        const MFS_GC_SEGMENT_INFO           *newHole,
                                        const MFS_GC_SEGMENT_INFO           *totalHole);

static SYSTEM_STATUS MFSGC_ReportVfileHole (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                            MFS_STORAGE_ENTITY_ID                shrecId,
                                            const MFS_GC_SESSION                *gcSession,
                                            const MFS_GC_SEGMENT_INFO           *vfileHole);

static SYSTEM_STATUS MFSGC_StorePFMReportForPowerFailure (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                          MFS_STORAGE_ENTITY_ID              shrecId,
                                                          const MFS_GC_SEGMENT_INFO         *result);

typedef void (*tReportNewHole)(const XI64 *newStart, const XI64 *newEnd,
                  const XI64 *totalStart, const XI64 *totalEnd);

tReportNewHole reportNewVfileHoleFunc = NULL;
tReportNewHole reportNewSegHoleFunc = NULL;

static XBOOL isPFMOpen;

/*=============================================================================*/


/* This function is called when deleting or trimming a vfile */
SYSTEM_STATUS MFSGC_CheckNewHoles (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                   MFS_STORAGE_ENTITY_ID                 shrecId,
                                   const MFS_GC_SEGMENT_INFO            *removedSegment)
{
    SYSTEM_STATUS           status = MSM_MFS_STATUS_OK;
    MFS_GC_SESSION          gcSession;
    MFS_GC_SEGMENT_INFO     totalHole, newHole;
    MFS_STORAGE_SHREC_DATA  shrecData;
    XBOOL                   isFound = XFALSE;
#ifdef MFS_XDEBUG
    MFS_HEX64               buf1, buf2;
#endif
    XDEBUG_DEFINE_FUNC_INFO("MFSGC_CheckNewHoles");

    XDEBUG_TRACE1_4("shrecId=%#x, dbConId=%d, start=%s, end=%s", shrecId, dbConId,
        MFS_UTIL_XI64ToChar(&(removedSegment->startTime), buf1),
        MFS_UTIL_XI64ToChar(&(removedSegment->endTime), buf2));

    status = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
    XDEBUG_IF_ERROR_1(status, " MFS_STORAGE_GetShrecData failed for shrecId=%d",
            shrecId);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
        {
            XDEBUG_TRACE1_1("shrecId=%#x is legacy, return !", shrecId);
        }

        else
        {
            status = MFSGC_BuildShrecGCInfo(dbConId, shrecId, &gcSession);
            XDEBUG_IF_ERROR_1(status, "MFSGC_BuildShrecGCInfo failed for shrecId %#x", shrecId);


            /* 2.  Scan all holes and check them with the new hole */
            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = MFSGC_GetNextHole(&gcSession, &totalHole, &isFound);

                /* set isPFMOPen to XFALSE.
                   If finally PFM is called and so a session is open, this boolean
                   will be set there to XTRUE and the session will be close here after
                   the loop below.
                */
                isPFMOpen = XFALSE;

                while ((isFound == XTRUE) && SYSTEM_STATUS_IS_OK(status))
                {
                    /* Get the intersection of two segments */
                    if (XTRUE == MFSGC_GetIntersection(removedSegment, &totalHole, &newHole))
                    {
                        if (reportNewVfileHoleFunc != NULL)
                        {
                            (*reportNewVfileHoleFunc)(&newHole.startTime, &newHole.endTime, &(totalHole.startTime), &(totalHole.endTime));
                        }

                        status = MFSGC_ReportVfileHole(dbConId, shrecId, &gcSession, &newHole);
                        XDEBUG_IF_ERROR_1(status, "MFSGC_ReportVfileHole failed for shrecId %#x", shrecId);
                    }
                    status = MFSGC_GetNextHole(&gcSession, &totalHole, &isFound);
                }
                XDEBUG_IF_ERROR_1(status, "MFSGC_GetNextHole failed for shrecId %#x", shrecId);

                if(isPFMOpen == XTRUE)
                {
                    status = PFM_CloseGCSession();
                    XDEBUG_IF_WARN_1(status, "PFM_CloseGCSession failed for shrecId %#x", shrecId);
                }


            }

            /* 3. Release the allocated session */
            MFSGC_FreeShrecGCInfo(&gcSession);
         }
    }

    return status;
}

/* Get all segments in the given boundaries */
/*  returns OK or GC_HOLE */
SYSTEM_STATUS MFSGC_GetMaxCloneRange (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                      MFS_STORAGE_ENTITY_ID              shrecId,
                                      const XI64                        *leftBoundary,
                                      const XI64                        *rightBoundary,
                                      XI64                              *start,
                                      XI64                              *end)
{
    SYSTEM_STATUS           status = MSM_MFS_STATUS_OK;
    SYSTEM_STATUS           tempStatus = MSM_MFS_STATUS_OK;
    int                     segNum=0;
    MFS_STORAGE_SHREC_SEGMENT_DATA  *segs;
#ifdef MFS_XDEBUG
    MFS_HEX64               buf1, buf2;
#endif
    int                     i;
    MFS_STORAGE_SHREC_DATA  shrecData;
    XI64                    shrecEndTime, left, right;
    XBOOL                   isAllocated = XFALSE;
    XBOOL                   startFound = XFALSE;
    XBOOL                   bStoreMdiIndex = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSGC_GetMaxCloneRange");

    status = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
    XDEBUG_IF_ERROR_2(status, "MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%d",shrecId, dbConId);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetPhysicalEnd(dbConId, &shrecData, bStoreMdiIndex, &shrecEndTime, NULL);
        XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetPhysicalEnd failed for dbConId=%d, shrecId %#x",dbConId, shrecId);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Limit the boundary by shrec end */
        XI64Set(&left,  MIN64(leftBoundary, &shrecEndTime));
        XI64Set(&right,  MIN64(rightBoundary, &shrecEndTime));
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_AllocateShrecSegmentsArray(dbConId, shrecId, &segs, &segNum, &isAllocated);
        XDEBUG_IF_ERROR_2(status, "MFSUTIL_AllocateShrecSegmentsArray failed for shrecId %#x, dbConId=%d", shrecId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        for (i=0; (i<segNum) && SYSTEM_STATUS_IS_OK(status); i++)
        {
            /* Find the beginning of the cloned vfile */
            if (startFound == XFALSE)
            {
                if (XTRUE == MFSUTIL_IsIntersected(&left, &right,
                    &segs[i].segStartTime, &segs[i].segEndTime))
                {
                    startFound = XTRUE;
                    XI64Set(start, MAX64(&segs[i].segStartTime, &left));
                }
            }

            /* Update Find the nearest point to the requested end */
            if ( XI64GR(&right, &segs[i].segStartTime) && (startFound == XTRUE))
            {
                XI64Set(end, MIN64(&right, &segs[i].segEndTime));
            }
        }

        if(startFound == XFALSE)
        {
            tempStatus = MSM_MFS_STATUS_GC_HOLE_REACHED;
        }
    }

    if (isAllocated == XTRUE)
    {
        MFSMemFree((void**)(&segs));
    }

    if (SYSTEM_STATUS_IS_OK(status) && (tempStatus == MSM_MFS_STATUS_GC_HOLE_REACHED))
    {
        XDEBUG_WARN1_0("Did not find any intersecting segment");
        status = tempStatus;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        XDEBUG_TRACE1_2("SegmentStart=%s, SegmentEnd=%s", MFS_UTIL_XI64ToChar(start, buf1),
            MFS_UTIL_XI64ToChar(end, buf2));
    }

    return status;
}


/* Get latest position in shrec with content */
/*  returns OK or GC_HOLE */
SYSTEM_STATUS MFSGC_GetEndContent (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                   MFS_STORAGE_ENTITY_ID                 shrecId,
                                   XBOOL                                *pNeedTruncation,
                                   XI64                                 *pTime,
                                   XI64                                 *pOffset)
{
    MFS_GC_SESSION    gcSession;
    SYSTEM_STATUS     status = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSGC_GetLatestVfileInShrek");

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSGC_BuildShrecGCInfo(dbConId, shrecId, &gcSession);
        XDEBUG_IF_ERROR_2(status, "MFSGC_BuildShrecGCInfo failed for shrecId %#x, dbConId=%d", shrecId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (gcSession.vfileNum == 0)
        {
            XDEBUG_ERR2_2("No vfiles with content in shrec %#x, dbConId=%d", shrecId, dbConId);
            status = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Get the boundaries of last vfile */
        *pTime = gcSession.vfiles[gcSession.vfileNum-1].endTime;
        *pOffset = gcSession.vfiles[gcSession.vfileNum-1].endBytes;

        if (XI64Equal(pTime, &(gcSession.shrecEndTime)) == XTRUE)
        {
            *pNeedTruncation = XFALSE;
        } else
        {
            *pNeedTruncation = XTRUE;
        }

        /* In case either shrec or one of its vfiles are still recording
         * return needTrunc=FALSE.  This should not happen but from the MFS point of
         * view it is not a problem so for the sake of robustness just return FALSE.
         */
        if (MFSUTIL_IsInvalid64(gcSession.shrecEndTime))
        {
            XDEBUG_ERR2_2("Shrec %#x, dbConId=%d is still recording. Return needTrunc=FALSE", shrecId, dbConId);
            *pNeedTruncation = XFALSE;
        }
        if (MFSUTIL_IsInvalid64(*pTime))
        {
            XDEBUG_ERR2_2("Some vfile is still recording on shrec %#x,dbConId=%d. Return needTrunc=FALSE", shrecId, dbConId);
            *pNeedTruncation = XFALSE;
        }
    }

    MFSGC_FreeShrecGCInfo(&gcSession);

    return status;
}

/*******************************************************************************/
SYSTEM_STATUS MFSGC_BuildShrecGCInfo (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                      MFS_STORAGE_ENTITY_ID              shrecId,
                                      MFS_GC_SESSION                    *gcSession)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    int           num = 0;
    XBOOL         isChanged;
    XBOOL         isAllocated = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSGC_BuildShrecGCInfo");

    XDEBUG_TRACE1_2("Start for shrecId = %#x, dbConId=%d", shrecId, dbConId);

    /* Init some data fields of the GC session */
    gcSession->curVfile = 0;
    gcSession->vfiles = NULL;
    gcSession->segs = NULL;
    XI64SetLong(&(gcSession->curHole.startTime), 0, 0U);
    XI64SetLong(&(gcSession->curHole.startBytes), 0, 0U);

    status = MFS_ALGEBRA_GetEndContent(dbConId, shrecId, &isChanged,
        &(gcSession->shrecEndTime), &(gcSession->shrecEndBytes));
    XDEBUG_IF_ERROR_0(status, "MFS_ALGEBRA_GetEndContent failed");

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Get number of vfiles in the shrec */

        status = MFS_STORAGE_GetNumForRequestById(dbConId, shrecId,
            MFS_STORAGE_REQUEST_TYPE_SHREC_VFILES,
            &num);

        XDEBUG_IF_ERROR_3(status, " MFS_STORAGE_GetNumForRequestById for shrecId=%#x, dbConId=%d, requestType=%d",
            shrecId, dbConId, MFS_STORAGE_REQUEST_TYPE_SHREC_VFILES);
    }

    /* Allocate memory for the list */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        gcSession->vfileNum = num;
        if (num > 0)
        {
            status = MFSMemAlloc((XULONG)num * sizeof(MFS_GC_SEGMENT_INFO),
                (void**)(&gcSession->vfiles));
            XDEBUG_IF_ERROR_1(status, " MFSMemAlloc failed to allocate MFS_GC_SEGMENT_INFO buffer of length=%d", num);
        } else
        {
            XDEBUG_ERR2_2("No vfiles in shrec %#x, dbConId=%d", shrecId, dbConId);
            status = MSM_MFS_STATUS_ERROR;
        }
    }

    /* Get the information about all vfiles (sorted by start time) */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFS_STORAGE_GetGCVfileList(dbConId, shrecId, &num, gcSession->vfiles);
        XDEBUG_IF_ERROR_2(status, " MFS_STORAGE_GetGCVfileList for shrecId=%#x, dbConId=%d", shrecId, dbConId);
    }

    /* Remove from the list all vfiles which are not yet started recording */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        while (gcSession->vfileNum > 0)
        {
            if (XTRUE == MFSUTIL_IsInvalid64(gcSession->vfiles[gcSession->vfileNum-1].startTime))
        {
            gcSession->vfileNum--;
        }
            else
            {
                /* The array is not empty so quit the while loop. */
                break;
            }
        }

        if (gcSession->vfileNum == 0)
        {
            MFSMemFree((void**)(&(gcSession->vfiles)));
        }

    /* Bring the list of shrec segments */
        status = MFSUTIL_AllocateShrecSegmentsArray(dbConId, shrecId, &gcSession->segs, &gcSession->segNum, &isAllocated);
        XDEBUG_IF_ERROR_2(status, "MFSUTIL_AllocateShrecSegmentsArray failed for shrecId=%#x, dbConId=%d", shrecId, dbConId);
    }

    /* Error handling */
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (gcSession->vfileNum != 0)
        {
            MFSMemFree((void**)(&(gcSession->vfiles)));
            gcSession->vfileNum = 0;
        }
        if ((gcSession->segNum != 0) && (isAllocated == XTRUE))
        {
            MFSMemFree((void**)(&(gcSession->segs)));
            gcSession->segNum = 0;
        }
        XDEBUG_ERR2_0("Failed");
    }
    return status;
}

void MFSGC_FreeShrecGCInfo(MFS_GC_SESSION *gcSession)
{
    if (gcSession->vfiles)
    {
        MFSMemFree((void**)(&(gcSession->vfiles)));
    }
    gcSession->vfileNum = 0;
    if (gcSession->segs)
    {
        MFSMemFree((void**)(&(gcSession->segs)));
    }
    gcSession->segNum = 0;
    return;
}

static SYSTEM_STATUS MFSGC_GetNextHole(MFS_GC_SESSION *gcSession,
                                       MFS_GC_SEGMENT_INFO *nextHole,
                                       XBOOL *isFound)
{
#ifdef MFS_XDEBUG
    MFS_HEX64   buf1, buf2, buf3, buf4;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSGC_GetNextHole");
    *isFound = XFALSE;

    while ((gcSession->curVfile < gcSession->vfileNum) && (*isFound == XFALSE))
    {
        gcSession->curHole.endTime = gcSession->vfiles[gcSession->curVfile].startTime;
        gcSession->curHole.endBytes = gcSession->vfiles[gcSession->curVfile].startBytes;
        if (XI64GR(&(gcSession->curHole.endTime), &(gcSession->curHole.startTime)))
        {
            *nextHole = gcSession->curHole;
            *isFound = XTRUE;
        }
        if (XI64GR(&gcSession->vfiles[gcSession->curVfile].endTime, &(gcSession->curHole.startTime)))
        {
            gcSession->curHole.startTime = gcSession->vfiles[gcSession->curVfile].endTime;
            gcSession->curHole.startBytes = gcSession->vfiles[gcSession->curVfile].endBytes;
        }
        gcSession->curVfile ++;
    }

    if (*isFound == XFALSE)
    {
        if (XI64GR(&gcSession->shrecEndTime, &(gcSession->curHole.startTime)))
    {
        *nextHole = gcSession->curHole;
        nextHole->endTime = gcSession->shrecEndTime;
        nextHole->endBytes = gcSession->shrecEndBytes;
        *isFound = XTRUE;
        gcSession->curHole.startTime = gcSession->shrecEndTime;
        gcSession->curHole.startBytes = gcSession->shrecEndBytes;
    }
    }

    if (*isFound == XTRUE)
    {
        XDEBUG_TRACE1_4("New hole: time: %s-%s, bytes: %s-%s",
            MFS_UTIL_XI64ToChar(&(nextHole->startTime), buf1),
            MFS_UTIL_XI64ToChar(&(nextHole->endTime), buf2),
            MFS_UTIL_XI64ToChar(&(nextHole->startBytes), buf3),
            MFS_UTIL_XI64ToChar(&(nextHole->endBytes), buf4));
    }
    else
    {
        XDEBUG_TRACE1_0("isFound=XFALSE");
    }

    return MSM_MFS_STATUS_OK;
}


static SYSTEM_STATUS MFSGC_ReportToPFM (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                        MFS_STORAGE_ENTITY_ID                shrecId,
                                        const MFS_GC_SEGMENT_INFO           *newHole,
                                       const MFS_GC_SEGMENT_INFO *totalHole)
{
    SYSTEM_STATUS             status = MSM_MFS_STATUS_OK, pfmStat;
    XI64                      newHoleSize, totalHoleSize;
    PFM_GCR_INFO              gcrInfo;
#ifdef MFS_XDEBUG
    MFS_HEX64                 buff1, buff2, buff3, buff4;
#endif
    XDEBUG_DEFINE_FUNC_INFO("MFSGC_ReportToPFM");

    if (reportNewSegHoleFunc != NULL)
    {
        (*reportNewSegHoleFunc)(&newHole->startTime, &newHole->endTime, &(totalHole->startTime), &(totalHole->endTime));
    }

    XI64Sub(&newHoleSize, &(newHole->endBytes), &(newHole->startBytes));
    XI64Sub(&totalHoleSize, &(totalHole->endBytes), &(totalHole->startBytes));

    XDEBUG_TRACE1_6("GCR on shrecId=%#x, dbConId=%d   NewHole: Time=[%s-%s], Bytes=[%s-%s]",
        shrecId, dbConId,
        MFS_UTIL_XI64ToChar(&newHole->startTime, buff1),
        MFS_UTIL_XI64ToChar(&newHole->endTime, buff2),
        MFS_UTIL_XI64ToChar(&newHole->startBytes, buff3),
        MFS_UTIL_XI64ToChar(&newHole->endBytes, buff4));
    XDEBUG_TRACE1_6("GCR on shrecId=%#x, dbConId=%d TotalHole: Time=[%s-%s], Bytes=[%s-%s]",
        shrecId, dbConId,
        MFS_UTIL_XI64ToChar(&totalHole->startTime, buff1),
        MFS_UTIL_XI64ToChar(&totalHole->endTime, buff2),
        MFS_UTIL_XI64ToChar(&totalHole->startBytes, buff3),
        MFS_UTIL_XI64ToChar(&totalHole->endBytes, buff4));


    gcrInfo.curOffset = newHole->startBytes;
    gcrInfo.totalOffset = totalHole->startBytes;
    gcrInfo.curNumbytes = newHoleSize;
    gcrInfo.totalNumbytes = totalHoleSize;
    pfmStat = PFM_GarbageCollect(&gcrInfo);
    XDEBUG_IF_ERROR_0(pfmStat, "PFM_GarbageCollect failed");

    return status;
}

/***********************   New part for holey vfiles  **************************/

SYSTEM_STATUS MFSGC_TruncateShrecSegment (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                          MFS_STORAGE_ENTITY_ID              shrecId,
                                          const XI64                        *endTime,
                                          const XI64                        *endByte)
{
    SYSTEM_STATUS         status = MSM_MFS_STATUS_OK;
    int                   i=0;
    int                   segNum=0;
    MFS_STORAGE_SHREC_SEGMENT_DATA  *segs;
    XBOOL                 isAllocated = XFALSE;
    XI64                  lastHoleTime, lastHoleBytes;  /* End of last hole in the shrec */
    XDEBUG_DEFINE_FUNC_INFO("MFSGC_TruncateShrecSegment");

    XI64Set(&lastHoleTime,endTime);
    XI64Set(&lastHoleBytes, endByte);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_AllocateShrecSegmentsArray(dbConId, shrecId, &segs, &segNum, &isAllocated);
        XDEBUG_IF_ERROR_2(status, "MFSUTIL_AllocateShrecSegmentsArray failed for shrecId %#x, dbConId=%d", shrecId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        for (i=0; i<(segNum-1); i++)
        {
            if (XI64GE(&segs[i].segEndTime, &lastHoleTime))
            {
                if (XI64GR(&lastHoleTime,  &segs[i].segStartTime))
                {
                    lastHoleTime = segs[i].segStartTime;
                    lastHoleBytes = segs[i].segStartBytes;
                }
                status = MFS_STORAGE_DeleteShrecSegmentById(dbConId, segs[i].segmentId);
                XDEBUG_IF_ERROR_3(status, "MFS_STORAGE_DeleteShrecSegmentById failed for shrecId %#x, dbConId=%d, segId=%u",
                    shrecId, dbConId, segs[i].segmentId);
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (XI64GR(&segs[i].segStartTime, &lastHoleTime))
        {
            segs[i].segStartTime = lastHoleTime;
            segs[i].segStartBytes = lastHoleBytes;
            status = MFS_STORAGE_UpdateShrecSegmentData(dbConId, &segs[i]);
            XDEBUG_IF_ERROR_3(status, "MFS_STORAGE_UpdateShrecSegmentData failed for shrecId %#x, dbConId=%d, segId=%u",
                shrecId, dbConId, segs[i].segmentId);
        }
    }

    if (isAllocated == XTRUE)
    {
        MFSMemFree((void**)(&segs));
    }

    return status;
}


static XBOOL MFSGC_GetIntersection(const MFS_GC_SEGMENT_INFO *seg1,
                                   const MFS_GC_SEGMENT_INFO *seg2,
                                   MFS_GC_SEGMENT_INFO *result)
{
    XBOOL isIntersected = XFALSE;

    /* Get the intersection of two segments */
    XI64Set(&result->startTime, MAX64(&seg1->startTime, &seg2->startTime));
    XI64Set(&result->startBytes, MAX64(&seg1->startBytes, &seg2->startBytes));
    XI64Set(&result->endTime, MIN64(&seg1->endTime, &seg2->endTime));
    XI64Set(&result->endBytes, MIN64(&seg1->endBytes, &seg2->endBytes));

    /* Check if intersection is not empty */
    if (XI64GR(&(result->endTime), &(result->startTime)))
    {
        isIntersected = XTRUE;
    }

    return isIntersected;
}

static SYSTEM_STATUS MFSGC_StorePFMReportForPowerFailure (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                       MFS_STORAGE_ENTITY_ID                 shrecId,
                                                       const MFS_GC_SEGMENT_INFO            *result)
{
    MFS_STORAGE_GC_HISTORY_DATA pfrdata;

    /* Store the PFM report */
    pfrdata.shrecId = shrecId;
    pfrdata.holeStartTime = result->startTime;
    pfrdata.holeStartBytes = result->endBytes;
    pfrdata.holeEndTime = result->endTime;
    pfrdata.holeEndBytes = result->endBytes;

    return MFS_STORAGE_StoreGCHistoryData(dbConId, &pfrdata);
}

static SYSTEM_STATUS MFSGC_ReportVfileHole (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                            MFS_STORAGE_ENTITY_ID                shrecId,
                                            const MFS_GC_SESSION                *gcSession,
                                            const MFS_GC_SEGMENT_INFO           *vfileHole)
{
    SYSTEM_STATUS        status = MSM_MFS_STATUS_OK, pfmStat;
    int                  i;
    MFS_GC_SEGMENT_INFO  result, segment, totalHole;
    MFS_STORAGE_SHREC_SEGMENT_DATA  newSegment;
    PFM_GC_SESSION_INFO                 gc_sessionInfo;
    static MFS_LOW_FILE_PATH            filePath, dirPath;

    XDEBUG_DEFINE_FUNC_INFO("MFSGC_ReportVfileHole");

    status = MFSUTIL_GetPfileStreamFileByShrecId(dbConId, shrecId, filePath);
    XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetPfileStreamFileByShrecId failed for shrecId=%d, dbConId=%d", shrecId, dbConId);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetDirPathFromFullPath((const XCHAR *)filePath, (XCHAR *)dirPath);
        XDEBUG_IF_ERROR_1(status, "GetDirPathFromFullPath failed for path=%s", filePath);
    }

    for (i=0; (i<gcSession->segNum) && SYSTEM_STATUS_IS_OK(status); i++)
    {
        segment.startTime = gcSession->segs[i].segStartTime;
        segment.startBytes = gcSession->segs[i].segStartBytes;
        segment.endTime = gcSession->segs[i].segEndTime;
        segment.endBytes = gcSession->segs[i].segEndBytes;

        if (MFSGC_GetIntersection(vfileHole, &segment, &result) == XTRUE)
        {
            bool  isHoleStartAfterSegment;
            bool  isHoleEndTimeBeforeEndOfSegment;
            XBOOL isHoleFinishingSameTimeAsSegment;
            XBOOL isHoleStartTimeSameAsSegment;

            /* Store the found range for power failure recovery */
            status = MFSGC_StorePFMReportForPowerFailure(dbConId, shrecId, &result);
            XDEBUG_IF_ERROR_0(status, "MFSGC_StorePFMReportForPowerFailure failed");



            isHoleStartAfterSegment = XI64GR(&result.startTime, &segment.startTime);
            isHoleFinishingSameTimeAsSegment = XI64Equal(&result.endTime, &segment.endTime);
            isHoleEndTimeBeforeEndOfSegment = XI64GR(&segment.endTime, &result.endTime);
            isHoleStartTimeSameAsSegment = XI64Equal(&result.startTime, &segment.startTime);

            if (isHoleStartAfterSegment && isHoleFinishingSameTimeAsSegment)
            {
                /* Seg  ----------------------------- */
                /* Hole                      -------- */

                /* Cut end of the shrec segment */
                gcSession->segs[i].segEndTime = result.startTime;
                gcSession->segs[i].segEndBytes = result.startBytes;
                status = MFS_STORAGE_UpdateShrecSegmentData(dbConId, &gcSession->segs[i]);
                XDEBUG_IF_ERROR_0(status, "MFS_STORAGE_UpdateShrecSegmentData failed for segEnd");
                /* Calculate total hole */
                totalHole.startTime = result.startTime;
                totalHole.startBytes = result.startBytes;

                totalHole.endTime = gcSession->segs[i+1].segStartTime;
                totalHole.endBytes = gcSession->segs[i+1].segStartBytes;

            }
            else if (isHoleEndTimeBeforeEndOfSegment && isHoleStartTimeSameAsSegment)
            {
                /* Seg  ----------------------------- */
                /* Hole --------                      */

                /* Cut start of the shrec segment */
                gcSession->segs[i].segStartTime = result.endTime;
                gcSession->segs[i].segStartBytes = result.endBytes;
                status = MFS_STORAGE_UpdateShrecSegmentData(dbConId, &gcSession->segs[i]);
                XDEBUG_IF_ERROR_0(status, "MFS_STORAGE_UpdateShrecSegmentData failed for segStart");

                /* Calculate total hole */
                totalHole.endTime = result.endTime;
                totalHole.endBytes = result.endBytes;
                if (i > 0)
                {
                    totalHole.startTime = gcSession->segs[i-1].segEndTime;
                    totalHole.startBytes = gcSession->segs[i-1].segEndBytes;
                } else
                {
                    XI64SetLong(&totalHole.startTime, 0, 0U);
                    XI64SetLong(&totalHole.startBytes, 0, 0U);
                }
            }
            else if (isHoleStartTimeSameAsSegment && isHoleFinishingSameTimeAsSegment)
            {
                /* Seg  ----------------------------- */
                /* Hole ----------------------------- */
                /* Remove the shrec segment completely */
                status = MFS_STORAGE_DeleteShrecSegmentById(dbConId, gcSession->segs[i].segmentId);
                XDEBUG_IF_ERROR_1(status, "MFS_STORAGE_DeleteShrecSegmentById failed for segId=%#x",
                    gcSession->segs[i].segmentId);

                if (i > 0)
                {
                    gcSession->segs[i] = gcSession->segs[i-1];
                } else
                {
                    XI64SetLong(&gcSession->segs[i].segStartTime, 0, 0U);
                    XI64SetLong(&gcSession->segs[i].segStartBytes, 0, 0U);
                    XI64SetLong(&gcSession->segs[i].segEndTime, 0, 0U);
                    XI64SetLong(&gcSession->segs[i].segEndBytes, 0, 0U);
                }

                /* Calculate total hole */
                if (i > 0)
                {
                    totalHole.startTime = gcSession->segs[i-1].segEndTime;
                    totalHole.startBytes = gcSession->segs[i-1].segEndBytes;
                } else
                {
                    XI64SetLong(&totalHole.startTime, 0, 0U);
                    XI64SetLong(&totalHole.startBytes, 0, 0U);
                }

                totalHole.endTime = gcSession->segs[i+1].segStartTime;
                totalHole.endBytes = gcSession->segs[i+1].segStartBytes;

            }
            else if (isHoleStartAfterSegment && isHoleEndTimeBeforeEndOfSegment)
            {
                /* Seg  ----------------------------- */
                /* Hole         -----------           */
                /* Split the shrec segment to two segments */
                newSegment.segmentId = 0U;
                newSegment.segShrecId = shrecId;
                newSegment.segStartTime = segment.startTime;
                newSegment.segStartBytes = segment.startBytes;
                newSegment.segEndTime = result.startTime;
                newSegment.segEndBytes = result.startBytes;
                status = MFS_STORAGE_CreateShrecSegment(dbConId, &newSegment);
                XDEBUG_IF_ERROR_0(status, "MFS_STORAGE_CreateShrecSegment failed");

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    gcSession->segs[i].segStartTime = result.endTime;
                    gcSession->segs[i].segStartBytes = result.endBytes;
                    status = MFS_STORAGE_UpdateShrecSegmentData(dbConId, &gcSession->segs[i]);
                    XDEBUG_IF_ERROR_0(status, "MFS_STORAGE_CreateShrecSegment failed");
                }

                /* In this case total hole is the same as new hole */
                totalHole = result;
                /* There is a potential error here, if the function is called again from the same function ie this function is in a loop.
                 * Then gcSession will not be updated and the totalHole could be incorrect and cause the STREAM.STR file to become corrupt.
                 * But we are not fixing it here as the impact is not known. So it have been fixed in the function MFSGC_CreateHoles(). */
            }
            else
            {

                /* Seg      -----------------------------        */
                /* Hole                              ----------- */
                /*                       or                      */
                /* Hole -----------                              */

                /* Don't know if this can happen so just reporting it. */
                XDEBUG_ERR2_0(" Hole is not contained completely with in the segment");
                status = MSM_MFS_STATUS_ERROR;
            }

            if (SYSTEM_STATUS_IS_OK(status))
            {
                if(isPFMOpen == XFALSE)
                {
                    gc_sessionInfo.p_file_name = filePath;
                    gc_sessionInfo.p_dir_path = dirPath;
                    gc_sessionInfo.pfrgc = XFALSE;

                    pfmStat = PFM_OpenGCSession (&gc_sessionInfo);
                    XDEBUG_IF_ERROR_0(pfmStat, "PFM_OpenGCSession failed");

                    isPFMOpen = XTRUE;
                }

                /* Perform GCR call to PFM */
                pfmStat = MFSGC_ReportToPFM(dbConId, shrecId, &result, &totalHole);
                XDEBUG_IF_ERROR_0(pfmStat, "MFSGC_ReportToPFM failed");
            }

            /* Remove the range from Store the found range for power failrue recovery */
            status = MFS_STORAGE_RemoveGCHistoryData(dbConId);
            XDEBUG_IF_ERROR_0(status, "MFS_STORAGE_RemoveGCHistoryData failed");
        }
    }

    return status;
}


/*
        Option 1:       result.start > seg.start && result.end < seg.end
          Action:       Cut the existing segment and create a new one

        Option 2:       result.start = seg.start && result.end < seg.end
          Action:       Cut start

        Option 3:       result.start > seg.start && result.end = seg.end
          Action:       Cut end

        Option 4:       result = seg
          Action:       Delete completely


        if (result.start = seg.start)
        {
          if (result.end = seg.end)
            DeleteSegment (Option 4)
          else
            CutStart (Option 2)
        } else
        {
          if (result.end = seg.end)
            CutEnd (Option 3)
          else
            CutStart + CreateNewSegment (Option 1)
        }

 */

SYSTEM_STATUS MFSGC_GCRRecovery (MFS_STORAGE_DB_CONTEXT_ID               dbConId,
                                 const MFS_STORAGE_GC_HISTORY_DATA      *gcrData,
                                 const MFS_STORAGE_SHREC_SEGMENT_DATA   *segs,
                                 int                                     segNum)
{
    SYSTEM_STATUS        status = MSM_MFS_STATUS_OK;
    MFS_GC_SEGMENT_INFO  totalHole, newHole;
    int                  i;
#ifdef MFS_XDEBUG
    MFS_HEX64            buff1, buff2, buff3, buff4;
#endif
    PFM_GC_SESSION_INFO                 gc_sessionInfo;
    static MFS_LOW_FILE_PATH            filePath, dirPath;

    XDEBUG_DEFINE_FUNC_INFO("MFSGC_GCRRecovery");

    status = MFSUTIL_GetPfileStreamFileByShrecId(dbConId, gcrData->shrecId, filePath);
    XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetPfileStreamFileByShrecId failed for shrecId=%d, dbConId=%d", gcrData->shrecId, dbConId);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetDirPathFromFullPath((const XCHAR *)filePath, (XCHAR *)dirPath);
        XDEBUG_IF_ERROR_1(status, "GetDirPathFromFullPath failed for path=%s", filePath);
    }


    XDEBUG_WARN2_2("Recovery is called for shrecId=%#x, dbConId=%d", gcrData->shrecId, dbConId);

    newHole.startTime = gcrData->holeStartTime;
    newHole.endTime = gcrData->holeEndTime;
    newHole.startBytes = gcrData->holeStartBytes;
    newHole.endBytes = gcrData->holeEndBytes;

    for (i=0; i<segNum; i++)
    {
        if (MFSUTIL_IsIntersected(&gcrData->holeStartTime, &gcrData->holeEndTime,&segs[i].segStartTime, &segs[i].segEndTime) == XTRUE)
        {
            XDEBUG_WARN2_6("The GCR data [%s-%s] for shrecId=%#x, dbConId=%d is still included in segment [%s-%s]. Leaving.",
                MFS_UTIL_XI64ToChar(&gcrData->holeStartTime, buff1),
                MFS_UTIL_XI64ToChar(&gcrData->holeEndTime, buff2),
                gcrData->shrecId, dbConId,
                MFS_UTIL_XI64ToChar(&segs[i].segStartTime, buff3),
                MFS_UTIL_XI64ToChar(&segs[i].segEndTime, buff4));
            break;
        }
        if (XI64GE(&segs[i].segStartTime, &gcrData->holeEndTime))
        {
            /* Find the total hole for reporting */
            if (i > 0)
            {
                XI64Set(&totalHole.startTime, &segs[i-1].segEndTime);
                XI64Set(&totalHole.startBytes, &segs[i-1].segEndBytes);
            }
            else
            {
                XI64SetLong(&totalHole.startTime, 0, 0U);
                XI64SetLong(&totalHole.startBytes, 0, 0U);
            }
            XI64Set(&totalHole.endTime,  &segs[i].segStartTime);
            XI64Set(&totalHole.endBytes, &segs[i].segStartBytes);

            if(isPFMOpen == XFALSE)
            {
                gc_sessionInfo.p_file_name = filePath;
                gc_sessionInfo.p_dir_path = dirPath;
                gc_sessionInfo.pfrgc = XFALSE;

                status = PFM_OpenGCSession (&gc_sessionInfo);
                XDEBUG_IF_ERROR_0(status, "PFM_OpenGCSession failed");

                isPFMOpen = XTRUE;
            }

            /* Perform GCR call to PFM */
            status = MFSGC_ReportToPFM(dbConId, gcrData->shrecId, &newHole, &totalHole);
            XDEBUG_IF_ERROR_0(status, "MFSGC_ReportToPFM failed");
        }
    }

    if(isPFMOpen == XTRUE)
    {
        status = PFM_CloseGCSession();
        XDEBUG_IF_WARN_1(status, "PFM_CloseGCSession failed for shrecId %#x", gcrData->shrecId);
    }

    return status;
}

SYSTEM_STATUS MFSGC_CreateHoles(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                               MFS_STORAGE_ENTITY_ID      shrecId,
                               const MSM_MFS_GC_HOLE_POSITION *gcHolePositions,
                               uint32_t numHolePositions)
{
    SYSTEM_STATUS           status;
    SYSTEM_STATUS           statusPfmClose = MSM_MFS_STATUS_OK;
    MFS_GC_SESSION          gcSession;
    MFS_GC_SEGMENT_INFO     newHole;
    uint32_t                i;
    XI64                    one64;
    XBOOL                   isAllocated = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSGC_CreateHoles");

    XDEBUG_TRACE1_2("shrecId=%#x, dbConId=%d", shrecId, dbConId);

    status = MFSGC_BuildShrecGCInfo(dbConId, shrecId, &gcSession);
    XDEBUG_IF_ERROR_1(status, "MFSGC_BuildShrecGCInfo failed for shrecId %#x", shrecId);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        isPFMOpen = XFALSE;

        XI64SetLong(&one64, 0, 1U);

        for (i=0; i<numHolePositions; i++)
        {
            xint64_t_to_XI64(&gcHolePositions[i].startTime, &newHole.startTime);
            xint64_t_to_XI64(&gcHolePositions[i].endTime, &newHole.endTime);
            xint64_t_to_XI64(&gcHolePositions[i].startBytes, &newHole.startBytes);
            xint64_t_to_XI64(&gcHolePositions[i].endBytes, &newHole.endBytes);

            /* adjust start time and byte by minus one because the MFSGC_ReportVfileHole
             * creates the hole after the start position and not including. */

            XI64Sub(&newHole.startTime, &newHole.startTime, &one64);
            XI64Sub(&newHole.startBytes, &newHole.startBytes, &one64);

            status = MFSGC_ReportVfileHole(dbConId, shrecId, &gcSession, &newHole);
            XDEBUG_TRACE1_0("### returned from MFSGC_ReportVfileHole ###");
            XDEBUG_IF_ERROR_3(status, "MFSGC_ReportVfileHole failed for shrecId %#x creating hole number  %d failed out of %d", shrecId, i+1, numHolePositions);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                /* This is just in case a new segment has been created by the function MFSGC_ReportVfileHole, This should be done inside the function where it creates
                 * a new segment. But we want to reduce risk. */
                if (gcSession.segs)
                {
                    MFSMemFree((void**)(&(gcSession.segs)));
                }

                status = MFSUTIL_AllocateShrecSegmentsArray(dbConId, shrecId, &gcSession.segs, &gcSession.segNum, &isAllocated);

                XDEBUG_IF_ERROR_0(status, "MFSUTIL_AllocateShrecSegmentsArray failed");
            }
        }

        if (XTRUE == isPFMOpen)
        {
            statusPfmClose = PFM_CloseGCSession();
            XDEBUG_IF_WARN_1(statusPfmClose, "PFM_CloseGCSession failed for shrecId %#x", shrecId);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = statusPfmClose;
            }
        }

        /* 3. Release the allocated session */
        MFSGC_FreeShrecGCInfo(&gcSession);
    }

    return status;
}



