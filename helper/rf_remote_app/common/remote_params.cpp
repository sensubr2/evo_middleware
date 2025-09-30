/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS
*  Task/Module Name    :  RF4CE OTA
*  File Name           :  remote_params.cpp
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

#include <cstring>
#include <stdio.h>
#include <stdint.h>
#include "rf4ceapp_if.h"
#include "remote_params.hpp"

UAPI_RemoteParams::UAPI_RemoteParams()
{
}

void UAPI_RemoteParams::setProfileID(uint8_t profileID)
{
    this->profileID = profileID;
}

void UAPI_RemoteParams::setVendorID(uint16_t vendorID)
{
    this->vendorID = vendorID;
}

uint8_t UAPI_RemoteParams::getProfileID()
{
    return this->profileID;
}

uint16_t UAPI_RemoteParams::getVendorID()
{
    return this->vendorID;
}

uint8_t* UAPI_RemoteParams::getDeviceAddr()
{
    return (uint8_t *)this->deviceAddr;
}


