/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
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
*                       :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.19  $$Author:   prakashk  $$Date:   Jan 31 2007 18:04:40  $
*
******************************************************************************/

/* General includes */
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include "type.h"

/*API includes*/
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "ucos.h"
#include "coredbg.h"

/* Intramodule includes */
#include "_n3t008.h"
#include "n3t009.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#ifdef ENABLE_HEP_SUPPORT
#include "capurchase.h"
#include "cmdc_hep_api.h"
/*lint +e19*/
/*lint +e10*/
#include "hepc_session.h"
#include "hepc_common.h"
#endif /* ENABLE_HEP_SUPPORT */
#include "ca_core.h"
#include "can3app.h"
#include "caconfig.h"
#include "caerr.h"
#include "caoshndl.h"
#include "cautil.h"
#include "catable.h"
#include "causer.h"
#include "caemail.h"
#include "ca_diags.h"
#include "casm_ev.h"
#include "cappv.h"
#ifdef CI_SUPPORT
#include "ci_ca.h"
#include "cinvram.h"
#endif /*CI_SUPPORT*/
#ifdef GPRSM_USED
#include "gprsm_mgr_interface.h"
#endif /*GPRSM_USED*/

#ifdef VG_SESSION_SUPPORT
#include "vg_cadrm_types.h"
#include "vg_cadrm_api.h"
#endif

#ifdef ENABLE_VGC_SESSION_INTERFACE
#include "vgc_api.h"
#endif /*ENABLE_VGC_SESSION_INTERFACE*/

#define CARD_IMAGE_VERSION_LENGTH           (2)         /* TWO Bytes */

#define VIEWING_ENABLER_DESC_EXPIRATION_DATE_LENGTH     (12)
#define OPPV_LOW_BALANCE_ENABLER                        (1)
#define TP_VIEWING_ENABLER                              (2)
#define PHONE_SLOT_VIEWING_ENABLER                      (3)

#ifdef HEP_BILL_ON_VIEW_USED
#define HEP_VIEWED_REQUEST_TAG                  "HEP"
#define HEP_VIEWED_REQUEST_TAG_LEN   3
#endif

#ifdef ENABLE_VGC_SESSION_INTERFACE
#define VGC_VERSION_PROPERTY_DATA_LENGTH                (256)
#define VGC_EXTENDED_VERSION_PROPERTY_DATA_LENGTH       (512)
#endif /*ENABLE_VGC_SESSION_INTERFACE*/

#define CHECK_DIGIT_IDX 5 /* Index of the check digit */

#ifdef BISS_SUPPORT
extern void EnableBiss(BOOLEAN biss_enabling);
#endif /* BISS_SUPPORT */

#ifdef VG_SESSION_SUPPORT
extern void SetCASystemId(USHORT ca_system_id);
#endif
/*  **Language Map**      Language             |   CA_ISO639     |   CA ID
*/
/* CQ:863468 */
static const ISO639LANG_CAIDLANG   f_lang_map[] = {
                        /*English*/            {{{ 'e','n','g' }},   0x00},
                        /*Spanish*/            {{{ 's','p','a' }},   0x01},
                        /*Portuguese*/         {{{ 'p','o','r' }},   0x02},
                        /*Arabic*/             {{{ 'a','r','a' }},   0x03},
                        /*Bengali*/            {{{ 'b','e','n' }},   0x04},
                        /*Burmese*/            {{{ 'b','u','r' }},   0x05},
                        /*CantoneseChinese*/   {{{ 'g','r','c' }},   0x06},
                        /*Hebrew*/             {{{ 'h','e','b' }},   0x07},
                        /*Hindi*/              {{{ 'h','i','n' }},   0x08},
                        /*Indonosian*/         {{{ 'i','n','d' }},   0x09},
                        /*Japanese*/           {{{ 'j','p','n' }},   0x0A},
                        /*Korean*/             {{{ 'k','o','r' }},   0x0B},
                        /*Malaysian*/          {{{ 'm','a','y' }},   0x0C},
                        /*Tagalog*/            {{{ 't','g','l' }},   0x0D},
                        /*Tamil*/              {{{ 't','a','m' }},   0x0E},
                        /*Thai*/               {{{ 't','h','a' }},   0x0F},
                        /*Urdu*/               {{{ 'u','r','d' }},   0x10},
                        /*ChineseTraditional*/ {{{ 'c','h','i' }},   0x11},
                        /*ChineseSimplified*/  {{{ 'm','i','s' }},   0x12},
                        /*MandarinChinese*/    {{{ 'g','o','h' }},   0x13},
                        /*MandarinTaiwan*/     {{{ 'f','r','o' }},   0x14},
                        /*Russian*/            {{{ 'r','u','s' }},   0x15},
                        /*German*/             {{{ 'd','e','u' }},   0x16},
                        /*Catalan*/            {{{ 'c','a','t' }},   0x17},
                        /*Gallegan*/           {{{ 'g','l','g' }},   0x18},
                        /*Romanian*/           {{{ 'r','u','m' }},   0x19},
                        /*Serbo-Croatian*/     {{{ 'h','r','v' }},   0x20}, /*1a-1f are reserved*/
                        /*Slovenian*/          {{{ 's','l','v' }},   0x21},
                        /*Hungarian/Magyar*/   {{{ 'h','u','n' }},   0x22},
                        /*Norwegian*/          {{{ 'n','o','r' }},   0x23},
                        /*Greek, Modern*/      {{{ 'g','r','e' }},   0x24},
                        /*Turkish*/            {{{ 't','u','r' }},   0x25},
                        /*Serbian*/            {{{ 's','r','p' }},   0x26},
                        /*Ukranian*/           {{{ 'u','k','r' }},   0x27},
                        /*Polish*/             {{{ 'p','o','l' }},   0x28},
                        /*French*/             {{{ 'f','r','e' }},   0x29},
                        /*ChineseSimplified2*/ {{{ 'z','h','o' }},   0x30},
                        /*Bulgarian*/          {{{ 'b','u','l' }},   0x31},
                        /*Telugu*/             {{{ 't','e','l' }},   0x32},
                        /*Kazak*/              {{{ 'k','a','z' }},   0x33},
                        /*Panjabi*/            {{{ 'p','a','n' }},   0x34},
                        /*Kannada*/            {{{ 'k','a','n' }},   0x35},
                        /*Malayalam*/          {{{ 'm','a','l' }},   0x36},
                        /*Marathi*/            {{{ 'm','a','r' }},   0x37},
                        /*Bosnian*/            {{{ 'b','o','s' }},   0x38},
                        /*Macedonian*/         {{{ 'm','a','c' }},   0x39}
                        };

static ULONG f_receiverID = 0xFF;
#ifdef VGS
static UBYTE f_receiver_chip_ID[RECEIVER_ID_LENGTH]={'\0'};
#endif
/*CQ:863468*/
CA_STB_IDENTITY_EX g_CA_STB_ID_ex = {{0}}; /* Structure to get the data for STB ID and CHIP ID */

CURRENCY_INFO f_currency_info = {INVALID_CURRENCY_ID};


extern OS_EVENT *ca_sem;
static CA_EVENT_INFO_CARD_INFO g_card_info = {0};
static CA_EVENT_INFO_CARD_VIEWING_CONFIG   g_card_viewing_config = {0};


/*Local Function prototypes*/
static GCA_STATUS ConvertCaLangIdToLangIso639(CA_ISO639 *iso_639, UBYTE ca_id);
static GCA_STATUS ConvertLangIso639ToCaLangId(CA_ISO639 *iso_639, UBYTE *ca_id);
static void DecodeJupiterCardType(UBYTE jcard_type, UBYTE *card_type);
static void DecodeJupiterCardStatus(UBYTE jcard_status, UBYTE *card_status);

static void ExtractCardStatusParams(UBYTE *payload_ptr, unsigned int bytes_processed);
static void ExtractViewingCardConfig(UBYTE *payload_ptr, unsigned int bytes_processed,  UBYTE desc_len);
static void ExtractSystemConfig(UBYTE *payload_ptr, unsigned int bytes_processed);
static void ExtractVerifierConfig(UBYTE *payload_ptr, unsigned int bytes_processed);
static void ExtractSubscriberConfig(UBYTE *payload_ptr, unsigned int bytes_processed);
static void ExtractExtendedConfig(UBYTE *payload_ptr, unsigned int bytes_processed);
static void ExtractReceiverID(UBYTE *payload_ptr, unsigned int bytes_processed);
static void ExtractCA_STB_ID(UBYTE *payload_ptr, unsigned int bytes_processed);
static void ExtractMasterCardInfo(UBYTE *payload_ptr, unsigned int bytes_processed);
static void ProcessPurchaseHistoryCompletedDesc(UBYTE *payload_ptr, unsigned int bytes_processed);
static void ExtractViewingEnablerDescriptor(UBYTE *payload_ptr, unsigned int bytes_processed, UBYTE desc_len);
static void ExtractSlotChangeStatusDescriptor(UBYTE *payload_ptr, unsigned int bytes_processed);
#ifdef GPRSM_USED
static void ExtractMiddlewareProblemDescriptor(UBYTE *payload_ptr, unsigned int bytes_processed);
#endif /*GPRSM_USED*/
static void HEPProcessHEPCompletedDesc( PL_CA_PURCHASE_COMPLETED *purchase_complete_desc,
                                                    UBYTE *payload_ptr,
                                                    ULONG *bytes_processed);
static HEP_COMPLETED_EVENT_CODES HEPProcessHEPCompletedPayload(ULONG payload_length, UBYTE *payload_ptr,
                     PL_CA_PURCHASE_COMPLETED *purchase_complete_desc);
static void HEPPostHEPEventToApp(HEP_COMPLETED_EVENT_CODES hep_complete_event,
                  PL_CA_PURCHASE_COMPLETED *purchase_complete_desc);

#ifdef HEP_BILL_ON_VIEW_USED
static HEP_COMPLETED_EVENT_CODES HEPProcessIsHepViewedReport(UBYTE *payload_ptr, UBYTE *desc_len,
                                     ULONG *bytes_processed);
static void HEPProcessHEPReceiptDesc( PL_CA_PURCHASE_COMPLETED *purchase_complete_desc,
                                                    UBYTE *payload_ptr, UBYTE *desc_len,
                                                    ULONG *bytes_processed);
static void HEPViewReportStatusMapper(VIEW_REPORT_STATUS_DESC *view_report_desc,
                                PL_CA_PURCHASE_COMPLETED *purchase_complete_desc);
#endif

