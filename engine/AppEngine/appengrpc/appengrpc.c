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
*  Project Name        :  AppEngine
*  Task/Module Name    :  AppEngine RPC
*  File Name           :  appengrpc.c
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Common code for applications(EPG/ITV/BROWSER/NF)
*                         and engine.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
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
#include "systemconfig.h"

#include "appengrpc.h"

#ifdef ENABLE_ANDROID_SUPPORT
#include "ashmem_wrapper.h"
#endif

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#else
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

typedef struct _APPENG_SHM_DETAILS APPENG_SHM_DETAILS;
struct _APPENG_SHM_DETAILS
{
    UBYTE key[APPENG_MAX_SHARED_MEM_KEY_SIZE];
    void* addr;
    ULONG size;
    APPENG_SHM_DETAILS* next;
};

/* FIXME: Multiple thread access protection needed? */
static APPENG_SHM_DETAILS* f_shared_memory_head = NULL;

static UBYTE* AllocSharedMemory(_in_ const UBYTE* key, _in_ ULONG size, _in_ ULONG open_flag);
static void FreeSharedMemory(_in_ const UBYTE* key, _in_ BOOLEAN do_unlink);
static void InsertToSharedMemoryList(_in_ const UBYTE* key, _in_ void* addr, _in_ ULONG size);
static STATUS RemoveFromSharedMemoryInfo(_in_ const UBYTE* key, _out_ APPENG_SHM_DETAILS* mem_details);

/*********** Static Functions declerations *****************/
SYSTEM_STATUS APPENGRPC_FillReturnStatus(_in_ IPCUtil_Message *msg, _in_ STATUS api_status)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    IPCUtil_AllocateMessage(msg, IPCUtil_SizeofUint32(), 0);
    status = IPCUtil_SerializeUint32(msg, api_status);

    EPGE_DBG((" %s - %d status[%d] api_status[%d]", __func__, __LINE__, status, api_status));

    /* Catching the return value is not required */
    return status;
}

void* APPENGRPC_Malloc(_in_ ULONG size)
{
    return malloc(size);
}

void APPENGRPC_Free(_in_ void* buf)
{
    if (buf != NULL)
    {
        free(buf);
    }
}

void* APPENGRPC_AllocSharedMemory(_in_ const UBYTE* key, _in_ ULONG size)
{
    void* addr;
    EPGE_ENTRY_DBG(("APPENGRPC_AllocSharedMemory"));

    addr = AllocSharedMemory(key, size, O_RDWR | O_CREAT);

    EPGE_EXIT_DBG(("APPENGRPC_AllocSharedMemory"));
    return addr;
}

void* APPENGRPC_MapSharedMemory(_in_ const UBYTE* key, _in_ ULONG size)
{
    void* addr;
    EPGE_ENTRY_DBG(("APPENGRPC_MapSharedMemory"));

    addr = AllocSharedMemory(key, size, O_RDWR);

    EPGE_EXIT_DBG(("APPENGRPC_MapSharedMemory"));
    return addr;
}

void APPENGRPC_FreeSharedMemory(_in_ const UBYTE* key)
{
    EPGE_ENTRY_DBG(("APPENGRPC_FreeSharedMemory"));
    if (key != NULL)
    {
        FreeSharedMemory(key, TRUE);
    }
    EPGE_EXIT_DBG(("APPENGRPC_FreeSharedMemory"));
}

void APPENGRPC_UnmapSharedMemory(_in_ const UBYTE* key)
{
    EPGE_ENTRY_DBG(("APPENGRPC_UnmapSharedMemory"));
    if (key != NULL)
    {
        FreeSharedMemory(key, FALSE);
    }
    EPGE_EXIT_DBG(("APPENGRPC_UnmapSharedMemory"));
}

void APPENGRPC_FlushSharedMemory(_in_ void* addr, _in_ ULONG size)
{
    EPGE_ENTRY_DBG(("APPENGRPC_FlushSharedMemory"));

    if (addr != NULL)
    {
        msync(addr, size, MS_SYNC|MS_INVALIDATE);
    }

    EPGE_EXIT_DBG(("APPENGRPC_FlushSharedMemory"));
}


