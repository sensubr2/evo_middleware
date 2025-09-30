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

#ifndef _CAMPMAN_PARSER_H_
#define _CAMPMAN_PARSER_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "carman.h"
#include "campman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define CAMPMAN_MAX_INDUSTRY_IDENTIFIER_LENGTH		(247U) /* 255 (-6) for NDS descriptor identifier, which should be included into descriptor length of Content Identifier descriptor and (-2) for Industry identifier header*/
#define CAMPMAN_MAX_TARGET_EXPRESSION_LENGTH		(254U) /* 255 (-1) for 1 byte descriptor length field in the target expression descriptor */ 
#define CAMPMAN_POSITION							uint8_t*
#define CAMPMAN_ILLEGAL_POSITION					(0x0U)


#define E_CAMPMAN_DESCRIPTOR_TYPE_TARGET_PROFILE      (0x05U)
#define E_CAMPMAN_DESCRIPTOR_TYPE_PLAYOUT_CONSTRAINT  (0x0AU)
#define E_CAMPMAN_DESCRIPTOR_TYPE_OPERATION_SIGNALING (0x13)
#define E_CAMPMAN_DESCRIPTOR_TYPE_PROMO               (0x14)
#define E_CAMPMAN_DESCRIPTOR_TYPE_QUOTA               (0x15)
#define E_CAMPMAN_DESCRIPTOR_TYPE_COPY_ROTATION       (0x07U)
#define E_CAMPMAN_DESCRIPTOR_TYPE_PARENT_CAMPAIGN     (0x16U)


typedef enum
{
	E_CAMPMAN_IDENTIFIER_TYPE_NDS       = 0x00U,
    E_CAMPMAN_IDENTIFIER_TYPE_INDUSTRY  = 0x01U, /*local Ad industry*/

	E_CAMPMAN_IDENTIFIER_TYPE_LAST 		= 0x02U
}CAMPMAN_IDENTIFIER_TYPE;

typedef enum
{
	E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_NONE          = 0x00U,
	E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_AV_CONTENT    = 0x01U,
	E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_IDENTIFIER    = 0x08U,
	E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_LAST		    = 0x09U
}CAMPMAN_CONTENT_DESCRIPTOR_TYPE;

typedef struct
{
	CAMPMAN_CAMPAIGN_TYPE	m_eCampaignType;
	uint16_t				m_nCampaignDescriptorLength;
	uint8_t*				m_pExtensionDescriptors;
}CAMPMAN_CAMPAIGN_EXTENSION_DESCRIPTOR;

typedef struct
{
	uint32_t	m_nEncodingProfile;
	uint32_t	m_nDurationSeconds;
	uint8_t		m_nDurationFrames;
	uint8_t		m_nFrameRate;
}CAMPMAN_AV_CONTENT_DESCRIPTOR;

typedef union
{
	uint32_t	m_nNdsIdentifier;
	uint8_t		m_pIndustryIdentifier[CAMPMAN_MAX_INDUSTRY_IDENTIFIER_LENGTH];
}CAMPMAN_IDENTIFIER;

typedef struct
{
	CAMPMAN_IDENTIFIER_TYPE m_eIdentifierType;
	uint8_t					m_nLength;
	CAMPMAN_IDENTIFIER		m_uIdentifier;
}CAMPMAN_IDENTIFIER_DESCRIPTOR;

typedef struct
{
	uint8_t		m_nIdentifiersNumber;
	uint8_t		*m_pIdentifiers;
}CAMPMAN_IDENTIFIER_DESCRIPTORS_SET;

typedef union
{
	CAMPMAN_AV_CONTENT_DESCRIPTOR		m_AvContent;
	CAMPMAN_IDENTIFIER_DESCRIPTORS_SET	m_IdentifiersSet;
}CAMPMAN_CONTENT_UNION;

typedef struct
{
	CAMPMAN_CONTENT_DESCRIPTOR_TYPE m_eType;
	uint8_t							m_nLength;
	CAMPMAN_CONTENT_UNION			m_uContent;
}CAMPMAN_CONTENT_DESCRIPTOR;

