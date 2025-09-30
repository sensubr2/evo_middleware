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
#include <stdio.h>
#include <string.h>

/* project include files */
#include "atm_test_debug.h"
#include "atm_test_input_tpm.h"
#include "atm_test_common.h"
#include "mhc_stub.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_ADT_BUFF_SIZE					1000U
#define MAX_NUM_TARGET_PROFILES 			1000U
#define MAX_PROFILE_EXPRESSION_LENGTH		ATM_TEST_INPUT_MAX_EXPRESSION_SIZE
#define MAX_TPT_BUFF_SIZE	    			((MAX_NUM_TARGET_PROFILES)*(MAX_PROFILE_EXPRESSION_LENGTH+4)+200U)
#define MAX_NUM_QUOTAS_IDS                  255U
#define MAX_QMT_BUFF_SIZE                   sizeof(ATM_TEST_INPUT_QMT_RECORD) * MAX_NUM_QUOTAS_IDS
#define MAX_TPM_BUFF_SIZE					(MAX_ADT_BUFF_SIZE + MAX_TPT_BUFF_SIZE + MAX_QMT_BUFF_SIZE + 20U)

/* Values */

#define DPE_TEST_DESCRIPTOR_TAG_ADT				(0x01)
#define DPE_TEST_DESCRIPTOR_TAG_TPT				(0x02)
#define DPE_TEST_DESCRIPTOR_TAG_QMT				(0x03)
#define DPE_TEST_ADT_RESERVED_VAL				(0xFF)
#define DPE_TEST_HE_ATTRIBUTE_RESERVED_VAL		(0x3F) /* Group (obsolete) = 2 bits 00, reserved = 6 bits 111111*/

/* Position */

/* In both ADT, TPT and QMT. */
#define DPE_TEST_POS_DESCRIPTOR_TAG				0
#define DPE_TEST_POS_DESCRIPTOR_LENGTH			1

/*ADT*/
#define DPE_TEST_POS_ADT_VERSION				3
#define DPE_TEST_POS_RESERVED					4
#define DPE_TEST_POS_ADT_NUM_ATTRIBUTES			5
#define DPE_TEST_POS_ADT_FIRST_ATTRIBUTE		7

/*TPT*/
#define DPE_TEST_POS_TPT_VERSION				3
#define DPE_TEST_POS_TPT_NUM_TARGET_PROFILES	4
#define DPE_TEST_POS_TPT_FIRST_TARGET_PROFILE	6

#define DPE_TEST_ATTRIBUTE_DATA_TYPE_HE 		(0x00)
#define DPE_TEST_ATTRIBUTE_DATA_TYPE_CA 		(0x01)

/*QMT*/
#define DPE_TEST_POS_QMT_TAG                    0U
#define DPE_TEST_POS_QMT_TABLE_LENGTH           1U
#define DPE_TEST_POS_QMT_VERSION                3U
#define DPE_TEST_POS_QMT_NUM_QUOTAS             4U
#define DPE_TEST_POS_QMT_FIRST_TARGET_PROFILE	5U

/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static uint32_t ModuleVersion = 1;
static uint8_t  AdtVersion = 1;
static uint32_t TPMLength = 0;

static MHC_API_MODULE_DATA	TpmModuleData;
static uint8_t				TpmBuff[MAX_TPM_BUFF_SIZE];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static uint32_t CreatAdtTable(uint8_t	*buff, ATM_TEST_INPUT_ADT_RECORD *records_def, bool is_new);
static void		SetDefaultValue(ATM_TEST_INPUT_ADT_RECORD	*source,
								uint16_t					*value_size,
								uint8_t						*value);

static uint32_t CreatTptTable(uint8_t	*buff, ATM_TEST_INPUT_TPT_RECORD *records_def, bool is_new);
static void		SetTargetProfileExpression(ATM_TEST_INPUT_TPT_RECORD	*source,
										   uint8_t						*expression_length,
										   uint8_t						*expression);
static uint32_t StringToNum(char *str, uint32_t *length);