#ifdef VG_SESSION_SUPPORT
extern GCA_STATUS ConvertVGVStatusToGCAStatus (VG_STATUS vgStatus);
#endif

/*******************************************************************************
 *
 *  Function Name : CaRegionGetProperties
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaRegionGetProperties(UBYTE *num_of_region_blocks, UBYTE *individual_block_lengths)
{
  GCA_STATUS status;
  int local_region_blocks;
  int local_region_block_length;
  unsigned char *dummy_region_data = NULL;

  if((status = CaApi_ReadRegionBytes( GET_NUMBER_AND_LENGTH_OF_REGION_BLOCKS,
                                      0,
                                      &local_region_blocks,
                                      &local_region_block_length,
                                      dummy_region_data)) == GCA_OK)
  {
    *num_of_region_blocks = (UBYTE)local_region_blocks;
    *individual_block_lengths = (UBYTE)local_region_block_length;
  }
  else
  {
    CaAssert(CA_CONFIG_JUPITER_READ_REGION_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaRegionBlockRead
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaRegionBlockRead(UBYTE region_block, UBYTE *region_data)
{
  GCA_STATUS status;
  int dummy_region_blocks;
  int dummy_region_block_length;

  if((status = CaApi_ReadRegionBytes( GET_REGION_BLOCK_DATA,
                                  (int)region_block,
                                   &dummy_region_blocks,
                                   &dummy_region_block_length,
                                   region_data)) != GCA_OK)
  {
    CaAssert(CA_CONFIG_JUPITER_READ_REGION_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaLanguaugeSetCurrent
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaLanguaugeSetCurrent(CA_ISO639 *iso639_lang)
{
  GCA_STATUS status = GCA_INVALID_LANGUAGE;
  unsigned char ca_id_lang;

  if(ConvertLangIso639ToCaLangId(iso639_lang, &ca_id_lang) == GCA_OK)
  {
    if((status = CaApi_SetCurrentLanguage(ca_id_lang)) != GCA_OK)
    {
      CaAssert(CA_CONFIG_JUPITER_SET_LANG);
      status = ConvertStatusJupiterToCore(status);
    }
  }
  else
  {
    CaAssert(CA_CONFIG_UNKNOWN_LANG);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaLanguaugeGetCurrent
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaLanguaugeGetCurrent(CA_ISO639 *iso639_lang)
{
  GCA_STATUS status;
  unsigned char ca_id_lang;

  if((status = CaApi_GetCurrentLanguage(&ca_id_lang)) == GCA_OK)
  {
    if(ConvertCaLangIdToLangIso639(iso639_lang, ca_id_lang) != GCA_OK)
    {
      status = GCA_ACTION_FAILED;
      CaAssert(CA_CONFIG_UNKNOWN_LANG);
    }
  }
  else
  {
    CaAssert(CA_CONFIG_JUPITER_GET_LANG_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaDiagnosticGetData
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaDiagnosticGetData(UBYTE *diag_data, USHORT *card_sw_version)
{
  GCA_STATUS status;

  if((status = CaApi_GetCaDiagData(diag_data, card_sw_version)) != GCA_OK)
  {
    CaAssert(CA_CONFIG_JUPITER_GET_DIAG_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaVgvDiagnosticGetData
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaVgvDiagnosticGetData(ULONG *diag_str_len, UBYTE *diag_str,ULONG vgv_diag_prop)
{
  GCA_STATUS status = GCA_NOT_SUPPORTED;

#ifdef VG_SESSION_SUPPORT
#ifdef ENABLE_VGC_SESSION_INTERFACE
    VGC_API_STATUS  vgc_api_stat;
    VGC_API_Handle  handle;
    uint8_t         data[VGC_EXTENDED_VERSION_PROPERTY_DATA_LENGTH] = {0};
    uint32_t        data_size = VGC_EXTENDED_VERSION_PROPERTY_DATA_LENGTH;
#else
    VG_STATUS vg_status = VG_STATUS_OK;
#endif /*ENABLE_VGC_SESSION_INTERFACE*/
#endif /*VG_SESSION_SUPPORT*/

#ifdef VG_SESSION_SUPPORT
#ifdef ENABLE_VGC_SESSION_INTERFACE
	if(!VGSS_GetClientID())
    {
        status= GCA_ACTION_FAILED;
#ifdef CA_DEBUG
        CaInfo("GCA: Info: CaVgvDiagnosticGetData Return status 0x%x[GCA_ACTION_FAILED] VGSS_GetClientID is invalid ",status);
#endif
        return status;
    }
    vgc_api_stat = VGC_API_CaDiagnosticInfo_CreateObject(&handle);
    if(vgc_api_stat == VGC_API_STATUS_OK)
    {
        vgc_api_stat = VGC_API_CaDiagnosticInfo_GetPropertyData(handle, vgv_diag_prop, data, &data_size);
        if(vgc_api_stat == VGC_API_STATUS_OK)
        {
            if(data_size <= *diag_str_len)
            {
                memcpy((void *)diag_str,(void *)data, data_size);
                *diag_str_len = data_size;
            }
            else
            {
                memcpy((void *)diag_str,(void *)data, *diag_str_len);
            }
        }
        vgc_api_stat |= VGC_API_CaDiagnosticInfo_DestroyObject(handle);
    }
    if(vgc_api_stat == VGC_API_STATUS_OK)
    {
        status = GCA_OK;
    }
    else
    {
        status= GCA_ACTION_FAILED;
    }
#else
    status = GCA_OK;

    if((vg_status = VG_GetVersionString(diag_str_len, diag_str))!= VG_STATUS_OK)
    {
      CaAssert(CA_CONFIG_JUPITER_GET_DIAG_ERROR);
      status = ConvertVGVStatusToGCAStatus(vg_status);
    }
#endif /*ENABLE_VGC_SESSION_INTERFACE*/
#endif /*VG_SESSION_SUPPORT*/

#ifdef CA_DEBUG
      CaInfo("GCA: Info: CaVgvDiagnosticGetData status 0x%x ,diag_str_len %d",vgc_api_stat,*diag_str_len);
#endif

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : CaVgv_GetSTBID
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaVgv_GetSTBID( )
{
  GCA_STATUS status = GCA_NOT_SUPPORTED;
#ifdef VG_SESSION_SUPPORT
#ifdef ENABLE_VGC_SESSION_INTERFACE
    VGC_API_STATUS  vgc_api_stat;
    VGC_API_Handle  handle;
    uint8_t         data[VGC_VERSION_PROPERTY_DATA_LENGTH]={0};
    uint32_t        data_size = VGC_VERSION_PROPERTY_DATA_LENGTH;
#else
    VG_STATUS vg_status = VG_STATUS_OK;
#endif /*ENABLE_VGC_SESSION_INTERFACE*/
#endif /*VG_SESSION_SUPPORT*/

#ifdef VG_SESSION_SUPPORT
#ifdef ENABLE_VGC_SESSION_INTERFACE
    vgc_api_stat = VGC_API_CaDiagnosticInfo_CreateObject(&handle);
    if(vgc_api_stat == VGC_API_STATUS_OK)
    {
        vgc_api_stat = VGC_API_CaDiagnosticInfo_GetPropertyData(handle, VGC_API_DIAG_INFO_CA_STB_LABEL_DATA, data, &data_size);
        if(vgc_api_stat == VGC_API_STATUS_OK)
        {
            ExtractCA_STB_ID(data, 0);
        }
        vgc_api_stat |= VGC_API_CaDiagnosticInfo_DestroyObject(handle);
    }
    if(vgc_api_stat == VGC_API_STATUS_OK)
    {
        status = GCA_OK;
    }
    else
    {
        status= GCA_ACTION_FAILED;
    }
#endif /*ENABLE_VGC_SESSION_INTERFACE*/
#endif /*VG_SESSION_SUPPORT*/

  return (status);
}

