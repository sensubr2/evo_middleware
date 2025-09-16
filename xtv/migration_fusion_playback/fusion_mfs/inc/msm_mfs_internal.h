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

#ifndef MSM_MFS_INTERNAL_H_
#define MSM_MFS_INTERNAL_H_

#include "system_common.h"
#include "sysinit_common.h"
#include "sysinit_api.h"

#include "mfs_storage.h"
#include "mfs_low.h"

#include "xtvtypes.h"



/** @addtogroup MSM_MFS_DATATYPES
  * The following typedefs and definitions belong to group MSM_MFS
  *  @{
  */

/** @brief the base of the write handles.
     The range of the write handles is from
     MSM_MFS_INTERNAL_WRITE_HANDLE_BASE until
     the base of the read handles -1 .
*/
#define MSM_MFS_INTERNAL_WRITE_HANDLE_BASE  0

/** @brief the base of the read handles.
     The range of the read handles is from
     MSM_MFS_INTERNAL_READ_HANDLE_BASE until
     MSM_MFS_HANDLE_ILLEGAL.
*/
#define MSM_MFS_INTERNAL_READ_HANDLE_BASE  0x80000000

/** @brief default value of maximum number
     of vfiles in a shrec. This is use in order
     to allocate an array of vfiles.
*/
#define MSM_MFS_MAX_VFILES_OF_SHREC       10

/** @brief Returns TRUE if the given entity handle
           is a write handle.
 */
#define MSM_MFS_INTERNAL_IS_WRITE_HANDLE(entity_handle) \
    (((entity_handle) < MSM_MFS_INTERNAL_READ_HANDLE_BASE) && !(MSM_MFS_INTERNAL_READ_HANDLE_BASE & (entity_handle)))

/** @brief Returns TRUE if the given entity handle
           is a read handle.
 */
#define MSM_MFS_INTERNAL_IS_READ_HANDLE(entity_handle) \
        (MSM_MFS_INTERNAL_READ_HANDLE_BASE & (entity_handle))


/** @}
  * End of group belonging
  */


/** @addtogroup MSM_MFS_INTERFACE
  * The following component interface belongs to the MSM_MFS group as described in the system architecture document.
  *  @{
  */


SYSTEM_STATUS MSM_MFS_INTERNAL_entityInUse (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                            MFS_STORAGE_ENTITY_ID           entityId,
                                            MSM_MFS_INTERNAL_ENTITY_TYPE    entityType);


SYSTEM_STATUS MSM_MFS_INTERNAL_releaseUseEntity (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                 MFS_STORAGE_ENTITY_ID              entityId,
                                                 MSM_MFS_INTERNAL_ENTITY_TYPE       entityType);

/* the shrec id is returned only if the entity type is vfile. */
SYSTEM_STATUS MSM_MFS_INTERNAL_getIdAndFileTypeByName (const MFS_LOW_FILE_NAME               entityName,
                                                       MFS_STORAGE_ENTITY_ID                *pEntityId,
                                                       MFS_STORAGE_DB_CONTEXT_ID            *pDbConId,
                                                       MFS_STORAGE_ENTITY_ID                *pShrecId,
                                                       MFS_LOW_FILE_TYPE                    *pFileType);

SYSTEM_STATUS MSM_MFS_INTERNAL_shrecIsAppend (SYSTEMLOCATOR_Handle      shrec_locator,
                                               XBOOL                       *pIsAppend);

SYSTEM_STATUS MFS_HIGH_INTERNAL_DeleteShrecRowAndFiles (MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                        MFS_STORAGE_ENTITY_ID               shrecId);

SYSTEM_STATUS MFS_HIGH_INTERNAL_DeleteVfile (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                             const MFS_STORAGE_VFILE_DATA      *pVfileData);

SYSTEM_STATUS MFS_HIGH_INTERNAL_CheckCloseDescOfDeactDisk (MFS_STORAGE_DB_CONTEXT_ID            dbConId);

SYSTEM_STATUS MFS_HIGH_INTERNAL_Init(void);

SYSTEM_STATUS MFS_HIGH_INTERNAL_Term(void);


/** @}
  * End of group belonging
  */


#endif /* COMP_IF_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */



