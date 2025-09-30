/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file dvrctlg.h
 *  \brief DVR Catalog.
 *
 *  Interfaces to catalog for DVR lite.
 *
 *  \author
*  $Revision:   1.0  $$Date:   Feb 06 2015 16:01:58  $
 *
 */

#ifndef _DVRCTLG_H_
#define _DVRCTLG_H_

void DVRLite_Init(void);

void DVRLite_SyncPlannerDBWithNVRAM(
                                    void *pl);
SYSTEM_STATUS DVRLite_AddEventToCatalog(
                                        _in_ DBP_CONTENT_ELEMENT *update_content,
                                        _in_ ULONG num_of_program_ids,
                                        _in_ ULONG *program_id,
                                        _in_ ULONG sources);

SYSTEM_STATUS DVRLite_AddRBEventToCatalog(
                                        _in_ DBP_CONTENT_ELEMENT *update_content,
                                        _in_ ULONG num_of_program_ids,
                                        _in_ ULONG *program_id);

SYSTEM_STATUS DVRLite_DeleteItemFromCatalog(_in_ ULONG prog_id);

SYSTEM_STATUS DVRLite_DeleteEventFromCatalog(
                                            _in_ DP_DELETE_CONTENT_REQ_PARAM *req_param,
                                            _in_ ULONG sources);

SYSTEM_STATUS DVRLite_HandlePropertyUpdate(_in_ DBP_DB_TYPE db_type,
                                           _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                           _in_ DBP_CONTENT_ELEMENT *update_content_element);

SYSTEM_STATUS DVRLite_StartChangeProcess(
                                        _in_ ULONG prog_id);

SYSTEM_STATUS DVRLite_FinishChangeProcess(
                                          _in_ ULONG prog_id,
                                          _in_ BOOLEAN commit);

SYSTEM_STATUS DVRLite_GetContent(
                                 _in_ ULONG program_id,
                                 _in_out_ DBP_CONTENT_RESULT_PROPERTY *property);

SYSTEM_STATUS DVRLite_GetContentByProp(
                                        _in_ DBP_CONTENT_REQUEST *content_request,
                                        _out_ DBP_CONTENT_RESULT *content_result);

SYSTEM_STATUS DVRLite_GetContentResult(_in_ ULONG prog_id,
                                        _in_out_ DBP_CONTENT_ELEMENT * result);

SYSTEM_STATUS DVRLite_AddIPEventToCatalog(
                                         _in_ DBP_CONTENT_ELEMENT *update_content,
                                         _in_ ULONG program_id);

#ifdef ENABLE_SYNC_AND_GO
SYSTEM_STATUS DVRLite_AddTranscodeToCatalog(
                                        _in_ DBP_CONTENT_ELEMENT *update_content,
                                        _in_ ULONG src_prog_id,
                                        _in_out_ ULONG *trans_prog_id);
#endif

SYSTEM_STATUS DVRLite_Lock(void);

SYSTEM_STATUS DVRLite_Unlock(void);

BOOLEAN DVRLite_IsEventAvailable(_in_ ULONG prog_id);

#endif /* _DVR_CTLG_H_ */