/*******************************************************************************
 *  Function Name : ExtractMasterCardIDFromDiagData
 *  Description   : Extracts the Master Card ID from the CA Diagnostic string.
 *
 *  Parameters    : [IN] *card_diag  CA Diagnostic String
 *                  [OUT] *master_card_id Master Card ID.
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS ExtractMasterCardIDFromDiagData(UBYTE *card_diag,ULONG *master_card_id)
{
    USHORT  index1 = 0;
    UBYTE   mstr_card_id[MASTER_CARD_ID_STR_LEN] = {0};
    GCA_STATUS  status = GCA_UNSPECIFIED;

    /*Run through the Diagonistic string to check if there is the Master Slave Data present*/
    for(index1 = 0;index1 < MAX_CA_DIAGNOSTIC_STRING_LEN;index1++)
    {
        card_diag ++;
        /*If we encounter a Carraige Return which Verifier inserts into the string to specify
        *New Line then check if this is the Start of the Master Slave Information
        */
        if (*card_diag == 0x0D)
        {
            card_diag++;
            /*Compare First three characters to MS: to check if it is the start of the Master
            Slave String*/
            if((card_diag[0] == 0x4D) &&
                (card_diag[1] == 0x53) &&
                (card_diag[2] == 0x3A))
            {
                /*It is the Master Slave String Skip MS:ddaaaaaaaa and copy next 8 bytes for mastercard id*/
                card_diag = card_diag + MASTER_CARD_ID_SKIP_LEN;
                memcpy(mstr_card_id, card_diag,MASTER_CARD_ID_LEN);
                *master_card_id = (ULONG)strtoul((const char *)mstr_card_id,NULL,16);
                status = GCA_OK;
                break;
            }
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CaCustomerIdSet
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaCustomerIdSet(USHORT customer_id)
{
  GCA_STATUS status;

  status = CaApi_SetCustomerId((int)customer_id);
  status = ConvertStatusJupiterToCore(status);

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CA_GetCurrencyCode
 *  Description   : This function exposes the currency code
 *                :
 *  Parameters    : *currency_code
 *                      - Holds the currency code extracted from smartcard
 *  Changes       : *currency_code
 *                :  - Updates the currency code extracted from smartcard,
 *                     It is callers responsiblity to check INVALID_CURRENCY_ID
 *  Returns       : None
 ******************************************************************************/

void CA_GetCurrencyCode( USHORT *currency_code )
{
   if ( currency_code != NULL)
   {
      *currency_code =  f_currency_info.currency_id;
   }
}

/*******************************************************************************
 *
 *  Function Name : ConvertLangIso639ToCaLangId
 *  Description   : Converts a ISO630 language code to an NDS CA Language code
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS  ConvertLangIso639ToCaLangId(CA_ISO639 *iso_639, UBYTE *ca_id)
{
  GCA_STATUS status = GCA_UNSPECIFIED;
  int i;

  for (i=0; i<NELEMENTS(f_lang_map); i++)
  {
    if (
        (f_lang_map[i].iso639.lang[0] == tolower(iso_639->lang[0])) &&
        (f_lang_map[i].iso639.lang[1] == tolower(iso_639->lang[1])) &&
        (f_lang_map[i].iso639.lang[2] == tolower(iso_639->lang[2]))
    )
    {
      *ca_id = f_lang_map[i].ca_id;
      status = GCA_OK;
      break;
    }
  }

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : ConvertLangIso639ToCaLangId
 *  Description   : Converts an NDS CA Language code to an CA_ISO639 Language code
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS  ConvertCaLangIdToLangIso639(CA_ISO639 *iso639, UBYTE ca_id)
{
  GCA_STATUS status = GCA_UNSPECIFIED;
  int i;

  for (i=0; i<NELEMENTS(f_lang_map); i++)
  {
    if(f_lang_map[i].ca_id == ca_id)
    {
      memcpy(&iso639->lang[0], &f_lang_map[i].iso639.lang[0], 3);
      status = GCA_OK;
      break;
    }
  }

  return (status);
}


/******************************************************************************/
/*                     Event Handling                                         */
/******************************************************************************/

/* CQ989672-HEP Implementation */
/*******************************************************************************
 *
 *  Function Name : CaHandleHEPCompletedStatus
 *  Description   :processes the status of the hep request complete
 *  Parameters    :payload_length       length of the payload
 *                  payload_ptr         ptr to the payload data
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
 void CaHandleHEPCompletedStatus(ULONG payload_length, UBYTE *payload_ptr)
{
    HEP_COMPLETED_EVENT_CODES hep_complete_event = EV_HEP_COMPLETED_EVENT_NONE;
    PL_CA_PURCHASE_COMPLETED purchase_complete_desc;

    memset(&purchase_complete_desc, 0x00, sizeof(PL_CA_PURCHASE_COMPLETED ));

    hep_complete_event = HEPProcessHEPCompletedPayload(payload_length, payload_ptr, &purchase_complete_desc);
    HEPPostHEPEventToApp(hep_complete_event, &purchase_complete_desc);
}

/*******************************************************************************
 *
 *  Function Name : HEPProcessHEPCompletedPayload
 *  Description   :processes the paylaod for hep complete
 *  Parameters    Parameters    : purchase_complete_desc ptr to  purchase complete desc
                  view_report_desc          ptr to the view report desc
 *  Changes       :none
 *  Returns       :hep complete event
 *
 ******************************************************************************/
static HEP_COMPLETED_EVENT_CODES HEPProcessHEPCompletedPayload(ULONG payload_length, UBYTE *payload_ptr,
                     PL_CA_PURCHASE_COMPLETED *purchase_complete_desc)
{
    ULONG bytes_processed = 0;
    UBYTE desc_tag = 0;
    UBYTE desc_len = 0;
    HEP_COMPLETED_EVENT_CODES hep_complete_event = EV_PURCHASE_COMPLETED;

    if (NULL != payload_ptr)
    {
        do
        {
        ExtractDescHeader(payload_ptr, (unsigned int*)(void*)&bytes_processed, &desc_tag, &desc_len);

            switch(desc_tag)
            {
                case HEP_COMPLETED_DESCRIPTOR_TAG:
                HEPProcessHEPCompletedDesc(purchase_complete_desc, payload_ptr, &bytes_processed);
                break;

#ifdef HEP_BILL_ON_VIEW_USED
                case HEP_PURCHASE_RECEIPT_DESCRIPTOR_TAG:
                HEPProcessHEPReceiptDesc(purchase_complete_desc, payload_ptr, &desc_len, &bytes_processed);
                break;

                case PURCHASE_INFO_DESCRIPTOR_TAG:
                hep_complete_event = HEPProcessIsHepViewedReport(payload_ptr, &desc_len, &bytes_processed);
                break;
#endif

                default:
                break;
            }
        }while(bytes_processed < payload_length);
    }

    HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE," ProcessHEPCompletedPayload"," Return:hep_complete_event: %u \n",
                                                       hep_complete_event));
    return hep_complete_event;
}

/*******************************************************************************
 *
 *  Function Name : HEPPostHEPEventToApp
 *  Description   : notify application about HEP purchase event
 *  Parameters    : payload_ptr          ptr to the payload data
 *                  desc_len        length of the desc
 *                  hep complete events
 *  Changes       :none
 *  Returns       :hep complete event
 *
 ******************************************************************************/
static void HEPPostHEPEventToApp(HEP_COMPLETED_EVENT_CODES hep_complete_event,
                  PL_CA_PURCHASE_COMPLETED *purchase_complete_desc)
{
#ifdef HEP_BILL_ON_VIEW_USED
    VIEW_REPORT_STATUS_DESC  view_report_desc;
    memset(&view_report_desc, 0x00, sizeof(VIEW_REPORT_STATUS_DESC ));
#endif
#ifdef ENABLE_HEP_SUPPORT
    CASM_PURCHASE_RESPONSE purchase_response;
    CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER pur_cb;
#ifdef PULL_EMM
    TAG      purchase_id_tag = NULL;
    CASM_PULLEMM_RESPONSE pullemm_response;
    CASM_API_PULLEMM_RESPONSE_LISTENER pullemm_cb;
#endif
#endif /* ENABLE_HEP_SUPPORT */

    switch(hep_complete_event)
    {
        case EV_PURCHASE_COMPLETED:
        /* ULive01756409:Casm changes to support OTT DRM VOD HE purchase */
#ifdef ENABLE_HEP_SUPPORT
#ifdef PULL_EMM
            if( HepcGetPullEmmType() == HEPC_PULL_EMM_AFTER_PURCHASE )
            {
                HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE," HEPPostHEPEventToApp"," PullEmm Request Type: HEPC_PULL_EMM_AFTER_PURCHASE\n"));
                memset(&purchase_response, 0x00, sizeof(CASM_PURCHASE_RESPONSE));
                /*Retrieve the purchase Response, Application Callback and Purchase_id_tag*/
                HepcGetPurchaseResponse(&purchase_response,&pur_cb,&purchase_id_tag);
                purchase_response.data.hep.error_code = purchase_complete_desc->purchase_status_descriptor.hep_status_descriptor.purchase_error_code;
                if(pur_cb != NULL)
                {
                    pur_cb(purchase_response.data.hep.request_tag, NULL, &purchase_response);
                }
                /* Free the purchase ID CMI memory allocated */
                if(purchase_id_tag != NULL)
                {
                    CORE_MFree((const HANDLE)purchase_id_tag);
                }
            }
            else if( HepcGetPullEmmType() == HEPC_PULL_EMM_FROM_APP )
            {
                HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE," HEPPostHEPEventToApp"," PullEmm Request Type: HEPC_PULL_EMM_FROM_APP\n"));
                memset(&pullemm_response, 0x00, sizeof(CASM_PULLEMM_RESPONSE));
                /*Retrieve the purchase Response, Application Callback*/
                HepcGetPullEmmResponse(&pullemm_response,&pullemm_cb);
                pullemm_response.error_code = purchase_complete_desc->purchase_status_descriptor.hep_status_descriptor.purchase_error_code;
                if(pullemm_cb != NULL)
                {
                    pullemm_cb(NULL, &pullemm_response);
                }
            }
            HepcSetPullEMMdataInUse(FALSE);
#else
            memset(&purchase_response, 0x00, sizeof(CASM_PURCHASE_RESPONSE));
            purchase_response.param_type = CASM_PURCHASE_RESPONSE_PARAM_TYPE_CA_HEP;
            purchase_response.data.ca_hep.offer_id = purchase_complete_desc->purchase_status_descriptor.hep_status_descriptor.offer_id;
            purchase_response.data.ca_hep.purchase_status = purchase_complete_desc->purchase_status_descriptor.hep_status_descriptor.purchase_status;
            purchase_response.data.ca_hep.purchase_error_code = purchase_complete_desc->purchase_status_descriptor.hep_status_descriptor.purchase_error_code;
            purchase_response.data.ca_hep.purchase_receipt_length = purchase_complete_desc->purchase_status_descriptor.hep_status_descriptor.purchase_receipt_length;
            memcpy(purchase_response.data.ca_hep.purchase_receipt, purchase_complete_desc->purchase_status_descriptor.hep_status_descriptor.purchase_receipt, MAX_PURCHASE_RECEIPT_LENGTH);
            pur_cb = GetPurchasecallback();
            pur_cb(CASM_INVALID_REQUEST_TAG, NULL, &purchase_response);
#endif

#else
        /* notification received for PURCHASE SUCCESS, Notify APP about purchase complete */
        CaOsEventSendToApp(EV_CA_PURCHASE_COMPLETED, purchase_complete_desc, sizeof(PL_CA_PURCHASE_COMPLETED));
#endif /* ENABLE_HEP_SUPPORT */
        break;

        case EV_VIEW_REPORT_COMPLETED:
#ifdef HEP_BILL_ON_VIEW_USED
        HEPViewReportStatusMapper(&view_report_desc, purchase_complete_desc);
        /* notification received for VIEW REPORT Notify APP about view report complete */
        CaOsEventSendToApp(EV_CA_VIEW_REPORT_COMPLETED, &view_report_desc, sizeof(VIEW_REPORT_STATUS_DESC));
#endif
        break;

        default:
        break;
    }

    HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE," PostHEPEventToApp","event: %u \n",
                                                       hep_complete_event));

}
/*******************************************************************************
 *
 *  Function Name : HEPprocessHEPOfferIdDesc
 *  Description   : extracts the processHEPOfferIdDesc
 *  Parameters    : payload_ptr          ptr to the payload data
 *                  desc_len        length of the desc
 *                  bytes_processed     number of bytes processed
 *  Changes       :none
 *  Returns       :hep complete event
 *
 ******************************************************************************/
