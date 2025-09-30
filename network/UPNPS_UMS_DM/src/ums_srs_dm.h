/****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Scheduled Recording Service(SRS)
*  File Name         : ums_srs_dm.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This contains the declarations of the data structures
*                      for UMS_SRS_DM
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#define UMS_SRS_DM_FUNC_ENTRY()       UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Entry"))
#define UMS_SRS_DM_FUNC_EXIT(status)  UMS_SRS_DM_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,__FUNCTION__,"Exit. Status: %X",status))

/*UPNP error codes*/
#define UPNP_ERROR_CODE_ACTION_FAILED                           UMS_SRS_MAKE_UPNP_ERROR_CODE(501)
#define UPNP_ERROR_CODE_INVALID_SYNTAX                          UMS_SRS_MAKE_UPNP_ERROR_CODE(701)
#define UPNP_ERROR_CODE_INVALID_INPUT_VALUE                     UMS_SRS_MAKE_UPNP_ERROR_CODE(703)
#define UPNP_ERROR_CODE_NO_SUCH_RECORDING                       UMS_SRS_MAKE_UPNP_ERROR_CODE(704)
#define UPNP_ERROR_CODE_ACTIVE_RECORD_TASK                      UMS_SRS_MAKE_UPNP_ERROR_CODE(705)
#define UPNP_ERROR_CODE_READ_ONLY_PROPERTY                      UMS_SRS_MAKE_UPNP_ERROR_CODE(707)
#define UPNP_ERROR_CODE_REQUIRED_PROPERTY                       UMS_SRS_MAKE_UPNP_ERROR_CODE(708)
#define UPNP_ERROR_CODE_OBJECT_RESTRICTED                       UMS_SRS_MAKE_UPNP_ERROR_CODE(711)
#define UPNP_ERROR_CODE_CANNOT_PROCESS_THE_REQUEST              UMS_SRS_MAKE_UPNP_ERROR_CODE(720)
#define UPNP_ERROR_CODE_CONFLICT                                UMS_SRS_MAKE_UPNP_ERROR_CODE(730)
#define UPNP_ERROR_CODE_PROTECTED_CONTENT                       UMS_SRS_MAKE_UPNP_ERROR_CODE(731)
#define UPNP_ERROR_CODE_NO_MEDIA                                UMS_SRS_MAKE_UPNP_ERROR_CODE(732)
#define UPNP_ERROR_CODE_PURCHASE_REQUIRED                       UMS_SRS_MAKE_UPNP_ERROR_CODE(733)
#define UPNP_ERROR_CODE_MEDIA_NO_SPACE                          UMS_SRS_MAKE_UPNP_ERROR_CODE(734)
#define UPNP_ERROR_CODE_MEDIA_ERROR                             UMS_SRS_MAKE_UPNP_ERROR_CODE(735)
#define UPNP_ERROR_CODE_TOO_MANY_RECORDS                        UMS_SRS_MAKE_UPNP_ERROR_CODE(736)
#define UPNP_ERROR_CODE_RESOURCE_ERROR                          UMS_SRS_MAKE_UPNP_ERROR_CODE(737)
#define UPNP_ERROR_CODE_SERVICE_NOT_AUTHORIZED                  UMS_SRS_MAKE_UPNP_ERROR_CODE(738)
#define UPNP_ERROR_CODE_PURCHASE_FAILED                         UMS_SRS_MAKE_UPNP_ERROR_CODE(801)
#define UPNP_ERROR_CODE_ASSET_INFO_INCORRECT                    UMS_SRS_MAKE_UPNP_ERROR_CODE(802)
#define UPNP_ERROR_CODE_NO_PDL_SUBSCRIPTION                     UMS_SRS_MAKE_UPNP_ERROR_CODE(803)
#define UPNP_ERROR_CODE_CARD_NOT_PRESENT                        UMS_SRS_MAKE_UPNP_ERROR_CODE(804)
#define UPNP_ERROR_CODE_PURCHASE_FAILED_INSUFFICIENT_CREDIT     UMS_SRS_MAKE_UPNP_ERROR_CODE(805)
#define UPNP_ERROR_CODE_PURCHASE_FAILED_CARD_ERROR              UMS_SRS_MAKE_UPNP_ERROR_CODE(806)
#define UPNP_ERROR_CODE_PURCHASE_FAILED_PPV_SLOTS_FULL          UMS_SRS_MAKE_UPNP_ERROR_CODE(807)
#define UPNP_ERROR_CODE_ITEM_CURRENTLY_PLAYING                  UMS_SRS_MAKE_UPNP_ERROR_CODE(808)
#define UPNP_ERROR_CODE_CANNOT_PROCESS_OFFER_CARD_ERROR         UMS_SRS_MAKE_UPNP_ERROR_CODE(809)
#define UPNP_ERROR_CODE_INVALID_NEW_VALUE                       UMS_SRS_MAKE_UPNP_ERROR_CODE(810)
#define UPNP_ERROR_CODE_INVALID_CUR_VALUE                       UMS_SRS_MAKE_UPNP_ERROR_CODE(811)
#define UPNP_ERROR_CODE_BAD_METADATA                            UMS_SRS_MAKE_UPNP_ERROR_CODE(812)
                                                                /*Code 813& 814 are used in UMS*/
