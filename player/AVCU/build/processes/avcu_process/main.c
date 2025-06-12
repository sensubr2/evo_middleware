/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <string.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <fcntl.h>
#include <spawn.h>

#include "ffextract.h"
#include "avcu_test_common.h"



int main(int argc, char* argv[])
{
    int ret = 0;

    printf("AVCU running in LEGACY test mode\n");
    ret = ffextract(argc, argv);
    printf("AVCU test complete\n");

    return ret;
}



