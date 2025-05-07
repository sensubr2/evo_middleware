#include "stdafx.h"

#include "type.h"
#include "apitype.h"
#include "hditype.h"
#include "hdinvram.h"
#include "apinvram.h"
#include "core_env.h"

using namespace bmock;

static const ULONG START     = 1024;
static const ULONG SIZE      = 2048;
static const USHORT CHECKSUM = 0x0C;
static UBYTE DATA[]= {0xFF,0xFE,0xFD,0xFC,0xFB,0xFA};

extern int TestMockFunction(int);

struct nvm_area_tester
{
    nvm_area_tester()
    {
        BMOCK_NVM_SetNvramFileStartSize(AREA_RESERVED_1, START, SIZE);
        validation_area.start = START;
        validation_area.size  = 2 * SIZE;
        CORESetNumNvramBytesXt(2 * MAX_NVRAM_SIZE); //disable cache
        BMOCK_CREATE_FUNCTION_MOCK(HDI*);
    }
    NVM_FILE_EXT validation_area;
};

BMOCK_TEST(nvm_area_tester, test_init)
{
    BOOST_CHECK_EQUAL(START, BMOCK_NVM_GetNvramFileStart(AREA_RESERVED_1));
    BOOST_CHECK_EQUAL(SIZE,  BMOCK_NVM_GetNvramFileSize(AREA_RESERVED_1));
}

BMOCK_TEST(nvm_area_tester, test_checksum)
{
    BOOST_CHECK_EQUAL(CHECKSUM, BMOCK_NVM_CalculateStartSizeCheckSum((UBYTE*)&START, (UBYTE*)&SIZE));
}

//Only basic test case
//For complete set see Fitnesse tests
BMOCK_TEST(nvm_area_tester, test_is_valid)
{
    BOOST_CHECK((START != validation_area.start) ? FALSE : TRUE);
    BOOST_CHECK((SIZE  >  validation_area.size)  ? FALSE : TRUE);
}


BMOCK_TEST(nvm_area_tester, test_write_data)
{
    BMOCK_EXPECT_RETURN(OK, HDIWriteNvramXt(START, SIZE, (UBYTE*)DATA));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, NVM_WriteNvramWrapper(START, SIZE, DATA));
    BMOCK_VERIFY;
}

BMOCK_TEST(nvm_area_tester, test_read_data)
{
    UBYTE buf[sizeof(DATA)];

    memset(buf,0x00,sizeof(buf));

    BMOCK_EXPECT_RETURN(OK, NVM_ReadNvramWrapper(START, SIZE, out_raw_mem(DATA, sizeof(DATA))));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, CORE_ReadNvram(AREA_RESERVED_1, 0, BMOCK_NVM_GetNvramFileSize(AREA_RESERVED_1), buf));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(sizeof(buf),mismatch_at(buf,buf+sizeof(buf),DATA));
}

