#include <stdafx.h>
#define __wtypes_h__
#include <Tests/ProjectInc/ndstypes.h>
#include <Tests/ProjectInc/core/type.h>
#include "ucos.h"
#include <framework/inc/amsEvents.h>
#include <play/inc/playAdapter.h>
#include <play/inc/playCompactor.h>
#include <TestPlayCompactor.h>
#include <framework/inc/outBuffer.h>
#include <directv/inc/amsQueue.h>
#define ZERO_PROG_ID "programid://0"

char message[256];
static const char PlayMessage[]   = {0x0,0x00,0x00,0x00,0x41,0x01,0x00,0x00};
static const char* asset = "asset";
static const char* group = "group";
static const char* content = "content";
static long speed = 1000;
static long offset = 2000;
static long catalogId = 456;

BMOCK_TEST(PlayAdapterFixture,testPlayStart) {
	BMOCK_EXPECT_RETURN(1,pAdapt->GetCatProgramId(0));
	BMOCK_EXPECT_RETURN(0,pAdapt->FindCatProgHandle(1));
	BMOCK_EXPECT(pAdapt->SetLocatorEvent());
	BMOCK_EXPECT_RETURN(1, pAdapt->IsPDLEvent());
	BMOCK_EXPECT_RETURN(strlen(asset), pAdapt->GetCatAssetIdLen());
	BMOCK_EXPECT_RETURN(strlen(group), pAdapt->GetCatGroupIdLen());
	BMOCK_EXPECT_RETURN(strlen(content), pAdapt->GetCatContentIdLen());
	BMOCK_EXPECT(pAdapt->GetCatAssetId(bmock::out_raw_mem(asset, 20)));
	BMOCK_EXPECT(pAdapt->GetGroupId(bmock::out_raw_mem(group, 20)));
	BMOCK_EXPECT(pAdapt->GetContentId(bmock::out_raw_mem(content, 20)));
	BMOCK_EXPECT_RETURN(speed, pAdapt->GetCatSpeed());
	BMOCK_EXPECT_RETURN(offset, pAdapt->GetCatOffset());
	BMOCK_EXPECT_RETURN(0, pAdapt->SetIpLocatorEvent());
	BMOCK_EXPECT_RETURN(catalogId, pAdapt->GetIpCatalogId());
	BMOCK_EXPECT(pAdapt->FreeProgramHandle());
	BMOCK_REPLAY;
	pAdapt->ProcessNotification(1, (void*)PlayMessage);
	BMOCK_VERIFY;
}

BMOCK_TEST(PlayCompactoreFixture,pdl) {
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
	BMOCK_REPLAY;
	pComp->Store(message);
	pComp->WriteData(b);
	BMOCK_VERIFY;
	PlayData* pd = pComp->GetNewData();
	BOOST_CHECK_EQUAL(pd->GetSpeed(), speed);
	BOOST_CHECK_EQUAL(pd->GetOffset(), offset);
	BOOST_CHECK_EQUAL(pd->GetCatalogId(), catalogId);
	BOOST_CHECK_EQUAL(bmock::mismatch_at(pd->GetGroupId(), pd->GetGroupId() + pd->GetGroupIdLen(), group), strlen(group));
	BOOST_CHECK_EQUAL(bmock::mismatch_at(pd->GetProgId(), pd->GetProgId() + pd->GetProgIdLen(), ZERO_PROG_ID), strlen(ZERO_PROG_ID));
}

BMOCK_TEST(PlayAdapterFixture,pdl_no_group) {
	BMOCK_EXPECT_RETURN(1,pAdapt->GetCatProgramId(0));
	BMOCK_EXPECT_RETURN(0,pAdapt->FindCatProgHandle(1));
	BMOCK_EXPECT(pAdapt->SetLocatorEvent());
	BMOCK_EXPECT_RETURN(1, pAdapt->IsPDLEvent());
	BMOCK_EXPECT_RETURN(strlen(asset), pAdapt->GetCatAssetIdLen());
	BMOCK_EXPECT_RETURN(0, pAdapt->GetCatGroupIdLen());
	BMOCK_EXPECT_RETURN(strlen(content), pAdapt->GetCatContentIdLen());
	BMOCK_EXPECT(pAdapt->GetCatAssetId(bmock::out_raw_mem(asset, 20)));
	BMOCK_EXPECT(pAdapt->GetGroupId(bmock::out_raw_mem(group, 20)));
	BMOCK_EXPECT(pAdapt->GetContentId(bmock::out_raw_mem(content, 20)));
	BMOCK_EXPECT_RETURN(speed, pAdapt->GetCatSpeed());
	BMOCK_EXPECT_RETURN(offset, pAdapt->GetCatOffset());
	BMOCK_EXPECT_RETURN(0, pAdapt->SetIpLocatorEvent());
	BMOCK_EXPECT_RETURN(catalogId, pAdapt->GetIpCatalogId());
	BMOCK_EXPECT(pAdapt->FreeProgramHandle());
	BMOCK_REPLAY;
	pAdapt->ProcessNotification(1, (void*)PlayMessage);
	BMOCK_VERIFY;
}

BMOCK_TEST(PlayCompactoreFixture,pdl_no_group) {
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
	BMOCK_REPLAY;
	pComp->Store(message);
	pComp->WriteData(b);
	BMOCK_VERIFY;
	PlayData* pd = pComp->GetNewData();
	BOOST_CHECK_EQUAL(pd->GetSpeed(), speed);
	BOOST_CHECK_EQUAL(pd->GetOffset(), offset);
	BOOST_CHECK_EQUAL(pd->GetCatalogId(), catalogId);
	BOOST_CHECK_EQUAL(bmock::mismatch_at(pd->GetGroupId(), pd->GetGroupId() + pd->GetGroupIdLen(), group), strlen(group));
	BOOST_CHECK_EQUAL(bmock::mismatch_at(pd->GetProgId(), pd->GetProgId() + pd->GetProgIdLen(), content), strlen(content));
}
