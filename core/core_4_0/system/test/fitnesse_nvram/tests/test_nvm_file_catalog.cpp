#include "stdafx.h"

#include "type.h"
#include "apitype.h"
#include "hditype.h"
#include "apinvram.h"
#include "core_env.h"

using namespace bmock;

extern HDI_STATUS  HDIAllocateNvram(ULONG length);
extern void HDIDeAllocateNvram();

struct nvm_file_catalog_tester
{
    nvm_file_catalog_tester()
    {
        HDIAllocateNvram(MAX_NVRAM_SIZE);
        CORESetNumNvramBytesXt(MAX_NVRAM_SIZE);
    }

    ~nvm_file_catalog_tester()
    {
        HDIDeAllocateNvram();
    }
};

BMOCK_TEST(nvm_file_catalog_tester, test_load)
{
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_RetrieveCommonNvmFile(MAX_NVRAM_AREA_TYPE));
}

BMOCK_TEST(nvm_file_catalog_tester, test_store)
{
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_StoreCommonNvmFile(MAX_NVRAM_AREA_TYPE, TRUE));
}