static uint32_t CreatQmtTable(uint8_t                   *buff,
                              ATM_TEST_INPUT_QMT_RECORD *records_def,
                              bool                       is_new);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		Public functions 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_INPUT_ADT_RECORD   *adt_def,
								ATM_TEST_INPUT_TPT_RECORD   *tpt_def,
								ATM_TEST_INPUT_QMT_RECORD   *qmt_def,
								ATM_TEST_INPUT_TPM_VERSIONS	*tpm_versions)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_TPM_SendTpm)
	uint32_t adt_length = 0U;
	uint32_t tpt_length = 0U;
    uint32_t qmt_length = 0U;

	/*if tpt or adt are new, then tpm is incremented*/
	if (tpm_versions->adt_is_new || tpm_versions->tpt_is_new || tpm_versions->qmt_is_new)
	{
		/* send version change notification */
		TpmModuleData.version = ModuleVersion++;
		MHC_STUB_SendModlueVersionChanged(MHC_STUB_CLIENT_ID_DPE, &TpmModuleData);
		ATM_TEST_Time_Delay(3U, 0);
	}
	else
	{
		/* Version has not changed but we want to trigger open module to process new TPM */
		MHC_STUB_SendModlueVersionChanged(MHC_STUB_CLIENT_ID_DPE, &TpmModuleData);
	}
	
	/* send application found */
	MHC_STUB_SandAppFound();
	ATM_TEST_Time_Delay(3U,0);

	/* Create TPM for sending */
    if (NULL != adt_def)
    {
        /* Add attribute definition table to TPM. */
        adt_length = CreatAdtTable(&TpmBuff[adt_length + tpt_length + qmt_length], adt_def, tpm_versions->adt_is_new);
    }

    if (NULL != tpt_def)
    {
        /* Add target profile table to TPM. */
        tpt_length = CreatTptTable(&TpmBuff[adt_length + tpt_length + qmt_length], tpt_def, tpm_versions->tpt_is_new);
    }

    if (NULL != qmt_def)
    {
        /* Add quota management table to TPM. */
        qmt_length = CreatQmtTable(&TpmBuff[adt_length + tpt_length + qmt_length], qmt_def, tpm_versions->qmt_is_new);
    }

	ATM_TEST_LOG_REPORT_4("adt_length %u, tpt_length %u, qmt_length %u, total %u", adt_length, tpt_length, qmt_length, (adt_length+tpt_length+qmt_length));

	TpmModuleData.data_length.msb = 0U;
	TpmModuleData.data_length.lsb = adt_length + tpt_length + qmt_length;
	TPMLength                     = TpmModuleData.data_length.lsb;
	TpmModuleData.data            = TpmBuff;

	ATM_TEST_LOG_REPORT_4("ModuleVersion: %d, ADT version: %d, TPT version: %d, QMT version: %d", TpmModuleData.version,
                                                                                                  TpmBuff[             DPE_TEST_POS_ADT_VERSION],
                                                                                                  TpmBuff[adt_length + DPE_TEST_POS_TPT_VERSION],
                                                                                                  TpmBuff[adt_length + tpt_length + DPE_TEST_POS_QMT_VERSION]);

	MHC_STUB_SendModuleOpened(MHC_STUB_CLIENT_ID_DPE, &TpmModuleData);
	ATM_TEST_Time_Delay(3U,0);
	
}

