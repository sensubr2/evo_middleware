/* *****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Task/Module Name    :  Graphics
*  File Name           :  davinci_genericlist.h
*  Description         :  Header file containing the list API's
*  Author              :  Ruchi Gupta
*  Originated          :  
*
*******************************************************************************/

#ifndef _DAVINCI_GENERIC_LIST_H_
#define _DAVINCI_GENERIC_LIST_H_


/*******************************************************************************
* public data
*******************************************************************************/
/* Macro defining the no of users for davinci request list  */     
#define DAVINCI_REQUEST_LIST_USER       5

typedef struct tagDavinciRequestNode
{
    void *data;      /* Pointer to the data */
    uint8_t slot;    /* Slot number used for traversing */
    uint32_t requestID;
    struct tagDavinciRequestNode *next; 
}DavinciRequestNode;

typedef struct
{
    DavinciRequestNode *request;   /* Address of the pre allocated memory */
    BOOLEAN available;             /* Indicates the availability of the slot */
}DavinciRequestList;

typedef enum tagGenericListUsers
{
    DAVINCI_ASYNCIMAGEDECODING_LIST = 0   

} DAVINCI_GENERICLIST_USERS;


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
                        DavinciRequestNode* newRequest);

/******************************************************************************
 *
 *  Function Name : genericlist_delete()
 *  Description   : This function will delete the node from the list.
 *
 *
 *  Parameters    : pHead      -  Pointer containing the head of the list.
 *                : cancelRequest -  Pointer containing the node which is to be 
 *                                deleted.  
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void genericlist_delete(DavinciRequestNode** pHead,
                        DavinciRequestNode* cancelRequest,
                        int32_t user);

/*******************************************************************************
 *
 *  Function Name : genericlist_createNode
 *  Description   : This function will get the slot free slot address and get 
 *                  the unique id and return  back the node
 *
 *  Parameters    : genric list user
 *
 *  Changes       : 
 *  Returns       : DavinciRequestNode*   Address of the node 
 *
 ******************************************************************************/
DavinciRequestNode* genericlist_createNode(int32_t user);

/*******************************************************************************
 *
 *  Function Name : genericlist_createLock()
 *  Description   : Initialises the semaphore which will prevent any linked list
 *                  updation simultaneously from app task and gfx task.
 *
 *  Parameters    : None
 *  Changes       :  
 *  Returns       : none
 *
 ******************************************************************************/
void genericlist_createLock(void);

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
void genericlist_lock(void);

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
void genericlist_unlock(void);

#endif /*_DAVINCI_GENERIC_LIST_H_ */
