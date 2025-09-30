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
*  Task/Module Name            : Test Code
*  File Name                   : example-server.cpp
*  Author                      : LokeshB
*  Originated                  : 08/06/2017
*
*  Description                 : An example server code to test the IPC using
*                                ashmem-libray
*
*******************************************************************************/

#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/mman.h>

#include "ashmem_wrapper.h"
#include "ashmem_log.h"

int CreateSharedMemoryForClient1()
{
    int fd = 0;
    int ashmemSize = 128;
    const char *shm_name = "HELLO";

    fd = android_shm_open(shm_name, ashmemSize, true);
    if (fd < 0) {
        SHM_LOGE("example-server: android_shm_open() failed\n");
        return -1;
    }
    else {
        ftruncate(fd, ashmemSize);
        void* ashmemAddr = mmap(NULL, ashmemSize, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (ashmemAddr == MAP_FAILED) {
        SHM_LOGE("unable to perform mmap()\n");
        return -1;
        }
        else {
            SHM_LOGI("copying string to memory\n");
            strcpy((char*)ashmemAddr, "hello client 1");
            if (-1 == munmap(ashmemAddr, ashmemSize)) {
                SHM_LOGE("unable to perform munmap(): %d, %s\n", errno, strerror(errno));
                return -1;
            }
        }
    }
    return 0;
}

int CreateSharedMemoryForClient2()
{
    int fd = 0;
    int ashmemSize = 128;
    const char *shm_name = "HELLO_2";

    fd = android_shm_open(shm_name, ashmemSize, true);
    if (fd < 0) {
        SHM_LOGE("example-server: android_shm_open() failed\n");
        return -1;
    }
    else {
        ftruncate(fd, ashmemSize);
        void* ashmemAddr = mmap(NULL, ashmemSize, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (ashmemAddr == MAP_FAILED) {
        SHM_LOGE("unable to perform mmap()\n");
        return -1;
        }
        else {
            SHM_LOGI("copying string to memory\n");
            strcpy((char*)ashmemAddr, "hello client 2");
            if (-1 == munmap(ashmemAddr, ashmemSize)) {
                SHM_LOGE("unable to perform munmap(): %d, %s\n", errno, strerror(errno));
                return -1;
            }
        }
    }
    return 0;
}

int main(void)
{
    (void)CreateSharedMemoryForClient1();
    (void)CreateSharedMemoryForClient2();

    while (1) {
        sleep(1);
    }

    return 0;
}