STATUS APPENGRPC_GetSharedMemoryInfo(_in_ const UBYTE* key, _out_ void** addr, _out_ ULONG* size)
{
    STATUS status = ERROR;
    APPENG_SHM_DETAILS* shared_mem_info = f_shared_memory_head;

    EPGE_ENTRY_DBG(("APPENGRPC_GetSharedMemoryInfo"));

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

    EPGE_EXIT_DBG(("APPENGRPC_GetSharedMemoryInfo"));
    return status;
}

void APPENGRPC_GetUniqueSharedMemoryKey(ULONG* unique_key)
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

static UBYTE* AllocSharedMemory(_in_ const UBYTE* key, _in_ ULONG size, ULONG open_flag)
{
    LONG fd;
    void *addr = NULL;
    ULONG exiting_size;

    EPGE_ENTRY_DBG(("APPENGRPC_AllocSharedMemory"));

    if (OK != APPENGRPC_GetSharedMemoryInfo(key, &addr, &exiting_size))
    {
        /*
        * In case the unlink code isn't executed at the end
        */
        /* Create a new memory object */
#ifdef ENABLE_ANDROID_SUPPORT
        fd = android_shm_open((const char*)key, size, true);
        if (fd == -1)
        {
            EPGE_ERROR_DBG(("APPENGRPC_AllocSharedMemory: android_shm_open failed"));
        }
#else
        mode_t old_umask =  umask(0);
        fd = shm_open((const char*)key, open_flag/*O_RDWR | O_CREAT*/, 0770);
        umask(old_umask);
        if (fd == -1)
        {
            EPGE_ERROR_DBG(("APPENGRPC_AllocSharedMemory: shm_open failed [%s]",strerror(errno)));
        }
#endif
        else
        {
#ifndef ENABLE_ANDROID_SUPPORT
            /* Set memory objects size */
            if (ftruncate(fd, size) == -1)
            {
                EPGE_ERROR_DBG(("APPENGRPC_AllocSharedMemory: ftruncate failed [%s]", strerror(errno)));
            }
            else
#endif
            {
                /* Map memory object */
                addr = mmap(0, size, PROT_READ | PROT_WRITE,
                           MAP_SHARED, fd, 0);
                if (addr == (void*) -1)
                {
                    EPGE_ERROR_DBG(("APPENGRPC_AllocSharedMemory: mmap failed [%s]",strerror(errno)));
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

    EPGE_EXIT_DBG(("APPENGRPC_AllocSharedMemory"));
    return addr;
}

static void FreeSharedMemory(_in_ const UBYTE* key, _in_ BOOLEAN do_unlink)
{

    STATUS status;
    APPENG_SHM_DETAILS mem_details;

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

static void InsertToSharedMemoryList(_in_ const UBYTE* key, _in_ void* addr, _in_ ULONG size)
{
    APPENG_SHM_DETAILS* new_node = (APPENG_SHM_DETAILS*)APPENGRPC_Malloc(sizeof(APPENG_SHM_DETAILS));
    APPENG_SHM_DETAILS* list_head = f_shared_memory_head;
    if (new_node != NULL)
    {
        strncpy((char*)new_node->key, (const char*)key, APPENG_MAX_SHARED_MEM_KEY_SIZE);
        new_node->key[APPENG_MAX_SHARED_MEM_KEY_SIZE-1] = '\0';

        new_node->addr = addr;
        new_node->size = size;
        f_shared_memory_head = new_node;
        new_node->next = list_head;
    }
    else
    {
        EPGE_ERROR_DBG(("InsertToSharedMemoryList: Memory Allocation Failed size [%u]",sizeof(APPENG_SHM_DETAILS)));
    }
}

static STATUS RemoveFromSharedMemoryInfo(_in_ const UBYTE* key, _out_ APPENG_SHM_DETAILS* mem_details)
{
    STATUS status = ERROR;
    APPENG_SHM_DETAILS* shared_mem_info = f_shared_memory_head, *prev_node = f_shared_memory_head;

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
            f_shared_memory_head = shared_mem_info->next;
        }
        else
        {
            prev_node->next = shared_mem_info->next;
        }

        *mem_details = *shared_mem_info;
        APPENGRPC_Free(shared_mem_info);
        status = OK;
    }

    return status;
}
