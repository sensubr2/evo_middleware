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

#ifndef MFS_LOW_INTERNAL_H
#define MFS_LOW_INTERNAL_H

#include "mfs_low.h"
#include "mfs_storage.h"
#include "xtvtypes.h"

/**  @brief Initialises the MFS_LOW library

    Initializes the library

  *  @return Returns MFS_STATUS_OK or MFS_STATUS_ERROR
  *
  *
  */
/** @brief include position in time and bytes  */
typedef struct MFS_LOW_POSITION_
{
    XI64  time64;
    XI64  offset;
}MFS_LOW_POSITION;

SYSTEM_STATUS MFS_LOW_INTERNAL_Init(void);

/**  @brief Terminates the MFS_LOW library

     Terminates the library and frees all resources.

  *  @return Returns MFS_STATUS_OK or MFS_STATUS_ERROR
  *
  *
  */
SYSTEM_STATUS MFS_LOW_INTERNAL_Term(void);

SYSTEM_STATUS MFS_LOW_INTERNAL_GetMdiCurrentRecordPosition(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                                           const MFS_STORAGE_SHREC_DATA         *pShrecData,
                                                           XBOOL                                 bStoreMdiIndex,
                                                           MFS_LOW_POSITION                     *current_position,
                                                           XBOOL                                 bReqTime);


SYSTEM_STATUS MFS_LOW_INTERNAL_GetMdiRecordingBoundaries (const uint8_t               *pDirPath,
                                                          MFS_LOW_POSITION            *pStartPosition,
                                                          MFS_LOW_POSITION            *pEndPosition);

SYSTEM_STATUS MFS_LOW_INTERNAL_Check_Offset_Reserved (MFS_STORAGE_DB_CONTEXT_ID         dbConId,
                                                      MFS_STORAGE_ENTITY_ID             vfile_id,
                                                      XI64                              start_byte_offset,
                                                      XI64                              end_byte_offset,
                                                      XBOOL                            *isReserved);

SYSTEM_STATUS MFS_LOW_INTERNAL_Delete_ShrecFiles(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                 MFS_STORAGE_ENTITY_ID              shrec_id);

SYSTEM_STATUS MFS_LOW_INTERNAL_CheckCloseSessionOfDeactDisk (MFS_STORAGE_DB_CONTEXT_ID          dbConId);

/* This is notification function to be called by Storage Cache when vfile in cache
 * is modified.  This is used to mark the cache as invalid in mfs low session.
 */
void MFS_LOW_INTERNAL_NotifyVfileChanged(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                         MFS_STORAGE_ENTITY_ID  vfileId);

SYSTEM_STATUS MFS_LOW_INTERNAL_Get_SpanEx( MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                           const MFS_STORAGE_VFILE_DATA    *pVfileData,
                                           XI64                            position,
                                           XBOOL                           isPosInBytes,
                                           XBOOL                           *pIsGc,
                                           XI64                            *pStartBytes,
                                           XI64                            *pStartTime,
                                           XI64                            *pEndBytes,
                                           XI64                            *pEndTime,
                                           MFS_LOW_REQUEST_STATUS          *pReq_status);

#endif



