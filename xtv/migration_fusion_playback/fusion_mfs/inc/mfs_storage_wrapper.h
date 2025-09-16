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

#ifndef MFS_STORAGE_WRAPPER_H_
#define MFS_STORAGE_WRAPPER_H_


#include "xtvtypes.h"
#include "mfs_storage.h"
#include "mfs_common.h"

/**   @brief Init of mfs storage wrapper at reboot.

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR error status when another error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_Init(void);


/**   @brief Called at reboot for the primary disk
             and each time that a new disk is activated.
             Build DB schema or open the DB if already exists.

      @param[in] version to support changes in data types
      @param[in] vfileBase - the base number from which incremental
                            vfile IDs are generated
      @param[in] shrecBase - the base number from which incremental
                            shrec IDs are generated
      @param[in] deviceHandle - the deviceHandle of the acivated disk.
      @param[out] pDbConId - context ID of the Db in storage wrapper for this disk.

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR error status when another error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_InitDbContext(int                                majorVersion,
                                             int                                minorVersion,
                                             MFS_STORAGE_ENTITY_ID              vfileBase,
                                             MFS_STORAGE_ENTITY_ID              shrecBase,
                                             SYSTEMCOMMON_DEVICE_HANDLE         deviceHandle,
                                             MFS_STORAGE_DB_CONTEXT_ID         *pDbConId);


/**   @brief Called when a disk is going to be disconnected.

      @param[in] dbConId - the db context ID of the disk.

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR error status when another error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_ReleaseDbContext (MFS_STORAGE_DB_CONTEXT_ID dbConId);

/**   @brief Finalize prepared statements and close DB

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_Term(void);

/**   @brief Sets the data version from DB

      @param[in] dbConId - the db context ID.
      @param[in] majorVer - major schema version stored in persistency
      @param[in] minorVer - minor schema version stored in persistency

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_SetVersion (MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                           int majorVer,
                                           int minorVer);



/**   @brief Gets the data version from DB

      @param[out] majorVer - major schema version stored in persistency
      @param[out] minorVer - minor schema version stored in persistency

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetVersion (MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                           int *majorVer,
                                           int *minorVer);



/**   @brief Create new shrec entity in the DB

      @param[in] pShrecData

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_CreateShrecEntity (MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                                  const MFS_STORAGE_SHREC_DATA         *pShrecData);



/**   @brief Create new vfile entity in the DB

      @param[in] pVfileData

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_CreateVfileEntity (MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                                  const MFS_STORAGE_VFILE_DATA         *pVfileData);

/**   @brief Create a new shrec segment in the DB and return the segmentID

      @param[in/out] pShrecSegData - the segment data

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_CreateShrecSegment(MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                                  MFS_STORAGE_SHREC_SEGMENT_DATA       *pShrecSegData);



/**   @brief Sets the shrec data in the DB

      @param[in] pShrecData

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_SetShrecData(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                            const MFS_STORAGE_SHREC_DATA           *pShrecData);



/**   @brief Sets the vfile data in the DB

      @param[in] pVFileData

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_SetVFileData(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                            const MFS_STORAGE_VFILE_DATA           *pVFileData);



/**   @brief Gets the shrec data in the DB

      @param[in] dbConId
      @param[in] shrecId
      @param[out] pShrecData

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecData (MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                             MFS_STORAGE_ENTITY_ID  shrecId,
                                             MFS_STORAGE_SHREC_DATA         *pShrecData);



/**   @brief Gets the vfile data in the DB

      @param[in] dbConId
      @param[in] vfileId
      @param[out] pVFileData

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetVFileData (MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                             MFS_STORAGE_ENTITY_ID  vfileId,
                                             MFS_STORAGE_VFILE_DATA         *pVFileData);



/**   @brief update properties of shrec  in DB

      @param[in] dbConId
      @param[in] shrecId
      @param[in] pPropArray array of shrec properties to set in DB
                    {SIZEPARAM(arrLen) SIZECONST(10)}
      @param[in] arrLen

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_SetShrecProperties (MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                                   MFS_STORAGE_ENTITY_ID                  shrecId,
                                                   const MFS_STORAGE_PROP_DATA           *pPropArray,
                                                   int                                    arrLen);



/**   @brief update properties of vfile  in the DB

      @param[in] dbConId
      @param[in] vfileId
      @param[in] pPropArray {SIZEPARAM(arrLen) SIZECONST(10)}
      @param[in] arrLen

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_SetVfileProperties (MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                                   MFS_STORAGE_ENTITY_ID                    vfileId,
                                                   const MFS_STORAGE_PROP_DATA             *pPropArray,
                                                   int                                      arrLen);



/**   @brief get properties of shrec from DB


      @param[in] shrecId
      @param[in] arrLen
      @param[in,out] pPropArray will define what properties are required
                        by user and update them in the wrapper
                        {SIZEPARAM(arrLen) SIZECONST(10)}

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecProperties (MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                                   MFS_STORAGE_ENTITY_ID                    shrecId,
                                                   int                                      arrLen,
                                                   MFS_STORAGE_PROP_DATA                   *pPropArray);



/**   @brief get next shrec entity id to allocate

      @param[out] pShrecId

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetNextShrecId (MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                               MFS_STORAGE_ENTITY_ID                   *pShrecId);



/**   @brief get next vfile entity id to allocate

      @param[out] pVfileId

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetNextVfileId  (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                MFS_STORAGE_ENTITY_ID                  *pVfileId);



/**   @brief delete shrec entity from DB

      @param[in] shrecId
      @param[out] pFilePath

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_DeleteShrec(MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                           MFS_STORAGE_ENTITY_ID                    shrecId);



/**   @brief delete vfile entity from DB

      @param[in] vfileId
      @param[in] vfileShrecId
      @param[out] bDeleteShrec

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_DeleteVfile(MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                           MFS_STORAGE_ENTITY_ID                    vfileId,
                                           MFS_STORAGE_ENTITY_ID                    vfileShrecId,
                                           XBOOL                                   *bDeleteShrec);


/**   @brief get overlapping vfiles based on startBytes and endBytes

      @param[in] entityId - the entityId for which is the request.
      @param[in] entityType - the entity type (vfile or shrec).

      @param[in] reqType - the request type.
      @param[out] pNumEntities - the number of entities according the request.

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetNumForRequestById(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                    MFS_STORAGE_ENTITY_ID                   entityId,
                                                    MFS_STORAGE_REQUEST_TYPE                reqType,
                                                    int                                    *pNumEntities);

/**   @brief get overlapping vfiles based on startBytes and endBytes

      @param[in] reqType - the request type.
      @param[out] pNumEntities - the result according to the request type.

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetNumForRequest(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                MFS_STORAGE_REQUEST_TYPE                reqType,
                                                int                                    *pNumEntities);



/**   @brief get overlapping vfiles based on startBytes and endBytes

      @param[in] vfileId - the id of the vfile for which to find overlapping
                            vfiles
      @param[in,out] numOverlappingVfiles - input: the number of maximum
                        number to be returned (based on how much room was
                        allocated),
                        output: the number of overlapping vfiles actually
                        found (will be less than or equal to input)
      @param[out] pVFileBytesInfo - array ordered ascending by startBytes
                        with the info of the overlapping vfiles

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetOverlappingVfilesInfo(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                        MFS_STORAGE_ENTITY_ID                   vfileId,
                                                        int                                    *numOverlappingVfiles,
                                                        MFS_STORAGE_VFILE_BYTES_INFO           *pVFileBytesInfo);



/**   @brief deletes all shrecs that are to be deleted and returns the path

      @param[in,out] numShrecsToBeDeleted in the maximum number of shrecs to
                    delete based on the amount of space allocated in the
                    array pShrecsToBeDeleted out the number of shrecs actually
                    deleted table of shrecs to be deleted
      @param[out] pShrecsToBeDeleted array with the id and path of the shrecs
                    that were deleted

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecsToBeDeleted(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                    int                                    *numShrecsToBeDeleted,
                                                    MFS_STORAGE_SHREC_TO_DELETE_INFO       *pShrecsToBeDeleted);

/**   @brief check if shrec is to be deleted

      @param[in] shrecId
      @param[out] bDeleteShrec - whether it is to be deleted or not

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_IsShrecToBeDeleted (MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                                   MFS_STORAGE_ENTITY_ID                    shrecId,
                                                   XBOOL                                   *bDeleteShrec);


/**   @brief store the data relevant to a last GCR.

      @param[in] pGCHistoryData - the data to store.

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_StoreGCHistoryData (MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                                   const MFS_STORAGE_GC_HISTORY_DATA       *pGCHistoryData);


/**   @brief get the data relevant to a last GCR.

      @param[out] pGCHistoryData - the GC history data.

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetGCHistoryData (MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                                 MFS_STORAGE_GC_HISTORY_DATA           *pGCHistoryData);


/**   @brief remove the data relevant to a last GCR.

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_RemoveGCHistoryData(MFS_STORAGE_DB_CONTEXT_ID        dbConId);



/**   @brief dump DB info (shrec and vfile data), each shrec followed
            by its vfiles

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_DumpDb(MFS_STORAGE_DB_CONTEXT_ID     dbConId);


/**   @brief returns number of vfiles in a shrec

      @param[in] shrecId
      @param[out] numVfiles - number of vfiles for that shrec

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecVfilesNum(MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                                 MFS_STORAGE_ENTITY_ID                  shrecId,
                                                 int                                   *numVfiles);


/**   @brief get GC info for all vfiles on a shrec

      @param[in] shrecId - the id of the shrec for which to find vfiles
      @param[in,out] numVfiles - input: the number of maximum
                        number to be returned (based on how much room was allocated),
                        output: the number of vfiles actually
                        found (will be less than or equal to input)
      @param[out] pVFileInfo - array ordered ascending by startTime
                        with the info of the found vfiles

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetGCVfileList(MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                              MFS_STORAGE_ENTITY_ID         shrecId,
                                              int                           *numVfiles,
                                              MFS_GC_SEGMENT_INFO           *pVFileInfo);



MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecsToCheck (MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                                 int                            numShrecToCheck,
                                                 MFS_STORAGE_SHREC_DATA        *pArrayShrecData);


MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecVfiles (MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                               MFS_STORAGE_ENTITY_ID      shrecId,
                                               int                        numShrecVfiles,
                                               MFS_STORAGE_VFILE_DATA     *pArrayVfileData,
                                               int                        *pActualNumShrecVfiles);


MFS_STATUS MFS_STORAGE_WRAPPER_GetNumShrecVfilesToTruncate(MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                                           MFS_STORAGE_ENTITY_ID            shrecId,
                                                           XI64                             shrecEndBytes,
                                                           int                             *pNumShrecVfiles);

MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecVfilesToTruncate(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                        MFS_STORAGE_ENTITY_ID           shrecId,
                                                        XI64                            shrecEndBytes,
                                                        int                             numShrecVfiles,
                                                        MFS_STORAGE_VFILE_DATA         *pArrayVfileData);

MFS_STATUS MFS_STORAGE_WRAPPER_SetStatusVfilesWithoutShrec (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                            MFS_STORAGE_ENTITY_STATUS       vfileStatus);


MFS_STATUS MFS_STORAGE_WRAPPER_SetStatusShrecVfiles (MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                                     MFS_STORAGE_ENTITY_ID          shrecId,
                                                     MFS_STORAGE_ENTITY_STATUS      vfileStatus);


MFS_STATUS MFS_STORAGE_WRAPPER_GetAllVfilesWithRef (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                    int                             numVfiles,
                                                    MFS_STORAGE_REFERENCE_VFILE    *pArrayRefVfile);


MFS_STATUS MFS_STORAGE_WRAPPER_DeleteAllVfilesByStatus (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                        MFS_STORAGE_ENTITY_STATUS       vfileStatus);


MFS_STATUS MFS_STORAGE_WRAPPER_DeleteAllShrecsByStatus (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                                        MFS_STORAGE_ENTITY_STATUS       shrecStatus);


MFS_STATUS MFS_STORAGE_WRAPPER_IsEntityExist (MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                              MFS_STORAGE_ENTITY_ID         entityId,
                                              MSM_MFS_INTERNAL_ENTITY_TYPE  entityType,
                                              XBOOL                          *pBExist);


/**   @brief Create a new shrec segment in the DB and return the segmentID

      @param[in/out] pShrecSegData - the segment data

      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_CreateShrecSegment (MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                                   MFS_STORAGE_SHREC_SEGMENT_DATA          *pShrecSegData);

/**   @brief update the data of a shrec segment in storage

      @param[in] pShrecSegData - the new segment data

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_UpdateShrecSegmentData (MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                                       const MFS_STORAGE_SHREC_SEGMENT_DATA    *pShrecSegData);


/**   @brief delete a shrec segment according to its segmentId

      @param[in] segmentId - the segment id

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_DeleteShrecSegmentById (MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                                       MFS_STORAGE_ENTITY_ID                    segmentId);


/**   @brief delete all the segments of the specified shrec

      @param[in] shrecId - the shrec id

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_DeleteAllSegmentsOfShrec (MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                                         MFS_STORAGE_ENTITY_ID    shrecId);


/**   @brief get the segments data of the specified shrec

      @param[in] shrecId - the shrec id
      @param[in] numSegments - the number of segments for this shrec
      @param[out] pShrecSegData - the array of segment data of the shrec
      @param[out] pActualNumSegments - actual number of segments for this shrec

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetSegmentsOfShrecOrderedByTime(MFS_STORAGE_DB_CONTEXT_ID         dbConId,
                                                               MFS_STORAGE_ENTITY_ID             shrecId,
                                                               int                               numSegments,
                                                               MFS_STORAGE_SHREC_SEGMENT_DATA    *pShrecSegData,
                                                               int                               *pActualNumSegments);


/**   @brief get the segments data of the specified shrec

      @param[in] numTempVfiles - number of temporary vfiles
      @param[out] pShrecSegData - the array of temp vfiles data

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */

MFS_STATUS MFS_STORAGE_WRAPPER_GetTempVfiles(MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                             int                                    numTempVfiles,
                                             MFS_STORAGE_VFILE_DATA                *pVfileDataArr);

/**   @brief Beging DB transaction

      @param[in] numTempVfiles - number of temporary vfiles
      @param[out] pShrecSegData - the array of temp vfiles data

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_BeginDBTransaction(MFS_STORAGE_DB_CONTEXT_ID  dbConId, bool isInternal);


/**   @brief Complete DB transaction

      @param[in] numTempVfiles - number of temporary vfiles
      @param[out] pShrecSegData - the array of temp vfiles data

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_EndDBTransaction(MFS_STORAGE_DB_CONTEXT_ID  dbConId, bool isInternal);

/**   @brief Rollback DB transaction

      @param[in] numTempVfiles - number of temporary vfiles
      @param[out] pShrecSegData - the array of temp vfiles data

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_RollbackDBTransaction(MFS_STORAGE_DB_CONTEXT_ID  dbConId, bool isInternal);

/**   @brief Finalize prepared statements that are used mostly during startup.

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_FinalizeStartupStmts(void);

/**   @brief Clean all db tables without removing the content on disk

      @return #STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_ClearAllTables (MFS_STORAGE_DB_CONTEXT_ID        dbConId);



/**   @brief Set shrec source
      @param[in] dbConId DB connection id
      @param[in] shrecId Shrec id
      @param[in] source_locator Source locator
      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_SetShrecSource(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                              MFS_STORAGE_ENTITY_ID shrecId,
                                              SYSTEMLOCATOR_Handle source_locator);

/**   @brief Get shrec source
      @param[in] dbConId DB connection id
      @param[in] shrecId Shrec id
      @param[out] p_source_locator Source locator
      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_GetShrecSource(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                              MFS_STORAGE_ENTITY_ID shrecId,
                                              SYSTEMLOCATOR_Handle *p_source_locator);

/**   @brief Discovers if one or more shrec source locators are null and require updating.
      @param[in] dbConId DB connection id
      @param[out] isUpdateReq True if a source locator requires updating, otherwise false.
      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_IsShrecSourceUpdReq(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                   bool *isUpdateReq);

/**   @brief Discovers if the shrec source locator uri matches for the shrec id.
      @param[in] dbConId DB connection id
      @param[in] shrecId Shrec id
      @param[in] source_locator_uri URI of source locator
      @param[out] isMatch True if the source locator matches, otherwise false.
      @return #MFS_STATUS_OK on success,
      @return #MFS_STATUS_ERROR when error occurs
 */
MFS_STATUS MFS_STORAGE_WRAPPER_IsShrecSourceAMatch(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                  MFS_STORAGE_ENTITY_ID shrecId,
                                                  const char* source_locator_uri,
                                                  bool *isMatch);
/** @}
  * End of group belonging
  */

#endif /* MFS_STORAGE_WRAPPER_H_ */


