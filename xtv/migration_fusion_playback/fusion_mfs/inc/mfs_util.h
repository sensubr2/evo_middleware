#ifndef MFS_UTIL_H_
#define MFS_UTIL_H_

#include "msm_types.h"
#include "xdebug.h"
#include "xtvfsapi.h"
#include "mfs_disk_man.h"

#include "fusion_to_ivp_wrapper_debug.h"

typedef enum _XDEBUG_MFS_FILE_ID {
    E_XDEBUG_MFS_ALGEBRA_FILE_ID,
    E_XDEBUG_MFS_COMMON_FILE_ID,
    E_XDEBUG_MFS_DISK_MAN_FILE_ID,
    E_XDEBUG_MFS_GC_FILE_ID,
    E_XDEBUG_MFS_INIT_FILE_ID,
    E_XDEBUG_MFS_LOW_FILE_ID,
    E_XDEBUG_MFS_REBOOT_FILE_ID,
    E_XDEBUG_MFS_SERIALIZE_FILE_ID,
    E_XDEBUG_MFS_STORAGE_FILE_ID,
    E_XDEBUG_MFS_STORAGE_WRAPPER_FILE_ID,
    E_XDEBUG_MFS_STUBS_FILE_ID,
    E_XDEBUG_MFS_UTIL_FILE_ID,
    E_XDEBUG_MFS_MSM_MFS_FILE_ID
} XDEBUG_MFS_FILE_ID;

/** @brief struct MFS_UTIL_CONFIG_DATA */
typedef struct MFS_UTIL_CONFIG_DATA_
{
    uint32_t    vflist_max;
    uint32_t    vflist_max_vfiles;
    uint32_t    max_shrec_cache;
    uint32_t    max_vfile_cache;
    uint32_t    max_open_sessions;
    MFS_BACKUP_POLICY_TYPE backup_policy;
} MFS_UTIL_CONFIG_DATA;


/*
 *    Init the MFSUTIL module
 */
void MFSUTIL_Init(void);

/*
 *    Checks if the given value is invalid.
 *  Returns XTRUE or XFALSE accordingly.
 */
XBOOL MFSUTIL_IsInvalid64 (XI64 val64);

/*
 *    Sets XI64 variable to invalid value
 */
void MFSUTIL_SetInvalid64 (XI64    *pVal64);


/* Retrieves vfile start and end in absolute position.  If the recording is in
 *           progress then queries metadata for the current end position.
 * params:   IN dbConId       - the db context ID.
 *             IN pVFileData - a pointer to the vfile data structure.
 *           OUT  start and end
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_RECORD_NOT_STARTED - if there is no yet start time
 *           MSM_MFS_STATUS_ERROR - in case of any other error
 */
SYSTEM_STATUS MFSUTIL_GetVfileBoundaries(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                         const MFS_STORAGE_VFILE_DATA        *pVfileData,
                                         XI64 *start, XI64                    *end);


/* Retrieves vfile start and end in bytes.  If the recording is in
 *           progress then queries metadata for the current end position.
 * params:   IN dbConId       - the db context ID.
 *             IN vfileId - entity ID of the vfile
 *           OUT  start and end
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_RECORD_NOT_STARTED - if there is no yet start time
 *           MSM_MFS_STATUS_ERROR - in case of any other error
 */
SYSTEM_STATUS MFSUTIL_GetVfileBytesBoundaries(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                              const MFS_STORAGE_VFILE_DATA        *pVfileData,
                                              XI64                                *start,
                                              XI64                                *end);


/* Maps reference points to the corresponding units
 * params:   IN refPoint - reference point
 *           OUT  units that are relevant for this ref point
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_INVALID_RELATIVE - in case ref point is invalid
 */
SYSTEM_STATUS MFSUTIL_GetUnitsFromRefPoint(MSM_REF_POINT refPoint, MSM_UNIT *units);


