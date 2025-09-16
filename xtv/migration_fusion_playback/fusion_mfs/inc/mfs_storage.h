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

#ifndef MFS_STORAGE_H_
#define MFS_STORAGE_H_

#include "xtvtypes.h"

#include "mfs_common.h"
#include "mfs_low.h"
#include "system_common.h"



/** @addtogroup MFS_STORAGE_DATATYPES
  * The following typedefs and definitions belong to group MFS_STORAGE
  *  @{
  */

typedef        XULONG        MFS_STORAGE_ENTITY_ID;
#define        MFS_STORAGE_ENTITY_ID_INVALID        0U

typedef        int        MFS_STORAGE_DB_CONTEXT_ID;
#define        MFS_STORAGE_DB_CONTEXT_ID_INVALID    -1

#define        MFS_STORAGE_SHREC_BASE    0x1U

#define        MFS_STORAGE_VFILE_BASE    0x50000000U


/*define the max number of properties in entry of vfile or shrec(the greater).
used to define global properties array in msm_mfs.c*/
#define MFS_STORAGE_MAX_PROPERTIES_NUM 10

/* MFS_BACKUP_POLICY_TYPE values are stored in mfs.cfg so they must not be changed! */
typedef enum MFS_BACKUP_POLICY_TYPE_
{
    MFS_BACKUP_POLICY_UNDEF = 0,
    MFS_BACKUP_POLICY_NONE,
    MFS_BACKUP_POLICY_DISK_SPIN_DOWN,
    MFS_BACKUP_POLICY_IMMEDIAT,
    MFS_BACKUP_POLICY_LAST,
}MFS_BACKUP_POLICY_TYPE;

typedef enum MFS_STORAGE_PROPERTY_TYPE_
{
    MFS_STORAGE_PROPERTY_TYPE_UNDEF=0,
    MFS_STORAGE_PROPERTY_TYPE_XI64,
    MFS_STORAGE_PROPERTY_TYPE_XULONG,
    MFS_STORAGE_PROPERTY_TYPE_XUSHORT,
    MFS_STORAGE_PROPERTY_TYPE_STRING,
    MFS_STORAGE_PROPERTY_TYPE_XBOOL,
    MFS_STORAGE_PROPERTY_TYPE_LAST

}MFS_STORAGE_PROPERTY_TYPE;

typedef enum MFS_STORAGE_ENTITY_STATUS_
{
    /* These statuses are for regular recording */
    MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED=0,
    MFS_STORAGE_ENTITY_STATUS_PARTIALLY_TRUNCATED,
    MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED,
    MFS_STORAGE_ENTITY_STATUS_CORRUPTED,
    MFS_STORAGE_ENTITY_STATUS_RECORDING,
    /* These statuses are for PDL shrec */
    MFS_STORAGE_ENTITY_STATUS_IMPORT_NOT_STARTED,
    MFS_STORAGE_ENTITY_STATUS_IMPORT_RUNNING,
    MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS,
    MFS_STORAGE_ENTITY_STATUS_IMPORT_FAILED,
    MFS_STORAGE_ENTITY_STATUS_IMPORT_ABORTED,
    MFS_STORAGE_ENTITY_STATUS_LAST
}MFS_STORAGE_ENTITY_STATUS;

typedef enum MFS_SHREC_TYPE_
{
    MFS_SHREC_TYPE_ILLEGAL,
    MFS_SHREC_TYPE_REGULAR,
    MFS_SHREC_TYPE_PDL,
    MFS_SHREC_TYPE_LEGACY,
    MFS_SHREC_TYPE_BDL,
    MFS_SHREC_TYPE_SSDL,
    MFS_SHREC_TYPE_STREAM_ONLY,
    MFS_SHREC_TYPE_LAST
} MFS_SHREC_TYPE;

