/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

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
#include <string.h>

/* project include files */
#include "atm_debug.h"
#include "campman_parser.h"
#include "atmlib_common.h"
#include "carman_parser.h"
#include "fusionsafec.h"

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

SYSTEM_STATUS ParseContentDescriptorAVContent(const CAMPMAN_POSITION pPosition,
									 CAMPMAN_CONTENT_DESCRIPTOR* pContent);

SYSTEM_STATUS ParseContentDescriptorIdentifierContent(CAMPMAN_POSITION pPosition,
											 CAMPMAN_CONTENT_DESCRIPTOR* pContent);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_ParseExtensionDescriptor(uint8_t* pDescriptor, CAMPMAN_CAMPAIGN_EXTENSION_DESCRIPTOR* pExtension)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_PARSER_ParseExtensionDescriptor)

     SYSTEM_STATUS status = ATM_STATUS_OK;
    /*TBD:error if pDescriptor==NULL*/

    /*campaignType = 4 bits*/
    pExtension->m_eCampaignType = (CAMPMAN_CAMPAIGN_TYPE)(pDescriptor[0] >> 4);
    /*TBD:error if m_eCampaignType>=E_CAMPMAN_CAMPAIGN_TYPE_LAST*/

    /*campaign_descriptor_Length = 12 bits*/
    pExtension->m_nCampaignDescriptorLength = (uint16_t)(((uint16_t)pDescriptor[0] & 0x0FU) << 8) + pDescriptor[1];

    pDescriptor += 2;

    /*address of descriptors*/
    pExtension->m_pExtensionDescriptors = pDescriptor;

    return status;
}

SYSTEM_STATUS CAMPMAN_PARSER_ParsePlayoutConstraintDescriptor(const CAMPMAN_POSITION position, CAMPMAN_CAMPAIGN_PLAYOUT_CONSTRAINT_DESCRIPTOR* pPlayoutConstraints)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_PARSER_ParsePlayoutConstraintDescriptor)
    SYSTEM_STATUS	status = ATM_STATUS_OK;
	uint8_t			descriptor_type;
	uint8_t			descriptor_length;

	descriptor_type = (uint8_t)position[0];
	descriptor_length = (uint8_t)position[1];

	ATM_XERR_CHECK_RAISE(pPlayoutConstraints != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(descriptor_type, E_CAMPMAN_DESCRIPTOR_TYPE_PLAYOUT_CONSTRAINT, status, ATM_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(descriptor_length, 7U, status, ATM_STATUS_ERROR);

	pPlayoutConstraints->m_nMaxImpressionsInTimePeriod = (uint16_t)( (((uint32_t)position[2] & 0xffU) << 8) +
									 ((uint32_t)position[3] & 0xffU) );

	pPlayoutConstraints->m_nMaxImpressions = (uint16_t)( (((uint32_t)position[4] & 0xffU) << 8) +
									 ((uint32_t)position[5] & 0xffU) );

	pPlayoutConstraints->m_nSeparation = (uint16_t)( (((uint32_t)position[6] & 0xffU) << 8) +
									 ((uint32_t)position[7] & 0xffU) );

	pPlayoutConstraints->m_nTimePeriodInDays = (uint8_t)(position[8]);
	/* TimePeriodInDays must be 1 or 0 (unlimited) for BSkyB */
	ATM_ASSERT((pPlayoutConstraints->m_nTimePeriodInDays==1u) || (pPlayoutConstraints->m_nTimePeriodInDays==0u));

	ATM_EXIT_POINT
	return(status);

}

SYSTEM_STATUS CAMPMAN_PARSER_ParseOperatorSignalingDescriptor(const CAMPMAN_POSITION position, uint16_t * pOperatorSignaling)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_PARSER_ParseOperatorSignalingDescriptor)
    SYSTEM_STATUS	status = ATM_STATUS_OK;
	uint8_t			descriptor_type;
	uint8_t			descriptor_length;
    bool            extension_bit;

	descriptor_type = (uint8_t)position[0];
	descriptor_length = (uint8_t)position[1];
    *pOperatorSignaling = 0u;

	ATM_XERR_CHECK_RAISE(pOperatorSignaling != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(descriptor_type, E_CAMPMAN_DESCRIPTOR_TYPE_OPERATION_SIGNALING, status, ATM_STATUS_ERROR);

    /* extract extention bit */
    extension_bit = ( (position[2] & 0x80U) != 0U);

    /* extract first byte of operation signaling */
	*pOperatorSignaling = (uint16_t)(((uint32_t)position[2] & 0xffU) << 8);

    /* if extention bit is 1 then add the second byte to operation signaling */
    if (extension_bit){
		*pOperatorSignaling += (uint16_t)((uint16_t)position[3] & 0xffU);
    }

	ATM_EXIT_POINT
	return(status);

}

