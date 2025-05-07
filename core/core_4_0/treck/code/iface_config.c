/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : TRECK
*  File Name        : iface_config.c
*  Author           : Divya K.V.
*  Originated       : 31/12/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"

/* Intermodule includes */
#include "iface_config.h"

/* Intramodule includes */
#include "trdhcp_config.h"

/* ULive01481062 */
typedef struct iface_config_details
{
    USHORT iface_index;
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH];
    UBYTE dhcp_option60_in_req[MAX_LEN_DHCP_OPTION60_STRING];
    UBYTE dhcp_option60_in_offer[MAX_LEN_DHCP_OPTION60_STRING];
    BOOLEAN verify_offer;
}IFACE_CONFIG_DETAILS;


/* f_iface_config_details will contain details of the supported interfaces on the box. This will come from project defines.
For ethernet : iface_index = 0; CM = 1; wifi = 2 ;
Also when there is only one interface supported on the box OR in the default settings : iface_index will be defined to 0*/
#if defined(IFACE_CONFIGURATION_DETAILS)
static IFACE_CONFIG_DETAILS f_iface_config_details[] = IFACE_CONFIGURATION_DETAILS;
#else
static IFACE_CONFIG_DETAILS f_iface_config_details[] = {{0,DEFAULT_ETHERNET_INTERFACE,CORE_IP_DHCP_VENDOR_CLASS_ID,{0},FALSE}};
#endif
static USHORT f_current_iface_index = 0 ; /* This will store the index into f_iface_config_details array, from where the currently chosen interface's details can be found. */

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
static UBYTE f_dhcp_option60_in_req[MAX_NUM_COEXISTING_NW_INTERFACES][MAX_LEN_DHCP_OPTION60_STRING] = {CORE_IP_DHCP_VENDOR_CLASS_ID};
static UBYTE f_iface_name[MAX_NUM_COEXISTING_NW_INTERFACES][MAX_IFACE_NAME_LENGTH] = {DEFAULT_ETHERNET_INTERFACE};
#endif/*ENABLE_MULTI_IF_COEXISTENCE_SUPPORT*/

/****************************************************************************************
 *  Function Name : GetIfaceName
 *  Description   : This function retrieves the interface name based on port_index from f_iface_config_details
 *  Parameters    : IN:
 *                      USHORT port_index : Port index to be used for return path
 *                         OUT:
 *                      UBYTE *iface_name : interface name corresponding to above port_index
 *  Returns       :  none
 *
 ****************************************************************************************/
void GetIfaceName(USHORT port_index, UBYTE *iface_name)
{
    USHORT indx = 0;
    USHORT num_of_iface = (sizeof(f_iface_config_details)/sizeof(f_iface_config_details[0]));
    
    for(indx=0; indx<num_of_iface ; indx++)
    {
        if(port_index == f_iface_config_details[indx].iface_index)
        {
            strncpy((char*)iface_name, (const char*)f_iface_config_details[indx].iface_name, MAX_IFACE_NAME_LENGTH);
            break;
        }
    }
}


/****************************************************************************************
 *  Function Name : SetCurrentIfaceIndex
 *  Description   : This function wil set f_current_iface_index based on port_index
 *  Parameters    : IN:
 *                      USHORT port_index : Port index to be used for return path
 *  Returns       :  none
 *
 ****************************************************************************************/
void SetCurrentIfaceIndex(USHORT port_index)
{
    USHORT indx = 0;
    USHORT num_of_iface = (sizeof(f_iface_config_details)/sizeof(f_iface_config_details[0]));

    for(indx=0; indx<num_of_iface; indx++)
    {
        if(port_index == f_iface_config_details[indx].iface_index)
        {
            f_current_iface_index = indx;
            break;
        }
    }
}


/****************************************************************************************
 *  Function Name : IsOfferValidationRequired
 *  Description   : This function returns the verify_offer field from the currently set interface's details
 *  Parameters  : none
 *  Returns       :  BOOLEAN TRUE/FALSE
 *
 ****************************************************************************************/
BOOLEAN IsOfferValidationRequired(void)
{
    return f_iface_config_details[f_current_iface_index].verify_offer ;
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
/****************************************************************************************
 *  Function Name : SetConfig_DhcpOption60InReq
 *  Description   : This function set the DHCP Option 60 to be sent in the DHCP messages from STB
 *  Parameters    : IN:
 *						DhcpVendorClassId:DHCP Vendor Class ID to be used while DHCP request
 *  Returns       :  none
 *
 ****************************************************************************************/
void SetConfig_DhcpOption60InReqBasedOnIfaceName(UBYTE *dhcp_vendor_class_id, UBYTE *iface_name)
{
    UBYTE index = 0;

    for ( index = 0; index < MAX_NUM_COEXISTING_NW_INTERFACES; ++index )
    {
        strncpy(f_dhcp_option60_in_req[index],&dhcp_vendor_class_id[index*MAX_LEN_DHCP_OPTION60_STRING],(MAX_LEN_DHCP_OPTION60_STRING-1U));
        f_dhcp_option60_in_req[index][MAX_LEN_DHCP_OPTION60_STRING-1U] = '\0';

        strncpy(f_iface_name[index],&iface_name[index*MAX_IFACE_NAME_LENGTH],(MAX_IFACE_NAME_LENGTH-1U));
        f_iface_name[index][MAX_IFACE_NAME_LENGTH-1U] = '\0';
    }
}

/****************************************************************************************
 *  Function Name : SetConfig_DhcpOption60InReq
 *  Description   : This function set the DHCP Option 60 to be sent in the DHCP messages from STB
 *  Parameters    : IN:
 *						DhcpVendorClassId:DHCP Vendor Class ID to be used while DHCP request
 *  Returns       :  none
 *
 ****************************************************************************************/
UBYTE *GetConfig_DhcpOption60InReqBasedOnIfaceName(UBYTE *iface_name)
{
    UBYTE index = 0;

    for ( index = 0; index < MAX_NUM_COEXISTING_NW_INTERFACES; ++index )
    {
        if ( OK == strcmp(iface_name,f_iface_name[index]))
        {
            return f_dhcp_option60_in_req[index];
        }
    }
}
#endif/*ENABLE_MULTI_IF_COEXISTENCE_SUPPORT*/
/****************************************************************************************
 *  Function Name : GetConfig_DhcpOption60InReq
 *  Description   : This function returns the DHCP Option 60 to be sent in the DHCP messages from STB
 *  Parameters  : none
 *  Returns       :  UBYTE * dhcp_option60_in_req
 *
 ****************************************************************************************/
UBYTE *GetConfig_DhcpOption60InReq(void)
{
    return (f_iface_config_details[f_current_iface_index].dhcp_option60_in_req);
}


/****************************************************************************************
 *  Function Name : GetConfig_DhcpOption60InOffer
 *  Description   : This function returns the DHCP Option 60 to validate all DHCP OFFERs against
 *  Parameters  : none
 *  Returns       :  UBYTE * dhcp_option60_in_offer
 *
 ****************************************************************************************/
UBYTE *GetConfig_DhcpOption60InOffer(void)
{
    return (f_iface_config_details[f_current_iface_index].dhcp_option60_in_offer);
}