typedef enum MFS_STORAGE_PROP_SHREC_
{
    MFS_STORAGE_PROP_SHREC_INVALID = 0,
    MFS_STORAGE_PROP_SHREC_ID,
    MFS_STORAGE_PROP_SHREC_MDI_END_TIME,
    MFS_STORAGE_PROP_SHREC_MDI_END_BYTES,
    MFS_STORAGE_PROP_SHREC_PFILE_PATH,
    MFS_STORAGE_PROP_SHREC_STATUS,
    MFS_STORAGE_PROP_SHREC_TYPE,
    MFS_STORAGE_PROP_SHREC_IS_GC_NEEDED,
    MFS_STORAGE_PROP_SHREC_ACQ_STATUS,
    MFS_STORAGE_PROP_SHREC_LAST
}MFS_STORAGE_PROP_SHREC;

typedef enum MFS_STORAGE_PROP_VFILE_
{
    MFS_STORAGE_PROP_VFILE_INVALID= 1000,
    MFS_STORAGE_PROP_VFILE_ID,
    MFS_STORAGE_PROP_VFILE_SHREC_ID,
    MFS_STORAGE_PROP_VFILE_MDI_START_TIME,
    MFS_STORAGE_PROP_VFILE_MDI_END_TIME,
    MFS_STORAGE_PROP_VFILE_MDI_START_BYTES,
    MFS_STORAGE_PROP_VFILE_MDI_END_BYTES,
    MFS_STORAGE_PROP_VFILE_IS_TEMP,
    MFS_STORAGE_PROP_VFILE_STATUS,
    MFS_STORAGE_PROP_VFILE_LAST
}MFS_STORAGE_PROP_VFILE;


/** @brief struct MFS_STORAGE_SHREC_DATA */
typedef struct MFS_STORAGE_SHREC_DATA_
{
    MFS_STORAGE_ENTITY_ID        shrecId;
    XI64                        shrecMdiEndTime;
    XI64                        shrecMdiEndBytes;
    XCHAR                        pfilePath[MFS_LOW_MAX_PATH_SIZE];
    MFS_STORAGE_ENTITY_STATUS   shrecStatus;
    MFS_SHREC_TYPE              shrecType;
    MSM_MFS_ACQ_STATUS          acqStatus;
    XBOOL                       isGCNeeded;
}MFS_STORAGE_SHREC_DATA;

/** @brief struct MFS_STORAGE_VFILE_DATA */
typedef struct MFS_STORAGE_VFILE_DATA_
{
    MFS_STORAGE_ENTITY_ID        vfileId;
    MFS_STORAGE_ENTITY_ID        vfileShrecId;
    XI64                        vfileMdiStartTime;
    XI64                        vfileMdiEndTime;
    XI64                        vfileMdiStartBytes;
    XI64                        vfileMdiEndBytes;
    XBOOL                        isTemp;
    MFS_STORAGE_ENTITY_STATUS   vfileStatus;
}MFS_STORAGE_VFILE_DATA;

typedef struct MFS_GC_SEGMENT_INFO_
{
/*    MFS_STORAGE_ENTITY_ID        vFileId;*/
    XI64  startTime;
    XI64  endTime;
    XI64  startBytes;
    XI64  endBytes;
} MFS_GC_SEGMENT_INFO;

/** @brief struct MFS_STORAGE_PROP_BUF */
typedef struct MFS_STORAGE_PROP_BUF_
{
    XUSHORT     length; /*!< @brief length of buff */
    XUCHAR     *buff; /*!< @brief buff size is length {SIZEPARAM(length) SIZECONST(255)} */
} MFS_STORAGE_PROP_BUF;


/** @brief union MFS_STORAGE_PROP_VALUE */
typedef union MFS_STORAGE_PROP_VALUE_
{
    XI64                  xi64Val;
    XULONG                xulongVal;
    XUSHORT               xushortVal;
    XBOOL                 xboolVal;
    MFS_STORAGE_PROP_BUF  bufVal;
} MFS_STORAGE_PROP_VALUE;


/** @brief struct MFS_STORAGE_PROP_DATA */
typedef struct MFS_STORAGE_PROP_DATA_
{
    XUSHORT                    propId;
    MFS_STORAGE_PROPERTY_TYPE  propType;
    MFS_STORAGE_PROP_VALUE     propValue;
}MFS_STORAGE_PROP_DATA;


