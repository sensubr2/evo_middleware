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
*  File Name                   : SHMServerImpl.cpp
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

using namespace android;

status_t BnSHMServerImpl::onTransact(uint32_t code, const Parcel& data,
            Parcel* reply, uint32_t flags)
{
    CHECK_INTERFACE(ISHMInterface, data, reply);
    switch(code) {
        case TRANSACTION_GETFD:
            {
                const char *ppname, *shm_name;
                int size = 0;
                int fd = 0;
                ppname = data.readCString();
                shm_name = data.readCString();
                SHM_LOGD("received %s | %s\n", ppname, shm_name);
                fd = getfd(ppname, shm_name, NULL);
                reply->writeFileDescriptor(fd);
            }
            return NO_ERROR;
        default:
            return BBinder::onTransact(code, data, reply, flags);
    }
}

// The Server implementation
SHMInterface::SHMInterface()
{
    SHM_LOGI("SHMInterface() Entry\n");
    head = NULL;
    SHM_LOGI("SHMInterface() Exit\n");
}

SHMInterface::~SHMInterface()
{
    SHM_LOGI("~SHMInterface() Entry/Exit\n");
}

int SHMInterface::SHMI_AddToList(const char *ppname, const char *shm_name, int fd)
{
    MemoryNode *n = new MemoryNode();

    SHM_LOGI("SHMI_AddToList() Entry\n");
    /* Insert new node at start of the list */
    if (n != NULL) {
        strcpy(n->parent_process_name, ppname);
        strcpy(n->shm_name, shm_name);
        n->fd = fd;
        n->next = head;
        head = n;
    }
    else {
        SHM_LOGE("Memory Allocation Failed\n");
        return -1;
    }
    SHM_LOGI("SHMI_AddToList() Exit\n");
    return 0;
}

int SHMInterface::SHMI_RemoveFromList(const char *ppname, const char *shm_name)
{
    MemoryNode *temp = NULL;
    MemoryNode **curr = NULL;
    int ret_status = -1;

    SHM_LOGI("SHMI_RemoveFromList() Entry\n");

    for (curr = &head; *curr; curr = &((*curr)->next))
    {
        if (strcmp(ppname, (*curr)->parent_process_name) == 0 &&
            strcmp(shm_name, (*curr)->shm_name) == 0)
        {
            temp = *curr;
            *curr = (*curr)->next;
            break;
        }
    }

    if (temp)
    {
        SHM_LOGI("Deleted shm_name=%s fd=%d\n", shm_name, temp->fd);
        delete temp;
        ret_status = 0;
    }
    else
    {
        SHM_LOGW("Unknown Shared Memory Inputted for Deletion\n");
    }

    SHM_LOGI("SHMI_RemoveFromList() Exit\n");
    return ret_status;
}

int SHMInterface::SHMI_GetFDFromList(const char *ppname, const char *shm_name)
{
    MemoryNode *temp = NULL;
    MemoryNode **curr = NULL;
    int fd = -1;

    SHM_LOGI("SHMI_GetFDFromList() Entry\n");

    for (curr = &head; *curr; curr = &((*curr)->next))
    {
        if (strcmp(ppname, (*curr)->parent_process_name) == 0 &&
            strcmp(shm_name, (*curr)->shm_name) == 0)
        {
            temp = *curr;
            *curr = (*curr)->next;
            break;
        }
    }

    if (temp) {
        SHM_LOGI("Deleted shm_name=%s fd=%d\n", shm_name, temp->fd);
        fd = temp->fd;
    }
    else {
        SHM_LOGW("Unknown Shared Memory Inputted for Deletion\n");
    }

    SHM_LOGI("SHMI_GetFDFromList() Exit\n");
    return fd;
}

int SHMInterface::getfd(const char *ppname, const char *shm_name, shmlib_parcel_t *shm_tag)
{
    int fd = 0;
    shm_tag = shm_tag; // no doing any operation on this

    fd = SHMI_GetFDFromList(ppname, shm_name);
    return fd;
}