/* Gets shrec for given vfile
 * params:   IN dbConId       - the db context ID.
 *             IN vfileId - vfile
 *           OUT  shrecId - shrec to which the given vfile belongs
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetVfileShrecId (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                       MFS_STORAGE_ENTITY_ID              vfileId,
                                       MFS_STORAGE_ENTITY_ID             *pShrecId);


/* Checks if recording was ever started for this shrec.   It checks MDI_END_TIME
 * attribute of the shrec in database.
 * Params:   IN dbConId       - the db context ID.
 *             IN shrecId - vfile
 *           OUT  isStarted - indicates if recording was ever started
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_IsShrecRecordStarted (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                            MFS_STORAGE_ENTITY_ID                 shrecId,
                                            XBOOL                                *isStarted);


/* Extracts ShrecId from its locator
 * Params:   IN   shrecLocator - shrec locator
 *           OUT  pShrecId - shrecId
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_INVALID_LOCATOR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetShrecIdByShrecLocator (SYSTEMLOCATOR_Handle        shrecLocator,
                                                MFS_STORAGE_ENTITY_ID     *pShrecId);

/* Extracts VfileId from its locator
 * Params:   IN   vfileLocator - vfile locator
 *           OUT  pVfileId - vfileId
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_INVALID_LOCATOR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetVfileIdByVfileLocator (SYSTEMLOCATOR_Handle        vfileLocator,
                                            MFS_STORAGE_ENTITY_ID     *pVfileId);


/* Get the shrecID of a vfile by giving the vfile locator.
 * Params:   IN   vfileLocator - the vfile locator.
 *           OUT  pShrecId - the shrecId of the vfile
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_INVALID_LOCATOR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetShrecIdByVfileLocator (SYSTEMLOCATOR_Handle        vfileLocator,
                                            MFS_STORAGE_ENTITY_ID     *pShrecId);


/* Get the db context ID of a vfile by giving the vfile locator.
 * Params:   IN   shrecLocator - the vfile locator.
 *           OUT  pDbConId - the db context ID
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_INVALID_LOCATOR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetDbConIdByShrecLocator (SYSTEMLOCATOR_Handle                   shrecLocator,
                                                MFS_STORAGE_DB_CONTEXT_ID            *pDbConId);


/* Get the db context ID of a shrec by giving the vfile locator.
 * Params:   IN   vfileLocator - the vfile locator.
 *           OUT  pDbConId - the db context ID
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_INVALID_LOCATOR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetDbConIdByVfileLocator (SYSTEMLOCATOR_Handle                   vfileLocator,
                                                MFS_STORAGE_DB_CONTEXT_ID            *pDbConId);




/* Create a locator for the specified shrec
 * Params:   IN   dbConId - the db context ID
 *             IN   shrecId - the shrec ID
 *           OUT  pShrecLocator - the locator handle of the shrec
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_INVALID_LOCATOR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_CreateShrecLocator(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                         MFS_STORAGE_ENTITY_ID        shrecId,
                                         SYSTEMLOCATOR_Handle       *pShrecLocator);

/* Create a locator for the specified shrec
 * Params:   IN   dbConId - the db context ID
 *             IN   vfileId - the vfile ID
 *             IN   shrecId - the shrec ID of the vfile
 *           OUT  pVfileLocator - the locator handle of the vfile
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_INVALID_LOCATOR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_CreateVfileLocator(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                         MFS_STORAGE_ENTITY_ID        vfileId,
                                         MFS_STORAGE_ENTITY_ID        shrecId,
                                         SYSTEMLOCATOR_Handle       *pVfileLocator);


/* Check if a directory exists
 * params:   IN dirPath - the path of the directory
 *           OUT  pDirExist - boolean which says if the directory exists
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_IsDirExist (const XCHAR  *pDirPath,
                                  XBOOL  *pDirExist);

/* Create a directory
 * params:   IN/OUT  pDirPath - the path of the directory to create.
 *                              the path may be modified in the case
 *                              that the given dir already exists.
 *
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_MakeDir (const XCHAR  *pDirPath);


/* Return the name of the stream file in a specific directory
 * params:   IN dirPath - the path of the directory
 *           OUT  pStrName - the stream name.
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetStreamNameInDir (const XCHAR            *pDirPath,
                                          MFS_LOW_FILE_NAME     strName);

/* Build a full path until the directory.
 * params:   IN   dbConId - DB context ID.
 *             IN   pPartition - the partition of the disk
 *             IN   pDirName - the directory name.
 *           OUT  pDirPath - the directory path.
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_BuildDirPath (MFS_STORAGE_DB_CONTEXT_ID    dbConId,
                                    const XCHAR                    *pPartition,
                                    const XCHAR                    *pDirName,
                                    XCHAR                        *pDirPath);

/* Build a the path which is stored in the shrec table.
 * params:   IN   pPartition - the partition of the disk
 *             IN   pDirName - the directory name.
 *             IN   pStreamName - the stream name.
 *           OUT  pDBPath - the path stored in the shrec table.
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_BuildDBPath (    const XCHAR                    *pPartition,
                                    const XCHAR                    *pDirName,
                                    const XCHAR                    *pStreamName,
                                    XCHAR                        *pDBPath);


/* Build a the path which is stored in the shrec table.
 * params:   IN  pDBPath - the path stored in the shrec table.
 *             OUT  pPartition  - the partition of the disk
 *             OUT  pDirName    - the directory name.
 *             OUT  pStreamName - the stream name.
  * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_BreakDBPath (const XCHAR                *pDBPath,
                                   XCHAR                    *pPartition,
                                   XCHAR                    *pDirName,
                                   XCHAR                    *pStreamName);


/* Build directory path from the path stored in the shrec table
 * params:   IN   dbConId - DB context ID.
 *             IN   pDBPath - the path stored in the shrec table
 *           OUT  pDirPath - the directory path
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetDirPathFromDBPath (MFS_STORAGE_DB_CONTEXT_ID    dbConId,
                                            const XCHAR                    *pDBpath,
                                            XCHAR                        *pDirPath);

/* Build directory path from the path stored in the shrec table
 * params:   IN   pFullpath - the full path included the .str file
 *           OUT  pDirPath - the directory path
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetDirPathFromFullPath (const XCHAR                *pFullpath,
                                              XCHAR                        *pDirPath);


/* Build full path from the path stored in the shrec table
 * params:   IN   dbConId - DB context ID.
 *             IN   pDBPath - the path stored in the shrec table
 *           IN   fullPathLen - the allocated length of pFullPath
 *           OUT  pFullPath - the full path
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetFullPathFromDBPath (MFS_STORAGE_DB_CONTEXT_ID   dbConId,
                                            const XCHAR                    *pDBpath,
                                            unsigned int                 fullPathLen,
                                            XCHAR                        *pFullPath);



/* Get the directory path of a specified shrec
 * params:   IN dbConId - the db context ID.
 *           IN shrecId - the shrec id
 *           OUT  filePath - the full path
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetPfileStreamFileByShrecId (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                                   MFS_STORAGE_ENTITY_ID                 shrecId,
                                                   MFS_LOW_FILE_PATH                     filePath);


/* Get the directory path of a specified shrec
 * params:   IN dbConId       - the db context ID.
 *             IN shrecId    - the shrec id
 *           OUT  dir_path - the directory path
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetPfileDirByShrecId (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                            MFS_STORAGE_ENTITY_ID                 shrecId,
                                            MFS_LOW_FILE_PATH                     dir_path);


/* Build the name of the specified entity (shrec or vfile)
 * params:   IN dbConId - the db context ID.
 *             IN entityId - the ID of the entity.
 *           IN entityShrecId - the shrecID of the entity.
 *                              In use only for a vfile.
 *           IN entityType - the type of the entity: shrec or vfile.
 *           OUT  pEntityName - the name of the entity
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_CreateEntityName (MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                        MFS_STORAGE_ENTITY_ID            entityId,
                                        MFS_STORAGE_ENTITY_ID            entityShrecId,
                                        MSM_MFS_INTERNAL_ENTITY_TYPE    entityType,
                                        MFS_LOW_FILE_NAME               entityName);


/* Build the name of the specified entity (shrec or vfile)
 * params:   IN entityId - the ID of the entity.
 *           IN entityShrecId - the shrecID of the entity.
 *                              In use only for a vfile.
 *           IN entityType - the type of the entity: shrec or vfile.
 *           OUT  pEntityName - the name of the entity
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of any error
 */
