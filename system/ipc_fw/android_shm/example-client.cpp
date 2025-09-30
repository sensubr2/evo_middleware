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
*  File Name                   : example-client.cpp
*  Author                      : LokeshB
*  Originated                  : 08/06/2017
*
*  Description                 : An example client code to test the IPC using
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

int main(void)
{
    int ashmemSize = 128;
    const char *ppname = "MW_PROCESS";
    const char *shm_name = "HELLO";

    int fd = android_shm_open(shm_name, ashmemSize, false);

    SHM_LOGI("example-client: fd=%d\n", fd);

    void* ashmemAddr = mmap(NULL, ashmemSize, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (ashmemAddr == MAP_FAILED) {
        SHM_LOGE("unable to perform mmap(): %d, %s\n", errno, strerror(errno));
        return -1;
    }
    else {
        SHM_LOGI("printing string from memory\n");
        SHM_LOGI("%s\n", (char*)ashmemAddr);
        if (munmap(ashmemAddr, ashmemSize) < 0) {
            SHM_LOGE("munmap failed");
        }
    }

    return 0;
}

