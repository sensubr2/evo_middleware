/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

	ADT syntax defined in document "DYN-REQ-004-Profile Management" Section 5.1

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "dpe_common.h"
#include "profile_holder.h"
#include "attribute.h"
#include "memman_api.h"
#include "tpm_parser.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef __cplusplus
extern          "C" {
#endif
ATM_DEFINE_LOGGING_ID
#ifdef __cplusplus
}
#endif

#define E_DPE_TPM_PARSER_TYPE_INVALID	0U
#define E_DPE_TPM_PARSER_TYPE_NEW_TPM	1U

#define TPM_PARSER_DESCRIPTOR_TAG_ADT			(0x01U)
#define TPM_PARSER_DESCRIPTOR_TAG_TPT			(0x02U)
#define TPM_PARSER_DESCRIPTOR_TAG_QMT			(0x03U)


#define VERIFIER_ID_CA_SERVICE_ID				1U
#define	VERIFIER_ID_CA_REGION_BITS				4U

#define TPM_PARSER_POS_DESCRIPTOR_TAG			0U
#define TPM_PARSER_POS_DESCRIPTOR_LENGTH		1U

#define TPM_PARSER_POS_ADT_VERSION				3U
#define TPM_PARSER_POS_ADT_RESERVED				4U
#define TPM_PARSER_POS_ADT_NUM_ATTRIBUTES		5U
#define TPM_PARSER_POS_ADT_FIRST_ATTRIBUTE		7U

#define TPM_PARSER_POS_TPT_VERSION				3U
#define TPM_PARSER_POS_TPT_NUM_TARGET_PROFILES	4U
#define TPM_PARSER_POS_TPT_FIRST_TARGET_PROFILE	6U

#define TPM_PARSER_POS_QMT_TAG                  0U
#define TPM_PARSER_POS_QMT_TABLE_LENGTH         1U
#define TPM_PARSER_POS_QMT_VERSION              3U
#define TPM_PARSER_POS_QMT_NUM_QUOTAS           4U
#define TPM_PARSER_POS_QMT_FIRST_TARGET_PROFILE	5U


#define ATTRIBUTE_DATA_TYPE_INT_16				0x02U
#define ATTRIBUTE_DATA_TYPE_INT_32 				0x03U
#define ATTRIBUTE_DATA_TYPE_INT_8				0x04U
#define ATTRIBUTE_DATA_TYPE_BOOL 				0x05U

#define TPM_PARSER_LOCATOR_TYPE_HE				0x00U
#define TPM_PARSER_LOCATOR_TYPE_CA				0x01U
#define TPM_PARSER_LOCATOR_TYPE_STB				0x03U

#define CYCLIC_INCREMENT(num)	( ((num) + 1U) % DPE_TPM_CONTAINERS_MAX_NUM )
#define CYCLIC_SIZE(first,last)	( (DPE_TPM_CONTAINERS_MAX_NUM+(last)-(first)) % DPE_TPM_CONTAINERS_MAX_NUM )

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* singleton object definition */
TpmParser* TpmParser::m_Instance = NULL;

extern uint32_t cfgMaxQuotaTableEntries;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

static void AddCaAttributeToProfile(uint16_t			attribute_id,
									DPE_ATTRIBUTE_TYPE	attribute_type,
									uint16_t			crb_start_location,
									uint8_t				crb_length);

static void AddNumericAttributeToProfile(uint16_t			attribute_id,
										 DPE_ATTRIBUTE_TYPE	attribute_type,
										 uint32_t			default_value);

static DPE_ATTRIBUTE_TYPE ConvertAttributeType(int attribute_type);

static SYSTEM_STATUS ConvertAttributeToNum(DPE_ATTRIBUTE_TYPE attribute_type,
										   const uint8_t      *data,
										   uint16_t           size,
										   uint32_t           *number);


/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
TpmParser* TpmParser::GetInstance()
{
	ATM_DEBUG_DEFINE_FUNC(TpmParser::GetInstance)

	if (m_Instance == NULL)
	{
		ATM_LOG_HIGH_REPORT_0("Creating TpmParser Singleton Instance");
		m_Instance = new TpmParser;
	}

	return m_Instance;
}



/*===========================================================================*/
TpmParser::~TpmParser(void)
{
	ATM_DEBUG_DEFINE_FUNC(TpmParser::~TpmParser)
	SYSTEM_STATUS	status;

	ATM_LOG_HIGH_REPORT_0("start TpmParser destructor");

	if (m_isInit == true)
	{
		ATM_LOG_HIGH_REPORT_0("delete TpmParser singleton instance");
		status = MEMMAN_API_FreeStaticP(m_MemPool, m_TptInfo);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

		m_TptInfo = NULL;
		m_isInit = false;
		m_Instance = NULL;
	}

	if (NULL != qmtApiPtr)
	{
		(void)MEMMAN_API_FreeStaticP(DPE_GetMemPool(), qmtApiPtr);
		qmtApiPtr = NULL;
	}

	m_numQuotasEntries = 0U;

	ATM_EXIT_POINT
	return;
}



