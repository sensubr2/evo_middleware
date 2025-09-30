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
*  File Name                   : ISHMInterface.h
*  Author                      : LokeshB
*  Originated                  : 08/06/2017
*
*  Description                 : This file provide the interfaces that are
*                                required to perform IPC operations using
*                                android's native binders.
*
*******************************************************************************/

#ifndef ISHMINTERFACE_H
#define ISHMINTERFACE_H

#include <stdint.h>
#include <sys/types.h>
#include <sys/mman.h>

#include <binder/Parcel.h>
#include <binder/IMemory.h>
#include <binder/IPCThreadState.h>
#include <binder/IServiceManager.h>
#include <binder/IInterface.h>

#include <utils/RefBase.h>
#include <utils/Errors.h>

#define MAX_PROCESS_NAME        (128)
#define MAX_SHMEM_NAME          (128)

typedef void* shmlib_parcel_t;

using namespace android;

// The binder message ids
enum {
    TRANSACTION_GETFD = IBinder::FIRST_CALL_TRANSACTION,
};

// The interface, both binder client and server should implement it
class ISHMInterface: public IInterface {
public:
    DECLARE_META_INTERFACE(SHMInterface);
    virtual int getfd(const char *ppname, const char *shm_name, shmlib_parcel_t *shm_tag) = 0;
};

// The Server Interface
class BnSHMServerImpl: public BnInterface<ISHMInterface> {
public:
    virtual status_t onTransact(uint32_t code, const Parcel& data,
            Parcel* reply, uint32_t flags);
};

// SHMInterface API's to maintain the list of created shared memories
class SHMInterface: public BnSHMServerImpl {
    struct MemoryNode {
        char parent_process_name[MAX_PROCESS_NAME];
        char shm_name[MAX_SHMEM_NAME];
        int fd;
        int client_count; // TODO: do we require this??
        MemoryNode *next;
    };
public:
    SHMInterface();
    ~SHMInterface();
    int SHMI_AddToList(const char *ppname, const char *shm_name, int fd);
    int SHMI_RemoveFromList(const char *ppname, const char *shm_name);
    int SHMI_GetFDFromList(const char *ppname, const char *shm_name);
    int getfd(const char *ppname, const char *shm_name, shmlib_parcel_t *shm_tag);

private:
    MemoryNode *head;
};

#endif // ISHMINTERFACE_H

