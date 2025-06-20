/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppManager
*  Task/Module Name    :  AppManager RPC
*  File Name           :  appmgr_rps_utils.c
*  Author              :  AkshayR
*  Originated          :
*
*  Description         :  Utility Functions for IPC with-in AppManager

******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   June 06 2017 16:26:10  $
*
******************************************************************************/
/* Posix Shared Memory related headers */
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>
#include <time.h>

/* Middle-ware type headers */
#include "type.h"
#include "hditype.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "applog.h"
#include "apisienq.h"
#include "systemutil_common.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "appmgr.h"
#include "appmgr_rpc.h"

#ifdef ENABLE_ANDROID_SUPPORT
#include "ashmem_wrapper.h"
#endif

#if (defined _DEBUG  || defined WIN32)
#undef EPGE_DBG
#undef EPGE_ERROR_DBG
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(STR)  do { printf("FUN: %s | LINE: %d | APP_ERROR | ", __FUNCTION__, __LINE__);printf STR; printf("\n"); } while (0)
#endif

typedef struct _APPMGR_SHM_DETAILS APPMGR_SHM_DETAILS;
struct _APPMGR_SHM_DETAILS
{
    uint8_t key[APPMGR_SHARED_MEM_KEY_SIZE];
    void* addr;
    uint32_t size;
    APPMGR_SHM_DETAILS* next;
};

static APPMGR_SHM_DETAILS* f_appmgr_shared_memory_head = NULL;

static uint8_t* AllocSharedMemory(_in_ const uint8_t* key, _in_ uint32_t size, _in_ uint32_t open_flag);
static void FreeSharedMemory(_in_ const uint8_t* key, _in_ BOOLEAN do_unlink);
static void InsertToSharedMemoryList(_in_ const uint8_t* key, _in_ void* addr, _in_ uint32_t size);
static STATUS RemoveFromSharedMemoryInfo(_in_ const uint8_t* key, _out_ APPMGR_SHM_DETAILS* mem_details);
static void* APPMGRRPC_Malloc(_in_ uint32_t size);
static void APPMGRRPC_Free(_in_ void* buf);


void* APPMGRRPC_Malloc(_in_ uint32_t size)
{
    return malloc(size);
}

void APPMGRRPC_Free(_in_ void* buf)
{
    if (buf != NULL)
    {
        free(buf);
    }
}

void* APPMGRRPC_AllocSharedMemory(_in_ const uint8_t* key, _in_ uint32_t size)
{
    void* addr;
    EPGE_ENTRY_DBG(("APPMGRRPC_AllocSharedMemory"));

    addr = AllocSharedMemory(key, size, O_RDWR | O_CREAT);

    EPGE_EXIT_DBG(("APPMGRRPC_AllocSharedMemory"));
    return addr;
}

void* APPMGRRPC_MapSharedMemory(_in_ const uint8_t* key, _in_ uint32_t size)
{
    void* addr;
    EPGE_ENTRY_DBG(("APPMGRRPC_MapSharedMemory"));

    addr = AllocSharedMemory(key, size, O_RDWR);

    EPGE_EXIT_DBG(("APPMGRRPC_MapSharedMemory"));
    return addr;
}

void APPMGRRPC_FreeSharedMemory(_in_ const uint8_t* key)
{
    EPGE_ENTRY_DBG(("APPMGRRPC_FreeSharedMemory"));
    if (key != NULL)
    {
        FreeSharedMemory(key, TRUE);
    }
    EPGE_EXIT_DBG(("APPMGRRPC_FreeSharedMemory"));
}

void APPMGRRPC_UnmapSharedMemory(_in_ const uint8_t* key)
{
    EPGE_ENTRY_DBG(("APPMGRRPC_UnmapSharedMemory"));
    if (key != NULL)
    {
        FreeSharedMemory(key, FALSE);
    }
    EPGE_EXIT_DBG(("APPMGRRPC_UnmapSharedMemory"));
}

void APPMGRRPC_FlushSharedMemory(_in_ void* addr, _in_ uint32_t size)
{
    EPGE_ENTRY_DBG(("APPMGRRPC_FlushSharedMemory"));

    if (addr != NULL)
    {
        msync(addr, size, MS_SYNC|MS_INVALIDATE);
    }

    EPGE_EXIT_DBG(("APPMGRRPC_FlushSharedMemory"));
}


STATUS APPMGRRPC_GetSharedMemoryInfo(_in_ const uint8_t* key, _out_ void** addr, _out_ uint32_t* size)
{
    STATUS status = ERROR;
    APPMGR_SHM_DETAILS* shared_mem_info = f_appmgr_shared_memory_head;

    EPGE_ENTRY_DBG(("APPMGRRPC_GetSharedMemoryInfo"));

    if (key !=NULL && addr != NULL && size != NULL)
    {
        while (shared_mem_info != NULL)
        {
            if (strcmp((char*)shared_mem_info->key, (const char*)key) == 0)
            {
                *addr = shared_mem_info->addr;
                *size = shared_mem_info->size;
                status = OK;
                break;
            }

            shared_mem_info = shared_mem_info->next;
        }
    }

    EPGE_EXIT_DBG(("APPMGRRPC_GetSharedMemoryInfo"));
    return status;
}

void APPMGRRPC_GetUniqueSharedMemoryKey(uint32_t* unique_key)
{
    struct timespec now;
    int ret_value = -1;
    int temp_err_no = -1;

    if (unique_key != NULL)
    {
        ret_value = clock_gettime(CLOCK_MONOTONIC, &now);
        temp_err_no = errno;

        if (ret_value == 0)
        {
            *unique_key = now.tv_sec * 1000.0 + now.tv_nsec / 1000000.0;
            /* Get the number of system ticks */
            *unique_key /= 10;
        }
        else
        {
            EPGE_ERROR_DBG(("errno  [%d] errorString [%s]", temp_err_no, strerror(temp_err_no)));
        }
    }
}

