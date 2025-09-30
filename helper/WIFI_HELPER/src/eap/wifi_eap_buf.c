/**
*   @file wifi_eap_buf.c
*
*   Copyright (c) NDS Limited 2011
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*   property rights that may be incorporated with this material.
*/
#include "wifi_eap_buf.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "wifi_handler.h"

#if (defined WIFI_SUPP_SM_SUPPORT || defined WIFI_WPS_SUPPORT)

static WifiEapBufList *eapBufListHead = NULL;
static WifiEapBufList *eapBufListTail = NULL;


/**
*   @brief This function allocates memory for the WifiEAPBuf and returns it. 
*           Total size allocated will be sizeof(WifiEAPBuf) + length
*
    @param[in] length - data length of this EAP Buffer
*/
WifiEAPBuf *wifi_eapb_alloc(int size)
{
    WifiEAPBuf *eapBuf;
    
    eapBuf = (WifiEAPBuf *)malloc(sizeof(WifiEAPBuf));

    if(!eapBuf)
    {
        return NULL;
    }
    
    memset(eapBuf,0,sizeof(WifiEAPBuf));

    /* if size is greater than 0, then allocate memory for the data of the EAPBuffer */
    if(size)
    {
        if(!wifi_eapb_alloc_data(eapBuf,size))
        {
            free(eapBuf);
            return NULL;
        }
    }

    WIFIH_INFO_EXTRA(("EapBuf addr = [%p]",eapBuf));
    return eapBuf;
}



/**
*   @brief This function frees the EAP buffer along with the data
*/
void wifi_eapb_free(WifiEAPBuf *eapBuf)
{
    if(!eapBuf)
        return;

    if(eapBuf->head)
        free(eapBuf->head);
    
    free(eapBuf);
}


/**
*   @brief This function frees the data of the EAP buffer
*/
void wifi_eapb_data_free(WifiEAPBuf *eapBuf)
{
    if((!eapBuf) || (!eapBuf->head))
        return;

    free(eapBuf->head);

    eapBuf->head = eapBuf->data = eapBuf->tail = eapBuf->end = NULL;
    eapBuf->dataLength = 0;
    eapBuf->totalLength = sizeof(WifiEAPBuf);
}


/**
*   @brief This function is used to allocate space for the data of the EAPBuf.
*   @param[in] eapBuf - WifiEAPBuf pointer
*   @param[in] size -  size of the data to be allocated
*/
unsigned char  *wifi_eapb_alloc_data(WifiEAPBuf *eapBuf,int size)
{
    if(!eapBuf)
        return NULL;

    /* head points to the start of the data */
    eapBuf->head = malloc(size);

    if(!eapBuf->head)
        return NULL;

    memset(eapBuf->head,0,size);
    
    eapBuf->data = eapBuf->tail = eapBuf->head;
    eapBuf->end = eapBuf->head + size;

    eapBuf->totalLength = sizeof(WifiEAPBuf) + size;   
    eapBuf->dataLength = 0;

    WIFIH_INFO_EXTRA(("EapBuf data addr = [%p]  : data end = [%p]: size = [%d]",eapBuf->data,eapBuf->end,size));
    return eapBuf->head;
}


/**
*   @brief This function reserves data in the data buffer of the EAP buffer and returns the pointer
*          The caller has to first call this reserving data of length specified in input parameter len.
*          The caller can then copy the data into the pointer returned by this function. It should not
*          copy data greater than the lenght reserved. 
*          This function has to be used during the framing of the EAP packet to be sent
*/
unsigned char *wifi_eapb_put(WifiEAPBuf *eapBuf, int len)
{
    unsigned char *tail = eapBuf->tail;

    /*check if it is not crossing the boundary */
    if(eapBuf->tail + len > eapBuf->end)
    {
    	WIFIH_INFO(("Boundary crossed . Returning NULL"));
    	WIFIH_INFO(("eapBuf->data = [%p] : eapBuf->end = [%p] : eapBuf->tail = [%p]: len = [%d]",eapBuf->data, eapBuf->end, eapBuf->tail, len));
        return NULL;
    }
    
    eapBuf->tail += len;
    eapBuf->dataLength += len;

    return tail;
}


/**
*   @brief This function reserves data of length 'len' at the start of the data
*/
unsigned char *wifi_eapb_push(WifiEAPBuf *eapBuf, int len)
{
    /*check if it is not crossing the boundary */
    if(eapBuf->data - len < eapBuf->head)
        return NULL;
    
    eapBuf->data -= len;
    eapBuf->dataLength += len;

    return eapBuf->data;
}

/**
*   @brief This function removes data from the start of the buffer of length 'len'
*          This function will be used during the processing of the received EAP frame
*/
unsigned char *wifi_eapb_pull(WifiEAPBuf *eapBuf, int len)
{
    if(len > eapBuf->dataLength)
        return NULL;

    eapBuf->dataLength -= len;
    eapBuf->data += len;

    return eapBuf->data;
}


void wifi_eapb_trim(WifiEAPBuf *eapBuf, int len)
{
    eapBuf->dataLength = len;
    eapBuf->tail = eapBuf->data + len;
}




/**
*   @brief This function adds the eapBuf to the tail of the EAPBuffer list
*/ 
void wifi_eapb_add_to_list(WifiEAPBuf *eapBuf)
{
    WifiEapBufList *bufList = malloc(sizeof(WifiEapBufList));
    bufList->eapBuf = eapBuf;
    bufList->next = NULL;

    
    if(eapBufListHead == NULL)
    {
        eapBufListHead = bufList;
        eapBufListTail = bufList;
    }
    else
    {
        eapBufListTail->next = bufList;
        eapBufListTail = bufList;
    }
}



/**
*   @nbrief This function returns the eapBuf from the EAPBuffer list
*/
WifiEAPBuf *wifi_eapb_get_from_list(void)
{
    if(eapBufListHead == NULL)
        return NULL;
    
    WifiEAPBuf *eapBuf;
    WifiEapBufList *bufList;
    
    eapBuf = eapBufListHead->eapBuf;
    bufList = eapBufListHead;

    eapBufListHead = eapBufListHead->next;
    free(bufList);

    return eapBuf;
}


/**
*   @brief This function deletes the entire EAP Buffer list
*/
void wifi_eapb_delete_list(void)
{
    WifiEapBufList *bufList;
    while(eapBufListHead)
    {
        bufList = eapBufListHead;
        eapBufListHead = eapBufListHead->next;      
        wifi_eapb_free(bufList->eapBuf);
        free(bufList);
    }
    
    eapBufListTail = NULL;
}

#endif /* WIFI_SUPP_SM_SUPPORT */

/* end of file */

