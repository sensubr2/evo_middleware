/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: 
\*****************************************************************************/

#ifndef _DPG_PARSER_H_
#define _DPG_PARSER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"
#include "systemlocator.h"

/* project include files */
#include "dpg_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define DPG_PARSER_BREAKID_DESCRIPTOR_TAG	 0x02U
#define DPG_PARSER_CLASH_DESCRIPTOR_TAG		 0x03U
#define DPG_PARSER_INACTIVITY_DESCRIPTOR_TAG 0x04U


typedef struct DPG_PARSER_CAMP_INFO_
{
	uint32_t  	campaign_id; 	
	bool		content_id_flag; 			
	uint32_t	content_id; 
	uint16_t	clash_descriptor_length;
	uint8_t		*clash_descriptor;
}DPG_PARSER_CAMP_INFO;

typedef struct DPG_PARSER_MAIN_DESCRIPTOR_INFO_
{
	uint16_t	break_id; 
	uint16_t	live_clash_descriptor_length;
	uint8_t		*live_clash_descriptor;
    uint16_t    inactivity_period_primary;
    uint16_t    inactivity_period_secondary;
    bool        inactivity_descriptor_present;
}DPG_PARSER_MAIN_DESCRIPTOR_INFO;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief .
    @param[in] data		
    @param[out] info		
    @return none
*/
void DPG_PARSER_GetMainDescriptorInfo(uint8_t							*data, 
									  DPG_PARSER_MAIN_DESCRIPTOR_INFO	*info);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] data		
    @param[out] camp_info		
    @return The size of the descriptor;
*/
uint32_t DPG_PARSER_ParseCampDescriptor(uint8_t					*data, 
										DPG_PARSER_CAMP_INFO	*camp_info);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] data		
    @return The size of the descriptor;
*/
uint32_t DPG_PARSER_JumpDescLoop(const uint8_t	*data);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] data		
    @return The size of the descriptor;
*/
uint32_t DPG_PARSER_JumpCampDescriptor(const uint8_t	*data);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] data		
    @return The size of the descriptor;
*/
uint32_t DPG_PARSER_JumpCampsLoop(const uint8_t	*data);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] data		
    @return The size of the descriptor;
*/
uint32_t DPG_PARSER_JumpSubstOption(const uint8_t	*data);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] data		
    @return The size of the descriptor;
*/
uint32_t DPG_PARSER_JumpSpot(const uint8_t	*data);
/*===========================================================================*/



#endif /* _DPG_PARSER_H_ */