static uint8_t* AllocSharedMemory(_in_ const uint8_t* key, _in_ uint32_t size, uint32_t open_flag)
{
    LONG fd;
    void *addr = NULL;
    uint32_t exiting_size;

    EPGE_ENTRY_DBG(("APPMGRRPC_AllocSharedMemory"));

    if (OK != APPMGRRPC_GetSharedMemoryInfo(key, &addr, &exiting_size))
    {
        /*
        * In case the unlink code isn't executed at the end
        */
        /* Create a new memory object */
#ifdef ENABLE_ANDROID_SUPPORT
        fd = android_shm_open((const char*)key, size, true);
#else
        fd = shm_open((const char*)key, open_flag/*O_RDWR | O_CREAT*/, 0777);
#endif
        if (fd == -1)
        {
#ifdef ENABLE_ANDROID_SUPPORT
            EPGE_ERROR_DBG(("APPMGRRPC_AllocSharedMemory: shm_open failed"));
#else
            EPGE_ERROR_DBG(("APPMGRRPC_AllocSharedMemory: shm_open failed [%s]",strerror(errno)));
#endif
        }
        else
        {
#ifndef ENABLE_ANDROID_SUPPORT
            /* Set memory objects size */
            if (ftruncate(fd, size) == -1)
            {
                EPGE_ERROR_DBG(("APPMGRRPC_AllocSharedMemory: ftruncate failed [%s]", strerror(errno)));
            }
            else
#endif
            {
                /* Map memory object */
                addr = mmap(0, size, PROT_READ | PROT_WRITE,
                           MAP_SHARED, fd, 0);
                if (addr == (void*) -1)
                {
                    EPGE_ERROR_DBG(("APPMGRRPC_AllocSharedMemory: mmap failed [%s]",strerror(errno)));
                    addr = NULL;
                }
            }

            if (addr == NULL)
            {
#ifdef ENABLE_ANDROID_SUPPORT
                android_shm_unlink((const char*)key, true);
#else
                shm_unlink((const char*)key);
#endif
            }
            else
            {
                InsertToSharedMemoryList(key, addr, size);
            }

#ifndef ENABLE_ANDROID_SUPPORT
            /* close the descriptor, because mmap having a reference already. Descritor removed
            when doing unmap*/
            close(fd);
#endif
        }
    }

    EPGE_EXIT_DBG(("APPMGRRPC_AllocSharedMemory"));
    return addr;
}

static void FreeSharedMemory(_in_ const uint8_t* key, _in_ BOOLEAN do_unlink)
{

    STATUS status;
    APPMGR_SHM_DETAILS mem_details;

    EPGE_ENTRY_DBG(("FreeSharedMemory"));
    /* key is not used in RemoveFromSharedMemoryList */
    status =  RemoveFromSharedMemoryInfo(key, &mem_details);
    if (status == OK)
    {
        if (mem_details.addr != NULL)
        {
            munmap(mem_details.addr, mem_details.size);
        }

        if (do_unlink == TRUE)
        {
#ifdef ENABLE_ANDROID_SUPPORT
            android_shm_unlink((const char*)mem_details.key, true);
#else
            shm_unlink((const char*)mem_details.key);
#endif
        }
    }

    EPGE_EXIT_DBG(("FreeSharedMemory"));
}

static void InsertToSharedMemoryList(_in_ const uint8_t* key, _in_ void* addr, _in_ uint32_t size)
{
    APPMGR_SHM_DETAILS* new_node = (APPMGR_SHM_DETAILS*)APPMGRRPC_Malloc(sizeof(APPMGR_SHM_DETAILS));
    APPMGR_SHM_DETAILS* list_head = f_appmgr_shared_memory_head;
    if (new_node != NULL)
    {
        strncpy((char*)new_node->key, (const char*)key, APPMGR_SHARED_MEM_KEY_SIZE);
        new_node->key[APPMGR_SHARED_MEM_KEY_SIZE-1] = '\0';

        new_node->addr = addr;
        new_node->size = size;
        f_appmgr_shared_memory_head = new_node;
        new_node->next = list_head;
    }
    else
    {
        EPGE_ERROR_DBG(("InsertToSharedMemoryList: Memory Allocation Failed size [%u]",sizeof(APPMGR_SHM_DETAILS)));
    }
}

static STATUS RemoveFromSharedMemoryInfo(_in_ const uint8_t* key, _out_ APPMGR_SHM_DETAILS* mem_details)
{
    STATUS status = ERROR;
    APPMGR_SHM_DETAILS* shared_mem_info = f_appmgr_shared_memory_head, *prev_node = f_appmgr_shared_memory_head;

    while (shared_mem_info != NULL)
    {
        if (strcmp((char*)shared_mem_info->key, (const char*)key) == 0)
        {
            break;
        }

        prev_node = shared_mem_info;
        shared_mem_info = shared_mem_info->next;
    }

    if (shared_mem_info != NULL)
    {
        /* First Node */
        if (prev_node == shared_mem_info)
        {
            f_appmgr_shared_memory_head = shared_mem_info->next;
        }
        else
        {
            prev_node->next = shared_mem_info->next;
        }

        *mem_details = *shared_mem_info;
        APPMGRRPC_Free(shared_mem_info);
        status = OK;
    }

    return status;
}