typedef struct MFS_STORAGE_VFILE_BYTES_INFO_
{
/*    MFS_STORAGE_ENTITY_ID        vFileId;*/
    XI64                        vFileMdiStartBytes;
    XI64                        vFileMdiEndBytes;
}MFS_STORAGE_VFILE_BYTES_INFO;


typedef struct MFS_STORAGE_SHREC_TO_DELETE_INFO_
{
    MFS_STORAGE_ENTITY_ID    shrecId;
    XUCHAR                    pFilePath[MFS_LOW_MAX_PATH_SIZE];
}MFS_STORAGE_SHREC_TO_DELETE_INFO;


typedef struct MFS_STORAGE_GC_HISTORY_DATA_
{
    MFS_STORAGE_ENTITY_ID    shrecId;
    XI64                    holeStartTime;
    XI64                    holeStartBytes;
    XI64                    holeEndTime;
    XI64                    holeEndBytes;
}MFS_STORAGE_GC_HISTORY_DATA;

typedef struct MFS_STORAGE_REFERENCE_VFILE_
{
    MFS_STORAGE_ENTITY_ID    vfileId;
    MFS_STORAGE_ENTITY_ID   vfileShrecId;
    int                     referenceCount;
}MFS_STORAGE_REFERENCE_VFILE;

typedef struct MFS_STORAGE_SHREC_SEGMENT_DATA_
{
    MFS_STORAGE_ENTITY_ID    segmentId;
    MFS_STORAGE_ENTITY_ID   segShrecId;
    XI64                    segStartTime;
    XI64                    segStartBytes;
    XI64                    segEndTime;
    XI64                    segEndBytes;
}MFS_STORAGE_SHREC_SEGMENT_DATA;


typedef enum MFS_STORAGE_REQUEST_TYPE_
{
    MFS_STORAGE_REQUEST_TYPE_OVERLAP_VFILES = 0,
    MFS_STORAGE_REQUEST_TYPE_SHREC_VFILES,
    MFS_STORAGE_REQUEST_TYPE_SHREC_SEGMENTS,
    MFS_STORAGE_REQUEST_TYPE_ALL_SHRECS,
    MFS_STORAGE_REQUEST_TYPE_ALL_VFILES,
    MFS_STORAGE_REQUEST_TYPE_TEMP_VFILES,
    MFS_STORAGE_REQUEST_TYPE_SHRECS_TO_DELETE
}MFS_STORAGE_REQUEST_TYPE;


/* for each vfile in the list */
typedef struct MFS_STORAGE_VFLIST_VFILE_DATA_
{
    MFS_STORAGE_DB_CONTEXT_ID   dbConId;        /* vfile DB connection id */
    MFS_STORAGE_ENTITY_ID       vfileId;        /* unique vfile id */
    MFS_STORAGE_ENTITY_ID       vfileShrecId;   /* unique shrec id */

    XI64 absTime;           /* list absolute time for the vfile when added to list */
    XI64 origMdiStartTime;  /* original start time for the vfile (shrec time) when added to list or start rec  */

    XI64 absBytes;          /* list absolute bytes for the vfile when added to list */
    XI64 origMdiStartBytes; /* original start bytes for the vfile (shrec bytes) when added to list or start rec */

} MFS_STORAGE_VFLIST_VFILE_DATA;

/* for each vfile list */
typedef struct MFS_STORAGE_VFLIST_DATA_
{
    MFS_STORAGE_VFLIST_VFILE_DATA   *pVFData;       /* pointer to array of vfile data */

    MFS_STORAGE_ENTITY_ID           VFListId;       /* unique list Id */
    uint32_t                        vfile_count;    /* count of vfiles in the list */
} MFS_STORAGE_VFLIST_DATA;


SYSTEM_STATUS MFS_STORAGE_Init(void);

SYSTEM_STATUS MFS_STORAGE_Term(void);

SYSTEM_STATUS MFS_STORAGE_InitDatabase(void);

