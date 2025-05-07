/* *****************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Task/Module Name    :  Davinci
*  File Name           :  davincirequest.h
*  Description         :  Interface to the genriclist releated APIs
*  Author              :  Ruchi Gupta
*  Originated          :  
*
********************************************************************************
*
*  Last Modification
*-------------------------------------------------------------------------------
*  $Revision:   $$Author:     $$Date:     $
*
*******************************************************************************/

#ifndef DAVINCIREQUEST_H_INCLUDED
#define DAVINCIREQUEST_H_INCLUDED

/******************************************************************************
 *
 *  Function Name : davinciRequest_getUniqueID()
 *  Description   : This function will generate unique request Id.
 *
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       : requestID : Unique request Id
 *
 ******************************************************************************/
uint32_t davinciRequest_getUniqueID(void);

/*******************************************************************************
 *
 *  Function Name : davinciRequest_getFreeSlot
 *  Description   : This function will traverse the global list and find the
 *                  available request id and Set the flag as unavilable
 *
 *  Parameters    : user
 *
 *  Changes       : 
 *  Returns       : DavinciRequestNode*   Address of the node 
 *
 ******************************************************************************/
DavinciRequestNode* davinciRequest_getFreeSlot(int32_t user);

 /******************************************************************************
 *
 *  Function Name : davinciRequest_createList()
 *  Description   : This function will allocate memory and initialise the 
 *                  global list with all the slots as avialable.
 *
 *
 *  Parameters    : nodeSize- size of the node
 *                : *genericList - linked list
 *                : listSize  - no of elements
 *                : user         - genericlist indentifier
 *
 *  Changes       :
 *  Returns       : ERR_DAVINCI_NOMEM - if malloc fails
 *                : ERR_DAVINCI_OK    - if initialisation is sucess
 *
 ******************************************************************************/
int32_t davinciRequest_createList(uint32_t nodeSize, 
                                 DavinciRequestList *genericList,
                                 uint32_t listSize, 
                                 int32_t user);


/*******************************************************************************
 *
 *  Function Name : davinciRequest_getNodeAddressForID()
 *  Description   : This function will traverse the global list and find the 
 *                  corresponding node 
 *
 *  Parameters    : requestID -  RequestID for which address to be searched.
 *
 *  Changes       : 
 *  Returns       : DaVinciRequestList*   Address of the node 
 *
 ******************************************************************************/
DavinciRequestNode* davinciRequest_getNodeAddressForID(uint32_t requestID, 
                                                       int32_t user);


/*******************************************************************************
 *
 *  Function Name : davinciRequest_freeSlot
 *  Description   : free slot for the given genericList 
 *
 *  Parameters    : genericlist indentifier and slot to be freed 
 *
 *  Changes       : 
 *  Returns       : void
 *
 ******************************************************************************/
void davinciRequest_freeSlot(int32_t user, int32_t slot);

/*******************************************************************************
 *
 *  Function Name : davinciRequest_deleteList
 *  Description   : free the alloacted memory for given user
 *
 *  Parameters    : genericlist indentifier and slot to be freed 
 *
 *  Changes       : 
 *  Returns       : void
 *
 ******************************************************************************/
void davinciRequest_deleteList(int32_t user);

#endif/* DAVINCIREQUEST_H_INCLUDED */



