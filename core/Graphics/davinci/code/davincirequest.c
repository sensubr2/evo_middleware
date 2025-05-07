/*******************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name        :  Graphics
*  Task/Module Name    :  
*  File Name           :  davinci_genericlist.c

*******************************************************************************/
#include <string.h>
#include <stddef.h>
#include <limits.h>
#include "type.h"
#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "davinciapi.h"
#include "davincidebug.h"
#include "davinciheap.h"
#include "davinci_genericlist.h"
#include "davincirequest.h"

typedef struct tagDavinciRequestUserList
{
    int32_t user;
    int32_t maxRequest;
    DavinciRequestList *genericList;    
    struct tagDavinciRequestUserList *next; 
}DavinciRequestUserList;

static DavinciRequestUserList f_userlist[DAVINCI_REQUEST_LIST_USER];
static uint32_t f_genericListCount = 0;

/* Unique request Id*/
static uint32_t f_requestID = 0;

static DavinciRequestList* getList(int32_t user);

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
uint32_t davinciRequest_getUniqueID(void)
{
    if(f_requestID == INT_MAX)
      f_requestID = 0;
    
    return f_requestID++;    
}

/*******************************************************************************
 *
 *  Function Name : davinciRequest_getFreeSlot()
 *  Description   : This function will traverse the global list and find the
 *                  address and Set the flag as unavailable
 *
 *  Parameters    :  user         - genericlist identifier
 *
 *  Changes       : 
 *  Returns       : DavinciRequestNode*   Address of the node 
 *
 ******************************************************************************/
DavinciRequestNode* davinciRequest_getFreeSlot(int32_t user)
{
    int32_t noOfRequest             = 0;
    DavinciRequestNode *request     = NULL;
    DavinciRequestList *genericList = NULL;
    
    DBG((CVR_API, MOD_IMG, "davinciRequest_getFreeSlot\n"));

    genericList = getList(user);

     if (genericList == NULL)
        return request;
        
    /* traverse the array to find the corresponding address */
    for(noOfRequest = 0; noOfRequest < (f_userlist[user].maxRequest); noOfRequest++)
    {
        /* Check which one is the first available */
        if( TRUE == genericList[noOfRequest].available)
        {
            request = genericList[noOfRequest].request;
            request->slot = noOfRequest;
            /* Update the availability as false */
            genericList[noOfRequest].available = FALSE;
            /* Found the address so break */
            break;
        }
        else
        {
            DBG((CVR_ERR, MOD_IMG, "davinciRequest_getFreeSlot::Slot[%d] not available \n",noOfRequest));
        }
    }
    DBG((CVR_API, MOD_IMG, "davinciRequest_getFreeSlot\n"));
    return request;
}

/*******************************************************************************
 *
 *  Function Name : davinciRequest_getNodeAddressForID
 *  Description   : This function will traverse the global list and find the 
 *                  corresponding node 
 *
 *  Parameters    : requestID -  RequestID for which address to be searched.
 *                   user     - genericlist identifier 
 *
 *  Changes       : 
 *  Returns       : DaVinciRequestList*   Address of the node 
 *
 ******************************************************************************/
DavinciRequestNode* davinciRequest_getNodeAddressForID(uint32_t requestID,
                                                       int32_t user)
{
    int32_t noOfRequest             = 0;
    DavinciRequestNode *request     = NULL;
    DavinciRequestList *genericList = NULL;
    
    DBG((CVR_API, MOD_IMG, "davinciRequest_getNodeAddressForID \n"));

    genericList = getList(user);

     if (genericList == NULL)
        return request;

     for(noOfRequest = 0; noOfRequest < (f_userlist[user].maxRequest);
         noOfRequest++)
     {
         if(requestID == genericList[noOfRequest].request->requestID)
         {
             request = genericList[noOfRequest].request;
             break;
         }
         else
         {
             DBG((CVR_ERR, MOD_IMG, "davinciRequest_getNodeAddressForID:: Node not availale \n"));
         }
     }

     DBG((CVR_API, MOD_IMG,"davinciRequest_getNodeAddressForID exit request=%d \n",request));
     return request;
}


 /******************************************************************************
 *
 *  Function Name : davinciRequest_createList()
 *  Description   : This function will allocate memory and initialize the
 *                  global list with all the slots as available.
 *
 *
 *  Parameters    : nodeSize- size of the node
 *                : *genericList - linked list
 *                : listSize  - no of elements
 *                : user         - genericlist identifier
 *
 *  Changes       :
 *  Returns       : ERR_DAVINCI_NOMEM - if malloc fails
 *                : ERR_DAVINCI_OK    - if initialization is success
 *
 ******************************************************************************/
