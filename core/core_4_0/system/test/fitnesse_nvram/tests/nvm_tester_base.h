#pragma once

#include "ucos.h"
#include "type.h"
#include "apitype.h"

//Hack. All static are disabled in the test mode
//Need to reset this variable to get predictable tests
//when cache is involved
extern OS_EVENT *f_sem_nvmram_cache;
extern BOOLEAN f_nvram_cache_dirty;

static UBYTE data[] = {0xFF,0xFE,0xFD,0xFC,0xFB,0xFA,0xF9,0xF8,0xF7,0xF6,0xF5,0xF4,0xF3,0xF2,0xF1,0xF0};

struct nvm_tester_base
{
    nvm_tester_base()
    {
        f_sem_nvmram_cache = NULL;
        BMOCK_CREATE_FUNCTION_MOCK(HDI*);
        BMOCK_CREATE_FUNCTION_MOCK(OS*);
        memset(buf,0x00,sizeof(buf));
        err = 0;
    }

    STATUS   status;
    UBYTE    buf[8];
    UBYTE    err;
    OS_EVENT semaphore;
};