/*===========================================================================*/
void ATM_TEST_INPUT_TPM_SendMultiTptTpm(ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER descriptors_order,
										ATM_TEST_INPUT_ADT_RECORD *adt_def,
										ATM_TEST_INPUT_TPT_RECORD **tpt_def_arr,
										uint32_t num_tpts,
										ATM_TEST_INPUT_TPM_VERSIONS	*tpm_versions)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_TPM_SendTpm)
	uint32_t adt_length;
	uint32_t tpt_length;
	uint32_t cur_position=0;
	uint32_t i_ind = 0;
	uint32_t first_stage_num_tpts = 1;

	/*if tpt or adt are new, then tpm is incremented*/
	if (tpm_versions->adt_is_new || tpm_versions->tpt_is_new)
	{
		/* send version change notification */
		TpmModuleData.version = ModuleVersion++;
		MHC_STUB_SendModlueVersionChanged(MHC_STUB_CLIENT_ID_DPE, &TpmModuleData);
		ATM_TEST_Time_Delay(3, 0);
	}
	else
	{
		/* Version has not changed but we want to trigger open module to process new TPM */
		MHC_STUB_SendModlueVersionChanged(MHC_STUB_CLIENT_ID_DPE, &TpmModuleData);
	}
	
	/* send application found */
	MHC_STUB_SandAppFound();
	ATM_TEST_Time_Delay(3,0);

	if (descriptors_order == E_ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER_ADT_FIRST)
	{
		first_stage_num_tpts = 0;
	}
	else if (descriptors_order == E_ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER_ADT_LAST)
	{
		first_stage_num_tpts = num_tpts;
	}
	else
	/* ADT In Between TPTs */
	{
		first_stage_num_tpts = 1;
	}


	for (i_ind=0; i_ind < first_stage_num_tpts; i_ind++)
	{
		tpt_length = CreatTptTable(&TpmBuff[cur_position], tpt_def_arr[i_ind], tpm_versions->tpt_is_new);
		ATM_TEST_LOG_REPORT_2("TPT [Part %u] length %d", (i_ind+1), tpt_length);
		cur_position += tpt_length;
	}


	adt_length = CreatAdtTable(&TpmBuff[cur_position], adt_def, tpm_versions->adt_is_new);
	ATM_TEST_LOG_REPORT_1("adt_length = %d", adt_length);
	cur_position += adt_length;

	for (; i_ind < num_tpts; i_ind++)
	{
		tpt_length = CreatTptTable(&TpmBuff[cur_position], tpt_def_arr[i_ind], tpm_versions->tpt_is_new);
		ATM_TEST_LOG_REPORT_2("TPT [Part %u] length %d", (i_ind+1), tpt_length);
		cur_position += tpt_length;
	}


	TpmModuleData.data_length.msb = 0;
	TpmModuleData.data_length.lsb = cur_position;
	TPMLength = cur_position;
	TpmModuleData.data = TpmBuff;

	ATM_TEST_LOG_REPORT_3("ModuleVersion: %d, ADT version: %d, TPT version: %d", TpmModuleData.version, TpmBuff[DPE_TEST_POS_ADT_VERSION], TpmBuff[adt_length + DPE_TEST_POS_TPT_VERSION]);
	MHC_STUB_SendModuleOpened(MHC_STUB_CLIENT_ID_DPE, &TpmModuleData);
	ATM_TEST_Time_Delay(3,0);
	
}

/*===========================================================================*/
void ATM_TEST_INPUT_TPM_ReSendTpm(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_TPM_ReSendTpm)

	ATM_TEST_LOG_REPORT_0("Start");

	TpmModuleData.version = ModuleVersion;
	TpmModuleData.data = TpmBuff;
	TpmModuleData.data_length.msb = 0;
	TpmModuleData.data_length.lsb = TPMLength;
	MHC_STUB_SendModuleOpened(MHC_STUB_CLIENT_ID_DPE, &TpmModuleData);
	ATM_TEST_Time_Delay(5, 0);

	ATM_TEST_LOG_REPORT_0("End");
}
/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static uint32_t CreatAdtTable(uint8_t *buff, ATM_TEST_INPUT_ADT_RECORD *records_def, bool is_new)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CreatAdtTable)
	uint32_t descriptor_length;
	uint16_t locator_size;
	uint16_t i;
	uint32_t j=0;

	buff[DPE_TEST_POS_DESCRIPTOR_TAG] = DPE_TEST_DESCRIPTOR_TAG_ADT;
	if(is_new == true)
	{
		AdtVersion++;
	}
	buff[DPE_TEST_POS_ADT_VERSION] = AdtVersion;
	
	
	buff[DPE_TEST_POS_RESERVED] = DPE_TEST_ADT_RESERVED_VAL;
	
	i = DPE_TEST_POS_ADT_FIRST_ATTRIBUTE;
	while( (records_def[j].data_type != ATM_TEST_INPUT_DATA_TYPE_ILLEGAL) &&
		   (i < MAX_ADT_BUFF_SIZE) )
	{
		buff[i] = (uint8_t)((records_def[j].attribute_id >> 8) & 0x00ff);
		buff[i+1] =	(uint8_t)((records_def[j].attribute_id) & 0x00ff);
		i += 2;
		buff[i] = records_def[j].data_type;				/* attribute type */
		i++;
		if(records_def[j].data_source == ATM_TEST_INPUT_DATA_SOURCE_CA) /* CA attribute */
		{
			buff[i] = DPE_TEST_ATTRIBUTE_DATA_TYPE_CA; /* attribute Locator Type - ATTRIBUTE_DATA_TYPE_CA */
			i++;
			buff[i+2] = (uint8_t)((records_def[j].verifier_id>> 8) & 0x00ff);
			buff[i+3] = (uint8_t)(records_def[j].verifier_id& 0x00ff);
			locator_size = 0;
			if(records_def[j].verifier_id == ATM_TEST_INPUT_CA_REGION_BITS)
			{
				buff[i+4] = (uint8_t)((records_def[j].start_location>> 8) & 0x00ff);
				buff[i+5] = (uint8_t)(records_def[j].start_location& 0x00ff);
				buff[i+6] = (uint8_t)(records_def[j].length);
				locator_size = 3;
			}
			locator_size += 2; // add length of verifier ID attribute (2 bytes)
		}
		else /* HE attribute */
		{
			buff[i] = DPE_TEST_ATTRIBUTE_DATA_TYPE_HE; 
			i++;
			buff[i+2] = DPE_TEST_HE_ATTRIBUTE_RESERVED_VAL;
			SetDefaultValue(&records_def[j], &locator_size, &buff[i+3]);
			locator_size++;	/* add length of the group size attribute (1 byte) */
		}
		buff[i] = (uint8_t)((locator_size >> 8) & 0x00ff); /* attribute Locator Size (16bit) */
		buff[i+1] =	(uint8_t)((locator_size) & 0x00ff);
		i += 2+locator_size; //locator_size + following bytes
		j++;
	}

	descriptor_length = i - (DPE_TEST_POS_DESCRIPTOR_LENGTH + 2U);	
	buff[DPE_TEST_POS_DESCRIPTOR_LENGTH] = (uint8_t)((descriptor_length >> 8) & 0x000000ff);
	buff[DPE_TEST_POS_DESCRIPTOR_LENGTH+1] = (uint8_t)((descriptor_length) & 0x000000ff);

	buff[DPE_TEST_POS_ADT_NUM_ATTRIBUTES] = (uint8_t)((j >> 8) & 0x00ff);
	buff[DPE_TEST_POS_ADT_NUM_ATTRIBUTES+1] = (uint8_t)((j) & 0x00ff);

	if (i >= MAX_ADT_BUFF_SIZE)
	{
		ATM_TEST_LOG_ERROR_0("MAX_ADT_BUFF_SIZE exceeded");
		CU_ASSERT(false);
		i = 0;
	}

	return(i);
}

