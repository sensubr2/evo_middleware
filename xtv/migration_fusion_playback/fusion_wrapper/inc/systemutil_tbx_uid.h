/**
 * @verbatim
 *
 * Copyright (c) NDS Limited 2008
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
 */

#ifndef _SYSTEMUTIL_TBX_UID_H_
#define _SYSTEMUTIL_TBX_UID_H_

/******************************************************************************/
/***************************** I N C L U D E S ********************************/
/******************************************************************************/

#include <stdint.h>

#include "system_common.h"

#include "systemutil_common.h"
#include "systemutil_ctx.h"

/**
 * @ingroup SYSTEMUTIL_TBX
 *
 * @{
 */
#ifdef __cplusplus
extern  "C"
{
#endif

/******************************************************************************/
/***************************** M A C R O S ************************************/
/******************************************************************************/

#define SYSTEMUTIL_TBX_UID_USERDATA_MAXLEN	(8U)
#define SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN	(16U)

/******************************************************************************/
/***************************** D E F I N I T I O N S **************************/
/******************************************************************************/

    typedef struct
    {
        uint32_t uid_array_sz;
        uint8_t user_data[SYSTEMUTIL_TBX_UID_USERDATA_MAXLEN];
        uint32_t user_data_len;
    } SYSTEMUTIL_TBX_UID_Attr_t;

    typedef struct
    {
        uint32_t magic;
        SYSTEMUTIL_TBX_UID_Attr_t attr;
        uint8_t bytes[SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN];
    } SYSTEMUTIL_TBX_UID_t;

/******************************************************************************/
/**************************** I N T E R F A C E S *****************************/
/******************************************************************************/

/**
 * @brief Initialize the SYSTEMUTIL_TBX_UID sub-library
 *
 * @pre The function SYSTEMUTIL_TBX_Init() must have been called beforehand.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED		the sub-library as not been initialised via SYSTEMUTIL_TBX_Init() call.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_UID_Init(void);

/**
 * @brief Configure UID algorithm generation to insert user data (not random) into the UID bytes array.
 *
 * @param[in]	attr		pointer to a caller #SYSTEMUTIL_TBX_UID_Attr_t object.
 * @param[in]	ctx		pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in]	uid_array_sz	size of the UID bytes array (i.e. : NDS-UID should be configured with a 'uid_array_sz' = 8, G-UID should be configured with a 'uid_array_sz' == 16).
 * @param[in]	user_data	pointer to a caller buffer (NULL means no user data used to configure the UID algorithm generation).
 * @param[in]	user_data_len	size of the buffer pointed by 'user_data' pointer (0 means no user data used to configure the UID algorithm generation).
 *
 * @note if 'attr' is NULL, then library uses the default values.
 * @note 'uid_array_sz' must be stricly upper than 0 and a power of two which can not exceed SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN length.
 * @note if 'user_data' is NULL, then 'user_data_len' is ignored.
 * @note 'user_data_len' can not exceed SYSTEMUTIL_TBX_UID_USERDATA_MAXLEN length.
 * @note 'user_data_len / uid_array_sz' shall not exceed 70% to have enough randomized bytes into the UID generated number.
 *
 * @code
 * {
 * #define USER_DATA_LEN (5U)	// note that USER_DATA_LEN < SYSTEMUTIL_TBX_UID_USERDATA_MAXLEN
 *
 * 	SYSTEM_STATUS status;
 * 	uint8_t my_data[USER_DATA_LEN] = { 0xABU //manufacter_id, 0xDEU, 0xADU, 0xBEU, 0xEFU // stb_id};
 * 	uint32_t my_data_len = USER_DATA_LEN; 
 *	SYSTEMUTIL_TBX_UID_t uid;
 *	SYSTEMUTIL_TBX_UID_Attr_t attr;
 *	uint8_t uid_bytes_array[SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN];
 *	uint32_t uid_bytes_arraysz = SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN;
 *
 * 	// call SYSTEMUTIL_TBX_Init()
 *
 * 	// call SYSTEMUTIL_TBX_UID_Init()
 *
 *	status = SYSTEMUTIL_TBX_UID_Configure(my_ctx, &attr, 8U, my_data, my_data_len);
 *
 *	// call SYSTEMUTIL_TBX_UID_Create(my_ctx, &attr, &uid), the generated UID 'uid->bytes' shall be {0xAB, 0xDE, 0xAD, 0xBE, 0xEF, 0xXX, 0xXX, 0xXX} (where XX are random hex-numbers)
 *
 *	// call SYSTEMUTIL_TBX_UID_GetBytes(my_ctx, &uid, uid_bytes_array, &uid_bytes_arraysz)
 *
 *	// call SYSTEMUTIL_TBX_UID_Destroy(my_ctx, &uid)
 *
 *	// call SYSTEMUTIL_TBX_UID_Term()
 *
 * }
 * @endcode
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED		the sub-library as not been initialised via SYSTEMUTIL_TBX_UID_Init() call.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		'uid' parameter is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT		the context 'ctx' is invalid (see SYSTEMUTIL_CTX_ContextCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_UID_Configure(SYSTEMUTIL_CTX_Context ctx,
                                                      SYSTEMUTIL_TBX_UID_Attr_t * attr,
                                                      uint32_t uid_array_sz,
                                                      const uint8_t * user_data,
                                                      uint32_t user_data_len);

/**
 * @brief Generate the Universal Identifier (UID)
 *
 * @param[in]	ctx	pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in]	attr	pointer to a caller #SYSTEMUTIL_TBX_UID_Attr_t object.
 * @param[in]	uid	pointer to a caller #SYSTEMUTIL_TBX_UID_t object.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED		the sub-library as not been initialised via SYSTEMUTIL_TBX_UID_Init() call.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		'uid' parameter is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT		the context 'ctx' is invalid (see SYSTEMUTIL_CTX_ContextCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_UID_Create(SYSTEMUTIL_CTX_Context ctx,
                                                   const SYSTEMUTIL_TBX_UID_Attr_t * attr,
                                                   SYSTEMUTIL_TBX_UID_t * uid);

/**
 * @brief Retrieve the bytes array representing the UID
 *
 * @param[in]		ctx		pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in]		uid		pointer to #SYSTEMUTIL_TBX_UID_t object created by calling SYSTEMUTIL_TBX_UID_Create() function.
 * @param[in]		uid_array	pointer to the UID bytes array. 
 * @param[in/out]	uid_array_len	in  : pointer to the estimated size of the caller UID bytes array (i.e. SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN)
 * 					out : pointer to the real size of the UID bytes array (i.e. 'uid_array_sz' value passed in SYSTEMUTIL_TBX_UID_Configure() call) 
 *
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED		the sub-library as not been initialised via SYSTEMUTIL_TBX_UID_Init() call.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		'uid', 'uid_array' and/or 'uid_array_sz' parameter is/are a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT		the context 'ctx' is invalid (see SYSTEMUTIL_CTX_ContextCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_UID_GetBytes(SYSTEMUTIL_CTX_Context ctx,
                                                     const SYSTEMUTIL_TBX_UID_t * uid,
                                                     uint8_t * uid_array, uint32_t * uid_array_len);

/**
 * @brief Release the SYSTEMUTIL_TBX_UID sub-library ressources
 *
 * @param[in]	ctx		pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in]	uid	pointer to #SYSTEMUTIL_TBX_UID_t object created by calling SYSTEMUTIL_TBX_UID_Create() function.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED		the sub-library as not been initialised via SYSTEMUTIL_TBX_UID_Init() call.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		'uid' is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT		the context 'ctx' is invalid (see SYSTEMUTIL_CTX_ContextCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_UID_Destroy(SYSTEMUTIL_CTX_Context ctx,
                                                    SYSTEMUTIL_TBX_UID_t * uid);

/**
 * @brief Release all ressources associated to SYSTEMUTIL_TBX_UID sub-library
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED		the sub-library as not been initialised via SYSTEMUTIL_TBX_UID_Init() call.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_UID_Term(void);

#ifdef __cplusplus
};
#endif

/**
 * @}
 */

#endif         /* _SYSTEMUTIL_TBX_UID_H_ */
