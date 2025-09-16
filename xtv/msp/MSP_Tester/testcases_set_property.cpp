#include "msp.h"
#include "msptypes.h"

#include "cmediasessionmgr.hpp"

#include "xcatalog_mock.h"
#include "stdafx.h"

using namespace std;
using namespace bmock;

#define TESTCASES_SET_PROPERTY
#ifdef TESTCASES_SET_PROPERTY

struct msp_set_property
{
	msp_set_property()
	{

	}

	~msp_set_property()
	{

	}
};

BMOCK_TEST(msp_set_property, TestCase_SetProperty_MaxActiveTranscodeSessions)
{
	ULONG value = 1;
	MSP_STATUS expected_status = 0;
	MSP_STATUS stat = -1;

	stat = MSP_SetProperty(E_MSP_PROP_MAX_ACTIVE_TRANSCODE_SESSIONS, &value);
	BOOST_CHECK_EQUAL(expected_status, stat);
}

BMOCK_TEST(msp_set_property, TestCase_SetProperty_MaxActiveTransferSessions)
{
	ULONG value = 1;
	MSP_STATUS expected_status = 0;
	MSP_STATUS stat = -1;

	stat = MSP_SetProperty(E_MSP_PROP_MAX_ACTIVE_TRANSFER_SESSIONS, &value);
	BOOST_CHECK_EQUAL(expected_status, stat);
}
#endif