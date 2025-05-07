#include <stdafx.h>
#include <dvr/inc/DVRCompactor.h>
#include <framework/inc/amsEvents.h>
#include <TestDVRCompactor.h>
#include <framework/inc/outBuffer.h>

static const char EvStartRBRecordDuration[]   = {RB_RECORDING_START,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0x10,0x00, //start time
									0x00,0x7D, 0x00, 0x00}; //duration 

static const char EvStartRBRecordNoDuration[]   = {RB_RECORDING_START,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0xBB,0x00, //start time
									0x00,0x00,0x00,0x00};  //duration 
									
static const char EvStartRBRecordShortDuration[]   = {RB_RECORDING_START,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0xBB,0x00, //start time
									0x00,0x00,0x27,0x10}; //duration (

static const char EvBackGroundProgramRecordingStartNoDuration[]   = {RECORDING_START,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0xBB,0x00, //start time
									0x00,0x00,0x00,0x00, //duration 
									0x00}; //RB flag

static const char EvBackGroundProgramRecordingStartDuration[]   = {RECORDING_START,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0x10,0x00, //start time
									0x00,0x7D,0x00,0x00, //duration 
									0x00}; //RB flag

static const char EvRBProgramRecordingStartDuration[]   = {RECORDING_START,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0x10,0x00, //start time
									0x00,0x7D,0x00,0x00, //duration 
									0x01}; //RB flag

static const char EvRBProgramRecordingStartNoDuration[]   = {RECORDING_START,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0xBB,0x00, //start time
									0x00,0x00,0x00,0x00, //duration 
									0x01}; //RB flag

static const char EvRecordingStopNoStartTime[]   = {RECORDING_STOP,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0x00,0x00, //start time
									0x00,0x00,0xCC,0x00, //end time
									0x00,0x42,0x68,0x00, //duration 
									0x00}; //RB flag

static const char EvRBRecordingStopRegDuration[]   = {RECORDING_STOP,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0xBB,0x00, //start time
									0x00,0x00,0xCC,0x00, //end time
									0x00,0x42,0x68,0x00, //duration 
									0x01}; //RB flag

static const char EvRBRecordingStopBigDuration[]   = {RECORDING_STOP,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0x10,0x00, //start time
									0x00,0x00,0xCC,0x00, //end time
									0x00,0xBF,0x68,0x00, //duration 
									0x01}; //RB flag

static const char EvBackGroundRecordingStopRegDuration[]   = {RECORDING_STOP,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0xBB,0x00, //start time
									0x00,0x00,0xCC,0x00, //end time
									0x00,0x42,0x68,0x00, //duration 
									0x00}; //RB flag

static const char EvBackGroundRecordingStopBigDuration[]   = {RECORDING_STOP,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0x10,0x00, //start time
									0x00,0x00,0xCC,0x00, //end time
									0x00,0xBF,0x68,0x00, //duration 
									0x00,//RB flag
									0x00,0x00,0x0,0x00,  // Network Id
									0x00,0x00,0x00,0x00,  // Transponder Id
									0x00,0x00,0x00,0x06};  // booking type

static const char EvCutAndSaveRegDuration[]   = {CUT_AND_SAVE ,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0xBB,0x00, //start time
									0x00,0x00,0xCC,0x00, //end time
									0x00,0x42,0x68,0x00, //duration 
									0x00,0x00,0x0,0x00,  // Network Id
									0x00,0x00,0x00,0x00, // Transponder id
									0x00,0x00,0x00,0x07}; // booking type


static const char EvCutAndSaveBigDuration[]   = {CUT_AND_SAVE ,0x00,0x00,0x00,0x02,
									0x00,0x00,0x02,0x02, //prog ID
									0x00,0x00,0x10,0x00, //start time
									0x00,0x00,0xCC,0x00, //end time
									0x00,0xBF,0x68,0x00 };//duration 
									 

static const char EvRBDelete[]   = {DELETE_PROG,0x00,0x00,0x00,0x02,
									0x00,0x00,0xBB,0x00, //rec time
									0x00,0x00,0x02,0x02, //prog ID
									0x01};

static const char EvBackGroundDelete[]   = {DELETE_PROG,0x00,0x00,0x00,0x02,
									0x00,0x00,0xBB,0x00, //rec time
									0x00,0x00,0x02,0x02, //prog ID
									0x00};

static const char EvDeleteNoRecTime[]   = {DELETE_PROG,0x00,0x00,0x00,0x02,
									0x00,0x00,0x00,0x00,
									0x00,0x00,0x02,0x02, //prog ID
									0x01};

static const char EvGarbage[] = {NO_AMS_EVENT,0x00};
static unsigned char buffer[]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};


/****************************************************
*start all new records (duration =0 at start)
*****************************************************/

BMOCK_TEST(DVRCompactoreFixture,DVRCompRecordBackGround) {
	pComp->Store(EvBackGroundProgramRecordingStartNoDuration);
	pComp->Store(EvBackGroundRecordingStopRegDuration);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetReviewBufferFlag(),0);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetStartRecord(),47872);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_RECORD);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),64);
}

BMOCK_TEST(DVRCompactoreFixture,DVRCompRecordRB) {
	pComp->Store(EvRBProgramRecordingStartNoDuration);
	pComp->Store(EvStartRBRecordNoDuration);
	pComp->Store(EvRBRecordingStopRegDuration);
	pComp->Store(EvCutAndSaveRegDuration);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetReviewBufferFlag(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetStartRecord(),47872);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetBookingType(),7);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_RECORD);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),64);
}

BMOCK_TEST(DVRCompactoreFixture,DVRCompRecordFromBackGroundToRB) {
	pComp->Store(EvBackGroundProgramRecordingStartNoDuration);

	pComp->Store(EvStartRBRecordShortDuration);

	pComp->Store(EvRBRecordingStopRegDuration);
	pComp->Store(EvCutAndSaveRegDuration);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetReviewBufferFlag(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetStartRecord(),47872);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_RECORD);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),64);
}

BMOCK_TEST(DVRCompactoreFixture,DVRCompRecordFromRBToBackGround) {
	pComp->Store(EvRBProgramRecordingStartNoDuration);
	pComp->Store(EvStartRBRecordNoDuration);

	pComp->Store(EvBackGroundRecordingStopRegDuration);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetReviewBufferFlag(),0);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetStartRecord(),47872);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_RECORD);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),64);
}


/****************************************************
*all appending records (duration !=0 at start)
*****************************************************/

BMOCK_TEST(DVRCompactoreFixture,DVRCompRecordBackGroundOnDuration) {
	pComp->Store(EvBackGroundProgramRecordingStartDuration);
	pComp->Store(EvBackGroundRecordingStopBigDuration);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetReviewBufferFlag(),0);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetStartRecord(),47872);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetBookingType(),6);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_RECORD);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),64);
}

BMOCK_TEST(DVRCompactoreFixture,DVRCompRecordRBOnDuration) {
	pComp->Store(EvRBProgramRecordingStartDuration);
	pComp->Store(EvStartRBRecordDuration);
	pComp->Store(EvRBRecordingStopBigDuration);
	pComp->Store(EvCutAndSaveBigDuration);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetReviewBufferFlag(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetStartRecord(),47872);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_RECORD);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),64);
}

BMOCK_TEST(DVRCompactoreFixture,DVRCompRecordFromBackGroundToRBOnDuration) {
	pComp->Store(EvBackGroundProgramRecordingStartDuration);

	pComp->Store(EvStartRBRecordDuration);

	pComp->Store(EvRBRecordingStopBigDuration);
	pComp->Store(EvCutAndSaveBigDuration);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetReviewBufferFlag(),1);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetStartRecord(),47872);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_RECORD);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),64);
}

BMOCK_TEST(DVRCompactoreFixture,DVRCompRecordFromRBToBackGroundOnDuration) {
	pComp->Store(EvRBProgramRecordingStartDuration);
	pComp->Store(EvStartRBRecordDuration);

	pComp->Store(EvBackGroundRecordingStopBigDuration);

	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetReviewBufferFlag(),0);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetStartRecord(),47872);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_RECORD);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),64);
}



/***************************************************************/
//removed this since we now filter records by duration and not by start time (hope it works)
//BMOCK_TEST(DVRCompactoreFixture,DVRCompRecordNoStartTime) {
//	pComp->Store(EvRecordingStopNoStartTime);
//	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);
//
//	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
//	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
//}

BMOCK_TEST(DVRCompactoreFixture,DVRCompDelete) {
	pComp->Store(EvBackGroundDelete);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),EV_DELETE_PROG);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),64);
}

BMOCK_TEST(DVRCompactoreFixture,DVRCompDeleteRB) {
	pComp->Store(EvRBDelete);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(DVRCompactoreFixture,DVRCompDeleteNoRecTume) {
	pComp->Store(EvDeleteNoRecTime);
	BOOST_CHECK_EQUAL(pComp->GetNewData()->GetChannelObgect(),2);

	BOOST_CHECK_EQUAL(pComp->GetRecordType(),NO_CHANGE);
	BOOST_CHECK_EQUAL(pComp->GetEventClass(),0);
}

BMOCK_TEST(DVRCompactoreFixture,DVRCompGarbage) {
	pComp->Store(EvGarbage);
}


BMOCK_TEST(DVRCompactoreFixture,DVRWriteRecord){
	static unsigned char ld[] = {0x00,0x01,0x00,0x00,0x04,0x0BC,0x00,0x00,0x05,0x78,'1',0x00,0x00,0x00,0x01};
	pComp->SetRecordType(EV_RECORD);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(compareBuffer(buffer,ld, b.GetBufLength()), 0); 
	BOOST_CHECK_EQUAL(b.GetBufLength(), 15);
}

BMOCK_TEST(DVRCompactoreFixture,DVRWriteGarbage){
	static unsigned char ld[] = {0x00,0x00,0x00,0x01,0x00,0x00,0x11,0x05C};
	pComp->SetRecordType(NO_CHANGE);
	OutBufferBe b(buffer);
	pComp->WriteData(b);
	BOOST_CHECK_EQUAL(b.GetBufLength(), 0);
}