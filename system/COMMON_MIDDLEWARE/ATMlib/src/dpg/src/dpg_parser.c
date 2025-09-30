/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h" 

/* project include files */
#include "dpg_parser.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void DPG_PARSER_GetMainDescriptorInfo(uint8_t							*data, 
									  DPG_PARSER_MAIN_DESCRIPTOR_INFO	*info)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_PARSER_GetMainDescriptorInfo)
	uint32_t	pos = 6U;
    uint8_t		num_spots;
    uint8_t		i;
	uint16_t	main_descriptor_loop_len;
	uint16_t		length;
	uint8_t		descriptor_length;
	uint8_t		descriptor_tag;

	num_spots = data[pos];
    pos++;

	for (i=0U; i<num_spots; i++)
	{
		pos += DPG_PARSER_JumpSpot(&(data[pos]));
	}

	/* main Descriptor */
	main_descriptor_loop_len = (uint16_t)(((uint16_t)(((uint16_t)((uint16_t)data[pos] & (uint16_t)0x0fU)) << 8U)) +
							   (uint16_t)data[pos+1u]);
	pos += 2u;
	length = 0u;
	while (length < main_descriptor_loop_len)
	{
		descriptor_tag = data[pos];		pos++;
		descriptor_length = data[pos];	pos++;
		length += 2u; /* for descriptor_tag & descriptor_length fields */
		switch(descriptor_tag)
		{
			case DPG_PARSER_BREAKID_DESCRIPTOR_TAG:
				info->break_id = (uint16_t)((uint16_t)(((uint16_t)data[pos]) << 8U) +
								  (uint16_t)data[pos+1u]);
				break;
			case DPG_PARSER_CLASH_DESCRIPTOR_TAG:
				info->live_clash_descriptor_length = ((uint16_t)descriptor_length) + 2U;
				info->live_clash_descriptor = &data[pos-2U];
				break;

            case DPG_PARSER_INACTIVITY_DESCRIPTOR_TAG:
                info->inactivity_period_primary   = (uint16_t)((uint16_t)(((uint16_t)data[pos     ]) << 8U) + (uint16_t)data[pos + 1U]);
                info->inactivity_period_secondary = (uint16_t)((uint16_t)(((uint16_t)data[pos + 2U]) << 8U) + (uint16_t)data[pos + 3U]);

                info->inactivity_descriptor_present = true;
                break;

			default:
				ATM_LOG_ERROR_1("Unknown descriptor tag: %d", descriptor_tag);
				ATM_XERR_GO_ZERO("Unknown descriptor tag.");
                break;
		}
		length += descriptor_length;
		pos += descriptor_length;
	}

	ATM_EXIT_POINT

	return;

}

/*===========================================================================*/
uint32_t DPG_PARSER_ParseCampDescriptor(uint8_t					*data, 
										DPG_PARSER_CAMP_INFO	*camp_info)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_PARSER_ParseCampDescriptor)
	uint32_t i=0u;

	ATM_XERR_GO(data != NULL);
	camp_info->campaign_id = ((uint32_t)data[0U] << 24U) +
							 ((uint32_t)data[1U] << 16U) +
							 ((uint32_t)data[2U] << 8U) +
							  (uint32_t)data[3U];

	camp_info->content_id_flag = ((data[4] >> 7) == 1U) ? true : false;
	i = 5U;
	if (camp_info->content_id_flag == true)
	{
		camp_info->content_id = ((uint32_t)data[i]    << 24U) +
							    ((uint32_t)data[i+1U] << 16U) +
							    ((uint32_t)data[i+2U] << 8U) +
							     (uint32_t)data[i+3U];
		i += 4U;
	}

	camp_info->clash_descriptor_length = (uint16_t)((uint16_t)(((uint16_t)((uint16_t)data[i] & (uint16_t)0x0fU)) << 8U) +
										  (uint16_t)data[i+1u]);
	i += 2U;
	camp_info->clash_descriptor = &data[i];
	i += camp_info->clash_descriptor_length;

	ATM_EXIT_POINT
	return(i);
}

/*===========================================================================*/
uint32_t DPG_PARSER_JumpDescLoop(const uint8_t	*data)
{
	uint16_t	len=0u;

	len = (uint16_t)((uint16_t)((uint16_t)((uint16_t)((uint16_t)data[0u] & (uint16_t)0x0fU)) << 8U) +
		   (uint16_t)data[1u]);
	len += 2U;
	
	return((uint32_t)len);
	
}

/*===========================================================================*/
uint32_t DPG_PARSER_JumpCampDescriptor(const uint8_t	*data)
{
	uint32_t	i = 4U;
	uint16_t	clash_descriptor_length;

	if ((data[i] >> 7u) == 1U)
	{
		i += 5U;
	}
	else
	{
		i += 1U;
	}


	clash_descriptor_length = (uint16_t)((uint16_t)((uint16_t)((uint16_t)data[i] & (uint16_t)0x0fU) << 8U) +
							   (uint16_t)data[i+1u]);
	i = i + clash_descriptor_length + 2U;

	return(i);
}

/*===========================================================================*/
uint32_t DPG_PARSER_JumpCampsLoop(const uint8_t	*data)
{
	uint8_t  num_campaigns;
	uint32_t pos = 0U;
	uint32_t i;

	num_campaigns = data[pos];
	pos += 1U; 
	for (i = 0U; i < num_campaigns; i++)
	{
		pos += DPG_PARSER_JumpCampDescriptor(&(data[pos]));
	}
	return(pos);
}

/*===========================================================================*/
uint32_t DPG_PARSER_JumpSubstOption(const uint8_t	*data)
{
	uint8_t  num_ads_in_spot;
	uint32_t pos = 0U;
	uint32_t i;

	num_ads_in_spot = data[pos];
	pos += 1U; 
	for (i = 0U; i < num_ads_in_spot; i++)
	{
		pos += DPG_PARSER_JumpCampsLoop(&(data[pos]));
		pos += DPG_PARSER_JumpDescLoop(&(data[pos]));
	}
	return(pos);
}

/*===========================================================================*/
uint32_t DPG_PARSER_JumpSpot(const uint8_t	*data)
{
	uint8_t  num_subst_options;
	uint32_t pos = 4U;
	uint32_t i;

	num_subst_options = data[pos];
	pos += 1U; 
	for (i = 0U; i < num_subst_options; i++)
	{
		pos += DPG_PARSER_JumpSubstOption(&(data[pos]));
		pos += DPG_PARSER_JumpDescLoop(&(data[pos]));
	}
	return(pos);
}