SYSTEM_STATUS MFSUTIL_GetFileTypeByName (const MFS_LOW_FILE_NAME  entityName,
                                         MFS_LOW_FILE_TYPE       *pFileType);


SYSTEM_STATUS MFSUTIL_GetIDByName (const MFS_LOW_FILE_NAME       entityName,
                                     MSM_MFS_INTERNAL_ENTITY_TYPE  entityType,
                                   MFS_STORAGE_ENTITY_ID        *pEntityId,
                                   MFS_STORAGE_ENTITY_ID        *pShrecId);

SYSTEM_STATUS MFSUTIL_GetDbConIdByName (const MFS_LOW_FILE_NAME   entityName,
                                          MFS_STORAGE_DB_CONTEXT_ID *dbConId);


/* Extracts real physical end of a shrec. In case that the end is not defined inside
 * the structure it queries MDI or XTVFS for the current end.
 * params:   IN dbConId - the DB context ID.
 *             IN pShrecData - the shrec data info
 *              bSaveMdiIndex - XTRUE if it is needed to store an MDI index
 *                             if MetaMfsGetCurrentPosition is called.
 *           OUT  pEndTime - end time of shrec
 *                pEndOffset - end byte of shrec
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS MFSUTIL_GetPhysicalEnd (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                      const MFS_STORAGE_SHREC_DATA         *pShrecData,
                                      XBOOL                                 bStoreMdiIndex,
                                      XI64                                   *pEndTime,
                                      XI64                                 *pEndOffset);

/* Sets vfile start time and start byte
 * params:   IN dbConId  - the DB context Id
 *           IN vfileId  - vfile Id
 *           IN endTime  - the new start time
 *           IN endByte  - the new start byte
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS  MFSUTIL_SetVfileStart (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                      MFS_STORAGE_ENTITY_ID                 vfileId,
                                      const XI64                        *startTime,
                                      const XI64                        *startByte);

/* Sets vfile end time and end byte
 * params:   IN dbConId  - the DB context Id
 *           IN vfileId  - vfile Id
 *           IN endTime  - the new end time
 *           IN endByte  - the new end byte
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS  MFSUTIL_SetVfileEnd (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                    MFS_STORAGE_ENTITY_ID                 vfileId,
                                    const XI64                            *endTime,
                                    const XI64                            *endByte);

/* Sets end time and end byte of a shrec
 * params:   IN dbConId  - the DB context Id
 *           IN shrecId  - shrec Id
 *              endTime - the new end time
 *              endByte - the new end byte
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS  MFSUTIL_SetShrecEnd (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                    MFS_STORAGE_ENTITY_ID                 shrecId,
                                    const XI64                            *endTime,
                                    const XI64                            *endByte);


/* Sets shrec status
 * params:   IN dbConId  - the DB context Id
 *           IN shrecId  - shrec Id
 *              shrecStatus - the new shrec status
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS  MFSUTIL_SetShrecStatus (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                       MFS_STORAGE_ENTITY_ID                shrecId,
                                       MFS_STORAGE_ENTITY_STATUS            shrecStatus);

/* Sets shrec status
 * params:   IN dbConId  - the DB context Id
 *           IN shrecId  - shrec Id
 *              isGCCheckNeeded - the new value of the flag
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS  MFSUTIL_SetShrecGCNeeded (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                         MFS_STORAGE_ENTITY_ID                shrecId,
                                         XBOOL                                isGCCheckNeeded);


/* Sets shrec acquisition status
 * params:   IN dbConId  - the DB context Id
 *           IN shrecId  - shrec Id
 *              acqStatus - the new shrec acquisition status
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS  MFSUTIL_SetShrecAcqStatus (MFS_STORAGE_DB_CONTEXT_ID         dbConId,
                                          MFS_STORAGE_ENTITY_ID             shrecId,
                                          MSM_MFS_ACQ_STATUS                acqStatus);


/* Verifies that we reached PVR run level
 * Returns:  MSM_MFS_STATUS_OK - if MSM is in PVR run level
 *           MSM_MFS_STATUS_ERROR - otherwise
 */
