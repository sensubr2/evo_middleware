/******************************************************************************
 *
 * msm_utl.h -- MSM utilities header file
 *
 * Copyright (C) 2007 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/

#ifndef MSM_UTIL_H_
#define MSM_UTIL_H_

#include "systemlang.h"
#include "systemlocator.h"

#include "nds/xstd.h"

#include "msm.h"
#include "msm_common.h"
#include "fusion_to_ivp_wrapper_debug.h"



/*===========================================================================*/
/**
 * @brief Performs initialization
 *
 * @return	MSM_STATUS_OK if successful,
 * @return	error status if an error occurred
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSMUTL_Init(void);
/*===========================================================================*/

/**
 * @brief Performs termination
 *
 * @return	MSM_STATUS_OK if successful,
 * @return	error status if an error occurred
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSMUTL_Term(void);

/*===========================================================================*/
/**
 * @brief  Allocates a block of memory
 *
 * @param[in] size		the size to be allocated
 * @param[out] ppBuffer	allocated block if MSM_STATUS_OK
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*===========================================================================*/
SYSTEM_STATUS MSMUTL_memAlloc	(uint32_t	size,
								 void	  **ppBuffer);


/*===========================================================================*/
/**
 * @brief  Frees a block of memory
 *
 * @param[in] location of pointer to block
 * @param[out] set to NULL
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*===========================================================================*/
SYSTEM_STATUS MSMUTL_memFree(void	 **ppBuffer);


/*===========================================================================*/
/**
 * @brief  Extract shrec id from shrec locator
 *
 * @param[in] 	shrecLocator 		Shrec locator
 * @param[out]	pShrecId			pointer to shrec id
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*===========================================================================*/
SYSTEM_STATUS MSMUTL_GetShrecIdByShrecLocator (SYSTEMLOCATOR_Handle      shrecLocator,
                                             uint32_t    				  *pShrecId);


/*===========================================================================*/
/**
 * @brief  Extract shrec and vfile id from vfile locator
 *
 * @param[in] 	shrecLocator 		Shrec locator
 * @param[out]	pShrecId			pointer to shrec id
 * @param[out]	pVfileId			pointer to vfile id
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*===========================================================================*/
SYSTEM_STATUS MSMUTL_GetShrecIdAndVfileIdByVfileLocator(SYSTEMLOCATOR_Handle      vfileLocator,
													uint32_t				 *pShrecId,
													uint32_t				 *pVfileId);

#endif

