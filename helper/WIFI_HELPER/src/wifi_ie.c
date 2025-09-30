/**
*   @file wifi_ie.c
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
*----------------------------------------------------------------------
*
*   This file provides the functionality to parse and maintian the information elements
*/

#include "wifi_ie.h"
#include "wifi_handler.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "wifi_ieee80211.h"

/**
*   @brief This function parses the ie attributes from the input parameter 'data' and stores it in the 'ie_attributes' out parameter
*   @param[in] data - data containing ie attributes
*   @param[in] length - length of the data
*   @param[out] ie_attributes - parsed ie attribute start locations are stored in this.
*               the caller after calling this function, can access ies as 
*               if(ie_attributes[WLAN_EID_RSN])
*               {
*                   ieattr = (struct ieattr *)ie_attributes[WLAN_EID_RSN];
*                   ieatr->ieType...
*                   ....
*               }
*
*   @return returns the number of attributes parsed
*/
int wifi_ie_parse_attributes(void *data, int length, unsigned long *ie_attributes)
{
    int noOfAttributes = 0;
    int8_t iIndex = -1;

    struct ieattr *attr = (struct ieattr *)data;

    if(!data)
        return 0;

    WIFIH_ENTER();

    while(length > 0)
    {
        iIndex = -1;
        WIFIH_INFO_EXTRA(("ieType = %d : length = %d",attr->ieType,attr->ieLength));
        
        switch(attr->ieType)
        {
            case WIFI_IE_ID_SSID:
                iIndex = WIFI_IE_ATTR_WLAN_EID_SSID;
                break;

            case WIFI_IE_DS_PARAMS:
                iIndex = WIFI_IE_ATTR_WLAN_EID_DS_PARAMS;
                break;

            case WIFI_IE_RSN:
                WIFIH_INFO_EXTRA(("WIFI_IE_RSN"));
                iIndex = WIFI_IE_ATTR_WLAN_EID_RSN;
                break;

            case WIFI_IE_WPA:
                iIndex = WIFI_IE_ATTR_WLAN_EID_WPA;
                break;

            case WIFI_IE_SUPPORTED_RATES:
                iIndex = WIFI_IE_ATTR_WLAN_EID_SUPP_RATES;
                break;

            case WIFI_IE_EXT_SUPP_RATES:
                iIndex = WIFI_IE_ATTR_WLAN_EID_EXT_SUPP_RATES;
                break;

            default:
                iIndex = -1;
                break;
        }


        if(attr->ieLength == 0)
            iIndex = -1;


        /* found a valid IE index. store the attr address in ie_attributes*/
        if(iIndex != -1)
        {
            ie_attributes[iIndex] = (unsigned long)attr;
            noOfAttributes++;
        }

        length -= attr->ieLength + sizeof(struct ieattr);
        attr = IE_NEXT_ATTR_LOC(attr);
    }
    
    return noOfAttributes;
}

/**
*   @brief This function adds an ieattr into the ielist
*/
struct ielist *wifi_ie_add_to_list(struct ielist *ielist, struct ieattr *ieattr)
{
    struct ielist *list;
    struct ielist *tmp;


    WIFIH_ENTER_E();
   
    
    list = malloc(sizeof(struct ielist));
    memset(list,0,sizeof(struct ielist));

    list->ieattr = ieattr;

    if(ielist == NULL)
    {
        WIFIH_INFO_EXTRA(("First element added"));        
        return list;
    }
    tmp = ielist;
    while(tmp->next != NULL)
        tmp = tmp->next;

    tmp->next = list;


    WIFIH_EXIT_VOID_E();

    return ielist;
}



/**
*   @brief This function deletes the ielist, freeing the ieattr
*/
void wifi_ie_delete_list(struct ielist *ielist)
{
    struct ielist *list;
    list = ielist;


    WIFIH_ENTER_E();

    while(ielist != NULL)
    {
        WIFIH_INFO_EXTRA(("ielist is not NULL"));
        list = ielist;
        ielist = ielist->next;

        if(list->ieattr)
            free(list->ieattr);
        free(list);
    }

    WIFIH_EXIT_VOID_E();
    
}


/**
*   @brief This function searches the ieattr from the ielist with type and returns it
*/
struct ieattr *wifi_ie_get_ie(struct ielist *ielist,uint8_t type)
{
    struct ieattr *ieattr = NULL;


    WIFIH_ENTER_E();

    
    while(ielist != NULL)
    {       
        ieattr = ielist->ieattr;

        if(ieattr == NULL)
        {            
            continue;
        }
        
        if(ieattr->ieType == type)
        {
            WIFIH_INFO_EXTRA(("ieattr found"));
            break;
        }

        ielist = ielist->next;
    }

    if(ielist == NULL)
    {
        WIFIH_INFO_EXTRA(("ieattr not found"));        
        return NULL;
    }
    

    WIFIH_EXIT_VOID_E();

    return ieattr;
}


struct ieattr *wifi_frame_wsc_ie(void)
{
    struct ieattr *ie = NULL;
    char *data;

    ie = malloc(100);
    if(!ie)return NULL;
    ie->ieType = 221;
    data = ((char *)ie + sizeof(struct ieattr));
    /*Ouid*/
    data[0] = 0x00;
    data[1] = 0x50;
    data[2] = 0xf2;
    data[3] = 0x04;
    data += 4;
    
    /*version attribute*/
    data[0] = 0x10; /*attribute 16 bits*/
    data[1] = 0x4a;
    data[2] = 0x00; /*len 16 bits - value = 1*/
    data[3] = 0x01;
    data[4] = 0x10; /*version value*/
    data += 5;

    /*Request type attribute*/
    data[0] = 0x10; /*attribute 16 bits*/
    data[1] = 0x3b;
    data[2] = 0x00; /*len 16 bits - value = 1*/
    data[3] = 0x01;
    data[4] = 0x1; /*Enrolle with open info*/
    data += 5;
    ie->ieLength = ((data - (char *)ie) - sizeof(struct ieattr));
    WIFIH_INFO((" -- WSC IE length  = %d\n", ie->ieLength));
    return ie;
}

/* end of file */