#ifdef HEP_BILL_ON_VIEW_USED
static HEP_COMPLETED_EVENT_CODES HEPProcessIsHepViewedReport(UBYTE *payload_ptr, UBYTE *desc_len,
                                     ULONG *bytes_processed)
{
   HEP_COMPLETED_EVENT_CODES hep_complete_event = EV_HEP_COMPLETED_EVENT_NONE;

    if( 0 == memcmp((payload_ptr + (*bytes_processed) + 4), HEP_VIEWED_REQUEST_TAG, HEP_VIEWED_REQUEST_TAG_LEN))
    {
        hep_complete_event = EV_VIEW_REPORT_COMPLETED;
        HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"processIsHepViewedReport","view-report complete set as true"));
    }
    else
    {
        hep_complete_event = EV_PURCHASE_COMPLETED;
    }

    (*bytes_processed) += *desc_len;

     HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE," ProcessIsHepViewedReport"," Return:hep_complete_event: %u \n",
                                                       hep_complete_event));
    return hep_complete_event;
}
/*******************************************************************************
 *
 *  Function Name : HEPProcessHEPReceiptDesc
 *  Description   : extracts the ProcessHEPReceiptDesc
 *  Parameters    : purchase_complete_desc ptr to  purchase complete desc
                    payload_ptr          ptr to the payload data
 *                  bytes_processed     number of bytes processed
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
static void HEPProcessHEPReceiptDesc(
                                    PL_CA_PURCHASE_COMPLETED *purchase_complete_desc,
                                    UBYTE *payload_ptr, UBYTE *desc_len,
                                    ULONG *bytes_processed)
{
    HEAD_END_PURCHASE_STATUS_DESC* pPurchase_desc = NULL;

    purchase_complete_desc->tag = HEADEND_PURCHASE_TAG;

    pPurchase_desc = &purchase_complete_desc->purchase_status_descriptor.hep_status_descriptor;

    pPurchase_desc->purchase_receipt_length = *desc_len;
    if (*desc_len < MAX_PURCHASE_RECEIPT_LENGTH)
    {
        memcpy(pPurchase_desc->purchase_receipt, &payload_ptr[*bytes_processed], *desc_len);
        (*bytes_processed) += *desc_len;
    }
    else
    {
        HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ProcessHEPReceiptDesc",
                            "Insufficient memory is allocated for Purchase receipt "));
    }
    HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE," ProcessHEPReceiptDesc"," receipt_length: %u purchase_receipt: %u \n",
                                                        pPurchase_desc->purchase_receipt_length,
                                                        pPurchase_desc->purchase_receipt));
}
/*******************************************************************************
 *
 *  Function Name : HEPViewReportErrorCodeMapper
 *  Description   : extracts the ProcessHEPReceiptDesc
 *  Parameters    : purchase_complete_desc ptr to  purchase complete desc
                    payload_ptr          ptr to the payload data
 *                  bytes_processed     number of bytes processed
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/

static void HEPViewReportStatusMapper(VIEW_REPORT_STATUS_DESC *view_report_desc, PL_CA_PURCHASE_COMPLETED *purchase_complete_desc)
{
    UBYTE error_code = 0;
    UBYTE view_report_update_status = 0;
    HEAD_END_PURCHASE_STATUS_DESC* hep_desc = NULL;

    purchase_complete_desc->tag = HEADEND_PURCHASE_TAG;
    hep_desc = &purchase_complete_desc->purchase_status_descriptor.hep_status_descriptor;

    view_report_desc->offer_id = hep_desc->offer_id;

    view_report_update_status = hep_desc->purchase_status;
    error_code = hep_desc->purchase_error_code;
    switch(error_code)
    {
        case HEP_PURCH_STATUS_NEW_PURCHASE:
        view_report_desc->view_report_error_code = VIEWING_STATUS_UPDATED;
        break;
        case HEP_PURCH_STATUS_ALREADY_PURCHASED:
        view_report_desc->view_report_error_code = VIEWING_STATUS_ALREADY_UPDATED;
        break;
        case HEP_PURCH_STATUS_COMMUNICATION_ERROR:
        view_report_desc->view_report_error_code = VIEWING_STATUS_COMMUNICATION_ERROR;
        break;
        case HEP_PURCH_STATUS_INVALID_PACKET:
        view_report_desc->view_report_error_code = VIEWING_STATUS_INVALID_PACKET;
        break;
        case HEP_PURCH_STATUS_BAD_OFFER:
        view_report_desc->view_report_error_code = VIEWING_STATUS_BAD_OFFER;
        break;
        case HEP_PURCH_STATUS_REGISTRATION_PROBLEM:
        view_report_desc->view_report_error_code = VIEWING_STATUS_REGISTRATION_PROBLEM;
        break;
        case HEP_PURCH_STATUS_ACCOUNT_NOT_IN_SERVICE:
        view_report_desc->view_report_error_code = VIEWING_STATUS_ACCOUNT_NOT_IN_SERVICE;
        break;
        case HEP_PURCH_STATUS_INSUFFICIENT_CREDIT:
        view_report_desc->view_report_error_code = VIEWING_STATUS_INSUFFICIENT_CREDIT;
        break;
        case HEP_PURCH_STATUS_SYSTEM_BUSY:
        view_report_desc->view_report_error_code = VIEWING_STATUS_SYSTEM_BUSY;
        break;
        case HEP_PURCH_STATUS_TIMEOUT:
        view_report_desc->view_report_error_code = VIEWING_STATUS_TIMEOUT;
        break;
        case HEP_PURCH_STATUS_CARD_OUT:
        view_report_desc->view_report_error_code = VIEWING_STATUS_CARD_OUT;
        break;
        case HEP_PURCH_STATUS_NO_EMM:
        view_report_desc->view_report_error_code = VIEWING_STATUS_NO_EMM;
        break;
        case HEP_PURCH_STATUS_BUFFER_TOO_SMALL:
        view_report_desc->view_report_error_code = VIEWING_STATUS_BUFFER_TOO_SMALL;
        break;
        case HEP_PURCH_STATUS_UNKOWN_ERROR:
        view_report_desc->view_report_error_code = VIEWING_STATUS_UNKOWN_ERROR;
        break;
        default:
        break;
    }

    switch(view_report_update_status)
    {
        case VIEW_REPORT_UPDATE_STATUS_SUCCESS:
        view_report_desc->view_report_update_status = VIEW_REPORT_UPDATE_STATUS_SUCCESS;
        break;
        case VIEW_REPORT_UPDATE_STATUS_SUCCESS_FAILED:
        view_report_desc->view_report_update_status = VIEW_REPORT_UPDATE_STATUS_SUCCESS_FAILED;
        break;
        default:
        break;
    }

    HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ViewReportStatusMapper","offer_id : %u view_report_status: %u view_report_error_code :%u",
                                                                view_report_desc->offer_id,
                                                                view_report_desc->view_report_update_status,
                                                                view_report_desc->view_report_error_code));
}

#endif

/*******************************************************************************
 *
 *  Function Name : HEPProcessHEPCompletedDesc
 *  Description   : extracts the ProcessHEPCompletedDesc
 *  Parameters    :payload_ptr          ptr to the payload data
 *                  bytes_processed     number of bytes processed
 *  Changes       :none
 *  Returns       :hep complete event
 *
 ******************************************************************************/

static void HEPProcessHEPCompletedDesc(PL_CA_PURCHASE_COMPLETED *purchase_complete_desc, UBYTE *payload_ptr, ULONG *bytes_processed)
{
    HEAD_END_PURCHASE_STATUS_DESC* hep_desc = NULL;
    purchase_complete_desc->tag = HEADEND_PURCHASE_TAG;

    hep_desc = &purchase_complete_desc->purchase_status_descriptor.hep_status_descriptor;
    hep_desc->offer_id = GetULongFromBigEndienDesc(&payload_ptr[*bytes_processed]);
    (*bytes_processed) += 4;
    hep_desc->purchase_status = payload_ptr[*bytes_processed];
    (*bytes_processed)++;
    hep_desc->purchase_error_code = payload_ptr[*bytes_processed];
    (*bytes_processed)++;

     HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ProcessHEPCompletedDesc","offer_id : %u purchase_status: %u purchase_error_code :%u",
                                                                    hep_desc->offer_id,
                                                                    hep_desc->purchase_status,
                                                                    hep_desc->purchase_error_code));
}
/*******************************************************************************
 *
 *  Function Name : CaHandleGetPurchaseHistoryCompletedStatus
 *  Description   :processes the status of the hep history request complete
 *  Parameters    :payload_length       length of the payload
 *                  payload_ptr         ptr to the payload data
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
void CaHandleGetPurchaseHistoryCompletedStatus(ULONG payload_length, UBYTE *payload_ptr)
{
    unsigned int bytes_processed = 0;
    UBYTE desc_tag = 0;
    UBYTE desc_len = 0;

    if(payload_ptr != NULL)
    {
        do
        {
            ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

            switch(desc_tag)
            {
                case GET_PURCHASE_HISTORY_COMPLETED_DESCRIPTOR_TAG:
                    ProcessPurchaseHistoryCompletedDesc(payload_ptr,bytes_processed);
                break;
            }
            bytes_processed += desc_len;
        }while(bytes_processed < payload_length);
    }
}

/*******************************************************************************
 *
 *  Function Name : ProcessPurchaseHistoryCompletedDesc
 *  Description   : extracts and posts the status to application
 *  Parameters    :payload_ptr          ptr to the payload data
 *                  bytes_processed     number of bytes processed
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/

static void ProcessPurchaseHistoryCompletedDesc(UBYTE *payload_ptr, unsigned int bytes_processed)
{
    PL_CA_GET_PURCHASE_HISTORY_COMPLETED purchase_history_complete = {0};

    purchase_history_complete.history_handle = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
    bytes_processed += 4;
    purchase_history_complete.history_status = payload_ptr[bytes_processed];
    bytes_processed++;
    purchase_history_complete.history_status_reason= payload_ptr[bytes_processed];
    bytes_processed++;
    purchase_history_complete.actual_buffer_size = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
    bytes_processed += 4;
    HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ProcessPurchaseHistoryCompletedDesc","history_handle:%u history_status : %u history_status_reason: %u actual_buffer_size :%u",
                                                    purchase_history_complete.history_handle,
                                                    purchase_history_complete.history_status,
                                                    purchase_history_complete.history_status_reason,
                                                    purchase_history_complete.actual_buffer_size
                                                    ));
    CaOsEventSendToApp(EV_CA_GET_PURCHASE_HISTORY_COMPLETED, &purchase_history_complete, sizeof(PL_CA_GET_PURCHASE_HISTORY_COMPLETED));

}
/*******************************************************************************
 *
 *  Function Name : CaConfigHandleCardStatus
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaConfigHandleCardStatus(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;

  do
  {
    /*Get the descriptor tag and length*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    if(desc_tag == CARD_STATUS_DESCRIPTOR_TAG)
    {
      /*Extract card params and send to APP*/
      ExtractCardStatusParams(payload_ptr, bytes_processed);
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;
  }
  while(bytes_processed < payload_length);
}

