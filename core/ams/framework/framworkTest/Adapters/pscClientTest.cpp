#include <stdafx.h>
#define __wtypes_h__
#include "pscClientFixture.h"


BMOCK_TEST(pscClientFixture,pscClientInitOK) {
	XCLIENT_ID clientId_ = 3;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCLIENT_Add((unsigned char*)CLIENT_NAME, &clientId_));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCLIENT_Open(clientId_, E_XCLIENT_NOTIFY_TYPE_FUNCTION, pscCl->xclient_notify));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCLIENT_SetPropNumber(clientId_, E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, F_XCLIENT_MSG_GROUP_ALL ));
	BMOCK_REPLAY;
	pscCl->Init();
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(pscCl->GetClientId(),clientId_);
}

BMOCK_TEST(pscClientFixture,pscClientInitClientAddFailed) {
	XCLIENT_ID clientId_ = 3;
	BMOCK_EXPECT_RETURN(XSTATUS_ERROR,XCLIENT_Add((unsigned char*)CLIENT_NAME, &clientId_));
	BMOCK_REPLAY;
	pscCl->Init();
	BMOCK_VERIFY;
}

BMOCK_TEST(pscClientFixture,pscClientInitOKOpenFailed) {
	XCLIENT_ID clientId_ = 3;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCLIENT_Add((unsigned char*)CLIENT_NAME, &clientId_));
	BMOCK_EXPECT_RETURN(XSTATUS_ERROR,XCLIENT_Open(clientId_, E_XCLIENT_NOTIFY_TYPE_FUNCTION, pscCl->xclient_notify));
	BMOCK_REPLAY;
	pscCl->Init();
	BMOCK_VERIFY;
}

BMOCK_TEST(pscClientFixture,pscClientInitSetPropFailed) {
	XCLIENT_ID clientId_ = 3;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCLIENT_Add((unsigned char*)CLIENT_NAME, &clientId_));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCLIENT_Open(clientId_, E_XCLIENT_NOTIFY_TYPE_FUNCTION, pscCl->xclient_notify));
	BMOCK_EXPECT_RETURN(XSTATUS_ERROR,XCLIENT_SetPropNumber(clientId_, E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, F_XCLIENT_MSG_GROUP_ALL ));
	BMOCK_REPLAY;
	pscCl->Init();
	BMOCK_VERIFY;
}


/*BMOCK_TEST(pscClientFixture,pscClientNotify) {
	XCLIENT_notifyParams params;
	pscCl->xclient_notify(5,&params);
}*/


