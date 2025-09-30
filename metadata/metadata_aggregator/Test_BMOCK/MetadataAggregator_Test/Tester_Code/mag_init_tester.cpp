#include "stdafx.h"
#include <bmock/bmock.hpp>

#include "magtype.h"
#include "magif.h"
#include "mag_common.h"

extern "C" void OSInit(void);

struct inittester
{
	MAG_STATUS ret_status;
	inittester()
	{
		ret_status = MAG_STATUS_ERR;
		OSInit();
	}
};

BMOCK_TEST(inittester, test_mag_init)
{
	ret_status = MAG_Init();
	BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
}