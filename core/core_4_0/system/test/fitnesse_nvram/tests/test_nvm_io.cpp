#include "stdafx.h"
#include "nvm_tester_base.h"

#include "type.h"
#include "apitype.h"
#include "hditype.h"
#include "hdinvram.h"
#include "apinvram.h"
#include "core_env.h"


using namespace bmock;

struct nvm_io_tester_no_cache
{
    nvm_io_tester_no_cache()
    {
        f_sem_nvmram_cache = NULL;
        BMOCK_CREATE_FUNCTION_MOCK(HDI*);
        BMOCK_CREATE_FUNCTION_MOCK(OS*);
        CORESetNumNvramBytesXt(2 * MAX_NVRAM_SIZE);
        memset(buf,0x00,sizeof(buf));
        err = 0;
    }

    STATUS   status;
    UBYTE    buf[8];
    UBYTE    err;
    OS_EVENT semaphore;
};


BMOCK_TEST(nvm_io_tester_no_cache, test_nvm_read_OK)
{
    BMOCK_EXPECT_RETURN(OK, HDIReadNvramXt(8, sizeof(buf) , out_raw_mem(data+8,sizeof(buf))));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_ReadNvram(8,sizeof(buf),buf));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(sizeof(buf),mismatch_at(buf,buf+sizeof(buf),data+8));
}

BMOCK_TEST(nvm_io_tester_no_cache, test_nvm_write_OK)
{
    BMOCK_EXPECT_RETURN(OK, HDIWriteNvramXt(0, sizeof(data), in_raw_mem(data,sizeof(data))));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_WriteNvram(0,sizeof(data),data));
    BMOCK_VERIFY;
}

struct nvm_io_tester_cache
{
    nvm_io_tester_cache()
    {
        f_sem_nvmram_cache = NULL;
        BMOCK_CREATE_FUNCTION_MOCK(HDI*);
        BMOCK_CREATE_FUNCTION_MOCK(OS*);
        BMOCK_EXPECT_RETURN(&semaphore, OSSemCreate(1));
        BMOCK_REPLAY;
        CORESetNumNvramBytesXt(MAX_NVRAM_SIZE);
        BMOCK_VERIFY;
        memset(buf,0x00,sizeof(buf));
        err = 0;
    }

    STATUS   status;
    UBYTE    buf[8];
    UBYTE    err;
    OS_EVENT semaphore;
};

// Only dirty tests
// For more cache test cases see nvm_cache_test
// Would not be required at all if we used mocks in production code

BMOCK_TEST(nvm_io_tester_cache, test_nvm_read_OK)
{
    BMOCK_EXPECT_RETURN(OK, HDIReadNvramXt  (0, NVRAM_CACHE_SIZE, out_raw_mem(data,sizeof(data))));
    BMOCK_EXPECT(OSSemPend(&semaphore,0,&err));
    BMOCK_EXPECT_RETURN(OK,OSSemPost(&semaphore));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_ReadNvram (8,sizeof(buf) ,buf ));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(sizeof(buf),mismatch_at(buf,buf+sizeof(buf),data+8));
}

BMOCK_TEST(nvm_io_tester_cache, test_nvm_write_OK)
{
    BMOCK_EXPECT_RETURN(OK, HDIReadNvramXt  (0, NVRAM_CACHE_SIZE , out_raw_mem(data,sizeof(data))));
    BMOCK_EXPECT(OSSemPend(&semaphore,0,&err));
    BMOCK_EXPECT_RETURN(OK,OSSemPost(&semaphore));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_WriteNvram(0,sizeof(data),data));
    BMOCK_VERIFY;
}

