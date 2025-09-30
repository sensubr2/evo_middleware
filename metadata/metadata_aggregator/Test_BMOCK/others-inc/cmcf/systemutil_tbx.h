#ifndef _SYSTEMUTIL_TBX_H_
#define _SYSTEMUTIL_TBX_H_

/******************************************************************************/
/***************************** I N C L U D E S ********************************/
/******************************************************************************/

#include "systemutil_tbx_mempool.h"
#include "systemutil_ctx.h"


#ifdef __cplusplus
extern  "C"
{
#endif

/**
 *  @addtogroup SYSTEMUTIL_TBX
 *
 *  This sub-library contains a collection of useful implementations
 *
 *  @{
 */

/******************************************************************************/
/*** I N T E R F A C E S ******************************************************/
/******************************************************************************/

/**
 * @brief
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_Init(void);

/**
 * @brief
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_Term(void);

/**
 * @}
 */

#ifdef __cplusplus
};
#endif

#endif         /* _SYSTEMUTIL_TBX_H_ */

