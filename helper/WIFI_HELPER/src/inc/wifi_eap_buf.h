/**
*   @file wifi_eap_buf.h
*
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
*
*   This file along with wifi_eap_buf.c is part of Wifi EAP Buffer module.
*   Wifi EAP Buffer module is a very small module which provides the functionality
*   to store the EAP data. 
*
*   It provides a structure WifiEAPBuf. This structure tries to model the skbuff kernel structure, providing the similar
*   functions like push, put, pull, trim etc.
*   It is not a perfect and complete implementation of skbuff, but have tried to model some part of it.
*/
#ifndef _EAP_BUF_H_
#define _EAP_BUF_H_

#include <net/if.h>
#include "nds/xwifi.h"





/**
*   @brief Structure to store the EAP  buffer
*
*   head - points to the start of the EAP data
*   end - points to the end of the EAP data
*   data and tail - keeps changing position betwen head and end (when wifi_eapb_put, wifi_eapb_push, wifi_eapb_pull.. functions are called)
*/
typedef struct eap_buf
{
    int sockFd;         /**< socket fd to be used for sending and receiving this buffer */
    int ifIndex;        /**< wifi interface index */
    int protocol;       /**< Protocol to be used. 0x888E Port Access Entity Ethernet Type is used */
    unsigned char private[8];   /**< private data */
    XWifiMacAddress sourceAddr; /**< source address of this EAP packet */
    XWifiMacAddress destAddr;   /**< destination mac address of this EAP packet */
    unsigned char *eapHeader;   /**< This pointer points to the EAP Header */
    unsigned char *head;        /**< this pointer points to the top of the data */
    unsigned char *data;        /**< this pointer points to the present data position */
    unsigned char *tail;        /**< this pointer points to the present tail position */
    unsigned char *end;         /**< this pointer points to the end of the data */
    int dataLength;             /**< data length */
    int totalLength;            /**< total length i,e length of the complete packet including the data */
    
}WifiEAPBuf;


#if defined (WIFI_SUPP_SM_SUPPORT) || defined (WIFI_WPS_SUPPORT)


/**
*   @brief This structure is used to maintain a linked list of EAP Buffers
*/
typedef struct eap_buf_list
{
    WifiEAPBuf *eapBuf;   /**< EAP buffer */
    struct eap_buf_list *next; /**< next Eap Buffer in the list */
}WifiEapBufList;


/**
*   @brief This function allocates memory for the WifiEAPBuf and returns it. 
*           Total size allocated will be sizeof(WifiEAPBuf) + length
*
    @param[in] length - data length of this EAP Buffer
*/
extern WifiEAPBuf *wifi_eapb_alloc(int length);

/**
*   @brief This function is used to allocate space for the data of the EAPBuf.
*   @param[in] eapBuf - WifiEAPBuf pointer
*   @param[in] size -  size of the data to be allocated
*/
extern unsigned char  *wifi_eapb_alloc_data(WifiEAPBuf *eapBuf,int size);


/**
*   @brief This function reserves some space on the data of the EAP buffer
*/  
static inline void wifi_eapb_reserve(WifiEAPBuf *eapBuf, int len)
{
    eapBuf->data += len;
    eapBuf->tail += len;
}


/**
*   @brief This function reserves data in the data buffer of the EAP buffer and returns the pointer
*          The caller has to first call this reserving data of length specified in input parameter len.
*          The caller can then copy the data into the pointer returned by this function. It should not
*          copy data greater than the lenght reserved. 
*          This function has to be used during the framing of the EAP packet to be sent
*/
extern unsigned char *wifi_eapb_put(WifiEAPBuf *eapBuf, int len);

/**
*   @brief This function reserves data of length 'len' at the start of the data
*/
extern unsigned char *wifi_eapb_push(WifiEAPBuf *eapBuf, int len);

/**
*   @brief This function removes data from the start of the buffer of length 'len'
*          This function will be used during the processing of the received EAP frame
*/
extern unsigned char *wifi_eapb_pull(WifiEAPBuf *eapBuf, int len);
extern void wifi_eapb_trim(WifiEAPBuf *eapBuf, int len);


/**
*   @brief This function frees the EAP buffer along with the data
*/
extern void wifi_eapb_free(WifiEAPBuf *eapBuf);

/**
*   @brief This function frees the data of the EAP buffer
*/
extern void wifi_eapb_data_free(WifiEAPBuf *eapBuf);

/**
*   @brief This function adds the eapBuf to the tail of the EAPBuffer list
*/  
extern void wifi_eapb_add_to_list(WifiEAPBuf *eapBuf);

/**
*   @nbrief This function returns the eapBuf from the EAPBuffer list
*/
extern WifiEAPBuf *wifi_eapb_get_from_list(void);

/**
*   @brief This function deletes the entire EAP Buffer list
*/
extern void wifi_eapb_delete_list(void);

#endif /* WIFI_SUPP_SM_SUPPORT || WIFI_WPS_SUPPORT */

#endif
/* End of file */
