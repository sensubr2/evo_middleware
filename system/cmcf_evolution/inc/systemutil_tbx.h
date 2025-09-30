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

/**
  * @brief Input value to start a new CRC32 computation. See SYSTEMUTIL_TBX_ALGO_ComputeCRC32().
  */
#define SYSTEMUTIL_TBX_CRC32_SEED 0xFFFFFFFFU

/**
 * @enum SYSTEMUTIL_TBX_CRC32_Algo
 * @brief The different algorithm currently supported by the library.
 */
typedef enum
{
  SYSTEMUTIL_TBX_CRC32_ALGO_UNDEF = 0U,
  SYSTEMUTIL_TBX_CRC32_ALGO_NORMAL,   /* Assumes the most significant bit within a byte is the first bit and hence uses the polynomial 0x04C11DB7  */
  SYSTEMUTIL_TBX_CRC32_ALGO_REVERSED, /* Assumes the least significant bit within a byte is the first bit and hence uses the polynomial 0xEDB88320 */
  SYSTEMUTIL_TBX_CRC32_ALGO_LAST_VALUE

} SYSTEMUTIL_TBX_CRC32_Algo;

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
 * @brief Initialize the SYSTEMUTIL_TBX_ALGO sub-library
 *
 * @pre The function SYSTEMUTIL_TBX_Init() must have been called beforehand.
 *
 * @retval #SYSTEMUTIL_STATUS_OK      action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED   the sub-library has not been initialised via SYSTEMUTIL_TBX_Init() call.
 */
extern SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_Init(void);

/**
 * @brief Release all ressources associated to SYSTEMUTIL_TBX_ALGO sub-library
 *
 * @retval #SYSTEMUTIL_STATUS_OK      action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED   the sub-library has not been initialised via SYSTEMUTIL_TBX_ALGO_Init() call.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_Term(void);


/**
 * @}
 */

#ifdef __cplusplus
};
#endif

#endif         /* _SYSTEMUTIL_TBX_H_ */