SYSTEM_STATUS MFSUTIL_ValidateRunLevelState(void);

/* Allocate an array which contains the valid segments of the specified shrec.
 * params:   IN dbConId  - the DB context Id
 *           IN shrecId -  The shrec ID
 *              ppShrecSegData - a pointer to the array to allocate.
 *           OUT pNumSegs - The num of segments into the array.
 *
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS MFSUTIL_AllocateShrecSegmentsArray (MFS_STORAGE_DB_CONTEXT_ID               dbConId,
                                                  MFS_STORAGE_ENTITY_ID                shrecId,
                                                  MFS_STORAGE_SHREC_SEGMENT_DATA     **ppShrecSegData,
                                                  int                                 *pNumSegs,
                                                  XBOOL                               *pbuffAllocated);

/* Check where is the given position in msecs regarding the list of shrec segments
 * params:   IN numSegs -  the number of segments in the shrec segments array
 *              pShrecSegData - the shrec segments array
 *              positionTime - the position for which to perform the check (in msecs).
 *           OUT pIsGc - boolean. true when the position is in a hole, false otherwise.
 *               pSegmentIndex - the index in the array of the segment which contains
 *                               the position or of the first next segment after
 *                               the position if the position is in a hole.
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS MFSUTIL_CheckPositionTimeInShrecSegments(int                                   numSegs,
                                                       const MFS_STORAGE_SHREC_SEGMENT_DATA    *pShrecSegData,
                                                       XI64                                  positionTime,
                                                       XBOOL                                *pIsGc,
                                                       int                                  *pSegmentIndex);

/* Check where is the given position in bytes regarding the list of shrec segments
 * params:   IN numSegs -  the number of segments in the shrec segments array
 *              pShrecSegData - the shrec segments array
 *              positionTime - the position for which to perform the check (in msecs).
 *           OUT pIsGc - boolean. true when the position is in a hole, false otherwise.
 *               pSegmentIndex - the index in the array of the segment which contains
 *                               the position or of the first next segment after
 *                               the position if the position is in a hole.
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS MFSUTIL_CheckPositionBytesInShrecSegments(int                               numSegs,
                                                        const MFS_STORAGE_SHREC_SEGMENT_DATA     *pShrecSegData,
                                                        XI64                              positionBytes,
                                                        XBOOL                            *pIsGc,
                                                        int                              *pSegmentIndex);

/* Returns the nearest shrec segment.
 * params:   IN pVfileData -  the vfile data structure
 *              numSegs - the number of segments in the array
 *              pShrecSegData - the shrec segments array
 *           OUT pVStartContent - the offset of the start of content in the vfile.
 *               pVEndContent   - the offset of the end of content in the vfile.
 *               pVStartContentTime - the time of the start of content in the vfile.
 *               pVEndContentTime - the time of the end of content in the vfile.
 *               pVstartSegIndex - the index of the segment in the array which
 *                                 contains the start of content.
 *               pVendSegIndex - the index of the segment in the array which
 *                                 contains the end of content.
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS MFSUTIL_GetVfileContentBoundaries (const MFS_STORAGE_VFILE_DATA   *pVfileData,
                                                 int                            numSegs,
                                                 const MFS_STORAGE_SHREC_SEGMENT_DATA  *pShrecSegData,
                                                 XI64                           *pVStartContentBytes,
                                                 XI64                           *pVEndContentBytes,
                                                 XI64                           *pVStartContentTime,
                                                 XI64                           *pVEndContentTime,
                                                 int                            *pVstartSegIndex,
                                                 int                            *pVendSegIndex);


/* Checks if a vfile is a complete hole.
 * params:   IN pVfileData -  the vfile data
 *              numSegs    -  the number of segments in the array
 *              pShrecSegData - the shrec segments array
 *          OUT pIsCompleteHole - boolean. true when the vfile is a entirely a hole, false otherwise.
 *
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */

