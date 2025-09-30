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

#ifndef TPM_PARSER_H
#define TPM_PARSER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "dpe_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DPE_TPM_CONTAINERS_MAX_NUM		(3U)

typedef enum _DPE_TPM_PARSER_NOTIFY_MSG
{
    E_DPE_TPM_PARSER_NOTIFY_MSG_ILLEGAL = 0,
    E_DPE_TPM_PARSER_NOTIFY_MSG_COMPLETE,
	E_DPE_TPM_PARSER_NOTIFY_MSG_LAST
} DPE_TPM_PARSER_NOTIFY_MSG;


typedef struct DPE_TPM_CONTAINER_
{
	int		length;
	uint8_t	*data;
}DPE_TPM_CONTAINER;

typedef struct DPE_TPM_PARSER_TABLE_INFO_
{
	uint8_t		*data;
	uint16_t	length;
	uint8_t		version;
}DPE_TPM_PARSER_TABLE_INFO;

/*****************************************************************************\
  \Class
\*****************************************************************************/

class TpmParser
{
public:

	static TpmParser* GetInstance();
	static void FreeInstance(void);
	SYSTEM_STATUS Init(MEMMAN_API_MemoryPoolHandle* mem_pool, uint32_t max_tpt_descriptors);

	SYSTEM_STATUS StoreTpm(int length,
						   uint8_t *data);

	/** @brief Parses the ADT table.
	  * @param[in] use_he_attributes	whether to use the HE attributes in the ADT (true if PAM is available)
	  * @param[out] is_new_adt	         whether the adt is a newer version
	  * @retval none */
	SYSTEM_STATUS NewTPMParseADT(bool use_he_attributes, bool * is_new_adt);

	/** @brief Parses the TPT.
      * @param[out] is_complete     parsing is complete.
	  * @retval none */
    SYSTEM_STATUS NewTPMParseTPT(bool *is_complete);

    /** @brief Parses the QMT.
    *   @retval none
    */
    void NewTPMParseQmt(bool *is_qmt_new);

    /** @brief Gets a pointer to the QMT.
    *   @retval QMT table pointer.
    */
    QUOTA_MANAGEMENT_TABLE *GetQmtPointer(void);

    /** @brief Gets the number of entries in the QMT.
    *   @retval none
    */
    uint8_t                 GetNumQuotasEntries(void);

private:
	static TpmParser  *m_Instance;     /* singleton instance object */
	DPE_TPM_CONTAINER Buff[DPE_TPM_CONTAINERS_MAX_NUM];
	uint32_t		  First;
	uint32_t		  Last;
	bool			  m_isInit;
	uint32_t		  m_MaxTptDescriptors;
	MEMMAN_API_MemoryPoolHandle* m_MemPool;
	DPE_TPM_PARSER_TABLE_INFO	*m_TptInfo;
    uint32_t          m_NumDescriptorsParsed;

    /* Quota Management. */
    DPE_TPM_PARSER_TABLE_INFO	m_QmtInfo;
    QUOTA_MANAGEMENT_TABLE      *qmtApiPtr;
    uint8_t                     m_numQuotasEntries;
    uint8_t                     m_qmtVersion;
    bool                        m_qmtVersionUninitialised;

	TpmParser();	/* TPM Parser is a singleton */

	~TpmParser();

	SYSTEM_STATUS ExtractTablesInfo(DPE_TPM_PARSER_TABLE_INFO *adt_info, uint32_t *tpt_descriptors_num);

	SYSTEM_STATUS ParseNewAdt(const uint8_t *data, int length, uint32_t *adt_num_attribs, bool use_he_attributes);
	SYSTEM_STATUS ParseNewTpt(uint8_t *data, int length, uint32_t *tpt_num);
    SYSTEM_STATUS ParseNewQmt(const uint8_t *data, int length);

	SYSTEM_STATUS AddAttribute(uint8_t	     locator_type,
							   uint16_t	     locator_size,
							   uint16_t	     attribute_id,
							   uint8_t	     attribute_type,
							   const uint8_t *data);

	SYSTEM_STATUS AddAttributeHE(uint16_t			locator_size,
								 uint16_t			attribute_id,
								 DPE_ATTRIBUTE_TYPE	attribute_type,
								 const uint8_t      *data);

	SYSTEM_STATUS AddAttributeCA(uint16_t			locator_size,
							     uint16_t			attribute_id,
								 DPE_ATTRIBUTE_TYPE	attribute_type,
								 const uint8_t      *data);

	SYSTEM_STATUS AddNewTargetProfile(uint16_t	target_profile_id,
									  uint8_t	bit_offset,
									  uint8_t	length,
									  uint8_t	*expression);

	SYSTEM_STATUS CheckNewVersion(bool *is_new_adt, bool *is_new_tpt);
};

#endif /* TPM_PARSER_H */

