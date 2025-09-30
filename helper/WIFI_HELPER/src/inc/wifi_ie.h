/**
*   @file wifi_ie.h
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
*-------------------------------------------------------------------------
*
*   This file along with wifi_ie.c provides functionality for parsing the information elements (IE) of an A.P/STA
*/

#ifndef _WIFI_IE_H_
#define _WIFI_IE_H_

#include <net/if.h>
#include "nds/xwifi.h"
#include "wifi_handler.h"
//#include "wifi_nl_comm.h"
#include "wifi_ieee80211.h"

/**
*   @brief structure to represent an IE object
*   IE object can be represented as 
*
*   -------------------------------------
*  | ie type | ie length | ie data        |
*   --------------------------------------
*   1 byte     1 byte       <lenght> bytes
*/
struct ieattr
{
    uint8_t ieType; /* ie type */
    uint8_t ieLength; /* ie length */
    /* data follows after this */
}__attribute__((packed));



/**
*   @brief structure to maintain a ie list
*/
struct ielist
{
    struct ieattr *ieattr;
    struct ielist *next;
};


/**
*   @brief macro to go to the next ie in the ie list
*/
#define IE_NEXT_ATTR_LOC(attr) (struct ieattr *)((char *) attr + (attr->ieLength) + sizeof(struct ieattr))

/**
*   @brief macro to get the data location 
*/
#define IE_ATTR_DATA_LOC(attr) (unsigned char *)((char *)attr + sizeof(struct ieattr))


/**
* ie attribute types
*/
#define WIFI_IE_ATTR_WLAN_EID_SSID              0
#define WIFI_IE_ATTR_WLAN_EID_DS_PARAMS         1
#define WIFI_IE_ATTR_WLAN_EID_RSN               2
#define WIFI_IE_ATTR_WLAN_EID_WPA               3
#define WIFI_IE_ATTR_WLAN_EID_SUPP_RATES        4
#define WIFI_IE_ATTR_WLAN_EID_EXT_SUPP_RATES    5


#define WIFI_IE_ATTR_LAST   WIFI_IE_ATTR_WLAN_EID_EXT_SUPP_RATES
#define WIFI_IE_ATTR_MAX    WIFI_IE_ATTR_LAST + 1


/**
*   @brief This function parses the ie attributes
*/
extern int wifi_ie_parse_attributes(void *data, int length, unsigned long *ie_attributes);

/**
*   @brief This function adds an ieattr into the ielist
*/
extern struct ielist * wifi_ie_add_to_list(struct ielist *ielist, struct ieattr *ieattr);

/**
*   @brief This function deletes the ielist, freeing the ieattr and ieattr data
*/
extern void wifi_ie_delete_list(struct ielist *ielist);

/**
*   @brief This function searches the ieattr from the ielist with type and returns it
*/
extern struct ieattr *wifi_ie_get_ie(struct ielist *ielist,uint8_t type);


/**
*   @brief This function frames a WSC IE (used for WPS) and returns it. The callers has to free the memory.
*/
extern struct ieattr *wifi_frame_wsc_ie(void);

#endif
/* end of file*/
