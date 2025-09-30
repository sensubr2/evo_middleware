/*****************************************************************************
*  Copyright (c) 2010  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     :
*  File Name            : pvrnvctlg.h
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef _PVRNVCTLG_H_
#define _PVRNVCTLG_H_
#define GET_SCHEDULER_EVENT_INFO_PROP_NUM (12)

typedef enum
{
    BOOKED_PROGRAM_REMINDER_NOT_SENT            = 0,
    BOOKED_PROGRAM_REMINDER_SENT                = 2,
    BOOKED_PROGRAM_REMINDER_ACCEPTED            = 3,
    BOOKED_ILLEGAL_BOOKING_STATUS               = 0xFFFE
}BOOKED_PROGRAM_REMINDER_STATUS;

typedef enum _dbp_nv_data_id_
{
    DBP_NV_DATA_ID_BOOKED_PROGRAM = 1,
    DBP_NV_DATA_ID_PPV_CARD_SLOT_NUM,
    DBP_NV_DATA_ID_PPV_VIEWED_FLAG,
    DBP_NV_DATA_ID_PPV_VIEWED_FLAG_TRY_STREAM,
    DBP_NV_DATA_ID_PPV_EXPIRATION_DATE,
    DBP_NV_DATA_ID_PPV_EXPIRATION_DATE_TRY_STREAM,
    DBP_NV_DATA_ID_CA_SERV_DATA,
} DBP_NV_DATA_ID;

typedef void (*DBP_GetPriceString) (_in_ ULONG price_value, _in_ UBYTE currency_format_num,
    _out_ UBYTE *price_str);

typedef void (*DBP_GetPriceValue) (_in_ UBYTE *price_str, _out_ ULONG *price_value,
    _out_ UBYTE *currency_format_num);

typedef SYSTEM_STATUS (*DBP_SrvcTypeFrmSrvcRef)(_in_ SERVICE_REF *serv_ref, _out_ UBYTE *serv_type);

typedef SYSTEM_STATUS (*DBP_StreamComponentTypeFrmSrvcRef)(_in_ SERVICE_REF *serv_ref, _out_ UBYTE *component_type);

typedef SYSTEM_STATUS (*DBP_StreamContentTypeFrmSrvcRef)(_in_ SERVICE_REF *serv_ref, _out_ UBYTE *stream_content);

typedef SYSTEM_STATUS (*DBP_NvramReadService)(_in_ NVRAM_BOOKED_PROGRAM *booked,
    _in_ UBYTE type_of_nvram_data, _in_ USHORT indx, _out_ void *data);

/*****************************************************************************
 *  Function Name : PVRNVCTLG_Init
 *****************************************************************************
 *
 *  brief           Init NVRAM catalog info
 *
 *****************************************************************************/
void PVRNVCTLG_Init(void);

/*****************************************************************************
 *  Function Name : PVRNVCTLG_SyncPlannerDBWithNVRAM
 *****************************************************************************
 *
 *  brief          Delete the Obsoletes from PVR
 *                 Iterate through all remind bookings present in PVR and delete them if not found in PCATALOG
 *                 This will be done if any reminder bookings were deleted while PVR was not present
 *
 *  return         Returns the status of success/failure
 *
 *****************************************************************************/
void PVRNVCTLG_SyncPlannerDBWithNVRAM(void *pl);

/******************************************************************************
 *  Function Name : PVRNVCTLG_AddEventToCatalog
 *****************************************************************************
 *
 * Brief          Add booking event into NVRAM for zapper.
 *
 * Params:        DBP_CONTENT_ELEMENT - booked content.
 *                 ULONG - no of prog ids.
                   ULONG* - program ids.
                   ULONG -  Catalog source mask.
 * return:        API execution status.
 *
 *****************************************************************************/
SYSTEM_STATUS PVRNVCTLG_AddEventToCatalog(_in_ DBP_CONTENT_ELEMENT *update_content,
                                         _in_ ULONG num_of_program_ids,
                                          _in_ ULONG *program_id,
                                          _in_ ULONG sources);