XBOOL MFS_STORAGE_GetIsDbInitalized(void);

SYSTEM_STATUS MFS_STORAGE_ActivateDbContext(SYSTEMCOMMON_DEVICE_HANDLE        deviceHandle,
                                            MFS_STORAGE_DB_CONTEXT_ID                   *pDbConId);

SYSTEM_STATUS MFS_STORAGE_ReleaseDbContext (MFS_STORAGE_DB_CONTEXT_ID dbConId);

SYSTEM_STATUS MFS_STORAGE_TermDatabase(void);


/**   @brief get new entity id for shrec and vfile

      @param[in] entityType
      @param[out] pNewEntityId

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_GetNewEntityId(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                         const MSM_MFS_INTERNAL_ENTITY_TYPE        entityType,
                                         MFS_STORAGE_ENTITY_ID                   *pNewEntityId);



/**   @brief create shrec entity in storage.

      @param[in] pShrecdata new shrec data

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_CreateShrecEntity(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                            const MFS_STORAGE_SHREC_DATA           *pShrecdata);


/**   @brief create vfile entity in storage.

      @param[in] pVfileData new vfile data

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_CreateVfileEntity(MFS_STORAGE_DB_CONTEXT_ID         dbConId,
                                            const MFS_STORAGE_VFILE_DATA    *pVfileData);

/**   @brief Delete vfile from storage

      @param[in] shrecId the entity id to delete
      @param[out] pFilePath the file path of the shrec that is being deleted

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_DeleteShrec(MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                      const MFS_STORAGE_ENTITY_ID       shrecId);

/**   @brief Delete vfile from storage

      @param[in] vfileId the vfile id to delete
      @param[in] vfileShrecId the vfile shrec id
      @param[out] bDeleteShrec

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_DeleteVfile(MFS_STORAGE_DB_CONTEXT_ID                    dbConId,
                                      const MFS_STORAGE_ENTITY_ID            vfileId,
                                      const MFS_STORAGE_ENTITY_ID            vfileShrecId,
                                      XBOOL                                   *bDeleteShrec);



/**   @brief update properties in storage

      @param[in] entityId
      @param[in] pPropArray {SIZEPARAM(arrLen) SIZECONST(10)}
      @param[in] arrLen

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_SetProperties(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                        const MFS_STORAGE_ENTITY_ID         entityId,
                                        MSM_MFS_INTERNAL_ENTITY_TYPE        entityType,
                                        const MFS_STORAGE_PROP_DATA         *pPropArray,
                                        int                                    arrLen);


/**   @brief get all data relating to specific shrec

      @param[in] shrecId
      @param[out] pShrecData  - data of the specific shrec

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_GetShrecData(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                       const MFS_STORAGE_ENTITY_ID            shrecId,
                                       MFS_STORAGE_SHREC_DATA               *pShrecData);


/**   @brief get all data relating to specific vfile

      @param[in] vfileId
      @param[out] pVfileData - data of the specifc vfile

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_GetVfileData(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                       const MFS_STORAGE_ENTITY_ID            vfileId,
                                       MFS_STORAGE_VFILE_DATA               *pVfileData);

/**   @brief MFS_Low starts using the entity

      @param[in] entityId

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_StartUsingEntity(MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                           MFS_STORAGE_ENTITY_ID            entityId,
                                           MSM_MFS_INTERNAL_ENTITY_TYPE     entityType);


/**   @brief MFS_Low end using the entity

      @param[in] entityId

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_EndUsingEntity(MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                         MFS_STORAGE_ENTITY_ID            entityId,
                                         MSM_MFS_INTERNAL_ENTITY_TYPE   entityType);



/**   @brief find entity type by it's id

      @param[in] entityId
      @param[out] pEntityType

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_GetEntityTypeById(MFS_STORAGE_ENTITY_ID                entityId,
                                            MSM_MFS_INTERNAL_ENTITY_TYPE       *pEntityType);


/**   @brief Print header with column names for printing shrec/vfile data

      @return #STATUS_OK on success,
 */