SYSTEM_STATUS MFSUTIL_VfileIsCompleteHole (const MFS_STORAGE_VFILE_DATA          *pVfileData,
                                           int                                    numSegs,
                                           const MFS_STORAGE_SHREC_SEGMENT_DATA  *pShrecSegData,
                                           XBOOL                                 *pIsCompleteHole);


#define MAX64(num1, num2)  ((XI64GE((num1), (num2))) ? (num1) : (num2))
#define MIN64(num1, num2)  ((XI64GE((num1), (num2))) ? (num2) : (num1))

/*
 *    The function returns XTRUE if segments (start1,end1) and (start2, end2) have
 *  non-empty intersection
 */
XBOOL MFSUTIL_IsIntersected(const XI64 *start1, const XI64 *end1,
                            const XI64 *start2, const XI64 *end2);


/* Checks if there is overlapping between the shrec segments.
 * params:   IN pShrecSegData - the shrec segments array
 *           IN numSegs - the number of segments in pShrecSegData.
 *
 * Returns:  XTRUE - if there is an overlapping
 *           XFALSE - if not.
 */

XBOOL MFSUTILS_CheckSegmentsOverlapping(const MFS_STORAGE_SHREC_SEGMENT_DATA  *pShrecSegData,
                                        int                                    numSegs);

