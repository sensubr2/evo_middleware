/*****************************************************************************
*  Copyright (c) 2015  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RF4CE Adaptor
*  Task/Module Name    :
*  File Name           :  rf4ce_mw_if.hpp
*  Author              :
*  Originated          :
*
*  Description         : Bridge between the MW process and DBus Adaptor for RF4CE notifications
*
*                      :
*
******************************************************************************/
#ifndef __RF4CE_MW_IF_H__
#define __RF4CE_MW_IF_H__

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*****************************************************************************
* Function Name :   RF4CEGenericServiceAdaptorInit
* Description   :   This method initializes the MW Service Adapter
* Parameters    :   void
* Changes       :
* Returns       :   None
*****************************************************************************/
void RF4CEGenericServiceAdaptorInit(void);

/*****************************************************************************
* Function Name :   Rf4ceAdapterNotifyDataReceived
* Description   :   Method to notify the client that the rf4ce data has been recieved.
*                   The data will be stored in the buffer module and it will be notified via dbus.
* Parameters    :   address - Device Address
*                   rw_data - RF4CE data buffer
* Changes       :
* Returns       :   Nothing
*****************************************************************************/
void Rf4ceAdapterNotifyDataReceived(HDISHIM_RF4CEIEEEAddress address, HDISHIM_RF4CE_GENERICRW_DATA *rw_data);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* !__RF4CE_MW_IF_H__ */

