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
*  File Name                   : ashmem_wrapper.cpp
*  Author                      : LokeshB
*  Originated                  : 22/05/2017
*
*  Description                 : This file implements the interfaces that are
*                                required to perform shared-memory operations
*                                using android's native binders.
*
*******************************************************************************/

#include <unistd.h>
#include <stdint.h>
#include <sys/types.h>
#include <fcntl.h>
#include <cutils/log.h>
#include <cutils/ashmem.h>

#include "ISHMInterface.h"
#include "ashmem_wrapper.h"
#include "ashmem_log.h"

#ifdef __cplusplus
extern  "C"
{
#endif

typedef struct __ashmservernode__
{
    char parent_process_name[MAX_PROCESS_NAME];
    char shm_name[MAX_SHMEM_NAME];
    int shm_size;
    SHMInterface *shm_service;
    __ashmservernode__ *next;
}ASHMSERVERNODE;

typedef struct __ashmclientnode__
{
    char parent_process_name[MAX_PROCESS_NAME];
    char shm_name[MAX_SHMEM_NAME];
    shmlib_parcel_t shm_tag;
    __ashmclientnode__ *next;
}ASHMCLIENTNODE;

ASHMSERVERNODE *server_head;
ASHMCLIENTNODE *client_head;

static void ashmserver_add_to_list(ASHMSERVERNODE *s_node)
{
    SHM_LOGI("ashmserver_add_to_list() Entry\n");
    if (s_node != NULL) {
        // TODO: lock() here
        s_node->next = server_head;
        server_head = s_node;
        // TODO: unlock() here
    }
    else {
        SHM_LOGE("invalid node inputted\n");
    }
    SHM_LOGI("ashmserver_add_to_list() Exit\n");
}

static void ashmserver_remove_from_list(char *ppname, char *shm_name)
{
    ASHMSERVERNODE *temp = NULL;
    ASHMSERVERNODE **head = NULL;

    SHM_LOGI("ashmserver_remove_from_list() Entry\n");

    // TODO: lock() here
    for (head = &server_head; *head; head = &((*head)->next))
    {
        if (strcmp(ppname, (*head)->parent_process_name) == 0 &&
            strcmp(shm_name, (*head)->shm_name) == 0)
        {
            temp = *head;
            *head = (*head)->next;
            break;
        }
    }

    if (temp)
    {
        SHM_LOGI("Deleted shm_name=%s\n", shm_name);
        free(temp->shm_service);
        free(temp);
    }
    else
    {
        SHM_LOGW("Unknown Shared Memory passed for Deletion\n");
    }

    // TODO: unlock() here
    SHM_LOGI("ashmserver_remove_from_list() Exit\n");
}

static ASHMSERVERNODE* ashmserver_get_from_list(char *ppname, char *shm_name)
{
    ASHMSERVERNODE *temp = NULL;
    ASHMSERVERNODE **head = NULL;

    SHM_LOGI("ashmserver_get_from_list() Entry\n");

    // TODO: lock() here
    for (head = &server_head; *head; head = &((*head)->next))
    {
        if (strcmp(ppname, (*head)->parent_process_name) == 0 &&
            strcmp(shm_name, (*head)->shm_name) == 0)
        {
            temp = *head;
            *head = (*head)->next;
            break;
        }
    }

    if (temp) {
        SHM_LOGI("Found shm_name=%s\n", shm_name);
    }
    else {
        SHM_LOGW("Unknown Shared Memory passed for Deletion\n");
    }

    // TODO: unlock() here
    SHM_LOGI("ashmserver_get_from_list() Exit\n");
    return temp;
}

static void ashmclient_add_to_list(ASHMCLIENTNODE *c_node)
{
    SHM_LOGI("ashmclient_add_to_list() Entry\n");
    if (c_node != NULL) {
        // TODO: lock() here
        c_node->next = client_head;
        client_head = c_node;
        // TODO: unlock() here
    }
    else {
        SHM_LOGE("invalid node inputted\n");
    }
    SHM_LOGI("ashmclient_add_to_list() Exit\n");
}

static void ashmclient_remove_from_list(char *ppname, char *shm_name)
{
    ASHMCLIENTNODE *curr = client_head;
    ASHMCLIENTNODE *prev = client_head;

    SHM_LOGI("ashmclient_remove_from_list() Entry\n");

    // TODO: lock() here
    /* If first node itself matches, then move the head */
    if ((client_head != NULL) &&
        strcmp(ppname, client_head->parent_process_name) == 0 &&
        strcmp(shm_name, client_head->shm_name) == 0)
    {
        SHM_LOGI("Deleted shm_name=%s\n", shm_name);
        client_head = client_head->next;
        Parcel *p = (Parcel *)curr->shm_tag;
        delete p;
        free(client_head);
    }
    else {
        int found = 0;
        curr = curr->next;
        while (curr != NULL)
        {
            if (strcmp(ppname, curr->parent_process_name) == 0 &&
                strcmp(shm_name, curr->shm_name) == 0)
            {
                found = 1;
                SHM_LOGI("Deleted shm_name=%s\n", shm_name);
                prev->next = curr->next;
                Parcel *p = (Parcel *)curr->shm_tag;
                delete p;
                free(curr);
                break;
            }
            else
            {
                prev = curr;
                curr = curr->next;
            }
        }
        if (found == 0) {
            SHM_LOGW("Unknown Shared Memory Inputted for Deletion\n");
        }
    }
    // TODO: unlock() here

    SHM_LOGI("ashmclient_remove_from_list() Exit\n");
}

static ASHMCLIENTNODE* ashmclient_get_from_list(char *ppname, char *shm_name)
{
    ASHMCLIENTNODE *curr = client_head;
    int found = 0;

    SHM_LOGI("ashmclient_get_from_list() Entry\n");
    // TODO: lock() here
    while (curr != NULL)
    {
        if (strcmp(ppname, curr->parent_process_name) == 0 &&
            strcmp(shm_name, curr->shm_name) == 0)
        {
            found = 1;
            SHM_LOGI("Found shm_name=%s\n", shm_name);
            break;
        }
        else {
            curr = curr->next;
        }
    }
    if (found == 0) {
        SHM_LOGW("Unknown Shared Memory Inputted for Search\n");
        return NULL;
    }
    // TODO: unlock() here
    SHM_LOGI("ashmclient_get_from_list() Exit\n");
    return curr;
}

static bool ashm_validate_authenticity(void)
{
    pid_t pid = -1;
    char buffer[64] = { 0 };
    int fd = -1;
    int len = 0;

    /* for running test applications, use the package name
     * as "/system/bin/sh"
     */
    const char *cisco_package_name = "com.cisco.catis";

    pid = getppid();
    snprintf(buffer, sizeof(buffer), "/proc/%u/cmdline", pid);
    fd = open(buffer, O_RDONLY);
    if (fd < 0) {
        return false;
    }
    memset(buffer, 0, sizeof(buffer));
    len = read(fd, buffer, sizeof(buffer));
    close(fd);
    fd = -1;
    if (len < 0 || len == sizeof(buffer)) {
        return false;
    }

    SHM_LOGI("The package name is %s\n", buffer);
    if (0 == strcmp(buffer, cisco_package_name)) {
        return true;
    }
    return false;
}

int android_shm_open(const char *shared_mem_name,
                     int size,
                     bool is_server)
{
    int fd = -1;
    const char *parent_process_name = "DROID";

    SHM_LOGI("android_shm_open() Entry\n");

    SHM_LOGI("pp_name=%s | shm_name=%s | size=%d | is_server=%d \n",
        parent_process_name, shared_mem_name, size, is_server);

#if !(__DEBUG)
    if (false == ashm_validate_authenticity()) {
        SHM_LOGE("Authenticity failed, cannot identify the caller \n");
        return fd;
    }
#endif

    switch (is_server) {
        case true:
        {
            ASHMSERVERNODE *s_node = (ASHMSERVERNODE*)malloc(sizeof(ASHMSERVERNODE));
            if (s_node != NULL) {
                SHMInterface *shm_service = new SHMInterface();

                sp<ProcessState> proc(ProcessState::self());
                ProcessState::self()->startThreadPool();
                defaultServiceManager()->addService(String16(shared_mem_name), shm_service);

                s_node->shm_service = shm_service;
                strcpy(s_node->parent_process_name, parent_process_name);
                strcpy(s_node->shm_name, shared_mem_name);
                s_node->shm_size = size;
                ashmserver_add_to_list(s_node);

                fd = ashmem_create_region(shared_mem_name, size);
                if (fd < 0) {
                    SHM_LOGE("unable to create ashmem_create_region()\n");
                    return -1;
                }
                else {
                    int setProtResult = ashmem_set_prot_region(fd, PROT_READ | PROT_WRITE);
                    if (setProtResult < 0) {
                        SHM_LOGE("unable to set ashmem_set_prot_region()\n");
                        return -1;
                    }
                }
                shm_service->SHMI_AddToList(parent_process_name, shared_mem_name, fd);
            }
        }
        break;
        case false:
        {
            ASHMCLIENTNODE *c_node = (ASHMCLIENTNODE*)malloc(sizeof(ASHMCLIENTNODE));
            if (c_node != NULL) {
                sp<ISHMInterface> service = interface_cast<ISHMInterface>(defaultServiceManager()->getService(String16(shared_mem_name)));
                fd = service->getfd(parent_process_name, shared_mem_name, &c_node->shm_tag);
                if (fd < 0) {
                    SHM_LOGE("unable to open shared memory : %s\n", shared_mem_name);
                    return -1;
                }
                else {
                    SHM_LOGI("successfully opened shared memory : %s\n", shared_mem_name);
                    ashmclient_add_to_list(c_node);
                }
            }
        }
        break;
    }
    SHM_LOGI("android_shm_open() Exit\n");
    return fd;
}

int android_shm_unlink(const char *shared_mem_name,
                       bool is_server)
{
    const char *parent_process_name = "DROID";
    SHM_LOGI("android_shm_unlink() Entry\n");

#if !(__DEBUG)
    if (false == ashm_validate_authenticity()) {
        SHM_LOGE("Authenticity failed, cannot identify the caller \n");
        return -1;
    }
#endif

    switch(is_server) {
        case true:
        {
            ASHMSERVERNODE *s_node = ashmserver_get_from_list((char*)parent_process_name, (char*)shared_mem_name);
            if (s_node != NULL) {
                s_node->shm_service->SHMI_RemoveFromList(parent_process_name, shared_mem_name);
                ashmserver_remove_from_list((char*)parent_process_name, (char*)shared_mem_name);
            }
        }
        break;
        case false:
        {
            ashmclient_remove_from_list((char*)parent_process_name, (char*)shared_mem_name);
        }
        break;
    }
    return 0;
    SHM_LOGI("android_shm_unlink() Exit\n");
}

#ifdef __cplusplus
}
#endif


