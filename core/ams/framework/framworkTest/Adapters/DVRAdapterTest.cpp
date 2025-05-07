#include <stdafx.h>
#define __wtypes_h__
#include "DVRAdapterFixture.h"
#include <amsEvents.h>
#include <DirecTV/amsQueue.h>


BMOCK_TEST(DVRAdapterFixture,playAdaptProcNotifGarbage) {
	XPROGRAM_ID progId = 1122;	
	ntParam.reason = E_XNOTIFY_TYPE_EXTERNAL_LAST; //Garbage
	ntParam.identifier = progId;
	
	progHandle_ = 2;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FindById(PlaycatHandle_ , &progHandle_ , progId));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FreeProgramHandle(PlaycatHandle_ , progHandle_));
	BMOCK_REPLAY;
	dvrAdpt->ProcessNotification(0,(void*)&ntParam);
	BMOCK_VERIFY;
}

BMOCK_TEST(DVRAdapterFixture,playAdaptProcNotifFailedtoFindId) {
	XPROGRAM_ID progId = 1122;	
	ntParam.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
	ntParam.identifier = progId;

	progHandle_ = 2;
	BMOCK_EXPECT_RETURN(XSTATUS_ERROR,XCATALOG_FindById(PlaycatHandle_ , &progHandle_ , progId));
	BMOCK_REPLAY;
	dvrAdpt->ProcessNotification(0,(void*)&ntParam);
	BMOCK_VERIFY;
}

BMOCK_TEST(DVRAdapterFixture,playAdaptProcNotifPrgDelete) {
	XPROGRAM_ID progId = 1122;	
	long chObjID = 1234; //0x4D2
	XULONG recTime = 1212;	 //4BC

	ntParam.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED; 
	ntParam.identifier = progId;

	progHandle_ = 2;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FindById(PlaycatHandle_ , &progHandle_ , progId));
	
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_GetPropNumber(PlaycatHandle_ , progHandle_ , E_XCATALOG_PROP_RECORD_TIME, &recTime));
	BMOCK_EXPECT_RETURN(chObjID,pscCat->GetCatChannelObjectId());	
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FreeProgramHandle(PlaycatHandle_ , progHandle_));
	unsigned char buffer[]= {DELETE_PROG,0x00,0x00,0x04,0xD2,0x00,0x00,0x04,0xBC};
	BMOCK_EXPECT(AmsQueue::GetInstance()->PostPayload(buffer,sizeof(buffer)));

	BMOCK_REPLAY;
	dvrAdpt->ProcessNotification(0,(void*)&ntParam);
	BMOCK_VERIFY;
}


BMOCK_TEST(DVRAdapterFixture,playAdaptProcNotifPrgRecordStop) {
	XPROGRAM_ID progId = 1122;	
	long chObjID = 1234; //0x4D2
	XBOOL is_review_buffer = XTRUE;
	XULONG recTime = 1212;	 //4BC

	ntParam.reason = E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP;
	ntParam.identifier = progId;

	progHandle_ = 2;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FindById(PlaycatHandle_ , &progHandle_ , progId));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_GetPropBool(PlaycatHandle_, progHandle_, E_XCATALOG_PROP_REVIEW_BUFFER, &is_review_buffer));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_GetPropNumber(PlaycatHandle_ , progHandle_ , E_XCATALOG_PROP_RECORD_TIME, &recTime));
	BMOCK_EXPECT_RETURN(chObjID,pscCat->GetCatChannelObjectId());	
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FreeProgramHandle(PlaycatHandle_ , progHandle_));
	unsigned char buffer[]= {RECORDING,0x00,0x00,0x04,0xD2,0x00,0x00,0x04,0xBC,0x01};
	BMOCK_EXPECT(AmsQueue::GetInstance()->PostPayload(buffer,sizeof(buffer)));

	BMOCK_REPLAY;
	dvrAdpt->ProcessNotification(0,(void*)&ntParam);
	BMOCK_VERIFY;
}