SYSTEM_STATUS CAMPMAN_PARSER_ParsePromoDescriptor(const CAMPMAN_POSITION position, uint16_t * pPromoId)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_PARSER_ParsePromoDescriptor)
    SYSTEM_STATUS	status = ATM_STATUS_OK;
	uint8_t			descriptor_type;
	uint8_t			descriptor_length;

	descriptor_type = (uint8_t)position[0];
	descriptor_length = (uint8_t)position[1];
    
	ATM_XERR_CHECK_RAISE(pPromoId != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(descriptor_length == 2, status, ATM_STATUS_ERROR);    
	ATM_XERR_CHECK_RAISE_P(descriptor_type, E_CAMPMAN_DESCRIPTOR_TYPE_PROMO, status, ATM_STATUS_ERROR);

     *pPromoId = (uint16_t)( (((uint32_t)position[2] & 0xffU) << 8) + 
                                  ((uint32_t)position[3] & 0xffU) );

    ATM_LOG_LOW_REPORT_3("Promo: descriptor_type 0x%x, descriptor_length %u, PromoId 0x%x", descriptor_type, descriptor_length, *pPromoId);

	ATM_EXIT_POINT
	return(status);

}


/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_ParseQuotaDescriptor(const CAMPMAN_POSITION position, uint8_t *quotaId)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_PARSER_ParseQuotaDescriptor)
    SYSTEM_STATUS status = ATM_STATUS_OK;
    uint8_t       descriptor_type;
    uint8_t       descriptor_length;

    descriptor_type   = (uint8_t)position[0U];
    descriptor_length = (uint8_t)position[1U];

    ATM_XERR_CHECK_RAISE(quotaId != NULL, status, ATM_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE_P(descriptor_type, E_CAMPMAN_DESCRIPTOR_TYPE_QUOTA, status, ATM_STATUS_ERROR);
    ATM_XERR_CHECK_RAISE_P(descriptor_length, 1U, status, ATM_STATUS_ERROR);

    *quotaId = (uint8_t)position[2U];

    ATM_LOG_LOW_REPORT_3("QMT: descriptor_type %u, descriptor_length %u, *quotaId %u", descriptor_type, descriptor_length, *quotaId);

    ATM_EXIT_POINT
    return(status);
}