/*****************************************************************************/
/***********************	Public functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS TpmParser::Init(MEMMAN_API_MemoryPoolHandle* mem_pool, uint32_t max_tpt_descriptors)
{
	SYSTEM_STATUS status = DPE_STATUS_OK;

	if (m_isInit == false)
	{
		m_TptInfo = (DPE_TPM_PARSER_TABLE_INFO *)MEMMAN_API_CallocStaticP(mem_pool, (uint32_t)max_tpt_descriptors,	sizeof(DPE_TPM_PARSER_TABLE_INFO));
		if (m_TptInfo == NULL)
		{
			status = DPE_STATUS_ERROR;

		}
		else
		{
			m_MemPool = mem_pool;
			m_MaxTptDescriptors = max_tpt_descriptors;
			m_isInit = true;
		}
	}

	return status;
}

/*===========================================================================*/
void TpmParser::FreeInstance(void)
{
	ATM_DEBUG_DEFINE_FUNC(TpmParser::FreeInstance)
	if (m_Instance != NULL)
	{
		delete m_Instance;
	}
}

/*===========================================================================*/
SYSTEM_STATUS TpmParser::StoreTpm(int	length,
								  uint8_t	*data)
{
	ATM_DEBUG_DEFINE_FUNC(TpmParser::StoreTpm)
	SYSTEM_STATUS	status = DPE_STATUS_PARAM_ERROR;
	DPE_TPM_PARSER_TABLE_INFO	adt_info;
	uint32_t tpt_version = 0U;
	uint32_t adt_version = 0U;
	uint32_t size;
	uint32_t num_tpt_descriptors = 0U;


	ATM_LOG_HIGH_REPORT_1("Start, length = %d", length);
	ATM_XERR_AB(data != NULL);

	size = CYCLIC_SIZE(First, Last);
	ATM_LOG_HIGH_REPORT_3("First:%d, Last:%d, Size:%d ", First, Last, size);
	if (size >= (DPE_TPM_CONTAINERS_MAX_NUM-1U) )
	{
		ATM_LOG_WARNING_0("Adt buff is full - drop Adt container");
		status = DPE_STATUS_ERROR;
		ATM_XERR_GO_P(status, DPE_STATUS_OK);
	}

	Buff[Last].length = length;
	Buff[Last].data = data;
	Last = CYCLIC_INCREMENT(Last);


	/* for milestones only */
	status = this->ExtractTablesInfo(&adt_info, &num_tpt_descriptors);
	ATM_XERR_GO_P(status, DPE_STATUS_OK);

	adt_version=adt_info.version;
	tpt_version=m_TptInfo[0].version;

    m_NumDescriptorsParsed = 0;

	ATM_LOG_MIL_DYNAMIC_PROFILE_MODULE_RECEIVED(adt_version,tpt_version);

	ATM_EXIT_POINT

	if (status != DPE_STATUS_OK)
	{
		First = CYCLIC_INCREMENT(First);
		ATM_LOG_WARNING_0("Store TPM failed, Closing Carousel Module");
	}

	return(status);
}

/*===========================================================================*/


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

TpmParser::TpmParser() : m_MaxTptDescriptors(0), m_MemPool(NULL)
{
    uint32_t i;

	for (i=0U; i<DPE_TPM_CONTAINERS_MAX_NUM; i++)
	{
	   Buff[i].data = NULL;
	   Buff[i].length = 0U;
	}

    m_TptInfo                 = NULL;
    m_isInit                  = false;
    First                     = 0U;
    Last                      = 0U;
    qmtApiPtr                 = NULL;
    m_numQuotasEntries        = 0U;
    m_qmtVersion              = 0U;
    m_qmtVersionUninitialised = true;
    m_QmtInfo.data            = NULL;
    m_QmtInfo.length          = 0U;
    m_QmtInfo.version         = 0U;
    m_NumDescriptorsParsed    = 0U;

}

