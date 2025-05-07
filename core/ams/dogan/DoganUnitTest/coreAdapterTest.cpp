#include <stdafx.h>
#include <Dogan/DoganUnitTest/coreAdapterTest.h>  
#include <framework/inc/amsEvents.h>
#include <framework/inc/outBuffer.h>
#include "ams.h"
#include "coreAmsAdapter.h"

AmsQueue *q = AmsQueue::GetInstance();


BMOCK_TEST(CoreAdapterFixture, buildProgOpen)
{
	unsigned short len=15;
	unsigned char signalRun[] ={SIGNAL_LOCK,0x00,0x00,0x00,0x00};
	char buf[] = {PROGRAM_OPEN,0x00,0x01,0x02,0x00,0x00,0x00,0x03};
	ULONG inputEvent = AMS_EV_SERVICE_STATUS;
	AMS_PL_SERVICE_STATUS pl ;
	pl.tuner_id = 1;
	pl.status = AMS_SS_SERVICE_RUNNING;
	pl.tuner_id = 0;
	pl.xconnection = 0;
	pl.service_ref.original_network_id = 1;
	pl.service_ref.transport_stream_id = 2;
	pl.service_ref.service_id = 3;
	ev.currentState_ = &ev.liveState_;
	OS_STATUS r = 1;
	BMOCK_EXPECT(q->PostPayload(signalRun, 5));
	BMOCK_REPLAY;
	ev.SetEvent(inputEvent, (char *)&pl, len);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ev.GetRecordLength(), 8);
	BOOST_CHECK_EQUAL(compareBuffer(ev.GetEvent(), buf, ev.GetRecordLength()), 0);
}

BMOCK_TEST(CoreAdapterFixture,signalBuild)
{
	unsigned short len=12;
	unsigned char signalLoss[] ={SIGNAL_LOSS,0x00,0x00,0x00,0x01,0x00,0x01,0x02,0x00,0x00,0x00,0x03};
	ULONG inEvent = AMS_EV_SERVICE_STATUS;
	AMS_PL_SERVICE_STATUS pl ;
	pl.tuner_id = 1;
	pl.status = AMS_SS_NO_SIGNAL_LOCK;
	pl.tuner_id = 1;
	pl.xconnection = 0;
	pl.service_ref.original_network_id = 1;
	pl.service_ref.transport_stream_id = 2;
	pl.service_ref.service_id = 3;
	ev.currentState_ = &ev.suspectedLiveState_;
	BMOCK_EXPECT(q->PostPayload(signalLoss, len));
	BMOCK_REPLAY;
	ev.SetEvent(inEvent, (char *)&pl, len);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(ev.GetRecordLength(), 0);
	BOOST_CHECK_EQUAL(ev.IsEvent(), false);
}


BMOCK_TEST(CoreAdapterFixture,streamBuild)
{
	unsigned short len=12;
	unsigned char signalLoss[] ={STREAM_OPEN,'V',0x00,0x01};
	ULONG inEvent = AMS_EV_STREAM_STATUS;
	AMS_PL_STREAM_STATUS pl ;
	pl.component_status = AMS_CS_RUNNING;
	pl.component_type =AMS_CT_VIDEO;
    pl.es_pid = 1;
   	pl.service_ref.original_network_id = 1;
	pl.service_ref.transport_stream_id = 2;
	pl.service_ref.service_id = 3;
	pl.xconnection = 0;
	ev.currentState_ = &ev.liveState_;
	ev.SetEvent(inEvent, (char *)&pl, len);
	BOOST_CHECK_EQUAL(ev.GetRecordLength(), 4);
	BOOST_CHECK_EQUAL(compareBuffer(ev.GetEvent(),(char*)signalLoss, ev.GetRecordLength()), 0);
}

BMOCK_TEST(CoreAdapterFixture,standbyBuild)
{
	unsigned short len=2;
	unsigned char standbyIn[] ={STANDBY_IN,0x01};
	ULONG inEvent = AMS_EV_STANDBY_STATUS;
	AMS_PL_OPERATING_MODE pl ;
	pl.standby_mode = AMS_STANDBY_MODE;
	ev.currentState_ = &ev.liveState_;
	ev.SetEvent(inEvent, (char *)&pl, len);
	BOOST_CHECK_EQUAL(ev.GetRecordLength(), 2);
	BOOST_CHECK_EQUAL(compareBuffer(ev.GetEvent(),(char*)standbyIn, ev.GetRecordLength()), 0);
}