SYSTEM_STATUS PVRNVCTLG_DeleteItemFromCatalog(_in_ ULONG prog_id);

/*****************************************************************************
 *  Function Name : PVRNVCTLG_DeleteEventFromCatalog
 *****************************************************************************
 *
 *  brief          @ Delete the content in NVRAM.
 *
 *  Params:        DBP_CONTENT_ELEMENT - delete content.
 *                 BOOLEAN - FALSE - about to delete. TRUE - Deleted
 *
 *****************************************************************************/

SYSTEM_STATUS PVRNVCTLG_DeleteEventFromCatalog(_in_ DP_DELETE_CONTENT_REQ_PARAM *req_param,
                                               _in_ ULONG sources);


/*****************************************************************************
 *  Function Name : PVRNVCTLG_HandleXTVPropertyUpdate
 *****************************************************************************
 *
 *  brief          This interface will update event to x37 catalog
 *                  search filter
 *
 *  return         Returns the status of success/failure
 *
 *****************************************************************************/

SYSTEM_STATUS PVRNVCTLG_HandlePropertyUpdate(_in_ DBP_DB_TYPE db_type,
                                             _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                             _in_ DBP_CONTENT_ELEMENT *update_content_element);


/*****************************************************************************
 *  Function Name : PVRNVCTLG_GetContent
 *****************************************************************************
 *
 *  brief          Get the property value which will be fetched from stream
 *                  Note: Mandatate


 * Function Name :   PVRNVCTLG_GetContent
 * Description   :
 *
 * Parameters    :   _in_ prog_id
 *                   _in_out_ DBP_CONTENT_PROPERTY
 *
 * Returns       :   SYSTEM_STATUS
 *
 *****************************************************************************/

SYSTEM_STATUS PVRNVCTLG_GetContent(_in_ ULONG program_id,_in_out_ DBP_CONTENT_RESULT_PROPERTY *property);

/*****************************************************************************
 *  Function Name : PVRNVCTLG_InitializeBookedProgramData
 *****************************************************************************
 *
 *  brief          @ Set default NVRAM booked values
 *
 *****************************************************************************/

SYSTEM_STATUS PVRNVCTLG_InitializeBookedProgramData(_out_ void *booked_program);


/*****************************************************************************
 *  Function Name : PVRNVCTLG_GetContentByProp
 *****************************************************************************
 *
 *  brief          Get the property value which will be fetched from stream
 *                 Note: Mandatate


 * Function Name :   PVRNVCTLG_GetContentByProp
 * Description   :
 *
 * Parameters    :   _in_ DBP_CONTENT_REQUEST
 *                   _in_ DBP_CONTENT_RESULT
 *
 * Returns       :   SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS PVRNVCTLG_GetContentByProp(
                                        _in_ DBP_CONTENT_REQUEST *content_request,
                                        _out_ DBP_CONTENT_RESULT *content_result);

/*****************************************************************************
 *  Function Name : PVRNVCTLG_GetContentResult
 *****************************************************************************
 *
 *  brief          Get the property value which will be fetched from stream.
 *                 EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED = TRUE once all stream
 *                 properties updated and will refered only from db not stream
 *                 Note: Mandatate
 *
 * Description   :
 *
 * Parameters    :   _in_ DBP_CONTENT_REQUEST
 *                   _in_ DBP_CONTENT_RESULT
 *
 * Returns       :   SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS PVRNVCTLG_GetContentResult(_in_ ULONG prog_id,
                                            _in_out_ DBP_CONTENT_ELEMENT * result);

/******************************************************************************
 *  Function Name : PVRNVCTLG_AddIPEventToCatalog
 *****************************************************************************
 *
 * Brief          Stub
 *
 * Params:
 *

 * return:
 *
 *****************************************************************************/
SYSTEM_STATUS PVRNVCTLG_AddIPEventToCatalog(
                    _in_ DBP_CONTENT_ELEMENT *update_content,
                    _in_ ULONG program_id);