SYSTEM_STATUS TpmParser::NewTPMParseADT(bool use_he_attributes, bool * is_new_adt)
{
	ATM_DEBUG_DEFINE_FUNC(TpmParser::NewTPMParseADT)
	SYSTEM_STATUS				status;
	DPE_TPM_PARSER_TABLE_INFO	adt_info;
	uint32_t					num_tpt_descriptors = 0U;
	ProfileHolder				*profile_holder;
	uint32_t			        version;


	/*we might need to recalc the ADT, even though the version is the same,
	   in the case where we calculated without taking in account HE attributes,
	   and now we do need to take them in account, and vica-versa*/
	static bool used_he_attributes;		/*for previous ADT table*/
	static uint8_t version_block;

	/* for milestones only */
	uint32_t adt_num_attribs = 0U;
	uint32_t adt_version     = 0U;

	*is_new_adt = false;

	ATM_LOG_LOW_REPORT_0("Start");
	status = this->ExtractTablesInfo(&adt_info, &num_tpt_descriptors);
	ATM_XERR_GO_P(status, DPE_STATUS_OK);

	adt_version=adt_info.version;

	profile_holder = ProfileHolder::GetInstance();

	version = profile_holder->GetTableVersion(E_DPE_PROFILE_HOLDER_TABLE_TYPE_ADT);

	/*first time or after disable->enable,  set version block*/
	if (version == DPE_TABLE_ILLEGAL_VERSION)
	{
		version_block = adt_info.version;
		used_he_attributes = use_he_attributes;
	}

	/* Parse ADT only if the version has changed  or if we have the same version, but it was processed previously with/out he attributes*/
	if ((version != adt_info.version) ||
		((adt_info.version == version_block) && (used_he_attributes != use_he_attributes)))
	{
		ATM_LOG_LOW_REPORT_2("New ADT version, old:[%d], new:[%d]",version, adt_info.version);

		status = this->ParseNewAdt(adt_info.data, adt_info.length, &adt_num_attribs, use_he_attributes);
		ATM_XERR_GO_P(status, DPE_STATUS_OK);

		profile_holder->SetTableVersion(E_DPE_PROFILE_HOLDER_TABLE_TYPE_ADT, adt_info.version);

		*is_new_adt = true;
	}
	/*set for next time...*/
	version_block = adt_info.version;

	/*always save previous - whether we use he or not*/
	used_he_attributes = use_he_attributes;
	ATM_LOG_MIL_DYNAMIC_PROFILE_ADT_PROCESSED(adt_num_attribs, adt_version);

	ATM_EXIT_POINT

	return status;

}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS TpmParser::NewTPMParseTPT(bool *is_complete)
{
    ATM_DEBUG_DEFINE_FUNC(TpmParser::NewTPMParseTPT)
    SYSTEM_STATUS               status;
    DPE_TPM_PARSER_TABLE_INFO   adt_info;
    ProfileHolder               *profile_holder;
    uint8_t                     version;
    uint32_t                    tpt_num = 0U;
    uint32_t                    num_tpt_descriptors = 0U;

    ATM_LOG_LOW_REPORT_0("Start");
    *is_complete = false;

    status = this->ExtractTablesInfo(&adt_info, &num_tpt_descriptors);
    ATM_XERR_GO_P(status, DPE_STATUS_OK);

    profile_holder = ProfileHolder::GetInstance();

    /*TPT should always be parsed, even if versions haven't changed. checking is for debug only*/
    version = profile_holder->GetTableVersion(E_DPE_PROFILE_HOLDER_TABLE_TYPE_TPT);
    if (version != m_TptInfo[0].version)
    {
        ATM_LOG_LOW_REPORT_2("New TPT version. Old:[%d], New:[%d]", version, m_TptInfo[0].version);
    }
    else
    {
        ATM_LOG_LOW_REPORT_1("No change in TPT version:[%d]", version);
    }

    /* Parse the TPT descriptors one at a time. m_NumDescriptorsParsed is used to keep track of progress and
       it will continue from where it left off when the function is called again. */
    ATM_LOG_LOW_REPORT_2("Num Of TPT Descriptors: %u, already parsed: %u", num_tpt_descriptors, m_NumDescriptorsParsed);
    if (m_NumDescriptorsParsed < num_tpt_descriptors)
    {
        ATM_LOG_LOW_REPORT_1("Now Parsing TPT No' %u", (m_NumDescriptorsParsed+1U));
        status = this->ParseNewTpt(m_TptInfo[m_NumDescriptorsParsed].data, m_TptInfo[m_NumDescriptorsParsed].length, &tpt_num);
        ATM_XERR_GO_P(status, DPE_STATUS_OK);
        m_NumDescriptorsParsed++;
    }

    /* if parsed all descriptors - completed  */
    if (m_NumDescriptorsParsed >= num_tpt_descriptors)
    {
        *is_complete = true;
        profile_holder->SetTableVersion(E_DPE_PROFILE_HOLDER_TABLE_TYPE_TPT, m_TptInfo[0].version);
    }

    ATM_EXIT_POINT

    ATM_LOG_LOW_REPORT_2("TPT descriptors parsed=%d, is_complete=%d", m_NumDescriptorsParsed, *is_complete);

    ATM_LOG_MIL_DYNAMIC_PROFILE_TPT_PROCESSED(tpt_num, m_TptInfo[0].version);

    return status;
}