int32_t davinciRequest_createList(uint32_t nodeSize, 
                                 DavinciRequestList *genericList,
                                 uint32_t listSize, 
                                 int32_t user)
{
    uint32_t  i    = 0;
    int32_t status  = ERR_DAVINCI_FAILED;    
    DavinciRequestNode *request = NULL;

    DBG((CVR_API, MOD_IMG, "davinciRequest_createList \n")); 

    if((0 == nodeSize) || (NULL == genericList) ||(0 == listSize) || (user < 0))
    {
       DBG((CVR_ERR, MOD_IMG, "davinciRequest_createList::Illegal Argument \n"));
       return ERR_DAVINCI_BADPARAM;
    }
            
    if (f_genericListCount != DAVINCI_REQUEST_LIST_USER)
    {
        f_userlist[f_genericListCount].genericList =  genericList;
        f_userlist[f_genericListCount].user = user;
        f_userlist[f_genericListCount].maxRequest = listSize;
        f_genericListCount++;
    }
    else
    {
        DBG((CVR_ERR, MOD_IMG, "davinciRequest_createList::Cannot create list Max user reached \n"));
        return status;   
    }
  
    for(i=0; i < listSize; i++)
    {
        /* Allocate memory for the Node */
        request = (DavinciRequestNode*)daVinciHEAP_allocate(sizeof(DavinciRequestNode), 
                   DAVINCI_HEAP_USER_ASYNC_IMAGE_DECODE_REQUEST);
        if (request == NULL)
        {            
            DBG((CVR_ERR, MOD_IMG, "davinciRequest_createList::Malloc failed \n"));
            status = ERR_DAVINCI_NOMEM;
            break;
        }
        else
        {
            /* Allocate memory for the data */
            request->data = daVinciHEAP_allocate(nodeSize, 
                                DAVINCI_HEAP_USER_ASYNC_IMAGE_DECODE_REQUEST);
            if (request->data == NULL)
            {            
                DBG((CVR_ERR, MOD_IMG, "davinciRequest_createList::Malloc failed \n"));
                status = ERR_DAVINCI_NOMEM;
                if(request != NULL)
                {
                    daVinciHEAP_free(request);
                    request = NULL;
                }
                break;
            }
            
            genericList[i].request = request;
            /* Initialize the flag as available */
            genericList[i].available = TRUE;

            status = ERR_DAVINCI_OK;
        }
    }

    DBG((CVR_API, MOD_IMG, "davinciRequest_createList:: status-%d \n", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : davinciRequest_freeSlot
 *  Description   : frees slot for the given genericList 
 *
 *  Parameters    : genericlist identifier and slot to be freed
 *
 *  Changes       : 
 *  Returns       : void
 *
 ******************************************************************************/
void davinciRequest_freeSlot(int32_t user, int slot)
{
    DavinciRequestList *genericList = NULL;

    /* get the list pointer for the corresponding user*/
    genericList = getList(user);
    if(NULL != genericList)
    {
        /* update the slot as free */
        genericList[slot].available = TRUE;
    }
}

/*******************************************************************************
 *
 *  Function Name : davinciRequest_deleteList
 *  Description   : free the allocated memory for given user
 *
 *  Parameters    : genericlist identifier
 *
 *  Changes       : 
 *  Returns       : void
 *
 ******************************************************************************/
void davinciRequest_deleteList(int32_t user)
{
    DavinciRequestList *genericList = NULL;
    int32_t noOfRequest = 0;

    /* get the list pointer for the corresponding user*/
    genericList = getList(user);
    if(NULL != genericList)
    {
        for(noOfRequest = 0; noOfRequest < (f_userlist[user].maxRequest);
            noOfRequest++)
        {
            if(genericList[noOfRequest].request != NULL)
            {
                daVinciHEAP_free(genericList[noOfRequest].request);
                genericList[noOfRequest].request = NULL;
            }
        }
        f_userlist[user].genericList = NULL;
        f_userlist[user].maxRequest = 0;
        f_userlist[user].user = -1;
    }
}

static DavinciRequestList* getList(int32_t user)
{
    DavinciRequestList *genericList = NULL;
    int i = 0;
    for(i = 0; i < DAVINCI_REQUEST_LIST_USER; i++)
    {
        if (user == f_userlist[i].user)
        {
            genericList = f_userlist[i].genericList;
            break;
        }
    }
    return genericList;    
}