typedef struct
{
	uint16_t	m_nMaxImpressionsInTimePeriod;
	uint16_t				m_nMaxImpressions;
	uint16_t				m_nSeparation;
	uint8_t				m_nTimePeriodInDays;
}CAMPMAN_CAMPAIGN_PLAYOUT_CONSTRAINT_DESCRIPTOR;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Parses the Extension Descriptor, and populates the Extension Descriptor structure
  *
  *  @param[in] pDescriptor		Pointer to Extension Descriptor
  *  @param[out] pExtension		Structure of Extension Descriptor
  *  
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_ParseExtensionDescriptor(uint8_t* pDescriptor, 
													  CAMPMAN_CAMPAIGN_EXTENSION_DESCRIPTOR* pExtension);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Gets the next Campaign Descriptor
  *
  *  @param[in]     pExtensionDescriptor	
  *  @param[in,out] pPosition	             
  *  
  *  @return #ATMLIB_STATUS_END_OF_LIST if no more descriptors exist
             #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_GetNextCampaignDescriptor(const CAMPMAN_CAMPAIGN_EXTENSION_DESCRIPTOR* pExtensionDescriptor, 
													/*in/out*/   CAMPMAN_POSITION* pPosition);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Gets the Campaign Descriptor type
  *
  *  @param[in]     pPosition   Campaign Descriptor 	
  *  @param[out]    peType	    Campaign Descriptor type          
  *  
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_GetCampaignDescriptorType(const CAMPMAN_POSITION position, 
													   uint8_t				  *descriptor_type);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Parse the Target Profile Descriptor (expression descriptor) and Get  
				the target profile id
  *  @param[in]     position			position to the Target Profile Descriptor 	
  *  @param[out]    target_profile_id	the target profile id          
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_GetTargetProfileId(const CAMPMAN_POSITION	position, 
												uint16_t				*target_profile_id);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Gets the next Content Descriptor
  *
  *  @param[in]      pContentInstance Instance with data of position & length	
  *  @param[in,out]  pPosition        	             
  *  
  *  @return #ATMLIB_STATUS_END_OF_LIST if no more descriptors exist
             #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_GetNextContentDescriptor(const CARMAN_INSTANCE* pContentInstance, 
													  /*in/out*/CAMPMAN_POSITION* pPosition);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Gets the Content Descriptor type
  *
  *  @param[in]     pPosition   Content Descriptor 	
  *  @param[out]    peType	    Content Descriptor type          
  *  
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_GetContentDescriptorType(const CAMPMAN_POSITION pPosition, 
													  CAMPMAN_CONTENT_DESCRIPTOR_TYPE* peType);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Parse the Content Descriptor and populate the Content Descriptor structure
  *
  *  @param[in]     pPosition   Content Descriptor 	
  *  @param[out]    pCampaign	Structure of Content Descriptor          
  *  
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_ParseContentDescriptor(CAMPMAN_POSITION pPosition, 
													CAMPMAN_CONTENT_DESCRIPTOR* pContent);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Gets the next Identifier Descriptor
  *
  *  @param[in]      pIdentifiersDescriptor 
  *  @param[in,out]  pPosition        	             
  *  
  *  @return #ATMLIB_STATUS_END_OF_LIST if no more descriptors exist
             #ATMLIB_STATUS_OK if completed successfully, 
*/

SYSTEM_STATUS CAMPMAN_PARSER_GetNextIdentifierDescriptor(const CAMPMAN_CONTENT_DESCRIPTOR* pIdentifiersDescriptor, 
													  /*in/out*/CAMPMAN_POSITION* pPosition);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Gets the Identifier Descriptor type
  *
  *  @param[in]     pPosition   Identifier Descriptor 	
  *  @param[out]    peType	    Identifier Descriptor type          
  *  
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_GetIdentifierDescriptorType(const CAMPMAN_POSITION pPosition, 
														 CAMPMAN_IDENTIFIER_TYPE* peType);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Parse the Identifier Descriptor and populate the Identifier Descriptor structure
  *
  *  @param[in]     pPosition   Identifier Descriptor 	
  *  @param[out]    pCampaign	Structure of Identifier Descriptor          
  *  
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_ParseIdentifierDescriptor(const CAMPMAN_POSITION pPosition, 
													   CAMPMAN_IDENTIFIER_DESCRIPTOR* pIdentifier);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Parse the Playout Constraints Descriptor and populate the Playout Constraints Descriptor structure
  *
  *  @param[in]     position   Playout Constraints Descriptor 	
  *  @param[out]    pPlayoutConstraints	Structure of Playout Constraints Descriptor          
  *  
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_ParsePlayoutConstraintDescriptor(const CAMPMAN_POSITION	position, CAMPMAN_CAMPAIGN_PLAYOUT_CONSTRAINT_DESCRIPTOR* pPlayoutConstraints);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Parse the Operator signaling Descriptor
  *
  *  @param[in]     position   position of Operator signaling Descriptor 	
  *  @param[out]    pOperatorSignaling	the operator signaling bits          
  *  
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_ParseOperatorSignalingDescriptor(const CAMPMAN_POSITION position, uint16_t * pOperatorSignaling);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Parse the Promo Descriptor
  *
  *  @param[in]     position   position of Promo Descriptor 	
  *  @param[out]    pPromoId - Id of the promo.          
  *  
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_ParsePromoDescriptor(const CAMPMAN_POSITION position, uint16_t * pPromoId);

/*===========================================================================*/
/**  @brief Parse the Quota Descriptor
  *
  *  @param[in]     position   position of Quota Descriptor 	
  *  @param[out]    quotaId  - Id of the quota.          
  *  
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_ParseQuotaDescriptor(const CAMPMAN_POSITION position, uint8_t *quotaId);
/*===========================================================================*/
/**  @brief Parse the Parent Campaign Descriptor
  *
  *  @param[in]     position   position of Parent Campaign Descriptor 	
  *  @param[out]    parentCampaignId - Id of the parent campaign. 
  *  
  *  @return #ATMLIB_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS CAMPMAN_PARSER_ParseParentCampaignDescriptor(const CAMPMAN_POSITION position, uint32_t *parentCampaignId);

/*===========================================================================*/

#endif /*_CAMPMAN_PARSER_H_*/

