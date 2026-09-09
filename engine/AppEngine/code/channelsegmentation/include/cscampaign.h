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
    CAMPAIGN_DATA_FIELDS_AUDIO = 0x05
}CAMPAIGN_DATA_FIELDS;

typedef enum  _STORAGE_TYPE
{
    STORAGE_TYPE_FFS,
    STORAGE_TYPE_RAM
} STORAGE_TYPE;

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

typedef struct _SERVICE_CAMPAIGN_SCRIPTS
{
    UBYTE num_enhanced_seg_srvs;
    USHORT *enhanced_seg_srvs;
    USHORT num_serv_campaigns;
    SERVICE_CAMPAIGNS *serv_campaigns;
}SERVICE_CAMPAIGN_SCRIPTS;

/**********************************************************************/
/* Function: CSCAMPAIGN_GenerateSegmentedserviceList                  */
/*                                                                    */
/* Description:function to parse campaign file and get enhananced     */
/*             segmented service list                                 */
/*                                                                    */
/* Parameters: _in_ storage_type                                      */
/* Return    : STATUS                                              */
/**********************************************************************/
STATUS CSCAMPAIGN_GenerateSegmentedServiceList(_in_ STORAGE_TYPE storage_type);


/**********************************************************************/
/* Function: CSCAMPAIGN_IsEnhancedSegmentedservice                    */
/*                                                                    */
/* Description:function to check passed service_id is signalled as    */
/*             enhananced segmented service                           */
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
/* Description:function to profles binary file info                   */
/*                                                                    */
/* Parameters: OUT version                                            */
/*             OUT file_name                                          */
/* Return    :STATUS - OK/NOT_OK                                      */
/**********************************************************************/
STATUS CSCAMPAIGN_GetCampaignFileInfo(_out_ USHORT *version,
    _out_ UBYTE *file_name);

#endif /*_CSCAMPAIGN_H_*/
