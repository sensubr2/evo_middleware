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
#ifndef MFS_ALGEBRA_H_
#define MFS_ALGEBRA_H_

#include "systemtime.h"
#include "nds/xstd.h"

#include "xtvtypes.h"

#include "msm_mfs.h"
#include "msm_mfs_common.h"
#include "msm_types.h"



SYSTEM_STATUS MFS_ALGEBRA_ConvertUtcTimeToAbsTime(MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                                  const MFS_STORAGE_SHREC_DATA *pEntityShrecData,
                                                  SYSTEMTIME_TIMEDATE           utcTimeOffset,
                                                  XI64                         *pAbsTime);


SYSTEM_STATUS MFS_ALGEBRA_ConvertAbsTimeToUtcTime(MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                                  const MFS_STORAGE_SHREC_DATA  *pEntityShrecData,
                                                  XI64                           entityStartBound,
                                                  XI64                           entityEndBound,
                                                  XI64                           absTime,
                                                  SYSTEMTIME_TIMEDATE           *pUtcTimeOffset);


SYSTEM_STATUS MSM_ALGEBRA_VFile_Convert(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                        const MFS_STORAGE_VFILE_DATA       *pEntityVfileData,
                                        MSM_UNITS                           from_unit,
                                         MSM_REF_POINT                      fromRefPoint,
                                         MSM_UNITS                          to_units,
                                         MSM_REF_POINT                      toRefPoint,
                                         MSM_POSITION                      *pPosition);

SYSTEM_STATUS MSM_ALGEBRA_VFile_ConvertPosition(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                const MFS_STORAGE_VFILE_DATA        *pEntityVfileData,
                                             MSM_VFILE_POSITION       fromPosition,
                                             MSM_REF_POINT                  toRefPoint,
                                             MSM_VFILE_POSITION      *toPosition);

SYSTEM_STATUS MFS_ALGEBRA_GetVfileVolumeBytes (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                               const MFS_STORAGE_VFILE_DATA         *pVfileData,
                                               MSM_MFS_SIZE_OPERATIONS               op_size,
                                               XI64                                 *pTotalBytes,
                                               XI64                                 *pSharedBytes);

SYSTEM_STATUS MFS_ALGEBRA_GetVfileTotalVolumeBytes (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                    const MFS_STORAGE_ENTITY_ID         *pVfileIdsArray,
                                                    unsigned int                         numLocators,
                                                    MSM_MFS_LIST_SIZE_OPERATIONS         operation,
                                                    XI64                                *pTotalBytes);

SYSTEM_STATUS MFSALG_ConvertAbsTimeToBytes (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                            const MFS_STORAGE_SHREC_DATA        *pShrecData,
                                            XI64                                 absTime,
                                            XI64                                *pBytes);

SYSTEM_STATUS MFSALG_ConvertAbsTimeToVfileTime (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                const MFS_STORAGE_VFILE_DATA        *pVfileData,
                                                XI64                                 absTime,
                                                MSM_REF_POINT                        toRefPoint,
                                                MSM_VFILE_POSITION                  *pToPosition);

SYSTEM_STATUS MFSALG_ConvertVfileTimeToAbsTime (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                const MFS_STORAGE_VFILE_DATA        *pEntityVfileData,
                                                MSM_VFILE_POSITION       fromPosition,
                                                XI64                    *pAbsTime);

SYSTEM_STATUS MFS_ALGEBRA_GetEndContent (MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                         MFS_STORAGE_ENTITY_ID               shrecId,
                                         XBOOL                              *pShrec_changed,
                                         XI64                               *pTime,
                                         XI64                               *pOffset);


SYSTEM_STATUS MSM_ALGEBRA_VFList_Convert(MFS_STORAGE_DB_CONTEXT_ID          VFListDbConId,
                                         MFS_STORAGE_ENTITY_ID              VFListId,
                                         MSM_UNITS                          from_unit,
                                         MSM_REF_POINT                      fromRefPoint,
                                         MFS_STORAGE_DB_CONTEXT_ID          vfileDbConId,
                                         MFS_STORAGE_ENTITY_ID              vfileId,
                                         MSM_UNITS                          to_units,
                                         MSM_REF_POINT                      toRefPoint,
                                         MSM_POSITION                       *pPosition,
                                         uint32_t                           *pVfile_index);

SYSTEM_STATUS MFSALG_ConvertVFListOffsetToVFListAbsPos(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                       MFS_STORAGE_ENTITY_ID VFListId,
                                                       const MSM_VFILE_POSITION *pVfilePos,
                                                       XI64 *listAbsTime);

SYSTEM_STATUS MFSALG_ConvertVFListAbsPosToVFListOffset(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                      MFS_STORAGE_ENTITY_ID VFListId,
                                                      const XI64 *listAbsTime,
                                                      MSM_REF_POINT toRefPoint,
                                                      MSM_VFILE_POSITION *pVfilePos);

SYSTEM_STATUS MFSALG_ConvertVFListAbsBytesToVFListAbsPos(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                      MFS_STORAGE_ENTITY_ID VFListId,
                                                      const XI64 *listAbsBytes,
                                                      XI64 *listAbsTime);

SYSTEM_STATUS MFSALG_ConvertVFListAbsPosToVFListBytes(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                      MFS_STORAGE_ENTITY_ID VFListId,
                                                      const XI64 *listAbsTime,
                                                      XI64 *listAbsBytes);

SYSTEM_STATUS MFSALG_ConvertVFListAbsPosToVfileAbsPos(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                      MFS_STORAGE_ENTITY_ID VFListId,
                                                      const XI64 *listAbsTime,
                                                      XI64 *vfileAbsTime,
                                                      uint32_t *pVfile_index);

SYSTEM_STATUS MFSALG_ConvertVfileAbsPosToVFListAbsPos(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                      MFS_STORAGE_ENTITY_ID VFListId,
                                                      const XI64 *vfile_absTime,
                                                      MFS_STORAGE_DB_CONTEXT_ID vfileDbConId,
                                                      MFS_STORAGE_ENTITY_ID vfileId,
                                                      uint32_t *pVfile_index,
                                                      XI64 *listAbsTime);

SYSTEM_STATUS MFS_ALGEBRA_GetVFListVolumeBytes (MFS_STORAGE_DB_CONTEXT_ID           VFListDbConId,
                                                MFS_STORAGE_ENTITY_ID               VFListId1,
                                                MFS_STORAGE_ENTITY_ID               VFListId2,
                                                MSM_MFS_SIZE_OPERATIONS             op_size,
                                                XI64                                *pTotalBytes,
                                                XI64                                *pSharedBytes);

#endif