/*  Check if the segment is in the shrec boundaries.
 *  The function returns is a truncation is needed to fix the problem.
 * params:   IN shrecData - the shrec data.
 *           IN shrecSegData - the shrec segment.
 *           IN segIndex - the segment index in the array of segments.
 *           IN numSegs - the number of segments in the array of segments.
 *             OUT pBCallTruncate - XTRUE if the shrec needs a truncation operation.
 *
 * Returns:  XTRUE - if the segments are all in the shrec boundaries
 *                    or if the function succeeded to fix it.
 *           XFALSE - in case that not all the segments are in the shrec
 *                    boundaries and the function failed to fix it.
 */
XBOOL MFSUTILS_CheckSegsInShrecBound(MFS_STORAGE_SHREC_DATA                 shrecData,
                                      MFS_STORAGE_SHREC_SEGMENT_DATA         shrecSegData,
                                     int                                    segIndex,
                                     int                                    numSegs,
                                     XBOOL                                 *pBCallTruncate);


SYSTEM_STATUS MFSUTILS_CheckAddSlash(char *pStr, unsigned int allocatedStrLength);


SYSTEM_STATUS MFSUTIL_CreateVFListLocator(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                          MFS_STORAGE_ENTITY_ID        VFListId,
                                          SYSTEMLOCATOR_Handle       *pVFListLocator);

SYSTEM_STATUS MFSUTIL_GetVFListIdByVFListLocator (SYSTEMLOCATOR_Handle   vfile_list_locator,
                                                 MFS_STORAGE_ENTITY_ID  *pVFListId);


void MFSUTIL_hex2bin(const char *p_hex, uint32_t hex_len, uint8_t *p_buf, uint32_t buf_len, uint32_t *bin_len);

SYSTEM_STATUS MFSUTIL_GetConfigData(void);


SYSTEM_STATUS MFSUTIL_GetPartitionRootDir(SYSTEMCOMMON_DEVICE_HANDLE deviceHandle,
                                    const XCHAR *pPartition, MFS_LOW_FILE_PATH dir_path);

SYSTEM_STATUS MFSUTIL_GetShrecParentDirByShrecId (MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                            MFS_STORAGE_ENTITY_ID shrecId,
                                            MFS_LOW_FILE_PATH dir_path);

const MFS_UTIL_CONFIG_DATA* MFS_UTIL_GetDataCfg(void);