/*******************************************************************************
 *
 *  Function Name : CaConfigHandleModuleConfig
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaConfigHandleModuleConfig(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;
  PL_CA_PERSONAL_BIT personal_bit;

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    switch(desc_tag)
    {
      case VIEWING_CARD_CONFIG_DESCRIPTOR_TAG:
        /* VIEWING_CARD_CONFIG_DESCRIPTOR has a different structure for some projects.
         * This difference in structure can be found from the length of this descriptor.
         * So pass the length of the descriptor to ExtractViewingCardConfig */

        ExtractViewingCardConfig(payload_ptr, bytes_processed, desc_len);

       /* The following switch is introduced to disable event enquiry during “CA_EV_CA_MODULE_CONFIG?event.
        * This is regarding an issue with IPPV purchase data for DOXTV as CASM is always sending the
        * purchase info callback for all the events which was purchased earlier also. DOXTV is having
        * Purchase from DISK. This switch can be defined in DOXTV project defines and for the rest of the
        * projects it will not be defined, so CASM flow remains un-changed.
        * CQ:608979 */

#ifndef SKIP_EVENT_ENQ_FOR_PURCHASED_EVENTS

        /*
         * Because of a problem with the P2 card the verifier will not send
         * new viewing status under some circumstances.
         * So CASM must now refresh the current PPV options here
         */
        PpvOptionsUpdate();
#endif
        break;

      case SYSTEM_CONFIG_DESCRIPTOR_TAG:
        ExtractSystemConfig(payload_ptr, bytes_processed);
        break;

      case VERIFIER_CONFIG_DESCRIPTOR_TAG:
        ExtractVerifierConfig(payload_ptr, bytes_processed);
        break;

      case SUBSCRIBER_CONFIG_DESCRIPTOR_TAG:
        ExtractSubscriberConfig(payload_ptr, bytes_processed);
        break;

      case EXTENDED_CONFIG_INFO_DESCRIPTOR_TAG:
        ExtractExtendedConfig(payload_ptr, bytes_processed);
        break;

    case RECEIVER_ID_DESCRIPTOR_TAG:
            ExtractReceiverID(payload_ptr, bytes_processed);
        break;

    case CA_STB_LABEL_DESCRIPTOR_TAG: /* CA_STB_ID Descriptor */

         /* Extract the valid data for STB ID and CHIP ID and store it
         * in CA_STB_IDENTITY structure:g_CA_STB_ID_ex
         */
        ExtractCA_STB_ID(payload_ptr, bytes_processed);
        break;

    case MASTER_CARD_ID_DESCRIPTOR_TAG:  /* Master CARD ID for multi room*/
         ExtractMasterCardInfo(payload_ptr, bytes_processed);
         break;

    case VIEWING_ENABLER_DESCRIPTOR_TAG:
         ExtractViewingEnablerDescriptor(payload_ptr, bytes_processed,desc_len);
         break;

#ifdef GPRSM_USED
    case MW_VIEWING_PROBLEMS_DESCRIPTOR_TAG: /* GPRSM usage */
         ExtractMiddlewareProblemDescriptor(payload_ptr, bytes_processed);
         break;
#endif /*GPRSM_USED*/

        case SLOT_CHANGE_STATUS_DESCRIPTOR_TAG:
        ExtractSlotChangeStatusDescriptor(payload_ptr, bytes_processed);
        break;

      default:
        break;
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;

  }while(bytes_processed < payload_length);


    /*ULive01743393*/
    /*
      sometimes can't read zipcode after re-insert SC.
      because DL task will handle the event in parallel with MW task,
      the sync of these two tasks caused the issue,now it is serial.

      need set zipcode first, then get it, so send EV_CA_PERSONAL_BIT_MODIFIED event
      after ExtractSubscriberConfig.
    */

   /* Send the APP that the Personal bit may be modified so that APP can call
    * CaApi_ReadRegionBytes() to check if the personal bit has been modified
    * or not. In GTV project, this bit notification is required so that the
    * Pubs & Clubs icon can be displayed on screen
    */
    personal_bit.reserved = 0;
    CaOsEventSendToApp(EV_CA_PERSONAL_BIT_MODIFIED, &personal_bit, sizeof(PL_CA_PERSONAL_BIT));

}

/*******************************************************************************
 *
 *  Function Name : ExtractReceiverID
 *  Description   : Set's the receiverID global variable, using the passed in event descriptor
 *  Parameters    : payload_ptr - pointer to the descriptors location in the event payload
 *  Changes       : receiverID and payload_ptr
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractReceiverID(UBYTE *payload_ptr, unsigned int bytes_processed)
{
	f_receiverID = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
	#ifdef VGS
	memcpy(f_receiver_chip_ID,&payload_ptr[bytes_processed],RECEIVER_ID_LENGTH);
	#endif
#ifdef ENABLE_FTM_SUPPORT
	CORE_SetReceiverId(f_receiverID);
#endif
}


/*******************************************************************************
 *
 *  Function Name : ExtractCA_STB_ID
 *  Description   : Set's the STB ID and the CHIP ID in the globalvariable,
 *					using the passed
 *					in event descriptor
 *  Parameters    : payload_ptr - pointer to the descriptors location in
 *					the event payload
 *					bytes_processed - total bytes processed to retrieve the data
 *  Changes       : receiverID and payload_ptr
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractCA_STB_ID(UBYTE *payload_ptr, unsigned int bytes_processed)
{
	USHORT total_length = 0;

	/* Extract the STB ID information */
    g_CA_STB_ID_ex.num_stb_digits = payload_ptr[bytes_processed++];

	if(!((g_CA_STB_ID_ex.num_stb_digits) % 2))
	{
		total_length = g_CA_STB_ID_ex.num_stb_digits / 2;
	}
	else
	{
		total_length = (g_CA_STB_ID_ex.num_stb_digits / 2) + 1;
	}

    memcpy(g_CA_STB_ID_ex.ca_stb_id, &payload_ptr[bytes_processed], total_length);


	bytes_processed += total_length;


	/* Extract the CHIP ID information */
	g_CA_STB_ID_ex.num_chip_digits = payload_ptr[bytes_processed++];

	if(!((g_CA_STB_ID_ex.num_chip_digits) % 2))
	{
		total_length = g_CA_STB_ID_ex.num_chip_digits / 2;
	}
	else
	{
		total_length = (g_CA_STB_ID_ex.num_chip_digits / 2) + 1;
	}

    memcpy(g_CA_STB_ID_ex.ca_chip_id, &payload_ptr[bytes_processed], total_length);


#ifdef VGS
	memcpy(&(g_CA_STB_ID_ex.ca_chip_id[total_length]), f_receiver_chip_ID, RECEIVER_ID_LENGTH);
	g_CA_STB_ID_ex.num_chip_digits+=RECEIVER_ID_LENGTH*2; /*The number of chip digits = number of decimals (BCD) where 1 byte can store 2 digits*/
#endif
}

/*******************************************************************************
 *
 *  Function Name : GetReceiverID
 *  Description   : return the receiver ID
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
ULONG GetReceiverID(void)
{
	return(f_receiverID);
}


/*******************************************************************************
 *
 *  Function Name : ExtractCardStatusParams
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractCardStatusParams(UBYTE *payload_ptr, unsigned int bytes_processed)
{
    PL_CA_CARD_STATUS app_payload;
    UBYTE card_type;
    UBYTE card_status;
#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
    CA_ATTRIBUTE attribute = {0};
#endif

    /*Extract the payload*/
    card_type = payload_ptr[bytes_processed];
    bytes_processed++; /*only local copy*/
    card_status = payload_ptr[bytes_processed];

    DecodeJupiterCardType(card_type, &app_payload.card_type);
    DecodeJupiterCardStatus(card_status, &app_payload.card_status);



    /* Set diagnostic value */
    SetCaDiagnosticAttribute(DIAG_SMART_CARD_STATUS, (TAG)&app_payload.card_status);

#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
    if((CA_CARD_INSERTED == app_payload.card_status) ||
        (CA_CARD_REMOVED == app_payload.card_status))
    {
        CA_GetAttribute(CA_SMART_CARD_ID, &attribute);
#ifdef CA_DEBUG_CONFIG
        CaInfo("GCA: Info: card_status = %#X ca_smart_card_id = %#X", app_payload.card_status, attribute.ca_smart_card_id);
#endif
    }

#endif /* ENABLE_FACTORY_CARD_STREAMING_SUPPORT */

#ifdef CI_SUPPORT
    if(CORE_IsCardRequiredForCAM())
    {
        BOOLEAN cam_emm_enabled;

        /* Check the cam status in NVRAM */
        cam_emm_enabled=CheckCamEnablingStatus();

        /* Change the CAM enabling status depending upon the card status and the NVRAM state */
        if ( (app_payload.card_status == CA_CARD_READY) && (cam_emm_enabled == TRUE) )
        {
            /* Smart ready, we can enable the CAM */
            EnableCam(TRUE);
        }
        else
        {
             /* No smart card or wrong one or CAM not enabled by headend, disable the CAM */
            EnableCam(FALSE);
        }
    }
#endif

#ifdef BISS_SUPPORT
    if ( (app_payload.card_status == CA_CARD_INSERTED))
    {
        EnableBiss(TRUE);
    }
    else if (app_payload.card_status == CA_CARD_REMOVED)
    {
        EnableBiss(FALSE);
    }
#endif /* BISS_SUPPORT */

#ifdef CA_DEBUG_CONFIG
  CaInfo("GCA: Info: EV_CA_CARD_STATUS type = 0x%X status = 0x%X", app_payload.card_type, app_payload.card_status);
#endif

    if (app_payload.card_status == CA_CARD_READY)
    {
#ifdef MONITOR_SUBSCRIPTION_STATUS
        /* subscription status should be updated eveytime on card insertion,
           so that the actual subscription status value will be used rather the
           default one */
        UpdateSubscriptionStatus();
#endif
        ParsePMTOnSmartCardInsertion();
    }

    /*Notify user code that card status has changed*/
  CaUserNewCardStatus(app_payload.card_status);

  if(app_payload.card_status == CA_CARD_REMOVED)
  {
      CaResetViewingCardConfig();
      CaResetCardInfo();
  }

  /*Send to APP */
  CaOsEventSendToApp(EV_CA_CARD_STATUS, &app_payload, sizeof(PL_CA_CARD_STATUS));

}


