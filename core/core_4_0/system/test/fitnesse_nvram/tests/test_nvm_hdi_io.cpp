#include "stdafx.h"
#include "nvm_tester_base.h"

#include "type.h"
#include "apitype.h"
#include "hditype.h"
#include "hdinvram.h"
#include "apinvram.h"
#include "core_env.h"

using namespace bmock;

extern HDI_STATUS  HDIAllocateNvram(ULONG length);
extern void HDIDeAllocateNvram();

struct nvm_hdi_io_terster
{

};


BMOCK_TEST(nvm_hdi_io_terster, test_nvram_write_read)
{
    HDI_STATUS status;
    UBYTE writebuff[16] = {0xFF,0xDD,0xEE,0xCC,0xBB,0xAA,0x99,0x88,0x77,0x66,0x55,0x44,0x33,0x22,0x11,0x00};
    UBYTE readbuff[16];

    status = HDIAllocateNvram(MAX_NVRAM_SIZE);
    BOOST_CHECK_EQUAL(OK, status);
    status = (STATUS)HDIWriteNvramXt (0, sizeof(writebuff), writebuff);
    BOOST_CHECK_EQUAL(OK, status);

    status = (STATUS)HDIReadNvramXt (0, 16, readbuff);
    BOOST_CHECK_EQUAL(OK, status);

    BOOST_CHECK_EQUAL(sizeof(readbuff), mismatch_at(readbuff, readbuff+sizeof(readbuff), writebuff));
    HDIDeAllocateNvram();
}