/*---------------------------------------------------------------------------*/
static void SetDefaultValue(ATM_TEST_INPUT_ADT_RECORD	*source,
							uint16_t					*value_size,
							uint8_t						*value)
{
	uint16_t	temp;

	switch (source->data_type)
	{
		case ATM_TEST_INPUT_DATA_TYPE_INT_8:
			*value = (uint8_t)source->default_number;
			*value_size = 1;
			break;

		case ATM_TEST_INPUT_DATA_TYPE_INT_16:
			temp = (unsigned short)source->default_number;
			value[0] = (uint8_t)((temp >> 8) & 0x00ff);
			value[1] = (uint8_t)(temp & 0x00ff);
			*value_size = 2;
			break;

		case ATM_TEST_INPUT_DATA_TYPE_INT_32:
			value[0] = (uint8_t)((source->default_number >> 24) & 0x000000ff);
			value[1] = (uint8_t)((source->default_number >> 16) & 0x000000ff);
			value[2] = (uint8_t)((source->default_number >> 8) & 0x000000ff);
			value[3] = (uint8_t)(source->default_number & 0x000000ff);
			*value_size = 4;
			break;

		case ATM_TEST_INPUT_DATA_TYPE_BOOL:
			*value = (uint8_t)source->default_number;
			*value_size = 1;
			break;

		default :
			*value_size = 0;
			break;
	}
}