#define UPNP_ERROR_CODE_TIME_NOT_AVAILABLE                      UMS_SRS_MAKE_UPNP_ERROR_CODE(815)
#define UPNP_ERROR_CODE_IPPV_PURCHASE_NOT_AVAILABLE             UMS_SRS_MAKE_UPNP_ERROR_CODE(816)

#define UPNP_ERROR_CODE_CARD_NOT_CONFIGURED                     UMS_SRS_MAKE_UPNP_ERROR_CODE(817)
#define UPNP_ERROR_CODE_PURCHASE_IN_PROGRESS                    UMS_SRS_MAKE_UPNP_ERROR_CODE(818)
#define UPNP_ERROR_CODE_SYSTEM_BUSY                             UMS_SRS_MAKE_UPNP_ERROR_CODE(819)
#define UPNP_ERROR_CODE_ACTION_NOT_ALLOWED                      UMS_SRS_MAKE_UPNP_ERROR_CODE(820)

#define INVALID_PROFILE_ID  0xffffffff

typedef struct
{
    PCDB_PARAMETER_BAG_PARAMETER *sch_param_bag;
    uint32_t num_of_params;
}UMS_SRS_DM_SEARCH_FILTER;

typedef struct _tag_ums_srs_dm_pcdb_client
{
    PCDB_CLIENT info;
}UMS_SRS_DM_PCDB_CLIENT;

typedef struct
{
    ULONG *object_ids;
    PCDB_SESSION_HANDLE pcdb_session_handle;
    BOOLEAN list_from_pcdb_notification;
    UMS_SRS_DM_PCDB_NOTIFICATION_LIST_TYPE list_type;
    XULONG total_num_of_results;
    UBYTE signup_search_status;
}UMS_SRS_DM_SEARCH_LIST_HANDLE;

STATUS UMS_SRS_DM_IsValidListHandle(UMS_SRS_DM_SEARCH_LIST_HANDLE *list_handle);

STATUS UMS_SRS_DM_GetFreeListHandle(UMS_SRS_DM_SEARCH_LIST_HANDLE **list_handle);

STATUS CreateParambagForDefaultFilter(UMS_SRS_DM_SEARCH_FILTER *search_filter);

void UMS_SRS_DM_WritePurchaseInfoComplete(ULONG upnp_error, void * private_data);

/* CQ 1288593 */
STATUS StartPCDBMonitorSessionForSRS(void);

void StopPCDBMonitorSessionForSRS(void);

ULONG ConvertProfileStringToID(UMS_String profile);

void ConvertAppSrsToUpnpErrCode(UBYTE err_code, ULONG *upnp_err_code);

