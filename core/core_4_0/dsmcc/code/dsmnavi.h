/*****************************************************************************
*  Copyright (c) 1995 - 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3
*  Task/Module Name    :    DSMCC
*  File Name           :    dsmnavi.h
*  Author              :    Nick Howroyd
*
*  Description         :    DSMCC Navigator Header
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*   $Revision:   1.5  $$Author:   HOWROYDN  $$Date:   Jul 31 2001 18:30:18  $
*
******************************************************************************/

#ifndef DSMNAVI_INCLUDED
#define DSMNAVI_INCLUDED

/*******Defines *********/

#define FULL_FLUSH                        (TRUE)
#define SEMI_FLUSH                        (FALSE)


/******* Function Protoypes *********/

/*DsmOfs Interace*/
extern DSM_STATUS NAVRequestObject(DSMCC_OBJECT_REF *p_obj_ref);
extern DSM_STATUS NAVScheduleObjectModules(OBJ_NAME_LIST *obj_name_list,USHORT no_of_objects);
extern DSM_STATUS NAVReadDsmccObject(OBJ_TAG object_tag, UBYTE *buffer, ULONG buffer_size);
extern DSM_STATUS NAVCancelObjectAcquisition(OBJ_TAG object_tag);
extern DSM_STATUS NAVEnquireDsmccObjectVersion(UBYTE *object_name, UBYTE object_name_len, UBYTE *p_version);
extern DSM_STATUS NAVReadStartUrl(ULONG carousel_id, UBYTE *ptr, UBYTE ptr_len);

extern DSM_STATUS NAVGetSRGObjectNameList(UBYTE *carousel_id_tag,
                                   USHORT *no_of_objects,
                                   OBJECT_REQUEST *object_request,
                                   BOOLEAN count_only_flag,
                                   OBJ_NAME_LIST *obj_name_list);

/*DsmTask Interface*/
extern void NAVInit(void);
extern void NAVEnableDsmccEngine(DSM_PL_ENABLE_DSMCC_CAROUSEL *payload);
extern void NAVDisableDsmccEngine(BOOLEAN full_disable);
extern void NAVRestartDsmccEngine(BOOLEAN full_disable);
extern void NAVDsiAcquired(DSM_PL_NEW_DSMCC_MSG *payload);
extern void NAVDiiAcquired(DSM_PL_NEW_DSMCC_MSG *payload);
extern void NAVModAcquired(DSM_PL_NEW_DSMCC_MSG *payload);
extern void NAVDsiTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG *payload);
extern void NAVDiiTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG *payload);
extern void NAVModTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG *payload);
extern SERVICE_REF *NAVGetServiceRefHandle(void);


#ifdef FEATURE_DEBUG_DIAGNOSTICS
void UpdateInteractiveUrl(UBYTE *url_ptr);
STATUS FetchDSMCCDiagnosticInfo(UBYTE *buf, USHORT buffer_size);
#endif

#endif /*DSMNAVI_INCLUDED*/