SYSTEM_STATUS MFS_STORAGE_PrintShrecDataHeader(void);

/**   @brief Print header with column names for printing shrec/vfile data

      @return #STATUS_OK on success,
 */
SYSTEM_STATUS MFS_STORAGE_PrintVfileDataHeader(void);


/**   @brief Print shrec data

      @param[in] pShrecData - data to print

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when parameter is null
 */
SYSTEM_STATUS MFS_STORAGE_PrintShrecData(const MFS_STORAGE_SHREC_DATA *pShrecData);


/**   @brief Print vfile data

      @param[in] pVFileData - data to print

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when parameter is null
 */
SYSTEM_STATUS MFS_STORAGE_PrintVfileData(const MFS_STORAGE_VFILE_DATA *pVFileData);


/**   @brief Returns the number of entities there are in the DB
             according to the request type.

      @param[in] entityId - id of the entity (shrec or vfile)
                            for which is the request.
      @param[in] reqType  - the type of the request (see above MFS_STORAGE_REQUEST_TYPE)
      @param[out] numEntities - the number of entities according to the request type.

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when parameter is null
 */
SYSTEM_STATUS MFS_STORAGE_GetNumForRequestById(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                               MFS_STORAGE_ENTITY_ID                entityId,
                                               MFS_STORAGE_REQUEST_TYPE                reqType,
                                               int                                   *pNumEntities);

/**   @brief Returns the number of entities there are in the DB
             according to the request type.

      @param[in] reqType  - the type of the request (see above MFS_STORAGE_REQUEST_TYPE)
      @param[out] numEntities - the number of entities according to the request type.

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when parameter is null
 */
SYSTEM_STATUS MFS_STORAGE_GetNumForRequest(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                           MFS_STORAGE_REQUEST_TYPE                reqType,
                                           int                                   *pNumEntities);

/**   @brief Get the StartBytes and EndBytes of all vfiles whose bytes
        overlap with the bytes of the vfile parameter

      @param[in] vfileId - id of vfile for which to find overlapping vfiles
      @param[in,out] numOverlappingVfiles - input: maximum number of vfiles
            to return as there is space allocated only for this
            output: number of vfiles actually returned
      @param[out] pVFileBytesInfo - array with startBytes and endBytes for
            each overlapping vfile

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when parameter is null
 */
SYSTEM_STATUS MFS_STORAGE_GetOverlappingVfilesInfo(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                                   const MFS_STORAGE_ENTITY_ID            vfileId,
                                                   int                                   *numOverlappingVfiles,
                                                   MFS_STORAGE_VFILE_BYTES_INFO           *pVFileBytesInfo);

