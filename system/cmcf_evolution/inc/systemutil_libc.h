/**
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005-2008
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 * 
 * @endverbatim
 *
 * @brief libc functions that do not belong to the POSIX subset
 */

#ifndef SYSTEMUTIL_LIBC_H_
#define SYSTEMUTIL_LIBC_H_

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#include <stdint.h>

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"

#ifdef __cplusplus
extern  "C"
{
#endif

/** @addtogroup SYSTEMUTIL_LIBC */

/** @{ */

/******************************************************************************/
/*** D E F I N I T I O N S ****************************************************/
/******************************************************************************/

/**
      @brief SYSTEMUTIL_LIBC_qSort comparison function type.
      @param[in] dataLeft left argument.
      @param[in] dataRight right argument.

      @retval integer less than 0 if dataLeft is less that dataRight.
      @retval integer equal to 0 if dataLeft is equal to dataRight.
      @retval integer greater than 0 if dataLeft is greater that dataRight.

 */

    typedef int32_t (*SYSTEMUTIL_LIBC_qSortCompareFunc_t)(const void *dataLeft,
                                                          const void *dataRight);


/******************************************************************************/
/*** I N T E R F A C E S ******************************************************/
/******************************************************************************/

/**   @brief Initialise SYSTEMUTIL_LIBC library.

      @retval #SYSTEMUTIL_STATUS_OK successful.
*/
    SYSTEM_STATUS SYSTEMUTIL_LIBC_Init(void);

/**   @brief Terminate SYSTEMUTIL_LIBC library.

      @retval #SYSTEMUTIL_STATUS_OK successful.
*/
    SYSTEM_STATUS SYSTEMUTIL_LIBC_Term(void);

/**   @brief Sort a table of data.
      @param[in] base the base address of the table to sort.
      @param[in] nbelem the number of elements in the table.
      @param[in] width the size in bytes of each table element.
      @param[in] compare comparison function.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 
      Sort an array of nbelem elements of width bytes, which starts at base. If
      nbelem equals zero, the comparison function is not called and the table is
      not sorted.  The elements of the table are sorted in ascending order
      according to the comparison function.  If two elements of the table are
      equal according to the comparison function, then their order in the sorted
      table is unspecified.
*/

    SYSTEM_STATUS SYSTEMUTIL_LIBC_qSort
                                   (void *base,
                                    uint32_t nbelem,
                                    uint32_t width,
                                    SYSTEMUTIL_LIBC_qSortCompareFunc_t compare);


/** @} */

#ifdef __cplusplus
};
#endif

#endif         /* SYSTEMUTIL_LIBC_H_ */
