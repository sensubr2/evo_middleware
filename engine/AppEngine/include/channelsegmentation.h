/******************************************************************************
*           Copyright (c) 2024       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name            :  AppEngine                                       *
*  Task/Module Name        :  Channel segmentation                            *
*  File Name               :  channelsegmentation.h                           *
*  Author                  :  Basavantakumar                                  *
*  Originated              :                                                  *
*                                                                             *
*  Description             :  Channel segmentation main Interfaces            *
*                          :                                                  *
*                                                                             *
******************************************************************************/

#ifndef _CHANNEL_SEGMENTATION_H_
#define _CHANNEL_SEGMENTATION_H_

#define ONE_BYTE 1
#define TWO_BYTES 2
#define FOUR_BYTES 4

#ifndef SAFEC_LIB_SUPPORT
#define strncpy_s(dest, dmax, src, n) strncpy(dest, src, n)
#define strcpy_s(dest, dmax, src) strcpy(dest, src)
#define strnlen_s(s, max) strnlen(s, max)
#define memcpy_s(dest, dmax, src, n) memcpy(dest, src, n)
#define memset_s(s, smax, c, n) memset(s, c, n)
#define strtok_s(s1, s1max, s2, p) strtok(s1, s2)
#define memmove_s(dest, dmax, src, n) memmove(dest, src, n)
#define rsize_t size_t
#endif

#define CS_MAX_FILE_NAME_SIZE (50)

typedef struct _CS_PROFILE_ID_LIST
{
    UBYTE num_profiles;
    UBYTE profile_ids[EPGE_NV_MAX_CS_APPLICABLE_PROFILES];
}CS_PROFILE_ID_LIST;

typedef struct _SWITCHED_SERVICE_INFO 
{
    LOCATOR switched_serv_loc; /* Switched service locator */
    LOCATOR original_serv_loc; /* Enhanced Segmented service locator */
    ISO639 audio_lang; /* Audio lang for switched service */
    ULONG slot_end_time; /* switched service play end time */
}SWITCHED_SERVICE_INFO;

typedef struct _CS_DIAGNOSTICS_INFO
{
    USHORT profile_version; /* Version of profile file */
    UBYTE profile_file_name[CS_MAX_FILE_NAME_SIZE+1]; /* Name of the profile file*/
    USHORT campaign_version; /* Version of profile file */
    UBYTE campaign_file_name[CS_MAX_FILE_NAME_SIZE+1]; /* Name of the campaign file */
    UBYTE schema_version; /* Version of the campaign schema */
    UBYTE num_profile; /*number of applicable_profiles*/
    UBYTE applicable_profiles[EPGE_NV_MAX_CS_APPLICABLE_PROFILES]; /* Applicable profiles of user */
}CS_DIAGNOSTICS_INFO;

typedef struct _CAMPAIGN_PROMOTEXT_INFO
{
    ISO639 lang_code;
    USHORT length;
    UBYTE *text;
    BOOLEAN showDueDate;
    BOOLEAN showBalance;
}CAMPAIGN_PROMOTEXT_INFO;


typedef void (*ServiceTunebackStatusListener)(_in_ LOCATOR *serv_loc);

/**********************************************************************/
/* Function: ENGAPICSGetSwitchedServiceInfo                           */
/*                                                                    */
/* Description:function to check service is Enhanced channel segment  */
/*        and get switched service info                               */
/*                                                                    */
/* Parameters: OUT -SWITCHED_SERVICE_INFO *switched_serv_info         */
/*             IN- LOCATOR *serv_loc for which info populated         */
/* Return :STATUS                                                     */
/*         OK - if schannel segmentation is signaled for the servie   */
/*         ERROR - If not signled                                     */
/**********************************************************************/
STATUS ENGAPICSGetSwitchedServiceInfo(_in_ LOCATOR *serv_loc,
                        _out_ SWITCHED_SERVICE_INFO *switched_serv_info);

/**********************************************************************/
/* Function: ENGAPICSRegisterTunebackStatusListener                   */
/*                                                                    */
/* Description:function to register listener to get notified on end of*/
/*        switched service slot time                                  */
/*                                                                    */
/* Parameters: IN -listener                                           */
/* Return :void                                                       */
/**********************************************************************/
void ENGAPICSRegisterTunebackStatusListener(
    _in_ ServiceTunebackStatusListener listener);

/**********************************************************************/
/* Function: ENGAPICSGetDiagnosticsInfo                               */
/*                                                                    */
/* Description:function to get diagnostics information                */
/*                                                                    */
/* Parameters: OUT -diagnostics                                       */
/* Return :STATUS OK/NOT_OK                                           */
/**********************************************************************/
STATUS ENGAPICSGetDiagnosticsInfo(_out_ CS_DIAGNOSTICS_INFO *diagnostics);

/**********************************************************************/
/* Function: ENGAPICSSetSwitchedServiceData                           */
/*                                                                    */
/* Description:function to set switched_serv_info. This will start    */
/*        tune back timer. On timer expiry notified if                */
/*        TunebackStatusListener is registered                        */
/*                                                                    */
/* Parameters: IN -switched_serv_info                                 */
/* Return :void                                                       */
/**********************************************************************/
void ENGAPICSSetSwitchedServiceData(
    _in_ SWITCHED_SERVICE_INFO *switched_serv_info);

/**********************************************************************/
/* Function: CS_HandleTableUpdate                                     */
/*                                                                    */
/* Description:function to generate profile and campaign parsing      */
/*                                                                    */
/* Parameters: IN -table_id                                           */
/* Return :void                                                       */
/**********************************************************************/
void CS_HandleTableUpdate(USHORT table_id);

/**********************************************************************/
/* Function: CS_HandleStartLive                                       */
/*                                                                    */
/* Description:function to handle first live tune notification        */
/*                                                                    */
/* Parameters: void                                                   */
/* Return :void                                                       */
/**********************************************************************/
void CS_HandleStartLive(void);

/**********************************************************************/
/* Function: CS_HandleCardStaus                                       */
/*                                                                    */
/* Description:function to handle smart card status                   */
/*                                                                    */
/* Parameters: void                                                   */
/* Return :void                                                       */
/**********************************************************************/
void CS_HandleCardStaus(UBYTE card_status);

/**********************************************************************/
/* Function: CS_HandleStreamEvent                                     */
/*                                                                    */
/* Description:function to handle stream events. This function        */
/*             will stop tune back timer                              */
/*                                                                    */
/* Parameters: void                                                   */
/* Return :void                                                       */
/**********************************************************************/
void CS_HandleStreamEvent(void);

/**********************************************************************/
/* Function: ENGAPICSGetCampaignPromoTextInfo                           */
/*                                                                    */
/* Description:function to get campaign promo text information        */
/*        matching the applicable profiles and box language           */
/*                                                                    */
/* Parameters: OUT -campaign_promotext_info                           */
/* Return :STATUS OK/NOT_OK                                           */
/**********************************************************************/
STATUS ENGAPICSGetCampaignPromoTextInfo(_out_ CAMPAIGN_PROMOTEXT_INFO *campaign_promotext_info);

#endif /*_CHANNEL_SEGMENTATION_H_*/
