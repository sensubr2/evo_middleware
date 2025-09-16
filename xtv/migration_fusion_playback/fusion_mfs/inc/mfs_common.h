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

#ifndef MFS_COMMON_H_
#define MFS_COMMON_H_

#include "xtvtypes.h"
#include "system_common.h"

/** @addtogroup MFS_COMMON_DATATYPES
  * The following typedefs and definitions belong to group MSM_MFS_COMMON
  *  @{
  */


/** @brief MFS_STATUS different values */
typedef enum MFS_STATUS_
{
    MFS_STATUS_OK = 0,
    MFS_STATUS_ERROR,
    MFS_STATUS_INVALID_PROPERTY,
    MFS_STATUS_ENTITY_NOT_FOUND,
    MFS_STATUS_INSUFFICIENT_STORAGE,
    MFS_STATUS_LAST
}MFS_STATUS;

/** @brief the different types of mfs entities.
*/
typedef enum
{
    MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID = 0,
    MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC,
    MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE,
    MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST,
    MSM_MFS_INTERNAL_ENTITY_TYPE_LAST
}MSM_MFS_INTERNAL_ENTITY_TYPE;

/** @brief the length of print64 buffer
*/
#define MFS_HEX64_LENGTH 20

/** @brief the buff for print 64bit
*/
typedef char                MFS_HEX64[MFS_HEX64_LENGTH];
/**  @brief Allocate a block of memory.

     @param[in] size - The size of memory to allocate

     @param[out] ppBuffer - allocated block

     @return #MFS_STATUS_OK on success, buffer was allocated.
     @return #MFS_STATUS_ERROR on error
*/
SYSTEM_STATUS MFSMemAlloc (XULONG      size,
                        void      **ppBuffer);

/**  @brief Free a block of memory.

     @param[in_out] ppBuffer - the allocated block, set to NULL if
                    #MFS_STATUS_OK

     @return no return status.
*/
void MFSMemFree  (void      **ppBuffer);


/**  @brief XI64 to Char character representation, 16 based.

     @param[in]

     @return XUCHR* the XI64 string
*/
char* MFS_UTIL_XI64ToChar(const XI64* ptarget, char* buff);


/**  @brief XI64 to Char character representation, 160 based.

     @param[in]

     @return XUCHR* the XI64 string
*/
char* MFS_UTIL_XI64ToCharWithLeadingZeros(const XI64* ptarget, char* buff);



/** @}
  * End of group belonging
  */

#endif /* COMP_IF_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */
