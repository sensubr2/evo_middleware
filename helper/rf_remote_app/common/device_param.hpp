/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS
*  Task/Module Name    :  RF4CE OTA
*  File Name           :  device_param.hpp
*  Author              :  Uvaraja Pandian
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef __DEVICE_PARAM_H__
#define __DEVICE_PARAM_H__

class DeviceParams
{
    protected :
        uint32_t deviceID; /*Remote ID*/

    public :
        virtual uint8_t* getDeviceAddr() = 0;
};

#endif /* !__DEVICE_PARAM_H__ */