/******************************************************************************
 *  Function Name : PVRNVCTLG_AddRBEventToCatalog
 *****************************************************************************
 *
 * Brief          Stub
 *
 * Params:
 *

 * return:
 *
 *****************************************************************************/
SYSTEM_STATUS PVRNVCTLG_AddRBEventToCatalog(_in_ DBP_CONTENT_ELEMENT *update_content,
                                            _in_ ULONG num_of_program_ids,
                                            _in_ ULONG *program_id);

#ifdef ENABLE_SYNC_AND_GO
/******************************************************************************
 *  Function Name : PVRNVCTLG_AddIPEventToCatalog
 *****************************************************************************
 *
 * Brief          Stub
 *
 * Params:
 *

 * return:
 *
 *****************************************************************************/
SYSTEM_STATUS PVRNVCTLG_AddTranscodeToCatalog(
                    _in_ DBP_CONTENT_ELEMENT *update_content,
                    _in_ ULONG src_prog_id,
                    _in_out_ ULONG *trans_prog_id);
#endif
/******************************************************************************
 *  Function Name : PVRNVCTLG_StartChangeProcess
 *****************************************************************************
 *
 * Brief          Refer:DBP_StartChangeProcess - Stub
 *
 * Params:
 *

 * return:
 *
 *****************************************************************************/
SYSTEM_STATUS PVRNVCTLG_StartChangeProcess(_in_ ULONG prog_id);

/******************************************************************************
 *  Function Name : PVRNVCTLG_FinishChangeProcess
 *****************************************************************************
 *
 * Brief          Refer:DBP_FinishChangeProcess - Stub
 *
 * Params:
 *

 * return:
 *
 *****************************************************************************/
SYSTEM_STATUS PVRNVCTLG_FinishChangeProcess(_in_ ULONG prog_id, _in_ BOOLEAN commit);

BOOLEAN PVRNVCTLG_IsEventAvailable(_in_ ULONG prog_id);

SYSTEM_STATUS PVRNVCTLG_Lock(void);

SYSTEM_STATUS PVRNVCTLG_Unlock(void);

SYSTEM_STATUS DBP_RegisterGetPriceString(DBP_GetPriceString func);

SYSTEM_STATUS DBP_RegisterGetPriceValue(DBP_GetPriceValue func);

SYSTEM_STATUS DBP_RegisterGetServTypeFromServRef(DBP_SrvcTypeFrmSrvcRef registerFunc);

SYSTEM_STATUS DBP_RegisterGetStreamComponentType(DBP_StreamComponentTypeFrmSrvcRef ComponentTypeGetFunction);

SYSTEM_STATUS DBP_RegisterGetStreamContentType(DBP_StreamContentTypeFrmSrvcRef StreamContentTypeGetFunction);

SYSTEM_STATUS DBP_RegisterNvramReadServices(DBP_NvramReadService nvramGetFunction);

SYSTEM_STATUS PVRNVCTLG_GetPropNumber(
                            _in_ ULONG nvram_slot,
                            _in_ NVRAM_BOOKED_PROGRAM *booked,
                            _in_ EMD_PLANNER_PROP prop,
                            _in_out_ ULONG *pVal);

SYSTEM_STATUS PVRNVCTLG_GetPropString(
                                    _in_ NVRAM_BOOKED_PROGRAM *booked,
                                    _in_ EMD_PLANNER_PROP prop,
                                    _in_out_ ULONG *dest_len,
                                    _in_out_ UBYTE *str);

SYSTEM_STATUS PVRNVCTLG_GetPropData(_in_ ULONG nvram_slot,
                                    _in_ NVRAM_BOOKED_PROGRAM *booked,
                                    _in_ EMD_PLANNER_PROP prop,
                                    _out_ void *pData); /* XDATA */

SYSTEM_STATUS PVRNVCTLG_HandleStrategyChange(_in_ ULONG prog_id);


#endif /* _PVRNVCTLG_H_ */

