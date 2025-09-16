/******************************************************************************
 *
 * carng_utl.h -- CA Range utilities header file
 *
 * Copyright (C) 2007 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/

#ifndef CARNG_UTIL_H_
#define CARNG_UTIL_H_

#include "systemlang.h"
#include "nds/xstd.h"

#include "sysinit_common.h"
#include "sysinit_api.h"

#include "ndstypes.h"
#include "carng_vgv.h" /* for CARNG_OK/CARNG_ERROR */


/* to silence the wornings*/
#define UNUSED_ARGUMENT(x) (void)(x)

typedef enum _CARANGE_PARAMS_TYPE
{
	CARNG_PARAMS_TYPE_INVALID = 0,
	CARNG_PARAMS_TYPE_NUM_OF_PLAYBACK,
	CARNG_PARAMS_TYPE_NUM_OF_RECORDING,
	CARNG_PARAMS_TYPE_NUM_OF_SUBSTITUTED_PLAYBACKS

}CARANGE_PARAMS_TYPE;

/*===========================================================================*/
/**
 * @Read parameters from SYSTEMCONFIG and initialize module's fields
 *
 * This function is to be called at init, the function calls SYSTEMCONFIG to get all the parametes needed for carage (i.e number of contexts).
 * The function updates module's fields with parameters values
 *
 *
 * @return	CARNG_OK if successful,
 * @return	CARNG_ERROR if an error occurred
 *		
 */
/*===========================================================================*/
CARNG_STATUS CARNGUTL_initParams(void);

/*===========================================================================*/
/**
 * @Get parameter for carange
 *
 * The function returns the wanted parameter from module's fields.
 * Assumption: CARNGUTL_initParams had beed called.
 *
 * @param[in] paramsType 	The type of the wanted parameter.
 *
 * @param[out] value		The value of the wanted parameter.
 *
 * @return	CARNG_OK if successful,
 * @return	CARNG_ERROR if an error occurred
 *		
 */
/*===========================================================================*/
CARNG_STATUS CARNGUTL_GetParameter(const CARANGE_PARAMS_TYPE paramsType,
								 	uint32_t * value);


/*===========================================================================*/
/**
 * @brief Converts an integer from MSB format
 *
 * This function converts an integer from a string of bytes, Most Significant
 * Byte first, to native format of the specified length.
 *
 * @param[in] pMsbBuffer the MSB string
 * @param[in] msbLength	 number of bytes in the MSB string
 * @param[in] pInt		 where to store the native-format integer
 * @param[in] intLength	 length of the native-format type
 *
 * @param[out] pInt	native-format integer, if CARNG_OK
 *
 * @return	CARNG_OK if successful,
 * @return	CARNG_ERROR if an error occurred
 *		
 */
/*===========================================================================*/
CARNG_STATUS CARNGUTL_ConvertMsbToInteger	(const uint8_t		   *pMsbBuffer,
											 uint32_t				msbLength,
											 void				   *pInt,
											 uint32_t				intLength);

/*===========================================================================*/
/**
 * @brief Converts an integer to MSB format
 *
 * This function converts an integer to a string of bytes, Most Significant
 * Byte first, from native format of the specified length.
 *
 * @param[in] pInt		 The native-format integer
 * @param[in] pMsbBuffer Where to store the MSB string
 * @param[in] length	 Length of both formats
 *
 * @param[out] pMsbBuffer MSB string, if CARNG_OK
 *
 * @return	CARNG_OK if successful,
 * @return	CARNG_ERROR if an error occurred
 *		
 */
/*===========================================================================*/
CARNG_STATUS CARNGUTL_ConvertIntegerToMsb	(const void		   *pInt,
											 uint8_t		   *pMsbBuffer,
											 uint32_t			length);

#endif