/**   @brief deletes all shrecs that are to be deleted and returns the path

      @param[in/out] numShrecsToBeDeleted - in: the maximum number of shrecs to
                    delete based on the amount of space allocated in the
                    array pShrecsToBeDeleted; out: the number of shrecs actually
                    deleted
                    table of shrecs to be deleted
      @param[out] pShrecsToBeDeleted - array with the id and path of the shrecs
                    that were deleted

      @return #MFS_STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_GetShrecsToBeDeleted(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                               int                                   *numShrecsToBeDeleted,
                                               MFS_STORAGE_SHREC_TO_DELETE_INFO       *pShrecsToBeDeleted);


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
SYSTEM_STATUS MFS_STORAGE_GetGCVfileList(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                         MFS_STORAGE_ENTITY_ID                 shrecId,
                                         int                                *numVfiles,
                                         MFS_GC_SEGMENT_INFO                *pVFileInfo);

/**   @brief check if shrec is to be deleted

      @param[in] shrecId
      @param[out] bDeleteShrec - whether it is to be deleted or not

      @return #MFS_STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_IsShrecToBeDeleted (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                              const MFS_STORAGE_ENTITY_ID        shrecId,
                                              XBOOL                               *bDeleteShrec);

/**   @brief store the data relevant to a GCR.

      @param[in] pGCHistoryData - the data to store.

      @return #MFS_STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_StoreGCHistoryData (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                              const MFS_STORAGE_GC_HISTORY_DATA *pGCHistoryData);

/**   @brief get the data relevant to a last GCR.

      @param[out] pGCHistoryData - the data of the GCR.
      @param[out] pMoreRow - boolean which says if there is more than 1
                             row or not in MFS_GC_HISTORY.


      @return #MFS_STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_GetGCHistoryData (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                            MFS_STORAGE_GC_HISTORY_DATA            *pGCHistoryData,
                                            XBOOL                                *pIsDataFound);

SYSTEM_STATUS MFS_STORAGE_RemoveGCHistoryData(MFS_STORAGE_DB_CONTEXT_ID                dbConId);


SYSTEM_STATUS MFS_STORAGE_GetShrecsToCheck (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                            int                                 numShrecToCheck,
                                               MFS_STORAGE_SHREC_DATA               *pArrayShrecData);


SYSTEM_STATUS MFS_STORAGE_GetShrecVfiles (MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                          MFS_STORAGE_ENTITY_ID      shrecId,
                                          int                        numShrecVfiles,
                                          MFS_STORAGE_VFILE_DATA     *pArrayVfileData,
                                          int                        *pActualNumShrecVfiles,
                                          MFS_STORAGE_VFILE_DATA     **ppArrayVfileData,
                                          XBOOL                      *pIsAllocated);


SYSTEM_STATUS MFS_STORAGE_GetNumShrecVfilesToTruncate(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                                      MFS_STORAGE_ENTITY_ID               shrecId,
                                                      XI64                                shrecEndBytes,
                                                      int                                *pNumShrecVfiles);

SYSTEM_STATUS MFS_STORAGE_GetShrecVfilesToTruncate(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                                   MFS_STORAGE_ENTITY_ID                   shrecId,
                                                   XI64                                    shrecEndBytes,
                                                   int                                     numShrecVfiles,
                                                   MFS_STORAGE_VFILE_DATA                 *pArrayVfileData);

SYSTEM_STATUS MFS_STORAGE_SetStatusShrecVfiles (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                                MFS_STORAGE_ENTITY_ID                shrecId,
                                               MFS_STORAGE_ENTITY_STATUS            vfileStatus);

SYSTEM_STATUS MFS_STORAGE_SetStatusVfilesWithoutShrec (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                                       MFS_STORAGE_ENTITY_STATUS            vfileStatus);

SYSTEM_STATUS MFS_STORAGE_GetAllVfilesWithRef (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                               int                                     numVfiles,
                                               MFS_STORAGE_REFERENCE_VFILE            *pArrayRefVfile);


SYSTEM_STATUS MFS_STORAGE_DeleteAllVfilesByStatus (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                                   MFS_STORAGE_ENTITY_STATUS            vfileStatus);


SYSTEM_STATUS MFS_STORAGE_DeleteAllShrecsByStatus (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                                   MFS_STORAGE_ENTITY_STATUS            shrecStatus);


SYSTEM_STATUS MFS_STORAGE_IsEntityExist (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                         MFS_STORAGE_ENTITY_ID                entityId,
                                         XBOOL                               *pBExist);


/**   @brief create a shrec segment in storage and return the segment id

      @param[in/out] pShrecSegData - the new segment data

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_CreateShrecSegment(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                             MFS_STORAGE_SHREC_SEGMENT_DATA    *pShrecSegData);


/**   @brief update the data of a shrec segment in storage

      @param[in] pShrecSegData - the new segment data

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_UpdateShrecSegmentData (MFS_STORAGE_DB_CONTEXT_ID                    dbConId,
                                                  const MFS_STORAGE_SHREC_SEGMENT_DATA *pShrecSegData);


/**   @brief update the data of a shrec segment in storage

      @param[in] segmentId - the segment id

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_DeleteShrecSegmentById (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                                  MFS_STORAGE_ENTITY_ID      segmentId);



/**   @brief delete all the segments of the specified shrec

      @param[in] shrecId - the shrec id

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_DeleteAllSegmentsOfShrec (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                                    MFS_STORAGE_ENTITY_ID                shrecId);


/**   @brief get the segments data of the specified shrec

      @param[in] shrecId - the shrec id
      @param[in] numSegments - the number of segments (result array size)
      @param[in] pShrecSegData - the segment data array to use for results (memory will be allocated if not large enough)
      @param[out] pActualNumSegments - actual number of segments for this shrec
      @param[out] ppShrecSegData - result array of segment data of the shrec
      @param[out] pIsAllocated - memory was allocated - free ppShrecSegData.

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_GetSegmentsOfShrecOrderedByTime(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                          MFS_STORAGE_ENTITY_ID              shrecId,
                                                          int                                numSegments,
                                                          MFS_STORAGE_SHREC_SEGMENT_DATA     *pShrecSegData,
                                                          int                                *pActualNumSegments,
                                                          MFS_STORAGE_SHREC_SEGMENT_DATA     **ppShrecSegData,
                                                          XBOOL                              *pIsAllocated);



/**   @brief get the segments data of the specified shrec

      @param[in]  numTempVfiles - number of temp vfiles in the DB.
      @param[out] pVfileDataArr - the array of temp vfiles data

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_GetTempVfiles(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                        int                                     numTempVfiles,
                                        MFS_STORAGE_VFILE_DATA                 *pVfileDataArr);


/**   @brief Print all db contents, shrec followed by its vfiles

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when parameter is null
 */
