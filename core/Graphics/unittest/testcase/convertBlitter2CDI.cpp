#include "stdafx.h"
#include "testcases.h"
#include "canvasstructure.h"
//#include "batchblitdefines.h"

using namespace bmock;

struct convertblitterERR2CDIErr
{
	convertblitterERR2CDIErr():status(-1),blitterErrorCode(0)
	{
	}
	int32_t status;
	int32_t blitterErrorCode;
};

BMOCK_TEST(convertblitterERR2CDIErr, TestconvertblitterERR2CDIErr)
{
	blitterErrorCode = BLITTER_ERR_OK;		/*Blitter_ERROR_OK*/
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_Convert2CDIErrorCode(blitterErrorCode));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_OK);
	BMOCK_VERIFY;
}

BMOCK_TEST(convertblitterERR2CDIErr, TestconvertblitterERR2CDIErr_ParamErr)
{
	blitterErrorCode = BLITTER_ERR_PARAM_ERROR;		/*Blitter_Param_ERROR*/
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_Convert2CDIErrorCode(blitterErrorCode));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_BADPARAM);
	BMOCK_VERIFY;
}

BMOCK_TEST(convertblitterERR2CDIErr, TestconvertblitterERR2CDIErr_NOTSup)
{
	blitterErrorCode = BLITTER_ERR_NOT_SUPPORTED;		/*Blitter_Not_Supported*/
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_Convert2CDIErrorCode(blitterErrorCode));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_NOT_SUPPORTED);
	BMOCK_VERIFY;
}

BMOCK_TEST(convertblitterERR2CDIErr, TestconvertblitterERR2CDIErr_Unimplemented)
{
	blitterErrorCode = BLITTER_ERR_UNIMPLEMENTED;		/*Blitter_UnImplemented*/
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_Convert2CDIErrorCode(blitterErrorCode));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_UNIMPLEMENTED);
	BMOCK_VERIFY;
}

BMOCK_TEST(convertblitterERR2CDIErr, TestconvertblitterERR2CDIErr_NOMem)
{
	blitterErrorCode = BLITTER_ERR_NO_MEM;		/*Blitter_No_Mem*/
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_Convert2CDIErrorCode(blitterErrorCode));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_NOMEM);
	BMOCK_VERIFY;
}

BMOCK_TEST(convertblitterERR2CDIErr, TestconvertblitterERR2CDIErr_Failed)
{
	blitterErrorCode = BLITTER_ERR_FAILED;		/*Blitter_Failed*/
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_Convert2CDIErrorCode(blitterErrorCode));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_FAILED);
	BMOCK_VERIFY;
}

BMOCK_TEST(convertblitterERR2CDIErr, TestconvertblitterERR2CDIErr_overflow)
{
	blitterErrorCode = BLITTER_ERR_OVERFLOW;		
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_Convert2CDIErrorCode(blitterErrorCode));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_BLIT_FAILED);
	BMOCK_VERIFY;
}

BMOCK_TEST(convertblitterERR2CDIErr, TestconvertblitterERR2CDIErr_Caps)
{
	blitterErrorCode = BLITTER_ERR_CAPS;		
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_Convert2CDIErrorCode(blitterErrorCode));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_BLIT_FAILED);
	BMOCK_VERIFY;
}

BMOCK_TEST(convertblitterERR2CDIErr, TestconvertblitterERR2CDIErr_default)
{
	blitterErrorCode = 500;		/*default*/
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = Blitter_Convert2CDIErrorCode(blitterErrorCode));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_FAILED);
	BMOCK_VERIFY;
}

