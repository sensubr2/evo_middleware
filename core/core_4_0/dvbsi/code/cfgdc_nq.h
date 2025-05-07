/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  Provision Manager
*  File Name           :  cnfdpars.h
*  Author              :  Alex J
*  Originated          :  30/5/08
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifdef ENABLE_CONFIG_DOC_SUPPORT

#define CONFIG_DOC_INVALID_TAG          (0xFF)
#define CONFIG_DOC_SERVER_TAG           (196)
#define CONFIG_DOC_CA_EMM_TAG           (197)
#define CONFIG_DOC_CA_SI_TAG            (198)
#define CONFIG_DOC_SW_DLD_TAG           (234)
#define CONFIG_DOC_OP_ID_TAG            (2)
#define CONFIG_DOC_SI_REGION_ID_TAG     (4)
#define CONFIG_DOC_RESOURCE_PKG         (9)
#define CONFIG_DOC_VERSION_TAG          (1)
#define CONFIG_DOC_TAG_FIELD_SIZE       (1) /*SIZE IN BYTES*/
#define CONFIG_DOC_LENGTH_FIELD_SIZE    (1) /*SIZE IN BYTES*/
#define CONFIG_DOC_INVALID_INDEX        (0xFFFFFFFF)
#define TLV_TAG_FIELD_INDEX             (0)
#define TLV_VALUE_FIELD_INDEX           (2)
#define TLV_LENGTH_FIELD_INDEX          (1)
#define TLV_SERVER_TIMEOUT_INDEX        (3)
#define TLV_SERVER_RETRIES_INDEX        (4)
#define TLV_SERVER_ADDRESS_INDEX        (5)
#define TLV_EMM_GROUP_ADDR_INDEX        (5)
#define TLV_EMM_GROUP_PORT_INDEX        (9)
#define TLV_EMM_CASID_INDEX             (2)
#define TLV_SI_GROUP_ADDR_INDEX         (2)
#define TLV_SI_GROUP_PORT_INDEX         (6)
#define TLV_SI_STREAM_TPID_INDEX        (8)
#define TLV_SI_STREAM_TID_INDEX         (10)
#define TLV_SW_DLD_MANUFACTURERID_INDEX (9)
#define TLV_SW_DLD_MODEL_LENGTH_INDEX   (10)
#define TLV_SW_DLD_FIRST_MODEL_ID_INDEX (11)
#define TLV_SW_DLD_TIMEOUT_INDEX        (2)
#define TLV_SW_DLD_GROUP_ADDR_INDEX     (3)
#define TLV_SW_DLD_GROUP_PORT_INDEX     (7)
#define TLV_OPID_LENGTH_INDEX           (1)
#define TLV_OPID_INDEX                  (2)
#define TLV_SI_REGION_ID_INDEX          (2)
#define TLV_RSRC_PKG_LENGTH_INDEX       (1)
#define TLV_RSRC_PKG_FILENAME_INDEX     (3)
#define TLV_RSRC_PKG_VERSION_INDEX      (2)
#define TLV_VERSION_INDEX               (2)

#define OIG_SERVER_PROTOCOL             (1)
#define SRM_SERVER_PROTOCOL             (2)
#define CAMC_SERVER_PROTOCOL            (3)
#define ICHANNEL_SERVER_PROTOCOL        (4)
#define PASFE_SERVER_PROTOCOL           (5)
#define OQTP_SERVER_PROTOCOL            (6)
#define SW_DOWNLOAD_SERVER_PROTOCOL     (7)
#define RESOURCE_SERVER_PROTOCOL        (8)
#define SGW_SERVER_PROTOCOL             (9)
#define INVALID_SERVER_PROTOCOL         (0xFFFFFFFF)

#define INVALID_SERVER_TYPE             (0xFF)

STATUS ConfigDocParser(UBYTE *raw_config_doc, USHORT config_doc_size,
                       PRIV_PROV_INFO_TYPE prov_info_type,
                       BOOLEAN prov_ex_req, void  *provision_info);

#endif /*ENABLE_CONFIG_DOC_SUPPORT*/
