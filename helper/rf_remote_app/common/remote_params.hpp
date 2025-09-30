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
*  Project Name        :
*  Task/Module Name    :
*  File Name           :  remote_params.hpp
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


#ifndef _UAPI_REMOTE_PARAMS_
#define _UAPI_REMOTE_PARAMS_

#include "device_param.hpp"
#include "rf4ce_cdi_header.hpp"

class UAPI_RemoteParams : public DeviceParams
{
    protected:
        uint8_t deviceAddr[RF4CECDI_DEVICE_ADDRESS_LENGTH];
        uint8_t profileID;
        uint16_t vendorID;
    public:
        UAPI_RemoteParams();
        void setProfileID(uint8_t profileID);
        uint8_t getProfileID();
        void setVendorID(uint16_t vendorID);
        uint16_t getVendorID();
        virtual uint8_t* getDeviceAddr();
};

#endif /* !_UAPI_REMOTE_PARAMS_ */

