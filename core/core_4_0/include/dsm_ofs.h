
/*****************************************************************************
*  Copyright (c) 1997 - 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE_2_5
*  Task/Module Name    :    DSMCC
*  File Name           :    dsm_ofs.h
*  Author              :    N.Howroyd
*  Originated          :
*
*  Description         :  OFS functions for DSM Referernce Eng
*
******************************************************************************/

#ifndef DSM_OFS_HEADER_INC
#define DSM_OFS_HEADER_INC

/******* Defines *********/

/******* Data structure definitions *********/

/******* Function Prototypes *********/

DSM_STATUS DSMRequestDsmccObject(OBJ_TAG object_tag, UBYTE *object_name, UBYTE object_name_len);
DSM_STATUS DSMCancelDsmccObjectAcquisition(OBJ_TAG object_tag);      
DSM_STATUS DSMReadDsmccObject(OBJ_TAG object_tag, UBYTE *buffer, ULONG buffer_size);
DSM_STATUS DSMEnquireDsmccObjectVersion(UBYTE *object_name, UBYTE object_name_len, UBYTE *p_version);
DSM_STATUS DSMReadDsmccAtvefTriggerPayload(TAG tag, UBYTE *pld, UBYTE ptr_len);
DSM_STATUS DSMReadDsmccStartUrl(ULONG carousel_id, UBYTE *ptr, UBYTE ptr_len);
DSM_STATUS DSMGetObjectNameList(UBYTE *carousel_id_tag,
                                USHORT *no_of_objects,
                                OBJECT_REQUEST *object_request,
                                OBJ_NAME_LIST *obj_name_list,
                                BOOLEAN count_only_flag);
DSM_STATUS DSMScheduleObjectModules(OBJ_NAME_LIST *obj_name_list,
                                    USHORT no_of_objects);

#endif /* DSM_OFS_HEADER_INC */