/*---------------------------------------------------------------------------*/
static uint32_t CreatTptTable(uint8_t *buff, ATM_TEST_INPUT_TPT_RECORD *records_def, bool is_new)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CreatTptTable)
	static uint8_t	tpt_version = 1;
	uint32_t		descriptor_length;
	uint8_t			expression_length;
	unsigned short	i;
	int j=0;

	buff[DPE_TEST_POS_DESCRIPTOR_TAG] = DPE_TEST_DESCRIPTOR_TAG_TPT;
	if(is_new == true)
	{
		tpt_version++;
	}
	buff[DPE_TEST_POS_TPT_VERSION] = tpt_version;
	

	i = DPE_TEST_POS_TPT_FIRST_TARGET_PROFILE;
	while( (records_def[j].target_profile_id != ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID) &&
		   (i < MAX_TPT_BUFF_SIZE) )
	{
		buff[i] = (uint8_t)((records_def[j].target_profile_id >> 8) & 0x00ff);
		buff[i+1] =	(uint8_t)((records_def[j].target_profile_id) & 0x00ff);
		i += 2;
		buff[i] = records_def[j].bit_offset;	i++;	/* targetProfileBitOffset: Set to 0xFF to signal not in use */

		SetTargetProfileExpression(&records_def[j], &expression_length, &buff[i+1]);
		buff[i] = expression_length; 
		i = i + 1 + expression_length;
		j++;
	}

	descriptor_length = i - (DPE_TEST_POS_DESCRIPTOR_LENGTH + 2U);	
	buff[DPE_TEST_POS_DESCRIPTOR_LENGTH] = (uint8_t)((descriptor_length >> 8) & 0x000000ff);
	buff[DPE_TEST_POS_DESCRIPTOR_LENGTH+1] = (uint8_t)((descriptor_length) & 0x000000ff);

	buff[DPE_TEST_POS_TPT_NUM_TARGET_PROFILES] = (uint8_t)((j >> 8) & 0x00ff);
	buff[DPE_TEST_POS_TPT_NUM_TARGET_PROFILES+1] = (uint8_t)((j) & 0x00ff);
	if (i >= MAX_TPT_BUFF_SIZE)
	{
		ATM_TEST_LOG_ERROR_0("MAX_TPT_BUFF_SIZE exceeded");
		CU_ASSERT(false);
		i = 0;
	}

	return(i);
}

/*---------------------------------------------------------------------------*/
static void SetTargetProfileExpression(ATM_TEST_INPUT_TPT_RECORD	*source,
									   uint8_t						*expression_length,
									   uint8_t						*expression)
{
	uint32_t num;
	uint32_t num_length;
	uint32_t i=0;
	uint8_t  j=0;
	
	while ( (source->expression[i] != '\0') && (i < ATM_TEST_INPUT_MAX_EXPRESSION_SIZE) )
	{
		switch(source->expression[i]) 
		{
			case 'a': /* attribute */
				i++;
				num = StringToNum(&(source->expression[i]), &num_length);
				expression[j] = 0x01; j++;
				expression[j] = (uint8_t)((num >> 8) & 0xff); j++;
				expression[j] = (uint8_t)(num & 0xff); j++;
				i+=num_length;
				break;

			case 'b': /* bool */
				i++;
				num = StringToNum(&(source->expression[i]), &num_length);
				expression[j] = 0x05; j++;
				expression[j] = (uint8_t)(num & 0xff); j++;
				i+=num_length;
				break;

			case 'c': /* char */
				i++;
				num = StringToNum(&(source->expression[i]), &num_length);
				expression[j] = 0x04; j++;
				expression[j] = (uint8_t)(num & 0xff); j++;
				i+=num_length;
				break;

			case 's': /* short */
				i++;
				num = StringToNum(&(source->expression[i]), &num_length);
				expression[j] = 0x02; j++;
				expression[j] = (uint8_t)((num >> 8) & 0xff); j++;
				expression[j] = (uint8_t)(num & 0xff); j++;
				i+=num_length;
				break;

			case 'l': /* long */
				i++;
				num = StringToNum(&(source->expression[i]), &num_length);
				expression[j] = 0x03; j++;
				expression[j] = (uint8_t)((num >> 24) & 0xff); j++;
				expression[j] = (uint8_t)((num >> 16) & 0xff); j++;
				expression[j] = (uint8_t)((num >> 8) & 0xff); j++;
				expression[j] = (uint8_t)(num & 0xff); j++;
				i+=num_length;
				break;

			case '=':
				expression[j] = 0x00; j++;
				expression[j] = 0x01; j++;
				i++;
				break;

			case '>':
				expression[j] = 0x00; j++;
				if (source->expression[i+1] == '=')
				{	/* >= */
					expression[j] = 0x05; j++;
					i+=2;
				}
				else
				{	/* > */
					expression[j] = 0x03; j++;
					i++;
				}
				break;
			case '<':
				expression[j] = 0x00; j++;
				if (source->expression[i+1] == '=')
				{	/* <= */
					expression[j] = 0x04; j++;
					i+=2;
				}
				else
				{	/* < */
					expression[j] = 0x02; j++;
					i++;
				}
				break;

			case '!':
				expression[j] = 0x00; j++;
				if (source->expression[i+1] == '=')
				{	/* != */
					expression[j] = 0x07; j++;
					i+=2;
				}
				else
				{	/* ! */
					expression[j] = 0x06; j++;
					i++;
				}
				break;

			case '&':
				if (source->expression[i+1] == '&')
				{	/* && */
					expression[j] = 0x00; j++;
					expression[j] = 0x08; j++;
					i+=2;
				}
				else
				{	/* Treated as space */
					i++;
				}
				break;

			case '|':
				if (source->expression[i+1] == '|')
				{	/* || */
					expression[j] = 0x00; j++;
					expression[j] = 0x09; j++;
					i+=2;
				}
				else
				{	/* Treated as space */
					i++;
				}
				break;

			default:	/* space */
				i++;
				break;
		} /* switch */
	}	/* while */

	*expression_length = j;
}