/*******************************************************************************
 *
 *  Function Name : ExtractViewingCardConfig
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractViewingCardConfig(UBYTE *payload_ptr, unsigned int bytes_processed, UBYTE desc_len)
{
  PL_CA_CARD_VIEWING_CONFIG app_config_payload;
  PL_CA_CARD_PAIRED app_paired_payload;
  PL_CA_CARD_CONFIG_EX app_card_config_ex_pl;
  UBYTE card_paired;
  PL_CA_CARD_IMAGE_VERSION app_card_image_version;
  unsigned int initial_bytes_processed;

  initial_bytes_processed = bytes_processed;
  app_card_config_ex_pl.tag = CA_CARD_CONFIG_TYPE_1;
  /*Get the card Id (4 bytes long)*/
  app_config_payload.card_id = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  app_card_config_ex_pl.card_config.card_config_type1.card_id = app_config_payload.card_id;
/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: Card id information from vgc */
  app_config_payload.unchecked_card_id = app_config_payload.card_id;
/* END_IRIS_DATA_TMS_PAM */

  bytes_processed += 4;

  /* Set diagnostic value */
  SetCaDiagnosticAttribute(DIAG_SMART_CARD_ID, (TAG)&app_config_payload.card_id);

#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
    VGDRM_Support_UpdateCardIdForSAC4(app_config_payload.card_id);
#endif /* ENABLE_FACTORY_CARD_STREAMING_SUPPORT */

  /*Calculate and insert check digit on to end of card ID*/
  app_config_payload.card_id = GetCheckedCardId(app_config_payload.card_id);


  /*Get the subscriber Id (4 bytes long)*/
  app_config_payload.subscriber_id = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  app_card_config_ex_pl.card_config.card_config_type1.subscriber_id = app_config_payload.subscriber_id;
  bytes_processed += 4;

  /*Get the card paired field (1 byte long)*/
  card_paired = payload_ptr[bytes_processed];
  bytes_processed++;

  /*This Jupiter event is for the viewing card only*/
  app_config_payload.card_type = CA_VIEWING_CARD;
  app_card_config_ex_pl.card_config.card_config_type1.card_type = CA_VIEWING_CARD;

  /*Get Card_id_check_digit field*/
  app_card_config_ex_pl.card_config.card_config_type1.card_id_check_digit = payload_ptr[bytes_processed];
  bytes_processed++;

  CaUpdateViewingCardConfig(&app_config_payload);
  /*Send the APP the viewing card config event*/
  CaOsEventSendToApp(EV_CA_CARD_VIEWING_CONFIG, &app_config_payload, sizeof(PL_CA_CARD_VIEWING_CONFIG));

  CaUpdateCardInfo(&app_card_config_ex_pl);
  CaOsEventSendToApp(EV_CA_CARD_CONFIG_EX, &app_card_config_ex_pl, sizeof(PL_CA_CARD_CONFIG_EX));

#ifdef CA_DEBUG_CONFIG
  CaInfo("GCA: Info: EV_CA_CARD_VIEWING_CONFIG id = 0x%X sub_id = 0x%X type = 0x%X",
         app_config_payload.card_id,
         app_config_payload.subscriber_id,
         app_config_payload.card_type);
#endif

  app_card_config_ex_pl.tag   = CA_CARD_INFO_TAG;
  /* 1 byte 'card_authorized' field */
  app_card_config_ex_pl.card_config.card_info.card_authorised = payload_ptr[bytes_processed];
  bytes_processed++;

  /* 1 byte 'num_of_card_info_bytes' field */
  app_card_config_ex_pl.card_config.card_info.card_info_length = payload_ptr[bytes_processed];
  bytes_processed++;

  memset(app_card_config_ex_pl.card_config.card_info.info_bytes, 0x00, sizeof(app_card_config_ex_pl.card_config.card_info.info_bytes));
  /*  1 byte 'card_info_byte_1' field */
  app_card_config_ex_pl.card_config.card_info.info_bytes[0] =  payload_ptr[bytes_processed];
  bytes_processed++;

  app_card_config_ex_pl.card_config.card_info.card_paired = card_paired;

#ifdef GPRSM_USED
    /* Notify Core the smart card authorise status for GPRSM usecase: station list sending type(current station list, or committed station list in FTI) */
    GPRSMM_SetSmartCardAuthoriseStatus(app_card_config_ex_pl.card_config.card_info.card_authorised);
#endif /*GPRSM_USED*/

  CaUpdateCardInfo(&app_card_config_ex_pl);
  CaOsEventSendToApp(EV_CA_CARD_CONFIG_EX, &app_card_config_ex_pl, sizeof(PL_CA_CARD_CONFIG_EX));

#ifdef CA_DEBUG_CONFIG
  CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractViewingCardConfig","card_authorised = 0x%X card_paired=0x%X\n",
       app_card_config_ex_pl.card_config.card_info.card_authorised, app_card_config_ex_pl.card_config.card_info.card_paired));
#endif

  /*If card paired to the STB*/
  if(card_paired != 0)
  {
    /*This Jupiter event is for the viewing card only*/
    app_paired_payload.card_type = CA_VIEWING_CARD;

    /*Send the APP the card paired event*/
    CaOsEventSendToApp(EV_CA_CARD_PAIRED, &app_paired_payload, sizeof(PL_CA_CARD_PAIRED));

#ifdef CA_DEBUG_CONFIG
    CaInfo("GCA: Info: EV_CA_CARD_PAIRED card_type = 0x%X", app_paired_payload.card_type);
#endif

  }

  /* All the above bytes are supported by all verifiers. But the latest verifier supports
   * descriptor length of 15 bytes. Two extra bytes are added to send in 'current_image_version' */
  if ((desc_len - (bytes_processed - initial_bytes_processed)) >= CARD_IMAGE_VERSION_LENGTH )
  {
      /* The verifier supports 'current_image_version'. Extract the Card Image Version */
      app_card_image_version.current_image_version = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
      CaOsEventSendToApp(EV_CA_CARD_IMAGE_VERSION, &app_card_image_version, sizeof(PL_CA_CARD_IMAGE_VERSION));
#ifdef CA_DEBUG_CONFIG
    CaInfo("GCA: Info: EV_CA_CARD_IMAGE_VERSION current_image_version = 0x%X", app_card_image_version.current_image_version);
#endif
  }
  /*Notify the Ca Table handler of this card id TBD*/
}


/*******************************************************************************
 *
 *  Function Name : ExtractSystemConfig
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractSystemConfig(UBYTE *payload_ptr, unsigned int bytes_processed)
{
  PL_CA_SYSTEM_CONFIG app_payload;

  /*Get the ca system ID (2 bytes long)*/
  app_payload.ca_system_id = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;

  /*Get the si filtering field (2 bytes long)*/
  app_payload.si_filtering = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;

#ifdef VG_SESSION_SUPPORT
  /* Set ca_system_id value*/
  SetCASystemId(app_payload.ca_system_id);
#endif /* VG_SESSION_SUPPORT */

  /* Set diagnostic value */
  SetCaDiagnosticAttribute(DIAG_SI_FILTERING, (TAG)&app_payload.si_filtering);

  /*Send the APP the viewing card config event*/
  CaOsEventSendToApp(EV_CA_SYSTEM_CONFIG, &app_payload, sizeof(PL_CA_SYSTEM_CONFIG));

#ifdef CA_DEBUG_CONFIG
  CaInfo("GCA: Info: EV_CA_SYSTEM_CONFIG ca_system_id = 0x%X si_filtering = 0x%X",
          app_payload.ca_system_id,
          app_payload.si_filtering);
#endif

}

/*******************************************************************************
 *
 *  Function Name : ExtractVerifierConfig
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractVerifierConfig(UBYTE *payload_ptr, unsigned int bytes_processed)
{
  PL_CA_VERSION app_payload;

  /*Get the ca api version (2 bytes long)*/
  app_payload.ca_api_version = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;

  /*Send the APP the ca api version event*/
  CaOsEventSendToApp(EV_CA_VERSION, &app_payload, sizeof(PL_CA_VERSION));

#ifdef CA_DEBUG_CONFIG
  CaInfo("GCA: Info: EV_CA_VERSION version = 0x%X ", app_payload.ca_api_version);
#endif

}

/*******************************************************************************
 *
 *  Function Name : ExtractSubscriberConfig
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractSubscriberConfig(UBYTE *payload_ptr, unsigned int bytes_processed)
{
  PL_CA_REGION_CONFIG app_payload;
  USHORT new_currency_id;

  /*Get Region code (1 byte)*/
  app_payload.region_code = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get the DVB country code (3 bytes long)*/
  memcpy(app_payload.country_code, &payload_ptr[bytes_processed], 3);
  bytes_processed +=3;

  /*Get the currency ID (2 bytes long)*/
  new_currency_id = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed +=2;

  /* Get the zip code (8 bytes long) */
  memcpy(app_payload.zipcode, &payload_ptr[bytes_processed], 8);

  /*Only if curency ID has changed*/
  if(f_currency_info.currency_id != new_currency_id)
  {
    f_currency_info.currency_id = new_currency_id;

    /*Schedule the acquisition of  the currency table*/
    CaTableEnableMultiPricingTable(new_currency_id);
  }

  /*Send the APP the region event*/
  CaOsEventSendToApp(EV_CA_REGION_CONFIG, &app_payload, sizeof(PL_CA_REGION_CONFIG));

#ifdef CA_DEBUG_CONFIG
  CaInfo("GCA: Info: EV_CA_REGION_CONFIG region = 0x%X country = %c%c%c currency = 0x%X",
          app_payload.region_code,
          app_payload.country_code[0],
          app_payload.country_code[1],
          app_payload.country_code[2],
          new_currency_id);
#endif

}

/*******************************************************************************
 *
 *  Function Name : ExtractExtendedConfig
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractExtendedConfig(UBYTE *payload_ptr, unsigned int bytes_processed)
{
  PL_CA_EXTENDED_CONFIG app_payload;

  /*Get the ca api version (2 bytes long)*/
  app_payload.info = payload_ptr[bytes_processed];

  /*Send the APP the ca extended info event*/
  CaOsEventSendToApp(EV_CA_EXTENDED_CONFIG, &app_payload, sizeof(PL_CA_EXTENDED_CONFIG));

#ifdef CA_DEBUG_CONFIG
  CaInfo("GCA: Info: PL_CA_EXTENDED_CONFIG info_byte = 0x%X ", app_payload.info);
#endif
}


