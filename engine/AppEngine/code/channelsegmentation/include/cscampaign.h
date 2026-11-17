/*********************************************************************************
*           Copyright (c) 2024       : NDS - News Digital Systems                *
*                                                                                *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                 *
**********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.          *
* without whose prior written permission its contents must not be published,     *
* adapted or reproduced in any form or disclosed or issued to any third party.   *
******************************************************************************   *
*                                                                                *
*  Project Name             :  AppEngine                                         *
*  Task/Module Name         :  Campaign Parser for channel segmentation          *
*  File Name                :  cscampaign.h                                      *
*  Author                   :  Basavantakumar                                    *
*  Originated               :                                                    *
*                                                                                *
*  Description              : Campaign interface for channel segmentation module *
*                                                                                *
**********************************************************************************
*                                                                                *
*  Last Modification  (Ref. PVCS for Modification History)                       *
*  -------------------------------------------------------                       * 
*                                                                                *
**********************************************************************************/
#ifndef _CSCAMPAIGN_H_
#define _CSCAMPAIGN_H_

#define PROMO_TXT_MAX_LANGUAGE_SUPPORTED (7)
#define PROMO_TXT_MAX_PROFILE_ID_SUPPORTED (20)

#define CAMPAIGN_SCHEMA_VERSION_1 (0x01)
#define CAMPAIGN_SCHEMA_VERSION_2 (0x02)
#define CAMPAIGN_RECORD_TYPE (0xFB)
#define CAMPAIGN_BINARY_HEADER_SIZE (12)

/************ Enums definations ******************************/

typedef enum _CAMPAIGN_HEADER_FIELD
{
    CAMPAIGN_HEADER_FIELD_RECORD_TYPE,
    CAMPAIGN_HEADER_FIELD_VERSION,
    CAMPAIGN_HEADER_FIELD_CREATION_DATE,
    CAMPAIGN_HEADER_FIELD_EXPIRATION_DATE,
    CAMPAIGN_HEADER_FIELD_SCHEMA
}CAMPAIGN_HEADER_FIELD;

typedef enum _CAMPAIGN_DATA_FIELDS
{
    CAMPAIGN_DATA_FIELDS_SERVICE_ID = 0x01,
    CAMPAIGN_DATA_FIELDS_START_TIME = 0x02,
    CAMPAIGN_DATA_FIELDS_END_TIME = 0x03,
    CAMPAIGN_DATA_FIELDS_PROFILE_ID = 0x04,
    CAMPAIGN_DATA_FIELDS_AUDIO = 0x05,
    CAMPAIGN_DATA_FIELDS_PROMOTEXT = 0x06,
    CAMPAIGN_DATA_FIELDS_LOCALIZED_TEXTS = 0x07,
    CAMPAIGN_DATA_FIELDS_SHOW_BALANCE = 0x08,
    CAMPAIGN_DATA_FIELDS_SHOW_DUE_DATE = 0x09
}CAMPAIGN_DATA_FIELDS;

typedef enum  _STORAGE_TYPE
{
    STORAGE_TYPE_FFS,
    STORAGE_TYPE_RAM
} STORAGE_TYPE;

typedef enum _CS_CAMPAIGN_UPDATE_RESULT
{
    CS_CAMPAIGN_REJECTED,
    CS_CAMPAIGN_UNCHANGED,
    CS_CAMPAIGN_UPDATED
} CS_CAMPAIGN_UPDATE_RESULT;

/********************* structures *****************************/
typedef struct _PROFILE_ID
{
    UBYTE num_profiles;
    UBYTE *profile_ids;
}PROFILE_ID;

typedef struct _CAMPAIGN_HEADER
{
    UBYTE record_type;
    USHORT version;
    ULONG expiration_date;
    UBYTE schema;
}CAMPAIGN_HEADER;

typedef struct _SERVICE_CAMPAIGNS
{
    USHORT service_id;
    ULONG start_time;
    ULONG end_time;
    ISO639 audio_lang;
    PROFILE_ID applicable_profile_id;
}SERVICE_CAMPAIGNS;

typedef struct _CAMPAIGN_SCRIPTS
{
    UBYTE num_subs_indexs;
    USHORT *subs_index_srvs;
    USHORT num_serv_campaigns;
    SERVICE_CAMPAIGNS *serv_cpgns;
}CAMPAIGN_SCRIPTS;

typedef struct _LOCALIZED_TEXTS
{
    ISO639 lang_code;
    USHORT ltext_len;
    UBYTE *ltext_str;
}LOCALIZED_TEXTS;

typedef struct _CAMPAIGN_PROMO_BLOCK
{
    USHORT promo_text_block_size;
    ULONG start_time;
    ULONG end_time;
    UBYTE num_profile_ids;
    UBYTE *profile_ids_start_ptr;
    UBYTE num_localized_texts;
    UBYTE *localized_texts_start_ptr;
    BOOLEAN show_balance;
    BOOLEAN show_due_date;
}CAMPAIGN_PROMO_BLOCK;

/* Parsing failure leaves result REJECTED. Persistence failure after acceptance
 * leaves result UPDATED and the accepted RAM cache available for use/retry.
 * UNCHANGED preserves the loaded core/promo caches and must not persist input.
 * Rejected core replacements retain the previously committed Campaign tree.
 * Service-campaign fields are singleton; duplicate tags are rejected. */

/* Read stored FFS data at boot unless a live RAM-derived cache is loaded.
 * This wrapper owns and releases its file buffer after parsing. */
STATUS CSCAMPAIGN_ProcessStoredCampaignFile(_out_ CS_CAMPAIGN_UPDATE_RESULT *result);

/* Read acquired RAM data, parse and conditionally persist UPDATED data to FFS.
 * This wrapper owns/releases the input buffer after parsing and persistence.
 * Pending persistence forces full validation on redelivery; failed persistence
 * retains the accepted RAM cache and pending state. MHC cleanup stays external. */
STATUS CSCAMPAIGN_ProcessAcquiredCampaignData(_out_ CS_CAMPAIGN_UPDATE_RESULT *result);

/* Clear pending only after the accepted RAM campaign is stored in FFS. */
void CSCAMPAIGN_ConfirmCampaignPersisted(void);

/**********************************************************************/
/* Function: CSCAMPAIGN_IsEnhancedSegmentedservice                    */
/*                                                                    */
/* Description:function to check passed service_id is signalled as    */
/*             enhanced segmented service using linear lookup        */
/*                                                                    */
/* Parameters: service_id                                             */
/* Return    : BOOLEAN TRUE/FALSE                                     */
/**********************************************************************/
BOOLEAN CSCAMPAIGN_IsEnhancedSegmentedservice(_in_ USHORT service_id);

/**********************************************************************/
/* Function: CSCAMPAIGN_GetSwitchedServiceCampaign                    */
/*                                                                    */
/* Description:function to get switched service camapaign info        */
/*                                                                    */
/* Parameters: _in_ seg_service_id                                    */
/*             _in_ profile_id_list                                   */
/*             _out _ switched_campaign                               */
/* Return    : BOOLEAN TRUE/FALSE                                     */
/**********************************************************************/
BOOLEAN CSCAMPAIGN_GetSwitchedServiceCampaign(_in_ USHORT seg_service_id,
    _in_ CS_PROFILE_ID_LIST *profile_id_list, _out_ SERVICE_CAMPAIGNS *switched_campaign);

/**********************************************************************/
/* Function: CSCAMPAIGN_GetCampaignFileInfo                           */
/*                                                                    */
/* Description: reports cached version, or stored file presence using */
/*              a bounded header read without loading the file body. */
/*              Without parsed data, version remains 0xFFFF.         */
/*                                                                    */
/* Parameters: OUT version                                            */
/*             OUT file_name                                          */
/* Return    :STATUS - OK/NOT_OK                                      */
/**********************************************************************/
STATUS CSCAMPAIGN_GetCampaignFileInfo(_out_ USHORT *version,
    _out_ UBYTE *file_name);

/**********************************************************************/
/* Function: CSCAMPAIGN_GetSchemaVersion                              */
/*                                                                    */
/* Description: return the schema version of the parsed campaign.     */
/*                                                                    */
/* Parameters: _out_ schema_version                                   */
/* Return    : STATUS - OK/NOT_OK                                     */
/**********************************************************************/
STATUS CSCAMPAIGN_GetSchemaVersion(_out_ UBYTE *schema_version);


/**********************************************************************/
/* Function: CSCAMPAIGN_ParsePromoBlockAndPopulateData                  */
/*                                                                    */
/* Description: parse cached promo binary data and populate the fixed  */
/*             array with applicable-profile matches and blocks with   */
/*             no profile IDs, without allocating block storage.       */
/*                                                                    */
/* Parameters: void                                                   */
/* Return    : void                                                   */
/**********************************************************************/
void CSCAMPAIGN_ParsePromoBlockAndPopulateData(void);

/**********************************************************************/
/* Function: CSCAMPAIGN_GetPromoTextInfo                              */
/*                                                                    */
/* Description:function to get campaign promo text information        */
/*             matching the applicable profiles and box language      */
/*                                                                    */
/* Parameters: _in_ box_language                                      */
/*             _out_ campaign_promotext_info                          */
/* Return    : STATUS - OK/NOT_OK                                     */
/**********************************************************************/
STATUS CSCAMPAIGN_GetPromoTextInfo(_in_ const ISO639 *box_language,
    _out_ CAMPAIGN_PROMOTEXT_INFO *campaign_promotext_info);

#endif /*_CSCAMPAIGN_H_*/