/*---------------------------------------------------------------------------*/
/** @brief Convert string to number
    @param[in] str		The srting
    @param[out] length	The srting length 
    @return The number
*/
static uint32_t StringToNum(char *str, uint32_t *length)
/*---------------------------------------------------------------------------*/
{
	uint32_t num = 0U;
	uint8_t	 i = 0U;

	while ( (str[i] >= '0') && (str[i] <= '9') )
	{
		num = (num * 10) + (str[i] - '0');
		i++;
	}
	*length = (uint32_t)i;
	return (num);
}

/*---------------------------------------------------------------------------*/
static uint32_t CreatQmtTable(uint8_t *buff, ATM_TEST_INPUT_QMT_RECORD *records_def, bool is_new)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CreatQmtTable)
    static uint8_t  qmt_version     = 1U;
    uint16_t        table_length    = 0U;
    uint16_t        i               = 0U;
    uint8_t         quota_entry_cnt = 0U;

    buff[DPE_TEST_POS_DESCRIPTOR_TAG] = DPE_TEST_DESCRIPTOR_TAG_QMT;
    if(is_new == true)
    {
        qmt_version++;
        ATM_TEST_LOG_REPORT_1("New QMT version %u.", qmt_version);
    }
    else
    {
        ATM_TEST_LOG_REPORT_1("QMT version is still %u.", qmt_version);
    }

    buff[DPE_TEST_POS_QMT_VERSION] = qmt_version;

    i = DPE_TEST_POS_QMT_FIRST_TARGET_PROFILE;
    while((records_def[quota_entry_cnt].quotaId != ATM_TEST_INPUT_DATA_TYPE_ILLEGAL) && (i < MAX_QMT_BUFF_SIZE))
    {
        ATM_TEST_LOG_REPORT_2("QMT extendedQuotaFlag[%u]:%u", quota_entry_cnt,records_def[quota_entry_cnt].extendedQuotaFlag);
        
        buff[i  ] = (uint8_t)((records_def[quota_entry_cnt].extendedQuotaFlag << 7) & 0x80);   /* In this byte bit 7 is the flag, the remaining bits are reserved. */
        i += 1U;

        buff[i  ] = records_def[quota_entry_cnt].quotaId;
        i += 1U;

		buff[i  ] = (uint8_t)((records_def[quota_entry_cnt].maxAssets >> 8U) & 0x00ff);
		buff[i+1] =	(uint8_t)((records_def[quota_entry_cnt].maxAssets      ) & 0x00ff);
        i += 2U;

		buff[i  ] = (uint8_t)((records_def[quota_entry_cnt].maxCampaigns >> 8U) & 0x00ff);
		buff[i+1] =	(uint8_t)((records_def[quota_entry_cnt].maxCampaigns      ) & 0x00ff);
        i += 2U;

        quota_entry_cnt++;
    }

    ATM_TEST_LOG_REPORT_1("Number of entries added to the QMT %u.", quota_entry_cnt);

    table_length = i - (DPE_TEST_POS_DESCRIPTOR_LENGTH + 2U);  
    buff[DPE_TEST_POS_DESCRIPTOR_LENGTH    ] = (uint8_t)((table_length >> 8U) & 0x00ff);
    buff[DPE_TEST_POS_DESCRIPTOR_LENGTH + 1] = (uint8_t)((table_length      ) & 0x00ff);


    buff[DPE_TEST_POS_QMT_NUM_QUOTAS] = quota_entry_cnt;

    if (i >= MAX_QMT_BUFF_SIZE)
    {
        ATM_TEST_LOG_ERROR_0("MAX_TPT_BUFF_SIZE exceeded");
        CU_ASSERT(false);
        i = 0U;
    }

    return(i);
}