/*---------------------------------------------------------------------------*/
void TpmParser::NewTPMParseQmt(bool *is_qmt_new)
{
    ATM_DEBUG_DEFINE_FUNC(TpmParser::NewTPMParseQmt)
    SYSTEM_STATUS               status;
    DPE_TPM_PARSER_TABLE_INFO   dummy1;      /* This is not needed in this method, ADT was first table and did not cater for TPM expansion. */
    uint32_t                    dummy2 = 0U; /* This is not needed in this method, ADT was first table and did not cater for TPM expansion. */

    m_QmtInfo.data = NULL;

    ATM_LOG_LOW_REPORT_0("QMT: Start");

    status = this->ExtractTablesInfo(&dummy1, &dummy2);
    ATM_XERR_GO_P(status, DPE_STATUS_OK);

    if (NULL != m_QmtInfo.data)
    {
        if ((m_qmtVersion != m_QmtInfo.version) || (true == m_qmtVersionUninitialised))
        {
            ATM_LOG_LOW_REPORT_2("QMT: New version %u, current version %u", m_QmtInfo.version, m_qmtVersion);

            m_qmtVersionUninitialised = false;
            *is_qmt_new               = true;
            m_qmtVersion              = m_QmtInfo.version;

            status = this->ParseNewQmt(m_QmtInfo.data, m_QmtInfo.length);
            ATM_XERR_GO_P(status, DPE_STATUS_OK);
        }
    }
    else
    {
        ATM_LOG_WARNING_0("QMT: No Quota Management Table found in TPM.");
    }

    ATM_EXIT_POINT

    First = CYCLIC_INCREMENT(First);  /* When new tables are added to the TPM move this to the last table to be processed. */
}


/*---------------------------------------------------------------------------*/
SYSTEM_STATUS TpmParser::ExtractTablesInfo(DPE_TPM_PARSER_TABLE_INFO *adt_info,
										   uint32_t *tpt_descriptors_num)
{
	ATM_DEBUG_DEFINE_FUNC(TpmParser::ExtractTablesInfo)
	SYSTEM_STATUS	status = DPE_STATUS_OK;
	uint8_t			descriptor_tag;
	uint16_t		descriptor_length;
	uint8_t			*data;
	int				container_size;
	int				size;
	uint32_t		cur_tpt_num = 0;
    uint16_t        num_attributes      = 0U;
    uint16_t        num_target_profiles = 0U;


	size = CYCLIC_SIZE(First, Last);
	ATM_LOG_HIGH_REPORT_3("First:%d, Last:%d, Size:%d ", First, Last, size);
	data		   = Buff[First].data;
	container_size = Buff[First].length;
	ATM_ASSERT(container_size > 0);

	adt_info->data = NULL;
	size = 0;

	*tpt_descriptors_num = 0;

	while (container_size > size)
	{
		descriptor_tag = data[TPM_PARSER_POS_DESCRIPTOR_TAG];
		descriptor_length = ((data[TPM_PARSER_POS_DESCRIPTOR_LENGTH] & 0xffU) << 8) +
							(data[TPM_PARSER_POS_DESCRIPTOR_LENGTH+1] & 0xffU) +
							TPM_PARSER_POS_DESCRIPTOR_LENGTH + 2U;
		size += descriptor_length;

		ATM_XERR_CHECK_RAISE(container_size >= size, status, DPE_STATUS_ERROR);
		switch (descriptor_tag)
		{
			case TPM_PARSER_DESCRIPTOR_TAG_ADT:
				ATM_LOG_HIGH_REPORT_0("TPM_PARSER_DESCRIPTOR_TAG_ADT");
                if (ATMLIB_GetEmptyMetadataCheckState())
                {
                    num_attributes = ((data[TPM_PARSER_POS_ADT_NUM_ATTRIBUTES    ] & 0xffU) << 8) +
                                      (data[TPM_PARSER_POS_ADT_NUM_ATTRIBUTES + 1] & 0xffU);

                    if (0U == num_attributes)
                    {
                        status = DPE_STATUS_ERROR;
                        ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "No ADTs present.", status);
                    }
                }

				adt_info->data = data;
				adt_info->length = descriptor_length;
				adt_info->version = (data[TPM_PARSER_POS_ADT_VERSION]);

				break;

			case TPM_PARSER_DESCRIPTOR_TAG_TPT:
                if (ATMLIB_GetEmptyMetadataCheckState())
                {
                    num_target_profiles = ((data[TPM_PARSER_POS_TPT_NUM_TARGET_PROFILES    ] & 0xffU) << 8) +
                                           (data[TPM_PARSER_POS_TPT_NUM_TARGET_PROFILES + 1] & 0xffU);

                    if (0U == num_target_profiles)
                    {
                        status = DPE_STATUS_ERROR;
                        ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "No TPTs present.", status);
                    }
                }

				if ( (*tpt_descriptors_num) == m_MaxTptDescriptors)
				{
					ATM_LOG_ERROR_0("Exceeded Max TPT Descriptors Num");
					break;
				}
				cur_tpt_num = (*tpt_descriptors_num);
				m_TptInfo[cur_tpt_num].data = data;
				m_TptInfo[cur_tpt_num].length = descriptor_length;
				m_TptInfo[cur_tpt_num].version = (data[TPM_PARSER_POS_TPT_VERSION]);

				/* Make sure that all TPT Parts are of the same version */
				if (cur_tpt_num > 0)
				{
					ATM_XERR_CHECK_RAISE((m_TptInfo[cur_tpt_num].version == m_TptInfo[cur_tpt_num-1].version), status, DPE_STATUS_ERROR);
				}

				(*tpt_descriptors_num)++;

				break;

			case TPM_PARSER_DESCRIPTOR_TAG_QMT:
				if (0U == data[TPM_PARSER_POS_QMT_NUM_QUOTAS])
                {
                	ATM_LOG_WARNING_0("No QMTs present.");
                }
				else
				{
					m_QmtInfo.data    = data;
					m_QmtInfo.length  = descriptor_length;
					m_QmtInfo.version = (data[TPM_PARSER_POS_ADT_VERSION]);
				}
				break;

			default:
				ATM_LOG_WARNING_1("Unknown descriptor_tag : 0x%x", descriptor_tag);
				break;
		}
		data = data + descriptor_length;	/* move to next descriptor */
	}

	ATM_XERR_CHECK_RAISE((adt_info->data != NULL) && (m_TptInfo->data != NULL), status, DPE_STATUS_ERROR);

	ATM_EXIT_POINT

	return(status);
}

