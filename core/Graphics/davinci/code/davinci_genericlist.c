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
*  Author              :  RuchiG
*  Originated          :
*
*******************************************************************************/

#include <string.h>
#include <stddef.h>
#include "type.h"
#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "davinciapi.h"
#include "davincidebug.h"
#include "ucos.h"
#include "davinci_genericlist.h"
#include "davincirequest.h"

/* Semaphore for protection  of linked list*/
OS_EVENT* f_listSemaphore = NULL;

/******************************************************************************
 *
 *  Function Name : genericlist_createNode()
 *  Description   : This function will check if the slot is available or 
 *                  not for the given user
 *
 *  Parameters    : user - genericlist identifier  
 *
 *  Changes       :
 *  Returns       : the address of the preallocated node
 *
 ******************************************************************************/
DavinciRequestNode* genericlist_createNode(int32_t user)
{
    DavinciRequestNode *pRequest = NULL;

    DBG((CVR_API, MOD_IMG, "genericlist_createNode \n"));
    
    pRequest = davinciRequest_getFreeSlot(user);
    
    DBG((CVR_API, MOD_IMG, "genericlist_createNode \n"));
    return pRequest;
}



/******************************************************************************
 *
 *  Function Name : genericlist_append()
 *  Description   : This function will append the new request in the linked list
 *
 *  Parameters    : pHead      -  Pointer containing the head of the list.
 *                : newRequest -  Pointer containing the node which is to be 
 *                                appended.  
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void genericlist_append(DavinciRequestNode** pHead, 
                        DavinciRequestNode* newRequest)
{

    DavinciRequestNode *node = NULL ;
    
    
    DBG((CVR_API, MOD_IMG, "genericlist_append \n"));

    if((NULL != pHead) && (NULL != newRequest))
    {
        genericlist_lock(); 
        node = *pHead;
        newRequest->next = NULL;
        
        /* is it the first item */
        if(*pHead == NULL)
        {
            *pHead = newRequest;
        }
        else
        {    
            /* Traverse down to end of the list.*/
            while(node->next != NULL)
                node = node->next;
            
            /* Append at the end of the list */
            node->next = newRequest;
        }
        
        genericlist_unlock();
    }
    
    DBG((CVR_API, MOD_IMG, "genericlist_append \n"));
}

/******************************************************************************
 *
 *  Function Name : genericlist_delete()
 *  Description   : This function will delete the node from the list.
 *
 *
 *  Parameters    : pHead         -  Pointer containing the head of the list.
 *                : cancelRequest -  Pointer containing the node which is to be 
 *                                   deleted.  
 *                : user          - genericlist identifier
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void genericlist_delete(DavinciRequestNode** pHead,
                        DavinciRequestNode* cancelRequest,
                        int32_t user)
{
    DavinciRequestNode *node = NULL;

    DBG((CVR_API, MOD_IMG, "genericlist_delete \n"));

    if((NULL != pHead) && (NULL != cancelRequest))
    {
        genericlist_lock();
        node = *pHead;
        
        /* if there is only one node in the list */
        if ( (*pHead == cancelRequest) && (cancelRequest->next == NULL))
        {
            *pHead = NULL;
        }
        
        /* is it the first item */
        else if (*pHead == cancelRequest)
        {
            *pHead = (*(pHead))->next;
        }
        
        /* if the node to be deleted is in middle */
        else
        {
            while((node->next != NULL) && (node->next != cancelRequest))
                node = node->next;
            
            /* add it to the tail */
            node->next = cancelRequest->next;
        }

        /* Make the slot as available */
        davinciRequest_freeSlot(user, cancelRequest->slot);

        genericlist_unlock();    
    }
    
    DBG((CVR_API, MOD_IMG, "genericlist_delete \n"));
}

/*******************************************************************************
 *
 *  Function Name : genericlist_createLock()
 *  Description   : Initializes the semaphore which will prevent any linked list
 *                  updation simultaneously from app task and gfx task.
 *
 *  Parameters    : None
 *  Changes       :  
 *  Returns       : none
 *
 ******************************************************************************/
void genericlist_createLock(void)
{    
    DBG((CVR_API, MOD_IMG, "genericlist_createLock \n"));
        
    if ( f_listSemaphore == NULL )
    {
        f_listSemaphore = OSSemCreate(1);        
    }

    DBG((CVR_API, MOD_IMG, "genericlist_createLock \n"));
}

/*******************************************************************************
 *
 *  Function Name : genericlist_lock()
 *  Description   : Acquires the semaphore 
 *
 *  Parameters    : None
 *  Changes       :  
 *  Returns       : none
 *
 ******************************************************************************/
void genericlist_lock(void)
{
    int32_t err = ERR_DAVINCI_FAILED;    
    
    DBG((CVR_API, MOD_IMG, "genericlist_lock \n"));                
    OSSemPend( f_listSemaphore, 0, (uint8_t *)&err);
    DBG((CVR_API, MOD_IMG, "genericlist_lock \n"));
}

/*******************************************************************************
 *
 *  Function Name : genericlist_unlock()
 *  Description   : Releases the semaphore.  
 *
 *  Parameters    : None
 *  Changes       :  
 *  Returns       : none
 *
 ******************************************************************************/
void genericlist_unlock(void)
{        
    DBG((CVR_API, MOD_IMG, "genericlist_unlock \n"));        
    OSSemPost( f_listSemaphore);
    DBG((CVR_API, MOD_IMG, "genericlist_unlock \n"));
}