SYSTEM_STATUS MFS_STORAGE_DumpDb(MFS_STORAGE_DB_CONTEXT_ID                dbConId);


/**   @brief Begin a DB transaction

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when parameter is null
 */
SYSTEM_STATUS MFS_STORAGE_BeginDBTransaction(MFS_STORAGE_DB_CONTEXT_ID  dbConId, bool isInternal);

/**   @brief End a DB transaction

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when parameter is null
 */
SYSTEM_STATUS MFS_STORAGE_EndDBTransaction(MFS_STORAGE_DB_CONTEXT_ID  dbConId, bool isInternal);

/**   @brief Rollback a DB transaction

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when parameter is null
 */
SYSTEM_STATUS MFS_STORAGE_RollbackDBTransaction(MFS_STORAGE_DB_CONTEXT_ID  dbConId, bool isInternal);

/**   @brief Finalize prepared statements that are used mostly during startup.

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_FinalizeStartupStmts(void);

/**   @brief Clean all db tables without removing the content on disk

      @return #STATUS_OK on success,
       @return #MFS_STATUS_ERROR when error occurs
 */
SYSTEM_STATUS MFS_STORAGE_ClearAllTables(MFS_STORAGE_DB_CONTEXT_ID        dbConId);


SYSTEM_STATUS MFS_STORAGE_CreateVFListEntity(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                             MFS_STORAGE_ENTITY_ID VFListId,
                                             XBOOL isTemp);

SYSTEM_STATUS MFS_STORAGE_VFListExists(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                       MFS_STORAGE_ENTITY_ID      VFListId,
                                       bool      *pExists);

SYSTEM_STATUS MFS_STORAGE_GetVFListData(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                       MFS_STORAGE_ENTITY_ID      VFListId,
                                       MFS_STORAGE_VFLIST_DATA      **ppVFListData);

SYSTEM_STATUS MFS_STORAGE_VFListAddVfile (MFS_STORAGE_ENTITY_ID            VFListId,
                                          MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                          MFS_STORAGE_ENTITY_ID            vfileId);


SYSTEM_STATUS MFS_STORAGE_VFListRemoveVfile (MFS_STORAGE_ENTITY_ID         VFListId,
                                             MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                             MFS_STORAGE_ENTITY_ID           vfileId);

SYSTEM_STATUS MFS_STORAGE_VFListRemoveVfileByIndex (MFS_STORAGE_ENTITY_ID VFListId,
                                                    uint32_t vfile_index);

SYSTEM_STATUS MFS_STORAGE_VFListRemoveAllVfiles (MFS_STORAGE_ENTITY_ID VFListId);