/*---------------------------------------------------------------------------*/
 SYSTEM_STATUS TpmParser::ParseNewAdt(const uint8_t *data, int length, uint32_t *adt_num_attribs, bool use_he_attributes)
{
	ATM_DEBUG_DEFINE_FUNC(TpmParser::ParseNewAdt)
	SYSTEM_STATUS	status = DPE_STATUS_OK;
	int				i;
	int				pos;
	uint16_t		num_attributes;
	uint8_t			attribute_type;
	uint8_t			locator_type;
	uint16_t		locator_size;
	uint16_t		attribute_id;

	num_attributes = (uint16_t)((uint16_t)data[TPM_PARSER_POS_ADT_NUM_ATTRIBUTES] << 8) +
					                      data[TPM_PARSER_POS_ADT_NUM_ATTRIBUTES+1];
	*adt_num_attribs=num_attributes;

	ATM_LOG_LOW_REPORT_1("Start, num_attributes:%d", num_attributes);
	pos = TPM_PARSER_POS_ADT_FIRST_ATTRIBUTE;
	for (i=0; i < num_attributes; i++)
	{
		attribute_id = (uint16_t)((uint16_t)data[pos] << 8) + data[pos+1];	pos+= 2;
		attribute_type = data[pos];						pos++;
		locator_type = data[pos];						pos++;
		locator_size = (uint16_t)((uint16_t)data[pos] << 8) + data[pos+1];	pos+= 2;

		/* if we do not want to take in account HE attributes, do not add attribute*/
		if (!((use_he_attributes == false) && (locator_type == TPM_PARSER_LOCATOR_TYPE_HE)))
		{
			ATM_LOG_LOW_REPORT_2("Going to add attribute_id:[%d], type:[%d]", attribute_id, locator_type);

			status = AddAttribute(locator_type,
								  locator_size,
							      attribute_id,
							      attribute_type,
							      &data[pos]);
		}

		pos += locator_size;
		ATM_XERR_GO_P(status, DPE_STATUS_OK);
		ATM_XERR_CHECK_RAISE(length >= pos, status, DPE_STATUS_ERROR);
	}

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS TpmParser::ParseNewTpt(uint8_t *data, int length, uint32_t *tpt_num)
{
	ATM_DEBUG_DEFINE_FUNC(TpmParser::ParseNewTpt)
	SYSTEM_STATUS	status = DPE_STATUS_OK;
	int				pos;
	uint16_t		num_target_profiles;
	uint16_t		target_profile_id;
	uint8_t			bit_offset;
	uint8_t			expression_length;
	uint8_t			*expression;
	int				i;

	num_target_profiles = ((data[TPM_PARSER_POS_TPT_NUM_TARGET_PROFILES] & 0xffU) << 8) +
							(data[TPM_PARSER_POS_TPT_NUM_TARGET_PROFILES+1] & 0xffU);

	*tpt_num=num_target_profiles;

	ATM_LOG_LOW_REPORT_1("Start, num_target_profiles:%d", num_target_profiles);

	pos = TPM_PARSER_POS_TPT_FIRST_TARGET_PROFILE;
	for (i=0; i < num_target_profiles && (status == DPE_STATUS_OK); i++)
	{
		target_profile_id = (uint16_t)((uint16_t)data[pos] << 8) + data[pos+1];	pos+= 2;
		bit_offset = data[pos];	pos++;
		expression_length = data[pos];						pos++;
		expression = (uint8_t*)&data[pos];

		status = AddNewTargetProfile(target_profile_id, bit_offset, expression_length, expression);
		pos += expression_length;

		/*if table is full, this is ok. Use max_size TPs, and reject the rest*/
		ATM_XERR_GO(((status == DPE_STATUS_OK) || (status == DPE_STATUS_TABLE_FULL)));
		ATM_XERR_CHECK_RAISE(length >= pos, status, DPE_STATUS_ERROR);
	}

	if(status == DPE_STATUS_TABLE_FULL)
	{
		ATM_LOG_WARNING_0("Num TPs in TPT exceeded max, OK");
		status = DPE_STATUS_OK;
	}

	ATM_EXIT_POINT
	return(status);
}
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS TpmParser::ParseNewQmt(const uint8_t *data, int length)
{
    ATM_DEBUG_DEFINE_FUNC(TpmParser::ParseNewQmt)
    SYSTEM_STATUS status = DPE_STATUS_OK;
    uint16_t      pos;
    uint8_t       numberOfQuotas;
    uint16_t      i;

    numberOfQuotas = data[TPM_PARSER_POS_QMT_NUM_QUOTAS];

    ATM_LOG_LOW_REPORT_1("QMT: Start, Number of Quota Table entries %u.", numberOfQuotas);

    if (numberOfQuotas > cfgMaxQuotaTableEntries)
    {
        ATM_LOG_WARNING_2("QMT: Configuration only allows for %u quota ids to be processed, table contains %u.", cfgMaxQuotaTableEntries, numberOfQuotas);
        numberOfQuotas = (uint32_t)cfgMaxQuotaTableEntries;
    }

    m_numQuotasEntries = numberOfQuotas;

	if (0U < m_numQuotasEntries)
	{
		if (NULL != qmtApiPtr)
		{
			(void)MEMMAN_API_FreeStaticP(DPE_GetMemPool(), qmtApiPtr);
			qmtApiPtr = NULL;
		}

	    qmtApiPtr = (QUOTA_MANAGEMENT_TABLE*)MEMMAN_API_AllocStaticP(DPE_GetMemPool(), sizeof(QUOTA_MANAGEMENT_TABLE) * numberOfQuotas);
	    ATM_XERR_CHECK_RAISE((NULL != qmtApiPtr), status, DPE_STATUS_ERROR);

	    pos = TPM_PARSER_POS_QMT_FIRST_TARGET_PROFILE;

	    for (i=0; i < numberOfQuotas; i++)
	    {
	        qmtApiPtr[i].extendedQuotaFlag = (((uint8_t)((uint8_t)data[pos]>>7))?true:false);  /* bslbf 1 (bit string, left bit first) */
	        pos += 1U;

	        qmtApiPtr[i].quotaId           = data[pos];
	        pos += 1U;

	        qmtApiPtr[i].maxAssets         = (uint16_t)((uint16_t)(((uint16_t)data[pos]) << 8U) + (uint16_t)data[pos + 1U]);
	        pos += 2U;

	        qmtApiPtr[i].maxCampaigns      = (uint16_t)((uint16_t)(((uint16_t)data[pos]) << 8U) + (uint16_t)data[pos + 1U]);
	        pos += 2U;

	        qmtApiPtr[i].campaignCnt       = 0U;
	        qmtApiPtr[i].assetCnt          = 0U;
	    }
	}
	else
	{
		ATM_LOG_WARNING_0("Number of quota management table entries is 0.");

		if (NULL != qmtApiPtr)
		{
			(void)MEMMAN_API_FreeStaticP(DPE_GetMemPool(), qmtApiPtr);
			qmtApiPtr = NULL;
		}
	}

    ATM_EXIT_POINT
    return(status);
}

/*---------------------------------------------------------------------------*/
QUOTA_MANAGEMENT_TABLE *TpmParser::GetQmtPointer(void)
{
	return qmtApiPtr;
}

/*---------------------------------------------------------------------------*/
uint8_t TpmParser::GetNumQuotasEntries(void)
{
	return m_numQuotasEntries;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS TpmParser::AddAttribute(uint8_t       locator_type,
									  uint16_t      locator_size,
									  uint16_t      attribute_id,
									  uint8_t       attribute_type,
									  const uint8_t *data)
{
	ATM_DEBUG_DEFINE_FUNC(TpmParser::AddAttribute)
	DPE_ATTRIBUTE_TYPE	dpe_attribute_type;
	SYSTEM_STATUS		status;

	dpe_attribute_type = ConvertAttributeType(attribute_type);
	ATM_XERR_CHECK_RAISE(dpe_attribute_type != E_DPE_ATTRIBUTE_TYPE_ILLEGAL, status, DPE_STATUS_ERROR);

	switch (locator_type)
	{
		case TPM_PARSER_LOCATOR_TYPE_HE:
			status = AddAttributeHE(locator_size, attribute_id, dpe_attribute_type, data);
			break;

		case TPM_PARSER_LOCATOR_TYPE_CA:
			status = AddAttributeCA(locator_size, attribute_id, dpe_attribute_type, data);
			break;

		default :
			status = DPE_STATUS_ERROR;
			break;
	}

	ATM_EXIT_POINT
	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
	return(status);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS TpmParser::AddAttributeHE(uint16_t           locator_size,
										uint16_t           attribute_id,
										DPE_ATTRIBUTE_TYPE attribute_type,
										const uint8_t      *data)
{
	ATM_DEBUG_DEFINE_FUNC(TpmParser::AddAttributeHE)
	SYSTEM_STATUS		status = DPE_STATUS_ERROR;
	uint32_t			num;

	/* Get the attribute size from the locator size - subtract the attributeGroup size (8bit) */
	locator_size--;
	ATM_XERR_GO(locator_size <= NumericAttribute::GetMaxLength());

	data++;

	status = ConvertAttributeToNum(attribute_type, data, locator_size, &num);
	ATM_XERR_GO_P(status, DPE_STATUS_OK);

	AddNumericAttributeToProfile(attribute_id, attribute_type, num);
	status = DPE_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS TpmParser::AddAttributeCA(uint16_t           locator_size,
										uint16_t           attribute_id,
										DPE_ATTRIBUTE_TYPE attribute_type,
										const uint8_t      *data)
{
	ATM_DEBUG_DEFINE_FUNC(TpmParser::AddAttributeCA)
	SYSTEM_STATUS	status = DPE_STATUS_ERROR;
	uint8_t			pos;
	uint16_t		verifier_id;
	uint16_t		ca_region_bits_start_location = 0;
	uint8_t			ca_region_bits_length = 0;

	verifier_id = (uint16_t)((uint16_t)data[0] << 8) + data[1];
	pos = 2;

	switch (verifier_id)
	{
		case VERIFIER_ID_CA_SERVICE_ID:
			attribute_type = E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID;
			ATM_XERR_GO_P(locator_size, 2);
			break;

		case VERIFIER_ID_CA_REGION_BITS:
			ATM_XERR_GO_P(locator_size, 5);
			ca_region_bits_start_location = (uint16_t)((uint16_t)data[pos] << 8) + data[pos+1];	pos+= 2;
			ca_region_bits_length = data[pos];
			/* Restriction - Bits cannot go across block boundary (block size 32 byte)*/
			ATM_XERR_GO_P((ca_region_bits_start_location / 256U),
						  ((ca_region_bits_start_location+ca_region_bits_length-1u) / 256U));
			break;

		default :
			ATM_LOG_ERROR_1("Unknown verifier_id: 0x%x", verifier_id);
			ATM_XERR_GO_ZERO("Unknown verifier_id");
			break;
	}

	AddCaAttributeToProfile(attribute_id, attribute_type, ca_region_bits_start_location, ca_region_bits_length);
	status = DPE_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS TpmParser::AddNewTargetProfile(uint16_t	target_profile_id,
											 uint8_t	bit_offset,
											 uint8_t	length,
											 uint8_t	*expression)
{
	ProfileHolder	*profile_holder;
	SYSTEM_STATUS	status;

	profile_holder = ProfileHolder::GetInstance();

	status = profile_holder->AddRecord(target_profile_id, bit_offset, length ,expression);

	return(status);
}

/*---------------------------------------------------------------------------*/
static void AddNumericAttributeToProfile(uint16_t			attribute_id,
										 DPE_ATTRIBUTE_TYPE	attribute_type,
										 uint32_t			default_value)
{
	ATM_DEBUG_DEFINE_FUNC(AddNumericAttributeToProfile)
	ProfileHolder		*profile_holder;
	SYSTEM_STATUS       status;
	NumericAttribute	record(attribute_id, attribute_type, default_value);

	profile_holder = ProfileHolder::GetInstance();
	status = profile_holder->AddRecord(&record);
	if(SYSTEM_STATUS_IS_OK(status))
	{
	   ATM_LOG_LOW_REPORT_2("after record id:[%d] added, def_val:[%d]", attribute_id, default_value);
	}
	else
	{
	   ATM_LOG_ERROR_1("AddRecord failed, status is 0x%x", status);
	}
}

/*---------------------------------------------------------------------------*/
static void AddCaAttributeToProfile(uint16_t			attribute_id,
									DPE_ATTRIBUTE_TYPE	attribute_type,
									uint16_t			crb_start_location,
									uint8_t				crb_length)
{
	ATM_DEBUG_DEFINE_FUNC(AddCaAttributeToProfile)
	ProfileHolder	*profile_holder;
	SYSTEM_STATUS   status;
	CaAttribute		record(attribute_id, attribute_type, crb_start_location, crb_length);


	profile_holder = ProfileHolder::GetInstance();
	status = profile_holder->AddRecord(&record);
	if(SYSTEM_STATUS_IS_OK(status))
	{
	    ATM_LOG_LOW_REPORT_1("after record id:[%d] added", attribute_id);
	}
	else
	{
	    ATM_LOG_ERROR_1("AddRecord failed, status is 0x%x", status);
	}
}

/*---------------------------------------------------------------------------*/
static DPE_ATTRIBUTE_TYPE ConvertAttributeType(int attribute_type)
{
	DPE_ATTRIBUTE_TYPE type;

	switch (attribute_type)
	{
		case ATTRIBUTE_DATA_TYPE_INT_16:
			type = E_DPE_ATTRIBUTE_TYPE_USHORT;
			break;

		case ATTRIBUTE_DATA_TYPE_INT_32:
			type = E_DPE_ATTRIBUTE_TYPE_ULONG;
			break;

		case ATTRIBUTE_DATA_TYPE_INT_8:
			type = E_DPE_ATTRIBUTE_TYPE_UCHAR;
			break;

		case ATTRIBUTE_DATA_TYPE_BOOL:
			type = E_DPE_ATTRIBUTE_TYPE_BOOL;
			break;

		default :
			type = E_DPE_ATTRIBUTE_TYPE_ILLEGAL;
			break;
	}

	return(type);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ConvertAttributeToNum(DPE_ATTRIBUTE_TYPE attribute_type,
										   const uint8_t      *data,
										   uint16_t           size,
										   uint32_t           *number)
{
	ATM_DEBUG_DEFINE_FUNC(ConvertAttributeToNum)
	SYSTEM_STATUS	status = DPE_STATUS_ERROR;
	uint32_t		num;

	switch (attribute_type)
	{
		case E_DPE_ATTRIBUTE_TYPE_USHORT:
			ATM_XERR_AB_P(size, 2);
			num = (uint32_t)(data[0]);
			num = (num << 8) + ((uint32_t)(data[1]));
			break;

		case E_DPE_ATTRIBUTE_TYPE_ULONG:
			ATM_XERR_AB_P(size, 4);
			num = (uint32_t)(data[0]);
			num = (num << 8) + ((uint32_t)(data[1]));
			num = (num << 8) + ((uint32_t)(data[2]));
			num = (num << 8) + ((uint32_t)(data[3]));
			break;

		case E_DPE_ATTRIBUTE_TYPE_UCHAR:
			ATM_XERR_AB_P(size, 1);
			num = (uint32_t)(data[0]);
			break;

		case E_DPE_ATTRIBUTE_TYPE_BOOL:
			ATM_XERR_AB_P(size, 1);
			num = (uint32_t)(data[0]);
			break;

		default :
			ATM_LOG_ERROR_0("Unknown attribute type");
			ATM_XERR_AB(0);
			break;
	}

	status = DPE_STATUS_OK;
	*number = num;

	ATM_EXIT_POINT
	return(status);
}