/*   Resets the Shrec directory to the point just after the import finished.
 *
 * This function truncated the AV file to zero length if one exists in the Shrec directory. If
 * the Metadata has not been imported successfully then it also removes all the metadate in the Shrec directory.
 * This is used in scenario "Buy To Own" deleting.
 *
 * IN  shrecData - the shrec data.
 *     dbConId   - the db context ID.
 *
 * Returns    #MSM_MFS_STATUS_OK on success
 *            other error status when another error occurs.
 */
SYSTEM_STATUS MFSUTIL_ResetShrecDirectory(MFS_STORAGE_SHREC_DATA const *shrecData, MFS_STORAGE_DB_CONTEXT_ID dbConId);

/*   Truncate a shrec according to shrec Id
 *
 *   This function is called when it is necessary to truncate the shrec and all its affected vfiles.
 *   It is used in scenarios before append and after reboot.
 *
 * IN  dbConId - the db context ID.
 *     shrecId - the shrecId which should be truncated.
 *     endByte - the offset in bytes of the truncate point.
 *     endTime - the offset in msecs of the truncate point.
 *
 * Returns    #MSM_MFS_STATUS_OK on success
 *            other error status when another error occurs.
 */
SYSTEM_STATUS  MFSUTIL_TruncateShrec(MFS_STORAGE_DB_CONTEXT_ID dbConId, MFS_STORAGE_ENTITY_ID shrecId, XI64 endByte, XI64 endTime);

/*   Gets the VfileId and the dbConId when passed a Vfile locator.
 *
 * IN  vfile_locator - the locator handle of the vfile
 *     vfileId       - the vfile ID
 *     dbConId       - the db context ID.
 *
 * Returns    #MSM_MFS_STATUS_OK on success
 *            other error status when another error occurs.
 */
SYSTEM_STATUS MFSUTIL_GetVfileIdAndDbConIdWithVfileLoc(SYSTEMLOCATOR_Handle vfile_locator, MFS_STORAGE_ENTITY_ID *vfileId, MFS_STORAGE_DB_CONTEXT_ID *dbConId);


/* Sets Vfile status
 * params:   IN dbConId  - the DB context Id
 *           IN vfileId  - vfile Id
 *              vfileStatus - the new vfile status
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS  MFSUTIL_SetVfileStatus (MFS_STORAGE_DB_CONTEXT_ID dbConId, MFS_STORAGE_ENTITY_ID vfileId, MFS_STORAGE_ENTITY_STATUS vfileStatus);


/* Sets end time and end byte of a shrec and the Vfile
 * params:   IN dbConId  - the DB context Id
 *           IN shrecId  - shrec Id
 *           IN vfileId     - the vfile ID
             IN pShrecData - the shrec data info
             IN bSaveMdiIndex - XTRUE if it is needed to store an MDI index
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS MFSUTIL_SetEndPosition(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                     MFS_STORAGE_ENTITY_ID                 shrecId,
                                     MFS_STORAGE_ENTITY_ID                 vfileId,
                                     const MFS_STORAGE_SHREC_DATA         *shrecData,
                                     XBOOL                                 bStoreMdiIndex);

/* Gets the Shrec data from a Vfile Id
 * params:   IN  dbConId     - the DB context Id
 *           IN  vfileId     - the vfile ID
 *           OUT pShrecData  - the shrec data info
 *
 * Returns:  MSM_MFS_STATUS_OK - if succeeded
 *           MSM_MFS_STATUS_ERROR - in case of error
 */
SYSTEM_STATUS MFSUTIL_GetShrecDataFromVfileId(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                              MFS_STORAGE_ENTITY_ID     vfileId,
                                              MFS_STORAGE_ENTITY_ID*    shrecId,
                                              MFS_STORAGE_SHREC_DATA    *pShrecData);


#define MFS_DEFAULT_DATA_PARTITION "DATA"
#define MFS_DEFAULT_REC_PARTITION "RECORDING"
#define MFS_DEFAULT_RAM_PARTITION "RAM"