SYSTEM_STATUS MFS_STORAGE_VFListGetVfileCount (MFS_STORAGE_ENTITY_ID        VFListId,
                                               uint32_t                     *pVfile_count);

SYSTEM_STATUS MFS_STORAGE_VFListGetVfileIdByIndex (MFS_STORAGE_ENTITY_ID      VFListId,
                                                 uint32_t                   vfile_index,
                                                 MFS_STORAGE_DB_CONTEXT_ID     *dbConId,
                                                 MFS_STORAGE_ENTITY_ID           *vfileId);


SYSTEM_STATUS MFS_STORAGE_DeleteVFListEntity(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                             MFS_STORAGE_ENTITY_ID  VFListId);


SYSTEM_STATUS MFS_STORAGE_SetShrecSource(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                         MFS_STORAGE_ENTITY_ID shrecId,
                                         SYSTEMLOCATOR_Handle source_locator);

SYSTEM_STATUS MFS_STORAGE_GetShrecSource(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                         MFS_STORAGE_ENTITY_ID shrecId,
                                         SYSTEMLOCATOR_Handle *p_source_locator);

SYSTEM_STATUS MFS_STORAGE_IsShrecSourceUpdReq(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                              bool *isUpdateReq);

SYSTEM_STATUS MFS_STORAGE_IsShrecSourceAMatch(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                              MFS_STORAGE_ENTITY_ID shrecId,
                                              const char* source_locator_uri,
                                              bool *isMatch);

SYSTEM_STATUS MFS_STORAGE_VFListGetVFListId (MFS_STORAGE_DB_CONTEXT_ID    dbConId,
                                             MFS_STORAGE_ENTITY_ID        vfileId,
                                             MFS_STORAGE_ENTITY_ID      *VFListId,
                                             uint32_t                     *vfile_index);


SYSTEM_STATUS MFS_STORAGE_VFListFindVfileMatchForAbsolutePosition (MFS_STORAGE_ENTITY_ID VFListId,
                                                                    const XI64 *pAbsTime,
                                                                    const XI64 *pAbsBytes,
                                                                    uint32_t *vfile_index,
                                                                    MFS_STORAGE_VFLIST_VFILE_DATA *pVFData);

SYSTEM_STATUS MFS_STORAGE_VFListGetVFData(MFS_STORAGE_ENTITY_ID VFListId,
                                          uint32_t vfile_index,
                                          MFS_STORAGE_VFLIST_VFILE_DATA *pVFData);

SYSTEM_STATUS MFS_STORAGE_VFListSetVFData(MFS_STORAGE_ENTITY_ID VFListId,
                                          uint32_t vfile_index,
                                          const MFS_STORAGE_VFLIST_VFILE_DATA *pVFData);

SYSTEM_STATUS MFS_STORAGE_VFListGetVFDataByVfileId(MFS_STORAGE_ENTITY_ID VFListId,
                                                   MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                   MFS_STORAGE_ENTITY_ID vfileId,
                                                   uint32_t *vfile_index,
                                                   MFS_STORAGE_VFLIST_VFILE_DATA *pVFData);
uint32_t MFS_STORAGE_VFListGetMax(void);
uint32_t MFS_STORAGE_VFListGetMaxVfiles(void);
uint32_t* MFS_STORAGE_VFListGetSortIndex(void);


MFS_BACKUP_POLICY_TYPE MFS_STORAGE_BackupPolicy(void);


/* stores a reference locator associated with a vfile, locator is removed with the vfile */
SYSTEM_STATUS MFS_STORAGE_StoreVfileRefLocator(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                               MFS_STORAGE_ENTITY_ID vfileId,
                                               MFS_STORAGE_ENTITY_ID shrecId,
                                               SYSTEMLOCATOR_Handle ref_locator);

/* if a reference locator is passed in that matches one stored a vfile locator is returned */
SYSTEM_STATUS MFS_STORAGE_GetVfileLocWithRefLoc(SYSTEMLOCATOR_Handle *locator);


#endif


