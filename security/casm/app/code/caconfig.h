/*  Copyright (c) 2001  : NDS - News Digital Systems
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  CORE
 *  Task/Module Name    :  CA Generic Interface
 *  File Name           :  CaConfig.c
 *  Author              :  Nicholas Howroyd
 *  Originated          :  02 July 2001
 *
 *  Description         :  Config functionality for NDS Jupiter N3T009 based CA Module
 *			           :
 *
 ******************************************************************************
 *
 *   Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 *	08.01.96 - v1.0		Initial version.
 *
 *  $Revision:   1.0  $$Author:   HOWROYDN  $$Date:   Nov 02 2001 16:48:48  $
 *
 ******************************************************************************/

#ifndef CACONFIG_H
#define CACONFIG_H

/**************
*   Defines   *
**************/

#define NELEMENTS(x)            (USHORT)(sizeof(x)/sizeof(x[0]))

#define INVALID_CURRENCY_ID     (0xFFFF)

#define CHIP_ID_OFFSET          (0x80000000)
#define MAX_CHIP_ID_LEN         (0x08)

/**************
* Typedefs    *
**************/

/*Map of CA_ISO639 Lang code to NDS CA Lang ID*/
typedef struct iso639lang_caidlang
{
  CA_ISO639 iso639;
  UBYTE ca_id;
}ISO639LANG_CAIDLANG;

typedef struct currency_info
{
    USHORT currency_id;
}CURRENCY_INFO;

#define MAX_CA_DIAGNOSTIC_STRING_LEN    (512)
#define MASTER_CARD_ID_LEN    (8)
#define MASTER_CARD_ID_SKIP_LEN    (13)
#define MASTER_CARD_ID_STR_LEN (MASTER_CARD_ID_LEN+1) // Master card ID String length macro to include null character for safe string termination

/**************
* Prototypes  *
**************/

void CaConfigHandleCardStatus(ULONG payload_length, UBYTE *payload_ptr);
void CaConfigHandleModuleConfig(ULONG payload_length, UBYTE *payload_ptr);
void CaHandleHEPCompletedStatus(ULONG payload_length, UBYTE *payload_ptr);
void CaHandleGetPurchaseHistoryCompletedStatus(ULONG payload_length, UBYTE *payload_ptr);


GCA_STATUS CaRegionGetProperties(UBYTE *num_of_region_blocks, UBYTE *individual_block_lengths);
GCA_STATUS CaRegionBlockRead(UBYTE region_block, UBYTE *region_data);
GCA_STATUS CaLanguaugeSetCurrent(CA_ISO639 *ca_ird_language);
GCA_STATUS CaLanguaugeGetCurrent(CA_ISO639 *ca_ird_language);
GCA_STATUS CaCustomerIdSet(USHORT customer_id);
GCA_STATUS CaDiagnosticGetData(UBYTE *diag_data, USHORT *card_sw_version);
GCA_STATUS ExtractMasterCardIDFromDiagData(UBYTE *card_diag,ULONG *master_card_id);
GCA_STATUS CaVgv_GetSTBID(void);

#ifdef HEP_BILL_ON_VIEW_USED
 GCA_STATUS HEPSendViewStatusReport(ULONG offer_id, UBYTE no_of_params,
                                HEP_METADATA_TAG_VALUE *pHep_metadata_info);
#endif
#ifdef ENABLE_HEP_SUPPORT
void ProcessChipID(CA_STB_IDENTITY_EX *ca_stb_identity_ex);
#endif

void ProcessStbChipID(CA_STB_IDENTITY_INFO *ca_stb_identity_info);

GCA_STATUS CaVgvDiagnosticGetData(ULONG *diag_str_len, UBYTE *diag_str,ULONG vgv_diag_prop);

void CaUpdateViewingCardConfig(PL_CA_CARD_VIEWING_CONFIG *app_config_payload);
void CaUpdateCardInfo(PL_CA_CARD_CONFIG_EX *app_card_config_ex_pl);
void CaResetViewingCardConfig(void);
void CaResetCardInfo(void);
GCA_STATUS CaGetCardInfo(CA_EVENT_INFO_CARD_INFO *card_info);
GCA_STATUS CaGetCardViewingConfigInfo(CA_EVENT_INFO_CARD_VIEWING_CONFIG *card_viewing_config);

#endif
