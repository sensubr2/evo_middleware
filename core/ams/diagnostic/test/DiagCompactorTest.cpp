#include <stdafx.h>
#include <xtv1_037.h>
#include <diagnostic/inc/DiskMngCompactor.h>
#include <framework/inc/amsEvents.h>
#include <TestDiagCompactor.h>
#include <framework/inc/outBuffer.h>

extern "C" {
	#include <xtv1_037.h>
};

static const char EvRecording[]   = {CALLBACK_TIMER,0x00,0x00,0x00,0x02,0x00,0x00,0xBB,0x00,0x00,0x00,0xCC,0x00,'1'};
static const char EvGarbage[] = {NO_AMS_EVENT,0x00};
static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
static unsigned char buffer2[]= {0x00,0x00,0x00};


BMOCK_TEST(DiagCompactoreFixture,DiagCompTimer) {
	pComp->Store(EvRecording);
	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_DISK_MNG);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),256);
}


BMOCK_TEST(DiagCompactoreFixture,DVRCompGarbage) {
	pComp->Store(EvGarbage);
}


BMOCK_TEST(DiagCompactoreFixture,DVRWriteData) {
	static unsigned char ld[] = {XQUOTA_ID_DEFAULT,0x00,0x00,0x00,0x14,EV_DISK_MNG,0x00,0x28,XQUOTA_ID_USER,0x00,0x00,0x00,0x14};
	OutBufferBe b(buffer);
	OutBufferBe c(buffer2);
	unsigned short myOffset = 40;   //0x28
	BMOCK_EXPECT_RETURN(myOffset,pComp->WriteTimeStamp(c));
	BMOCK_REPLAY;
	pComp->SetRecordType(EV_DISK_MNG);
	pComp->WriteData(b);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 13);
//	BOOST_CHECK_EQUAL(LOG_FORMAT_VERSION, 6);
}
