/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
CORE DIAG interface file
*/

#ifndef COREDIAG_CLIENT_API_H
#define COREDIAG_CLIENT_API_H

#include "corediag_params_api.h"

typedef enum _COREDIAG_API_ACTION_TYPE_
{
    COREDIAG_API_ACTION_TYPE_START = 0X00,
    COREDIAG_API_ACTION_TYPE_REBOOT =0X01,
    COREDIAG_API_ACTION_TYPE_RESTORE_FACTORY_DEFAULTS = 0X02,
    COREDIAG_API_ACTION_TYPE_FORMAT_HARDDISK = 0X03,
    COREDIAG_API_ACTION_TYPE_END = 0X04
} COREDIAG_API_ACTION_TYPE;


COREDIAG_API_STATUS COREDIAG_API_PARAM_Changed(COREDIAG_API_PARAM param, 
                                                  const COREDIAG_PARAM_IVECTOR_t iVec,
                                                  const COREDIAG_API_ABSTRACT_DATA_STORAGE* pNewVal);

COREDIAG_API_STATUS COREDIAG_API_PARAM_Set_Response(COREDIAG_API_REQ_H reqH,
                                                  COREDIAG_API_STATUS status);
                                        
COREDIAG_API_STATUS COREDIAG_API_ACTION_Response(COREDIAG_API_REQ_H reqH,
                                                  COREDIAG_API_STATUS status);

COREDIAG_API_STATUS COREDIAG_API_LIST_Created_Response(COREDIAG_API_REQ_H reqH,
                                                  COREDIAG_API_STATUS func_status, uint32_t num_items);

COREDIAG_API_STATUS COREDIAG_API_ERROR_Notify(COREDIAG_API_PARAM param,const COREDIAG_PARAM_IVECTOR_t iVec, int32_t error);


typedef struct _COREDIAG_HANDLER_LIST_
{
    /* discovery functions */
    COREDIAG_API_STATUS (*GetNumberOfReadParametersCB)(int32_t *nrOfItems); /* Get the number of parameters supported by the Component for read */
    COREDIAG_API_STATUS (*GetReadParameterListCB)(int32_t *nrOfItems, COREDIAG_API_PARAM *pParameterList); /* Get the list of "read" parameters supported by the Component */
    COREDIAG_API_STATUS (*GetNumberOfWriteParametersCB)(int32_t *nrOfItems);  /* Get the number of parameters supported by the Component for write */
    COREDIAG_API_STATUS (*GetWriteParameterListCB)(int32_t *nrOfItems, COREDIAG_API_PARAM *pParameterList); /* Get the list of "write" parameters supported by the component */
    COREDIAG_API_STATUS (*GetNumberOfActionParametersCB)(int32_t *nrOfItems); /* Get the number of parameters supported by the Component for actions */
    COREDIAG_API_STATUS (*GetActionListCB)(int32_t *nrOfItems, COREDIAG_API_ACTION_TYPE *pActionList); /* Get the list of "Remote actions" supported by the component */

    /* parameter related functions */
    COREDIAG_API_STATUS (*GetParameterCB) (COREDIAG_API_REQ_H reqH, COREDIAG_API_PARAM param, const COREDIAG_PARAM_IVECTOR_t iVec,COREDIAG_API_ABSTRACT_DATA_STORAGE *pVal);     /* "Read" parameter API */
    COREDIAG_API_STATUS (*SetParameterCB) (COREDIAG_API_REQ_H reqH, COREDIAG_API_PARAM param, const COREDIAG_PARAM_IVECTOR_t iVec, const COREDIAG_API_ABSTRACT_DATA_STORAGE *pVal);    /* "Write" parameter API */
    COREDIAG_API_STATUS (*GetNumberofInstancesCB)(COREDIAG_API_PARAM param,int32_t dimension,int32_t *pInstances); /* Get the number of instances of a parameter - placeholder */ 
    COREDIAG_API_STATUS (*CreateListCB)(COREDIAG_API_REQ_H reqH, const COREDIAG_API_PARAM *params, uint32_t numParams);  /* Prepare for List access - Notify using NotifyListCreatedCB() */
    COREDIAG_API_STATUS (*GetInstanceRangeCB)(COREDIAG_API_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances);
    COREDIAG_API_STATUS (*DestroyListCB)(COREDIAG_API_REQ_H reqH); /* Destroy list created */
    
    /* actions related functions */
    COREDIAG_API_STATUS (*RemoteActionCB) (COREDIAG_API_REQ_H reqH, COREDIAG_API_ACTION_TYPE action); /* "Execute Remote Action" command */
} COREDIAG_HANDLER_LIST;



COREDIAG_API_STATUS COREDIAG_API_CLIENT_Register(
                                COREDIAG_HANDLER_LIST handler,
                                COREDIAG_API_REQ_H *client_handle );

COREDIAG_API_STATUS COREDIAG_API_CLIENT_Unregister(
                                COREDIAG_API_REQ_H client_handle );

COREDIAG_API_STATUS COREDIAG_API_Init( void );

COREDIAG_API_STATUS COREDIAG_API_Term( void );

#endif /* COREDIAG_CLIENT_H */

