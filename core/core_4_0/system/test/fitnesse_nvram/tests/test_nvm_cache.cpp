#include "stdafx.h"
#include "nvm_tester_base.h"

#include "hditype.h"
#include "hdinvram.h"
#include "apinvram.h"
#include "core_env.h"

using namespace bmock;

struct nvm_cache_tester : nvm_tester_base
{
};

BMOCK_TEST(nvm_cache_tester, test_too_large_nvram)
{
    status = BMOCK_NVM_InitCacheNVRAM(2 * NVRAM_CACHE_SIZE);
    BOOST_CHECK_EQUAL(NOT_OK, status);
    BOOST_CHECK_EQUAL(FALSE , BMOCK_NVM_IsCacheEnabled());
}

BMOCK_TEST(nvm_cache_tester, test_too_no_semaphore)
{
    BMOCK_EXPECT_RETURN((OS_EVENT *)NULL, OSSemCreate(1));
    BMOCK_REPLAY;
    status = BMOCK_NVM_InitCacheNVRAM(NVRAM_CACHE_SIZE);
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(NOT_OK, status);
    BOOST_CHECK_EQUAL(FALSE , BMOCK_NVM_IsCacheEnabled());
}

struct nvm_enabled_cache_tester : public nvm_cache_tester
{
    nvm_enabled_cache_tester()
    {
        BMOCK_EXPECT_RETURN(&semaphore, OSSemCreate(1));
        BMOCK_REPLAY;
        status = BMOCK_NVM_InitCacheNVRAM(NVRAM_CACHE_SIZE);
        BMOCK_VERIFY;
    }
};

BMOCK_TEST(nvm_enabled_cache_tester, test_init)
{
    BOOST_CHECK_EQUAL(OK   , status);
    BOOST_CHECK_EQUAL(TRUE , BMOCK_NVM_IsCacheEnabled());
}

BMOCK_TEST(nvm_enabled_cache_tester, test_read)
{
    /* test dirty */
    BMOCK_EXPECT_RETURN(OK, HDIReadNvramXt  (0, NVRAM_CACHE_SIZE , out_raw_mem(data,sizeof(data))));
    BMOCK_EXPECT(OSSemPend(&semaphore,0,&err));
    BMOCK_EXPECT_RETURN(OK,OSSemPost(&semaphore));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_ReadNvram(0,sizeof(buf), buf ));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(sizeof(buf),mismatch_at(buf,buf+sizeof(buf),data));
    /* test not dirty */
    BMOCK_EXPECT(OSSemPend(&semaphore,0,&err));
    BMOCK_EXPECT_RETURN(OK,OSSemPost(&semaphore));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_ReadNvram(8,sizeof(buf) ,buf ));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(sizeof(buf),mismatch_at(buf,buf+sizeof(buf),data+8));
}


BMOCK_TEST(nvm_enabled_cache_tester, test_write_same_data)
{
    /* test dirty */
    BMOCK_EXPECT_RETURN(OK, HDIReadNvramXt  (0, NVRAM_CACHE_SIZE , out_raw_mem(data,sizeof(data))));
    BMOCK_EXPECT(OSSemPend(&semaphore,0,&err));
    BMOCK_EXPECT_RETURN(OK,OSSemPost(&semaphore));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_WriteNvram(0,sizeof(data),data));
    BMOCK_VERIFY;
    /* not dirty */
    BMOCK_EXPECT(OSSemPend(&semaphore,0,&err));
    BMOCK_EXPECT_RETURN(OK, OSSemPost(&semaphore));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_WriteNvram(0,sizeof(data),data));
    BMOCK_VERIFY;
}

BMOCK_TEST(nvm_enabled_cache_tester, test_write_different_data)
{
    /* test dirty */
    BMOCK_EXPECT_RETURN(OK, HDIReadNvramXt  (0, NVRAM_CACHE_SIZE , out_raw_mem(data,sizeof(data))));
    BMOCK_EXPECT(OSSemPend(&semaphore,0,&err));
    BMOCK_EXPECT_RETURN(OK, HDIWriteNvramXt  (0, sizeof(data)-1 , (UBYTE *)data+1));
    BMOCK_EXPECT_RETURN(OK,OSSemPost(&semaphore));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_WriteNvram(0,sizeof(data)-1,data+1));
    BMOCK_VERIFY;
    /* not dirty */
    BMOCK_EXPECT(OSSemPend(&semaphore,0,&err));
    BMOCK_EXPECT_RETURN(OK, HDIWriteNvramXt  (1, sizeof(data)-1 , (UBYTE *)data));
    BMOCK_EXPECT_RETURN(OK, OSSemPost(&semaphore));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_WriteNvram(1,sizeof(data)-1, data));
    BMOCK_VERIFY;
}

BMOCK_TEST(nvm_enabled_cache_tester, test_read_fail)
{
    /* test read error */
    BMOCK_EXPECT_RETURN(NOT_OK, HDIReadNvramXt  (0, NVRAM_CACHE_SIZE , out_raw_mem(data,sizeof(data))));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(NOT_OK, BMOCK_NVM_ReadNvram(0,sizeof(buf) ,buf ));
    BMOCK_VERIFY;
}

BMOCK_TEST(nvm_enabled_cache_tester, test_write_fail)
{
    /* test write error */
    BMOCK_EXPECT_RETURN(OK, HDIReadNvramXt  (0, NVRAM_CACHE_SIZE , out_raw_mem(data,sizeof(data))));
    BMOCK_EXPECT(OSSemPend(&semaphore,0,&err));
    BMOCK_EXPECT_RETURN(NOT_OK, HDIWriteNvramXt  (0, sizeof(data)-1 , (UBYTE *)data+1));
    BMOCK_EXPECT_RETURN(OK,OSSemPost(&semaphore));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(NOT_OK, BMOCK_NVM_WriteNvram(0,sizeof(data)-1,data+1));
    BMOCK_VERIFY;
}

