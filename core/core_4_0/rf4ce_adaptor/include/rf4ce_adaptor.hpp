/*****************************************************************************
*  Copyright (c) 2018 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            : Core
*  Task/Module Name        : MWService
*  File Name               : rf4ce_adaptor.hpp
*  Author                  : Uvaraja Pandian
*  Originated              : 15-01-2018
*  Description             : MW Service adaptor provided for DBUS.
*
******************************************************************************/

#ifndef __RF4CE_ADAPTOR__
#define __RF4CE_ADAPTOR__

typedef struct _rf4cebuf_notified_list_
{
    ULONG identifier;
    HDISHIM_RF4CE_GENERICRW_DATA gen_data;
} RF4CEBUF_NOTIFIED_LIST;

/*****************************************************************************
* Function Name :   Rf4ceAdapterReceiveData
* Description   :
* Parameters    :
* Changes       :
* Returns       :
*****************************************************************************/
void Rf4ceAdapterReceiveData(const std::vector< uint8_t >& deviceID, const uint32_t& seqNo, const uint32_t& maxMsg,
                    std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToReceive,
                    uint32_t& status);

/*****************************************************************************
* Function Name :   Rf4ceAdapterSendData
* Description   :
* Parameters    :
* Changes       :
* Returns       :
*****************************************************************************/
uint32_t Rf4ceAdapterSendData(const std::vector< uint8_t >& deviceID, const std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToWrite);

#endif /* !__RF4CE_ADAPTOR__ */
