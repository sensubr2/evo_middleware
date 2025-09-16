/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef MFS_GC_H_
#define MFS_GC_H_

#include "mfs_storage.h"
#include "system_common.h"

/* This function is called when deleting or trimming a vfile */
SYSTEM_STATUS MFSGC_CheckNewHoles (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                   MFS_STORAGE_ENTITY_ID                 shrecId,
                                   const MFS_GC_SEGMENT_INFO            *removedSegment);

/* Get max range inside given boundaries that can be used for vfile creation */
/*  returns OK or GC_HOLE if there is no content at all in the range */
SYSTEM_STATUS MFSGC_GetMaxCloneRange (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                      MFS_STORAGE_ENTITY_ID              shrecId,
                                      const XI64                        *leftBoundary,
                                      const XI64                        *rightBoundary,
                                      XI64                              *start,
                                      XI64                              *end);

/* Get latest position in shrec whith content */
/*  returns OK or GC_HOLE */
SYSTEM_STATUS MFSGC_GetEndContent (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                   MFS_STORAGE_ENTITY_ID                 shrecId,
                                   XBOOL                                *pNeedTruncation,
                                   XI64                                 *pTime,
                                   XI64                                 *pOffset);


/* Updates segment table of a given shrec following shrec truncate
 * It makes sure that after truncate there is no any GCed areas beyond the shrec
 * boundary
 */
SYSTEM_STATUS MFSGC_TruncateShrecSegment (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                          MFS_STORAGE_ENTITY_ID              shrecId,
                                          const XI64                        *endTime,
                                          const XI64                        *endByte);

/* Checks the interrupted by power failrue GCR. If the area is already freed in
 * segment table the function forces call to PFM for GCR
 * The function must only be used during power failure recovery on reboot.
 */
SYSTEM_STATUS MFSGC_GCRRecovery (MFS_STORAGE_DB_CONTEXT_ID               dbConId,
                                 const MFS_STORAGE_GC_HISTORY_DATA      *gcrData,
                                 const MFS_STORAGE_SHREC_SEGMENT_DATA   *segs,
                                 int                                     segNum);

/*******************************************************************************/
/* the following definitions are not static only for cunit testing.  They should
 * not be used in the rest of the code
 */
typedef struct MFS_GC_SESSION_
{
  MFS_GC_SEGMENT_INFO *vfiles;
  int                 vfileNum;
  MFS_STORAGE_SHREC_SEGMENT_DATA  *segs;
  int                 segNum;
  MFS_GC_SEGMENT_INFO curHole;
  int                 curVfile;
  XI64                shrecEndTime;
  XI64                shrecEndBytes;
} MFS_GC_SESSION;


/* This function will query database for all vfiles in the given shrec and build
 * sorted list of vfiles with all relevant data.   This array can be used for GC
 * calculation.
 */
SYSTEM_STATUS MFSGC_BuildShrecGCInfo (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                      MFS_STORAGE_ENTITY_ID              shrecId,
                                      MFS_GC_SESSION                        *gcSession);

/* This function frees all memory associated with the given handle (that was returned
 * by previous call to MFSGC_BuildShrecGCInfo
 */
void MFSGC_FreeShrecGCInfo(MFS_GC_SESSION *gcSession);

/* This function will create a number of holes in the Shrec and the STREAM file if
 * they are on the sector boundary's.
 */
SYSTEM_STATUS MFSGC_CreateHoles(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                MFS_STORAGE_ENTITY_ID      shrecId,
                                const MSM_MFS_GC_HOLE_POSITION *gcHolePositions,
                                uint32_t numHolePositions);
#endif