/* subdir for zapper box mode on RAM partition */
#define MFS_DEFAULT_RAM_PARTITON_SUBDIR "/mfs"



#ifdef XDEBUG_CONFIG_COMPILE_LEVEL

/* MFS_XDEBUG macro can be used to conditionally execute code in debug mode */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
#define MFS_XDEBUG
#endif

#endif

/* CUNIT_METADATA_MOCKS is defined in libraries.mk for cunit project only  */
#ifdef CUNIT_METADATA_MOCKS

XTVFSSTATUS CUNIT_XTVFS_stat(char*  filename, XTVFSFileStatus* info);
int CUNIT_XTVFS_Delete(char* filename);

#define XTVFS_Delete                    CUNIT_XTVFS_Delete
#define XTVFS_stat                      CUNIT_XTVFS_stat


#endif


#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

#define XDEBUG_IF_ERROR_0(stat, fmt) do{if (!SYSTEM_STATUS_IS_OK(stat)){XDEBUG_ERR1_0(fmt);}}while(0)
#define XDEBUG_IF_ERROR_1(stat, fmt, p1) do{if (!SYSTEM_STATUS_IS_OK(stat)){XDEBUG_ERR1_1((fmt), (p1));}}while(0)
#define XDEBUG_IF_ERROR_2(stat, fmt, p1, p2) do{if (!SYSTEM_STATUS_IS_OK(stat)){ XDEBUG_ERR1_2((fmt), (p1), (p2));}}while(0)
#define XDEBUG_IF_ERROR_3(stat, fmt, p1, p2, p3) do{if (!SYSTEM_STATUS_IS_OK(stat)){ XDEBUG_ERR1_3((fmt), (p1), (p2), (p3));}}while(0)
#define XDEBUG_IF_ERROR_4(stat, fmt, p1, p2, p3, p4) do{if (!SYSTEM_STATUS_IS_OK(stat)){ XDEBUG_ERR1_4((fmt), (p1), (p2), (p3), (p4));}}while(0)
#define XDEBUG_IF_ERROR_5(stat, fmt, p1, p2, p3, p4, p5) do{if (!SYSTEM_STATUS_IS_OK(stat)){ XDEBUG_ERR1_5((fmt), (p1), (p2), (p3), (p4), (p5));}}while(0)

#define XDEBUG_IF_WARN_0(stat, fmt) do{if (!SYSTEM_STATUS_IS_OK(stat)){XDEBUG_ERR1_0(fmt);}}while(0)
#define XDEBUG_IF_WARN_1(stat, fmt, p1) do{if (!SYSTEM_STATUS_IS_OK(stat)){XDEBUG_ERR1_1((fmt), (p1));}}while(0)
#define XDEBUG_IF_WARN_2(stat, fmt, p1, p2) do{if (!SYSTEM_STATUS_IS_OK(stat)){ XDEBUG_ERR1_2((fmt), (p1), (p2));}}while(0)
#define XDEBUG_IF_WARN_3(stat, fmt, p1, p2, p3) do{if (!SYSTEM_STATUS_IS_OK(stat)){ XDEBUG_ERR1_3((fmt), (p1), (p2), (p3));}}while(0)

#else
#define XDEBUG_IF_ERROR_0(stat, fmt)
#define XDEBUG_IF_ERROR_1(stat, fmt, p1)
#define XDEBUG_IF_ERROR_2(stat, fmt, p1, p2)
#define XDEBUG_IF_ERROR_3(stat, fmt, p1, p2, p3)
#define XDEBUG_IF_ERROR_4(stat, fmt, p1, p2, p3, p4)
#define XDEBUG_IF_ERROR_5(stat, fmt, p1, p2, p3, p4, p5)

#define XDEBUG_IF_WARN_0(stat, fmt)
#define XDEBUG_IF_WARN_1(stat, fmt, p1)
#define XDEBUG_IF_WARN_2(stat, fmt, p1, p2)
#define XDEBUG_IF_WARN_3(stat, fmt, p1, p2, p3)


#endif

#endif

