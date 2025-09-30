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
*  File Name            : pvrxctlg.h
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef _PVRXCTLG_H_
#define _PVRXCTLG_H_

typedef struct _cat_program_details_
{
    XPROGRAM_ID prog_id;
    XPROGHANDLE prog_handle;
} CAT_PROGRAM_DETAILS;

/*****************************************************************************
 *  Function Name : PVRXCTLG_OpenXTVCatalogs
 *****************************************************************************/
 /*!
 *  \brief          This interface to open xtv catalog views
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_OpenXTVCatalogs(void);

/*****************************************************************************
 *  Function Name : PVRXCTLG_CloseXTVCatalogs
 *****************************************************************************/
 /*!
 *  \brief          This interface to close xtv catalog views
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_CloseXTVCatalogs(void);

/*****************************************************************************
 *  Function Name : PVRXCTLG_AddEventToCatalog
 *****************************************************************************/
 /*!
 *  \brief          This interface will Add event to x37 catalog
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_AddEventToCatalog(_in_ DBP_CONTENT_ELEMENT *update_content,
                                         _in_ ULONG num_of_program_ids,
                                         _in_ ULONG *program_id,
                                         _in_ ULONG sources);


/*****************************************************************************
 *  Function Name : PVRXCTLG_AddIPEventToCatalog
 *****************************************************************************/
 /*!
 *  \brief          This interface will Add IP event to x37 catalog
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_AddIPEventToCatalog(
                    _in_ DBP_CONTENT_ELEMENT *update_content,
                    _in_ ULONG program_id);

/*****************************************************************************
 *  Function Name : PVRXCTLG_AddRBEventToCatalog
 *****************************************************************************/
 /*!
 *  \brief          This interface will Add RB event to x37 catalog
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_AddRBEventToCatalog(_in_ DBP_CONTENT_ELEMENT *update_content,
                                           _in_ ULONG num_of_program_ids,
                                           _in_ ULONG *program_id);

#ifdef ENABLE_SYNC_AND_GO
/*****************************************************************************
 *  Function Name : PVRXCTLG_AddTranscodeToCatalog
 *****************************************************************************/
 /*!
 *  \brief          This interface will Add transcode to x37 catalog
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_AddTranscodeToCatalog(
                    _in_ DBP_CONTENT_ELEMENT *update_content,
                    _in_ ULONG src_prog_id,
                    _in_out_ ULONG *trans_prog_id);
#endif

/*****************************************************************************
 *  Function Name : PVRXCTLG_HandleXTVPropertyUpdate
 *****************************************************************************/
 /*!
 *  \brief          This interface will update event to x37 catalog
 *                  search filter
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_HandleXTVPropertyUpdate(_in_ DBP_DB_TYPE db_type,
                                               _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                               _in_ DBP_CONTENT_ELEMENT *update_content_element);

/*****************************************************************************
 *  Function Name : PVRXCTLG_DeleteItemFromCatalog
 *****************************************************************************/
 /*!
 *  \brief          @ Refer:XCATALOG_CommitDeleteItem
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_DeleteItemFromCatalog(_in_ ULONG prog_id);

/*****************************************************************************
 *  Function Name : PVRXCTLG_DeleteEventFromCatalog
 *****************************************************************************/
 /*!
 *  \brief          @ Refer:XCATALOG_CommitDeleteItemEx
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_DeleteEventFromCatalog(_in_ DP_DELETE_CONTENT_REQ_PARAM *req_param,
                                              _in_ ULONG sources);

/*****************************************************************************
 *  Function Name : PVRXCTLG_GetXTVProperty
 *****************************************************************************/
 /*!
 *  \brief          @ Refer:DBP_GetXTVProperty
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_GetXTVProperty(_in_ ULONG program_id,_in_out_ DBP_CONTENT_RESULT_PROPERTY *property);

SYSTEM_STATUS PVRXCTLG_GetContentProperty(
                                        _in_ DBP_CONTENT_REQUEST *content_request,
                                        _out_ DBP_CONTENT_RESULT *content_result);

SYSTEM_STATUS PVRXCTLG_GetContentResult(_in_ ULONG prog_id,
                                            _in_out_ DBP_CONTENT_ELEMENT * result);

SYSTEM_STATUS PVRXCTLG_StartChangeProcess(_in_ ULONG prog_id);

SYSTEM_STATUS PVRXCTLG_FinishChangeProcess(_in_ ULONG prog_id, _in_ BOOLEAN commit);

void PVRXCTLG_Synchronize(void *pl);

void PVRXCTLG_Init(void);

SYSTEM_STATUS PVRXCTLG_Lock(void);

SYSTEM_STATUS PVRXCTLG_Unlock(void);
/*****************************************************************************
 *  Function Name : PVRXCTLG_ImportProgramsFromCatalog
 *****************************************************************************/
 /*!
 *  \brief          This interface to be called whenever planner database is
 *                  freshly created in disk. This will import existing entries
 *                  from the storage device's xcatalog.
 *
 *  \params         db_type - specifies planner-transcode-signup db
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_ImportProgramsFromCatalog(DBP_DB_TYPE db_type);

/*****************************************************************************
 *  Function Name : PVRXCTLG_GetXcatalogNumProgs
 *****************************************************************************/
 /*!
 *  \brief          This interface to know number of programs in catalog based on db
 *
 *  \params         db_type - specifies planner-transcode-signup db
 *                        num_items - stores the number of programs in catalog
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_GetXcatalogNumProgs(_in_ DBP_DB_TYPE db_type, ULONG *num_items);

/*****************************************************************************
 *  Function Name : PVRXCTLG_GetXcatalogProgList
 *****************************************************************************/
/*!
 *  \brief          This interface to know number of programs in catalog based on db
 *
 *  \params      db_type - specifies planner-transcode-signup db
 *                    num_items - stores the number of programs retrieved
 *                    prog_list - stores the program handle and prog IDs
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_GetXcatalogProgList(_in_ DBP_DB_TYPE db_type, _in_out_ ULONG *num_items,
                                                    _out_ CAT_PROGRAM_DETAILS *prog_list);

/*****************************************************************************
 *  Function Name : PVRXCTLG_DeleteProgramByProgHandle
 *****************************************************************************/
/*!
 *  \brief          This interface to delete program in catalog by prog handle
 *
 *  \params         prog_handle - prog handle of the program to be deleted
 *
 *  \return         Returns the status of success/failure
 *
 *****************************************************************************/
SYSTEM_STATUS PVRXCTLG_DeleteProgramByProgHandle(XPROGHANDLE prog_handle);

SYSTEM_STATUS PVRDB_RemoveTempRecords(void);

SYSTEM_STATUS PVRDB_SyncXDBProps(DBP_DB_TYPE db_type, ULONG num_items, CAT_PROGRAM_DETAILS *prog_list);

BOOLEAN PVRXCTLG_IsEventAvailable(_in_ ULONG prog_id);

BOOLEAN PVRXCTLG_IsEventAvailableInTransDB(_in_ ULONG prog_id);

#endif /* _PVRXCTLG_H_ */