/*******************************************************************************
 *
 *  Function Name : DecodeJupiterCardType
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DecodeJupiterCardType(UBYTE jcard_type, UBYTE *card_type)
{
  switch(jcard_type)
  {
    case VIEWING_CARD:
      *card_type = CA_VIEWING_CARD;
      break;
    case INTERACTIVE_CARD:
      *card_type = CA_INTERACTIVE_CARD;
      break;
    case AUXILIARY_CARD:
      *card_type = CA_AUXILIARY_CARD;
      break;
    case OLD_VIEWING_CARD:
      *card_type = CA_OLD_VIEWING_CARD;
      break;
    default:
      *card_type = CA_VIEWING_CARD;
      CaAssert(CA_CONFIG_UNKNOWN_CARD_TYPE_ERROR);
      break;
  }
}

/*******************************************************************************
 *
 *  Function Name : DecodeJupiterCardStatus
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DecodeJupiterCardStatus(UBYTE jcard_status, UBYTE *card_status)
{
  BOOLEAN cancelPpvTimer = TRUE;
  switch(jcard_status)
  {
    case CARD_REMOVED:
      *card_status = CA_CARD_REMOVED;
      break;
    case CARD_READY:
      *card_status = CA_CARD_READY;
      cancelPpvTimer = FALSE;
      break;
    case CARD_FAILURE:
      *card_status = CA_CARD_FAILURE;
      break;
    case CARD_INVALID:
      *card_status = CA_CARD_INVALID;
      break;
    case CARD_CLOSED:
      *card_status = CA_CARD_CLOSED;
      break;
    case CARD_TRANSITION:
      *card_status = CA_CARD_IN_TRANSITION;
      break;
    case CARD_INSERTED:
      *card_status = CA_CARD_INSERTED;
      cancelPpvTimer = FALSE;
      break;
    case VGS_DNS_ERROR:
      *card_status = CA_VGS_DNS_ERROR;
      break;
    case VGS_DHCP_ERROR:
        *card_status = CA_VGS_DHCP_ERROR;
        break;
    case VGS_HW_ERROR:
        *card_status = CA_VGS_HW_ERROR;
        break;
    case VGS_FIRST_REG_ERROR:
        *card_status =CA_VGS_FIRST_REG_ERROR;
        break;
    case VGS_SECOND_REG_ERROR:
        *card_status =CA_VGS_SECOND_REG_ERROR;
        break;
    case VGS_SENDING_DATA_ERROR:
            *card_status =CA_VGS_SENDING_DATA_ERROR;
        break;
    case VGS_UNKNOWN_STB_ERROR:
        *card_status =CA_VGS_UNKNOWN_STB_ERROR;
        break;
    case VGS_PUBID_NOT_EXIST_IN_EMMG:
        *card_status =CA_VGS_PUBID_NOT_EXIST_IN_EMMG;
        break;
    case VGS_PUBID_NOT_ACTIVE_IN_EMMG:
        *card_status =CA_VGS_PUBID_NOT_ACTIVE_IN_EMMG;
        break;
    case VGS_EMMG_COMM_ERROR:
        *card_status =CA_VGS_EMMG_COMM_ERROR;
        break;
    case VGS_INVALID_DNONCE:
        *card_status =CA_VGS_INVALID_DNONCE;
        break;
    case VGS_NO_VGS_SERVER:
        *card_status =CA_VGS_NO_VGS_SERVER;
        break;
    case VGS_ERROR_IN_VGS_SERVER:
        *card_status =CA_VGS_ERROR_IN_VGS_SERVER;
        break;
    case VGS_INVALID_REQUEST_FORMAT:
        *card_status =CA_VGS_INVALID_REQUEST_FORMAT;
        break;
    case VGS_BAD_SIGNATURE:
        *card_status =CA_VGS_BAD_SIGNATURE;
        break;
    case VGS_PUBID_NOT_EXIST_IN_VGS:
        *card_status =CA_VGS_PUBID_NOT_EXIST_IN_VGS;
        break;
    case CARD_IDL:
        *card_status =CA_CARD_IDL;
        break;
    case VGS_SERVER_BUSY:
        *card_status =CA_VGS_SERVER_BUSY;
        break;
    case VGS_PUBID_DELETED:
        *card_status =CA_VGS_PUBID_DELETED;
        break;
    default:
      CaAssert(CA_CONFIG_UNKNOWN_CARD_STATUS_ERROR);
      *card_status = CA_CARD_FAILURE;
      break;
  }
  if (cancelPpvTimer == TRUE)
  {
    PpvCancelOptionsUpdateTimer();
  }
}

/*******************************************************************************
 *
 *  Function Name : ExtractMasterCardInfo
 *  Description   : Extracts the Master CARD ID and Check digit information
 *                  in the CA_EV_CA_MODULE_CONFIG event
 *  Parameters    : payload_ptr - pointer to the descriptors location in
 *                  the event payload
 *                  bytes_processed - total bytes processed to retrieve the data
 *  Changes       : payload_ptr
 *  Returns       : none
 *
 ******************************************************************************/
static void ExtractMasterCardInfo(UBYTE *payload_ptr, unsigned int bytes_processed)
{


      /**********************************************************************
       * MASTER_CARD_ID_DESCRIPTOR format
       * Syntax                                       Length    Treat as
       *                                              in bytes
       * master_card_id_descriptor(){
       * descriptor_tag                                 1        unsigned char
       * descriptor_length                              1        unsigned char
       * Master card ID                                 4        unsigned int
       * Master card ID Check Digit                     1        unsigned char
      ***********************************************************************/

      PL_CA_MASTER_SLAVE_DETAILS app_payload;

      app_payload.master_card_id = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
      bytes_processed += 4;
      app_payload.mater_card_id_check_digit = payload_ptr[bytes_processed];
      bytes_processed++;

      /*Send the APP the master slave details event*/
      CaOsEventSendToApp(EV_CA_MASTER_SLAVE_DETAILS, &app_payload, sizeof(PL_CA_MASTER_SLAVE_DETAILS));

#ifdef CA_DEBUG_CONFIG

        CaInfo("GCA: Info: EV_CA_MASTER_SLAVE_DETAILS master card id = 0x%X Check digit = 0x%X",
                app_payload.master_card_id, app_payload.mater_card_id_check_digit );
#endif

}

/* ULive00974550 - Low Balance OSD Implementation */

/*******************************************************************************
 *
 *  Function Name : ExtractViewingEnablerDescriptor
 *  Description   : Extracts the expiration date from CA_EV_CA_MODULE_CONFIG event
 *  Parameters    : payload_ptr - pointer to the descriptors location in
 *                  the event payload
 *                  bytes_processed - total bytes processed to retrieve the data
                    desc_len - Length of the descriptor
 *  Changes       : payload_ptr
 *  Returns       : none
 *
 ******************************************************************************/
static void ExtractViewingEnablerDescriptor(UBYTE *payload_ptr,
					unsigned int bytes_processed, UBYTE desc_length)
{

    /**********************************************************************
    * VIEWING_ENABLER_DESCRIPTOR format
    * Syntax                              Length    Treat as
    *                                     in bytes
    * VIEWING_ENABLER_DESCRIPTOR
    * {
    *    descriptor_tag                     1   unsigned char
    *    descriptor_length                  1   unsigned char
    *    data_block_size                    1   unsigned char
    *
    *    for i = (1 to enablers number)     Loop
    *    {
    *        enabler_type                   1   unsigned char
    *        flags                          1   unsigned char
    *        expiration_date                12  Date/Time format
    *    }
    * }
    ***********************************************************************/

    UBYTE data_block_size = 0;
    UBYTE desc_loop_count = 0;
    UBYTE enabler_type = 0;
    BOOLEAN fta_enabler_status = 0;

    data_block_size = payload_ptr[bytes_processed];
    bytes_processed++;

#ifdef CA_DEBUG_CONFIG
	CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractViewingEnablerDescriptor",
	"desc length = %x data block size : %x No of loops = %d \n",desc_length, data_block_size, ((desc_length - 1) / data_block_size)));
#endif

    /* No of loops depend on (desc length - 1(size of data block size)) / length of data block size */
    for (desc_loop_count = 0;
         desc_loop_count < ((desc_length - 1) / data_block_size);
         desc_loop_count++)
    {
        enabler_type = payload_ptr[bytes_processed];
        bytes_processed++;

#ifdef CA_DEBUG_CONFIG

		CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractViewingEnablerDescriptor",
			" enabler_type = 0x%X loop index = %d \n",enabler_type, desc_loop_count));
#endif

        switch (enabler_type)
        {
            case OPPV_LOW_BALANCE_ENABLER:
            {
                PL_CA_VIEWING_ENABLER_DESCRIPTOR app_payload = {0,0,0};

                app_payload.enabler_type = enabler_type;
                app_payload.flags = payload_ptr[bytes_processed];
                bytes_processed++;

				app_payload.expiration_date = ConvertJupiterDateTimeToSecondsSince1970(&payload_ptr[bytes_processed]);
                bytes_processed += VIEWING_ENABLER_DESC_EXPIRATION_DATE_LENGTH;

#ifdef CA_DEBUG_CONFIG

				CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractViewingEnablerDescriptor",
					" expiration_date = 0x%X\n", app_payload.expiration_date));

#endif
                /* This event will be posted to application on bootup and on smart card reinsertion */
                /* Send the low balance enabler event */
                (void)CaOsEventSendToApp(EV_CA_OPPV_LOW_BALANCE_ENABLER, &app_payload, sizeof(PL_CA_VIEWING_ENABLER_DESCRIPTOR));

            }
            break;

            /*CQ1503294-Supporting of FTA Enbler functionality in CASM */
            case TP_VIEWING_ENABLER:
            {
                fta_enabler_status = ((payload_ptr[bytes_processed] & 0x80) >> 7);/* bit 7 contains the FTA enabler status */
                bytes_processed += VIEWING_ENABLER_DESC_EXPIRATION_DATE_LENGTH;

                /* This event will be posted to application on bootup and on smart card reinsertion */
                /* Send the TP Viewing enabler event */
                (void)CaOsEventSendToApp(EV_CA_TP_VIEWING_ENABLER_STATUS, (void*)&fta_enabler_status, sizeof(BOOLEAN));
            }
            break;

            case PHONE_SLOT_VIEWING_ENABLER:
            {
                PL_CA_VIEWING_ENABLER_DESCRIPTOR app_payload = {0,0,0};

                app_payload.enabler_type = enabler_type;
                app_payload.flags = payload_ptr[bytes_processed];
                bytes_processed++;

				app_payload.expiration_date = ConvertJupiterDateTimeToSecondsSince1970(&payload_ptr[bytes_processed]);
                bytes_processed += VIEWING_ENABLER_DESC_EXPIRATION_DATE_LENGTH;

#ifdef CA_DEBUG_CONFIG

				CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractViewingEnablerDescriptor",
					" expiration_date = 0x%X\n", app_payload.expiration_date));

