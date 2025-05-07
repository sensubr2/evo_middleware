#include "stdafx.h"

#include "type.h"
#include "apitype.h"
#include "hditype.h"
#include "nvmcore.h"
#include "hdinvram.h"
#include "apinvram.h"
#include "core_env.h"

using namespace bmock;

static const ULONG    OFFSET    = 256;
static const ULONG    START     = 1024;
static const ULONG    SIZE      = 2048;
static const USHORT   CHECKSUM  = 0x0C;

struct nvm_file_header_tester
{
    nvm_file_header_tester()
    {
        BMOCK_NVM_SetNvramFileStartSize(AREA_RESERVED_1, START, SIZE);
        BMOCK_CREATE_FUNCTION_MOCK(HDI*);
        CORESetNumNvramBytesXt(2 * MAX_NVRAM_SIZE); //disable cache
        hdr_buf.start    = START;
        hdr_buf.size     = SIZE;
        hdr_buf.checksum = CHECKSUM;
        offset           = OFFSET;
    }
    NVM_FILE_EXT        hdr_buf;
    ULONG               offset;
};

BMOCK_TEST(nvm_file_header_tester, test_checksum)
{
    BOOST_CHECK_EQUAL(BMOCK_NVM_GetNvramFileStartSizeChecksum(AREA_RESERVED_1), CHECKSUM);
}

BMOCK_TEST(nvm_file_header_tester, test_is_corrupted)
{
    BOOLEAN corruption_status;
    (void)APIGetNvmManagerCorruptionStatus(AREA_RESERVED_1, &corruption_status);
    BOOST_CHECK_EQUAL(FALSE, corruption_status);
}

//Only basic test case
//For full specification see Fitnesse tests
BMOCK_TEST(nvm_file_header_tester, test_is_valid)
{
    BOOST_CHECK_EQUAL(START, BMOCK_NVM_GetNvramFileStart(AREA_RESERVED_1));
    BOOST_CHECK_EQUAL(SIZE,  BMOCK_NVM_GetNvramFileSize(AREA_RESERVED_1));
}

BMOCK_TEST(nvm_file_header_tester, test_reset)
{
    BOOLEAN bit;
    UBYTE count;
    ULONG length, offset, nvm_offset;
    NVM_FILE_EXT hdr1;

    length = sizeof(NVM_FILE_HEADER_LONG) - 2;
    nvm_offset = ((2*MAX_NVRAM_SIZE) - 20U)  - length;

    /* mock for f_common_nvm_file */
    for(count = 0; count < (UBYTE)MAX_NVRAM_AREA_TYPE; count++)
    {
        hdr1.start     = NVM_FILE_START;
        hdr1.size      = NVM_SET_CORRUPTION_BIT;
        hdr1.corrupted = FALSE;
        hdr1.checksum  = BMOCK_NVM_CalculateStartSizeCheckSum((UBYTE*) &hdr1.start, (UBYTE*) &hdr1.size);

        offset = nvm_offset - (count * length);

        BMOCK_EXPECT_RETURN(OK, HDIWriteNvramXt(offset, length, (UBYTE *)&hdr1));
    }

    /* mock for f_nvm_used */
    nvm_offset = ((2*MAX_NVRAM_SIZE) - 20U);
    offset     = NVM_FILE_START;
    BMOCK_EXPECT_RETURN(OK, HDIWriteNvramXt(nvm_offset, sizeof(offset), (UBYTE *)&offset));

    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_ResetCommonNvmFile());
    BMOCK_VERIFY;

    BOOST_CHECK_EQUAL(NVM_FILE_START, BMOCK_NVM_GetNvramFileStart(AREA_RESERVED_1));
    APIGetNvmManagerCorruptionStatus(AREA_RESERVED_1, &bit);
    BOOST_CHECK_EQUAL(TRUE, bit);
}

BMOCK_TEST(nvm_file_header_tester, test_load)
{
    NVM_FILE_EXT hdr1;

    memset(&hdr1, 0x00, sizeof(hdr1));
    BMOCK_EXPECT_RETURN(OK, HDIReadNvramXt(OFFSET, sizeof(hdr_buf), out_raw_mem((UBYTE *)&hdr_buf, sizeof(hdr_buf))));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_ReadNvram(offset, sizeof(hdr1), (UBYTE*)&hdr1));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(START,    hdr1.start);
    BOOST_CHECK_EQUAL(SIZE,     hdr1.size);
    BOOST_CHECK_EQUAL(CHECKSUM, hdr1.checksum);
}

BMOCK_TEST(nvm_file_header_tester, test_store)
{
    NVM_FILE_EXT hdr1;
    memset(&hdr1, 0x00, sizeof(hdr1));

    BMOCK_EXPECT_RETURN(OK, HDIWriteNvramXt(OFFSET, sizeof(hdr_buf), (UBYTE *)&hdr_buf));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_WriteNvram(offset, sizeof(hdr_buf), (UBYTE *)&hdr_buf));
    BMOCK_VERIFY;
    BMOCK_EXPECT_RETURN(OK, HDIReadNvramXt(OFFSET, sizeof(hdr_buf), out_raw_mem((UBYTE *)&hdr_buf, sizeof(hdr_buf))));
    BMOCK_REPLAY;
    BOOST_CHECK_EQUAL(OK, BMOCK_NVM_ReadNvram(offset, sizeof(hdr1), (UBYTE*)&hdr1));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(hdr_buf.start,    hdr1.start);
    BOOST_CHECK_EQUAL(hdr_buf.size,     hdr1.size);
    BOOST_CHECK_EQUAL(hdr_buf.checksum, hdr1.checksum);
}

struct nvm_corrupted_file_header_tester
{
    nvm_corrupted_file_header_tester()
    {
        BMOCK_NVM_ResetCommonNvmFile();
    }
};

BMOCK_TEST(nvm_corrupted_file_header_tester, test_is_corrupted)
{
    BOOLEAN corruption_status;
    (void)APIGetNvmManagerCorruptionStatus(AREA_RESERVED_1, &corruption_status);
    BOOST_CHECK_EQUAL(TRUE, corruption_status);
}