/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_GetNextCampaignDescriptor(const CAMPMAN_CAMPAIGN_EXTENSION_DESCRIPTOR* pExtensionDescriptor,
											           CAMPMAN_POSITION* pPosition)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_PARSER_GetNextCampaignDescriptor)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    uint8_t length = 0U;

    /*TBD:error if params==NULL*/

    /*first campaign descriptor*/
    if (*pPosition == CAMPMAN_ILLEGAL_POSITION)
    {
        *pPosition = pExtensionDescriptor->m_pExtensionDescriptors;
    }
    else
    {
        /*check that we do not exceed length*/
        if (*pPosition < (pExtensionDescriptor->m_pExtensionDescriptors +
                                 pExtensionDescriptor->m_nCampaignDescriptorLength)) /*lint !e946 pointers all from same object */
        {
            length = (*pPosition)[1];
            *pPosition = (*pPosition + length + 2); /*(+2) for descriptor_tag (8 bits) & descriptor_length (8 bits)*/
            if(*pPosition >= (pExtensionDescriptor->m_pExtensionDescriptors +
                                 pExtensionDescriptor->m_nCampaignDescriptorLength))
            {
                *pPosition = CAMPMAN_ILLEGAL_POSITION;
                status = ATM_STATUS_END_OF_LIST;
            }
            else
            {
                /*Do Nothing*/
            }
        }
        /*if campaign descriptor length is 0 then handle below case*/
        else
        {
            *pPosition = CAMPMAN_ILLEGAL_POSITION;
            status = ATM_STATUS_END_OF_LIST;
        }
    }
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_GetCampaignDescriptorType(const CAMPMAN_POSITION	position,
													   uint8_t					*descriptor_type)
{	/* TBD:need range checking */
    *descriptor_type = (uint8_t)(position[0]);
    return (ATM_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_GetTargetProfileId(const CAMPMAN_POSITION	position,
												uint16_t				*target_profile_id)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_PARSER_GetTargetProfileId)
    SYSTEM_STATUS	status = ATM_STATUS_OK;
	uint8_t			descriptor_type;
	uint8_t			descriptor_length;

	descriptor_type = (uint8_t)position[0];
	descriptor_length = (uint8_t)position[1];

	ATM_XERR_CHECK_RAISE(target_profile_id != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(descriptor_type, E_CAMPMAN_DESCRIPTOR_TYPE_TARGET_PROFILE, status, ATM_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(descriptor_length, 2U, status, ATM_STATUS_ERROR);

	*target_profile_id = (uint16_t)( (((uint32_t)position[2] & 0xffU) << 8) +
									 ((uint32_t)position[3] & 0xffU) );

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_GetNextContentDescriptor(const CARMAN_INSTANCE* pContentInstance,
													  CAMPMAN_POSITION* pPosition)
{
    SYSTEM_STATUS status = ATM_STATUS_OK;
    uint8_t length = 0U;

    /*TBD:error if params==NULL*/

    /*first content descriptor*/
    if (*pPosition == CAMPMAN_ILLEGAL_POSITION)
    {
        *pPosition = pContentInstance->m_pContentDescriptors;
    }
    else
    {
        if (*pPosition < (pContentInstance->m_pContentDescriptors +
                                pContentInstance->m_nContentDescriptorLength)) /*lint !e946 pointers all from same object */
        {
            length = (*pPosition)[1];
            *pPosition = (*pPosition + length + 2); /*(+2) for descriptor_tag (8 bits) & descriptor_length (8 bits)*/
        }
        else
        {
            *pPosition = CAMPMAN_ILLEGAL_POSITION;
            status = ATM_STATUS_END_OF_LIST;
        }
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_GetContentDescriptorType(const CAMPMAN_POSITION pPosition,
													  CAMPMAN_CONTENT_DESCRIPTOR_TYPE* peType)
{
    SYSTEM_STATUS status = ATM_STATUS_OK;

    *peType = (CAMPMAN_CONTENT_DESCRIPTOR_TYPE)(pPosition[0]);
    /*TBD:need to value checking*/
    /*should be :E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_AV_CONTENT, or E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_IDENTIFIER,*/

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_ParseContentDescriptor(CAMPMAN_POSITION pPosition,
													CAMPMAN_CONTENT_DESCRIPTOR* pContent)
{
    SYSTEM_STATUS status = ATM_STATUS_OK;

    pContent->m_eType = (CAMPMAN_CONTENT_DESCRIPTOR_TYPE)pPosition[0]; /*lint !e64 all m_eType values are unsigned  */
    switch (pContent->m_eType)
    {
    case E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_AV_CONTENT:
        status = ParseContentDescriptorAVContent(pPosition, pContent);
        break;
    case E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_IDENTIFIER:
        status = ParseContentDescriptorIdentifierContent(pPosition, pContent);
        break;
    default:
        break;
        /*error*/
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_GetNextIdentifierDescriptor(const CAMPMAN_CONTENT_DESCRIPTOR* pIdentifiersDescriptor,
														 CAMPMAN_POSITION* pPosition)
{
    SYSTEM_STATUS status = ATM_STATUS_OK;
    uint8_t id_length = 0U;


    /*check that pIdentifiersDescriptor->m_eType == E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_IDENTIFIER, otherwise assert*/

    if (*pPosition == CAMPMAN_ILLEGAL_POSITION)
    {
        *pPosition = pIdentifiersDescriptor->m_uContent.m_IdentifiersSet.m_pIdentifiers;
    }
    else
    {
        if (*pPosition < (pIdentifiersDescriptor->m_uContent.m_IdentifiersSet.m_pIdentifiers +
                                pIdentifiersDescriptor->m_nLength)) /*lint !e946 pointers all from same object */
        {
            id_length = (*pPosition)[0];
            *pPosition = (*pPosition + id_length + 2); /*(+2) for length (8 bits) & identifier_type (4 bits) & reserved (4 bits)*/
        }
        else
        {
            *pPosition = CAMPMAN_ILLEGAL_POSITION;
            status = ATM_STATUS_END_OF_LIST;
        }
    }
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_GetIdentifierDescriptorType(const CAMPMAN_POSITION pPosition,
														 CAMPMAN_IDENTIFIER_TYPE* peType)
{
    SYSTEM_STATUS status = ATM_STATUS_OK;

    *peType = (CAMPMAN_IDENTIFIER_TYPE)(pPosition[1]>>4);
    /*check that < E_CAMPMAN_IDENTIFIER_TYPE_LAST*/

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_ParseIdentifierDescriptor(const CAMPMAN_POSITION pPosition,
													   CAMPMAN_IDENTIFIER_DESCRIPTOR* pIdentifier)
{
    SYSTEM_STATUS status = ATM_STATUS_OK;
    errno_t rc;

    pIdentifier->m_nLength = pPosition[0];
    pIdentifier->m_eIdentifierType = (CAMPMAN_IDENTIFIER_TYPE)(pPosition[1])>>4; /*lint !e64  !e960 all m_eType values are unsigned  */

    switch(pIdentifier->m_eIdentifierType)
    {
    case E_CAMPMAN_IDENTIFIER_TYPE_NDS:
        pIdentifier->m_uIdentifier.m_nNdsIdentifier = ((uint32_t)pPosition[2]<<24) +
                                                      ((uint32_t)pPosition[3]<<16) +
                                                      ((uint32_t)pPosition[4]<<8)  +
                                                      (uint32_t)pPosition[5];
        break;

    case E_CAMPMAN_IDENTIFIER_TYPE_INDUSTRY:
        pPosition += 2;
        rc = memcpy_s(pIdentifier->m_uIdentifier.m_pIndustryIdentifier, CAMPMAN_MAX_INDUSTRY_IDENTIFIER_LENGTH, pPosition, (size_t)pIdentifier->m_nLength);
        if(rc != EOK)
        {
            status = ATM_STATUS_ERROR;
        }
        break;
    default:
        break;
        /*error*/
    }
    return status;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ParseContentDescriptorAVContent(const CAMPMAN_POSITION pPosition,
                                              CAMPMAN_CONTENT_DESCRIPTOR* pContent)
{
    SYSTEM_STATUS status = ATM_STATUS_OK;

    pContent->m_eType   = (CAMPMAN_CONTENT_DESCRIPTOR_TYPE) pPosition[0]; /*lint !e64 !e960 all m_eType values are unsigned  */
    /*TBD: check the type is: E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_AV_CONTENT, otherwise assert*/
	pContent->m_nLength = pPosition[1];
	pContent->m_uContent.m_AvContent.m_nEncodingProfile = ((uint32_t)pPosition[2]<<24) +
                                                          ((uint32_t)pPosition[3]<<16) +
                                                          ((uint32_t)pPosition[4]<<8)  +
                                                          (uint32_t)pPosition[5];

    pContent->m_uContent.m_AvContent.m_nDurationSeconds = ((uint32_t)pPosition[6]<<24) +
                                                   	   	   ((uint32_t)pPosition[7]<<16) +
                                                   	   	   ((uint32_t)pPosition[8]<<8) +
                                                   	   	   (uint32_t)pPosition[9];
    pContent->m_uContent.m_AvContent.m_nDurationFrames = (uint8_t)pPosition[10];
    pContent->m_uContent.m_AvContent.m_nFrameRate = (uint8_t)((uint8_t)pPosition[11]>>5);
	/*if(encodingProfile & 0x80000000) {
		encodingProfileExtension
	}*/
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ParseContentDescriptorIdentifierContent(CAMPMAN_POSITION pPosition,
                                                      CAMPMAN_CONTENT_DESCRIPTOR* pContent)
{
    SYSTEM_STATUS status = ATM_STATUS_OK;

    pContent->m_eType   = (CAMPMAN_CONTENT_DESCRIPTOR_TYPE)pPosition[0]; /*lint !e64  !e960 all m_eType values are unsigned  */
    /*TBD: check that type is E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_IDENTIFIER, otherwise assert*/
    pContent->m_nLength = pPosition[1];

    /*4 bits reserved, 4 bits number of identifiers*/
    pContent->m_uContent.m_IdentifiersSet.m_nIdentifiersNumber = (uint8_t)pPosition[2] & 0x0FU;

    pPosition += 3;
    pContent->m_uContent.m_IdentifiersSet.m_pIdentifiers = pPosition;

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_PARSER_ParseParentCampaignDescriptor(const CAMPMAN_POSITION position, uint32_t *parentCampaignId)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_PARSER_ParseParentCampaignDescriptor)
    SYSTEM_STATUS status = ATM_STATUS_OK;
    uint8_t       descriptor_type;
    uint8_t       descriptor_length;

    descriptor_type   = (uint8_t)position[0];
    descriptor_length = (uint8_t)position[1];

    ATM_XERR_CHECK_RAISE(parentCampaignId != NULL, status, ATM_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE_P(descriptor_type, E_CAMPMAN_DESCRIPTOR_TYPE_PARENT_CAMPAIGN, status, ATM_STATUS_ERROR);
    ATM_XERR_CHECK_RAISE_P(descriptor_length, 4U, status, ATM_STATUS_ERROR);

    *parentCampaignId = (((uint32_t)position[2]<<24) +
                        ((uint32_t)position[3]<<16) +
                        ((uint32_t)position[4]<<8)  +
                        ((uint32_t)position[5]));

    ATM_LOG_LOW_REPORT_3("descriptor_type %u, descriptor_length %u, *parentCampaignId %u", descriptor_type, descriptor_length, *parentCampaignId);

    ATM_EXIT_POINT
    return(status);
}