#endif
                /* This event will be posted to application on bootup and on smart card reinsertion */
                /* Send the phone slot viewing enabler event */
                (void)CaOsEventSendToApp(EV_CA_PHONE_SLOT_VIEWING_ENABLER, &app_payload, sizeof(PL_CA_VIEWING_ENABLER_DESCRIPTOR));
             }
            break;

            default:
            break;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ExtractSlotChangeStatusDescriptor
 *  Description   : Extracts the slot status change descriptor
 *                  in the CA_EV_CA_MODULE_CONFIG event
 *  Parameters    : payload_ptr - pointer to the descriptors location in
 *                  the event payload
 *                  bytes_processed - total bytes processed to retrieve the data
 *  Changes       : payload_ptr
 *  Returns       : none
 *
 ******************************************************************************/
static void ExtractSlotChangeStatusDescriptor(UBYTE *payload_ptr, unsigned int bytes_processed)
{
    UBYTE slot_count = 0;
    CA_EVENT_SLOT_TYPE_VERSION_INFO app_payload = {0};
    app_payload.number_of_slots = payload_ptr[bytes_processed];
    bytes_processed++;

    if(app_payload.number_of_slots > CA_MAX_CARD_SLOT_TYPES)
        app_payload.number_of_slots = CA_MAX_CARD_SLOT_TYPES;

    for (slot_count ; slot_count < app_payload.number_of_slots; slot_count++)
    {
        app_payload.slot_status_data[slot_count].slot_type = payload_ptr[bytes_processed];
        bytes_processed++;
        app_payload.slot_status_data[slot_count].version_number = payload_ptr[bytes_processed];
        bytes_processed++;
    }
    (void)CaOsEventSendToApp(EV_CA_SLOT_TYPE_VERSION_CHANGE, &app_payload, sizeof(CA_EVENT_SLOT_TYPE_VERSION_INFO));

    return;
}

#ifdef GPRSM_USED
/*******************************************************************************
 *
 *  Function Name : ExtractMiddlewareProblemDescriptor
 *  Description   : Extracts the middleware problem descriptor
 *                  in the CA_EV_CA_MODULE_CONFIG event
 *  Parameters    : payload_ptr - pointer to the descriptors location in
 *                  the event payload
 *                  bytes_processed - total bytes processed to retrieve the data
 *  Changes       : payload_ptr
 *  Returns       : none
 *
 ******************************************************************************/
static void ExtractMiddlewareProblemDescriptor(UBYTE *payload_ptr, unsigned int bytes_processed)
{
  /**********************************************************************
    * Middleware Problem Descriptor (0x78)

    * MW_PROBLEM_DESCRIPTOR  {
    * descriptor_tag  1   unsigned char
    * descriptor_length   1   unsigned char
    * MW generated exception  1   Will be 0 if not specified differently.
    * Problems byte   1   unsigned char
    * }

    * Table : Middleware Problems Byte
    * Bit Meaning Comments
    * Bit 0   =1  GSM ID mismatch
    * Bit 1   =1  Stations list mismatch
    * Bit 2   =1  Stations list empty
    * Bit 3   = 1 GPRSM signature check failed
    * Bit 4   Reserved
    * Bit 5   Spare
    * Bit 6   Spare
    * Bit 7   Spare
    ***********************************************************************/

    PL_CA_MIDDLEWARE_PROBLEM app_payload;
    app_payload.mw_generated_exception = payload_ptr[bytes_processed];/* Equal to 0 if not specified differently */
    bytes_processed++;

    app_payload.problem_byte= payload_ptr[bytes_processed];
    bytes_processed++;

    /*Send the APP the middleware problem event*/
    CaOsEventSendToApp(EV_CA_MIDDLEWARE_PROBLEM, &app_payload, sizeof(PL_CA_MIDDLEWARE_PROBLEM));

#ifdef CA_DEBUG_CONFIG
    CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractMiddlewareProblemDescriptor",
        "EV_CA_MIDDLEWARE_PROBLEM mw_generated_exception = 0x%X Check digit = 0x%X",
    app_payload.mw_generated_exception, app_payload.mw_generated_exception));
#endif

}
#endif /*GPRSM_USED*/

#ifdef ENABLE_HEP_SUPPORT
void ProcessChipID(CA_STB_IDENTITY_EX *ca_stb_identity_ex)
{
    SHORT idx = 0;
    ULONG pow_10 = 1;
    ULONG chip_id = 0;

    for(idx = 4; idx >= 0; idx--)
    {
        chip_id += (ca_stb_identity_ex->ca_chip_id[idx] & 0xF) * pow_10;
        ca_stb_identity_ex->ca_chip_id[idx] >>= 4;/* next nibble */
        pow_10 *= 10;    /* next power of ten */
        chip_id += (ca_stb_identity_ex->ca_chip_id[idx] & 0xF) * pow_10;
        pow_10 *= 10;    /* next power of ten */
    }
    if(chip_id & CHIP_ID_OFFSET )
    {
        /* VGV has provided the STB ID  need to convert to chip id */
        chip_id -= CHIP_ID_OFFSET;
    }

    ca_stb_identity_ex->chip_checkdigit = ca_stb_identity_ex->ca_chip_id[CHECK_DIGIT_IDX];

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessChipID", " chip ID = 0x%X\n", chip_id));
    (void)ConvertBigEndienULongToFourBytes (ca_stb_identity_ex->ca_chip_id, &chip_id);
    ca_stb_identity_ex->num_chip_digits = MAX_CHIP_ID_LEN;
}
#endif


void ProcessStbChipID(CA_STB_IDENTITY_INFO *ca_stb_identity_info)
{
    UBYTE stb_id_length = 5;
    ULONG stb_chip_id   = 0;

    CA_ConvertBCDToDecimal( &(ca_stb_identity_info->ca_stb_identity_ex.ca_chip_id[0]),
                             stb_id_length, &stb_chip_id );

    if(stb_chip_id & CHIP_ID_OFFSET )
    {
        /* VGV has provided the STB ID  need to convert for the chip id*/
        ca_stb_identity_info->stb_id  = stb_chip_id;
        ca_stb_identity_info->chip_id = stb_chip_id - CHIP_ID_OFFSET;
    }
    else
    {
        /* VGV has provided the Chip ID */
        ca_stb_identity_info->stb_id  = stb_chip_id + CHIP_ID_OFFSET;
        ca_stb_identity_info->chip_id = stb_chip_id;
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessStbChipID", " chip ID = %lu stb_id = %lu\n", ca_stb_identity_info->chip_id, ca_stb_identity_info->stb_id));
}


void CaUpdateViewingCardConfig(PL_CA_CARD_VIEWING_CONFIG *app_config_payload)
{
    UBYTE err;

    OSSemPend(ca_sem, 0, &err);
    g_card_viewing_config.card_id = app_config_payload->card_id;
    g_card_viewing_config.subscriber_id = app_config_payload->subscriber_id;
    g_card_viewing_config.card_type = app_config_payload->card_type;
/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: Card id information from vgc */
    g_card_viewing_config.unchecked_card_id = app_config_payload->unchecked_card_id;
/* END_IRIS_DATA_TMS_PAM */
    OSSemPost(ca_sem);
}

void CaUpdateCardInfo(PL_CA_CARD_CONFIG_EX *app_card_config_ex_pl)
{
    UBYTE err;
    int i;

    OSSemPend(ca_sem, 0, &err);
    g_card_info.card_authorised = app_card_config_ex_pl->card_config.card_info.card_authorised;
    g_card_info.card_paired = app_card_config_ex_pl->card_config.card_info.card_paired;
    g_card_info.card_info_length = app_card_config_ex_pl->card_config.card_info.card_info_length;
    g_card_info.valid = TRUE;
    for(i=0; i<CA_MAX_CARD_INFO_BYTES; i++)
    {
        g_card_info.info_bytes[i] = app_card_config_ex_pl->card_config.card_info.info_bytes[i];
    }
    OSSemPost(ca_sem);
}

void CaResetViewingCardConfig(void)
{
    UBYTE err;

    OSSemPend(ca_sem, 0, &err);
    g_card_viewing_config.card_id = 0;
    g_card_viewing_config.subscriber_id = 0;
    g_card_viewing_config.card_type = 0;
    OSSemPost(ca_sem);
}

void CaResetCardInfo(void)
{
    UBYTE err;

    OSSemPend(ca_sem, 0, &err);
    g_card_info.card_authorised = FALSE;
    g_card_info.card_paired = FALSE;
    g_card_info.card_info_length = 0;
    g_card_info.valid = FALSE;
    OSSemPost(ca_sem);
}

GCA_STATUS CaGetCardInfo(CA_EVENT_INFO_CARD_INFO *card_info)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    int i;
    UBYTE err;

    if(card_info != NULL)
    {
        OSSemPend(ca_sem, 0, &err);
        card_info->card_authorised = g_card_info.card_authorised;
        card_info->card_paired = g_card_info.card_paired;
        card_info->card_info_length = g_card_info.card_info_length;
        card_info->valid = g_card_info.valid;
        for(i=0; i<CA_MAX_CARD_INFO_BYTES; i++)
        {
            card_info->info_bytes[i] = g_card_info.info_bytes[i];
        }
        OSSemPost(ca_sem);
        status = GCA_OK;
    }
    return status;
}

GCA_STATUS CaGetCardViewingConfigInfo(CA_EVENT_INFO_CARD_VIEWING_CONFIG *card_viewing_config)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    UBYTE err;

    if(card_viewing_config != NULL)
    {
        OSSemPend(ca_sem, 0, &err);
        card_viewing_config->card_id = g_card_viewing_config.card_id;
        card_viewing_config->subscriber_id = g_card_viewing_config.subscriber_id;
        card_viewing_config->card_type = g_card_viewing_config.card_type;
/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: Card id information from vgc */
        card_viewing_config->unchecked_card_id = g_card_viewing_config.unchecked_card_id;
/* END_IRIS_DATA_TMS_PAM */

        OSSemPost(ca_sem);
        status = GCA_OK;
    }
    return status;
}

