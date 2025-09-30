/*******************************************************************************
*  Copyright (c) 2017  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Cisco Systems Inc. and may not be used except in accordance with the terms
*  of the license that you have entered into with Cisco Systems Inc.
*  Use of this material without an express license from Cisco Systems Inc.
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name                : ASHMEM-LIB
*  Task/Module Name            : SHM Interface
*  File Name                   : SHMClientImpl.cpp
*  Author                      : LokeshB
*  Originated                  : 08/06/2017
*
*  Description                 : This file provide the wrapper implementation that
*                                are required to perform IPC operations using
*                                android's native binders.
*
*******************************************************************************/

#include <cutils/log.h>
#include "ISHMInterface.h"
#include "ashmem_log.h"

// The Client interface
class BpSHMInterface: public BpInterface<ISHMInterface>
{
public:
    BpSHMInterface(const sp<IBinder>& impl)
        : BpInterface<ISHMInterface>(impl)
    {
    }

    virtual int getfd(const char *ppname, const char *shm_name, shmlib_parcel_t *shm_tag)
    {
        status_t status;
        Parcel data;
        Parcel *reply = new Parcel;
        int fd = -1;
        data.writeInterfaceToken(ISHMInterface::getInterfaceDescriptor());
        if (ppname != NULL && shm_name != NULL)
        {
            data.writeCString(ppname);
            data.writeCString(shm_name);
        }
        status = remote()->transact(TRANSACTION_GETFD, data, reply);
        if (status == OK) {
            fd = reply->readFileDescriptor();
            *shm_tag = (shmlib_parcel_t)reply;
        }
        SHM_LOGI("getfd(): remote()->transact status = %d, FileDesc=%d \n", status, fd);
        return fd;
    }
};

IMPLEMENT_META_INTERFACE(SHMInterface, "com.cisco.shminterface");

