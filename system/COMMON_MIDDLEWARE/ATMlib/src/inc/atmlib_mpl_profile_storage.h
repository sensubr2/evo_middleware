/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/** @mainpage atmlib mpl profile storage

      @author Aharon Mazor
      @date 03/1/2010

    @section Document Information 

        Document Title: atmlib mpl profile storage @n
        Document Number:     @n
        Release date:   @n
        Owner: Aharon Mazor  @n
        Writer: Aharon Mazor   @n
        Classification: Confidential    @n
        Restricted to: NDS & Approved Recipients  @n
        © NDS Limited 2007. All rights reserved. @n@n

	@section References
 
	@section Introduction
		This document came to describe the atmlib api to the middleware porting layer to store 
		profile attributes massage. @n
		The api assumes that it can be called even if no disk is available. @n
		The profile attributes massage will be store in a cell. The API support more then one 	
			profile attributes massage to store simultaneously. @n

	@section Copyright
        This file and the information contained in it is confidential and the property 
	   of NDS Limited. The technologies herein may be the subject of patents 
	   pending and granted or other similar protection. This document must not be 
	   used for commercial purposes other than your own internal discussions, nor 
	   copied, disclosed, reproduced, stored in a retrieval stem, or transmitted in 
	   any form or by any means (electronic, mechanical, photocopying, recording, 
	    or otherwise), or otherwise used, whether in whole or in part except in 
	    accordance with the prior written agreement of NDS Limited. NDS Limited 
         reserves the right to request the return of this document at any time and any 
         copies thereto. NDS Limited standard terms and conditions apply unless 
         specific supply terms have been mutually agreed in writing.
*/

#ifndef ATMLIB_MPL_PROFILE_STORAGE_H
#define ATMLIB_MPL_PROFILE_STORAGE_H



/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "stdint.h"
#include "stdbool.h"
#include "system_common.h"

/* project include files */
#include "atmlib_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ATMLIB_MPL_PS_STATUS_OK				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_PS, SEVERITY_NONE, 0)		/*!< @brief Success status */
#define ATMLIB_MPL_PS_STATUS_ERROR			SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_PS, SEVERITY_SEVERE, 1)	/*!< @brief General error */
#define ATMLIB_MPL_PS_STATUS_OUT_OF_BOUND	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_PS, SEVERITY_SEVERE, 2)	/*!< @brief The parameter is not legal */
#define ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_PS, SEVERITY_NONE, 3)	/*!< @brief The data requested is not found */
#define ATMLIB_MPL_PS_STATUS_NOT_INIT		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_PS, SEVERITY_SEVERE, 5)	/*!< @brief The parameter is not legal */
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Init this module, 
	@return ATMLIB_MPL_PS_STATUS_OK when the profile storage is ready
*/
SYSTEM_STATUS ATMLIB_MPL_PS_Init(void);
/*===========================================================================*/
/*===========================================================================*/
/** @brief Init this module, 
	@return ATMLIB_MPL_PS_STATUS_OK when the profile storage is ready
*/
SYSTEM_STATUS ATMLIB_MPL_PS_PAM_Init(void);
/*===========================================================================*/
/*===========================================================================*/
/** @brief Close all the resoses used be the  profile storage module. 
	@return ATMLIB_MPL_PS_STATUS_OK when the profile storage is ready
*/
SYSTEM_STATUS ATMLIB_MPL_PS_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Store a byte array & it's length
    @param[in] cell_num		The number of cell to use
    @param[in] byte_array	Pointer to a uint8_t array that contains the data to set.
    @param[in] array_length	The size of the byte array.
    @return ATMLIB_MPL_PS_STATUS_OK if ok, ATMLIB_MPL_PS_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_PS_StoreByteArray(uint8_t *byte_array, uint32_t array_length);
/*===========================================================================*/
/** @brief Store a integer by keyname in persistent data
    @param[in] keyname	the keyname of the value to store
    @param[in] value	value to store.
    
    @return ATMLIB_MPL_PS_STATUS_OK if ok, ATMLIB_MPL_PS_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_PS_StoreUint32(const char* keyname, uint32_t value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get the byte array  & length.
	@param[out] byte_array			Pointer to a uint8_t array that contains the data to set.
         @param[in,out] array_length		The allocated size of the byte array, the returned length of data.
    @return ATMLIB_MPL_PS_STATUS_OK if ok, ATMLIB_MPL_PS_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_PS_GetByteArray(uint8_t **byte_array, uint32_t *array_length);
/*===========================================================================*/
/** @brief Get a integer by keyname from persistent data
    @param[in] keyname	the keyname of the value to get
    @param[in] value	value to get by keyname
    
    @return ATMLIB_MPL_PS_STATUS_OK if ok, ATMLIB_MPL_PS_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_PS_GetUint32(const char* keyname, uint32_t *value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief . 
    @return ATMLIB_MPL_PS_STATUS_OK if ok, ATMLIB_MPL_PS_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_PS_ClearStorage(void);
/*===========================================================================*/


#ifdef __cplusplus
}
#endif
#endif /* ATMLIB_MPL_PROFILE_STORAGE_H */

