#include <stdafx.h>
#define __wtypes_h__
#include "PlayAdapterFixture.h"
#include <amsEvents.h>
#include <DirecTV/amsQueue.h>


BMOCK_TEST(playAdapterFixture,playAdaptProcNotifGarbage) {
	ntParam.reason = E_XNOTIFY_TYPE_EXTERNAL_LAST; //Garbage
	ntParam.identifier = 5;
	XPROGRAM_ID progId = 1122;	
	
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetProgramId(ntParam.identifier, &progId));
	progHandle_ = 2;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FindById(PlaycatHandle_ , &progHandle_ , progId));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FreeProgramHandle(PlaycatHandle_ , progHandle_));
	BMOCK_REPLAY;
	pAdpt->ProcessNotification(0,(void*)&ntParam);
	BMOCK_VERIFY;
}
											

BMOCK_TEST(playAdapterFixture,playAdaptProcNotifPrgIdNotFound) {
	ntParam.reason = E_XPVR_NOTIFY_START_PLAY;
	ntParam.identifier = 3;
	XPROGRAM_ID progId = 1122;

	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetProgramId(ntParam.identifier, &progId));
	//return error
	BMOCK_EXPECT_RETURN(XSTATUS_ERROR,XCATALOG_FindById(PlaycatHandle_ , &progHandle_ , progId));
	BMOCK_REPLAY;
	pAdpt->ProcessNotification(0,(void*)&ntParam);
	BMOCK_VERIFY;
}


BMOCK_TEST(playAdapterFixture,playAdaptProcNotifStartPlay) {
	ntParam.reason = E_XPVR_NOTIFY_START_PLAY;
	ntParam.identifier = 5;

	XPROGRAM_ID progId = 1122;
	long chObjID = 1234; //0x4D2
	XBOOL is_review_buffer = XTRUE;
	long speed = 3000; //BB8
	XTIME recPos;
	recPos.time = 1212;	//4BC
	recPos.milli = 0;

	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetProgramId(ntParam.identifier, &progId));
	progHandle_ = 21;
	BMOCK_EXPECT_RETURN(X_OK,XCATALOG_FindById(PlaycatHandle_ , &progHandle_ , progId));
	
	xconnection_ = ntParam.identifier;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_GetPropBool(PlaycatHandle_, progHandle_, E_XCATALOG_PROP_REVIEW_BUFFER, &is_review_buffer));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetSpeed(xconnection_ , &speed ));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetRecordTime(xconnection_ , &recPos ));
	BMOCK_EXPECT_RETURN(chObjID,pscCat->GetCatChannelObjectId());
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FreeProgramHandle(PlaycatHandle_ , progHandle_));
	
	unsigned char buffer[]= {PLAY_START,0x00,0x00,0x04,0xD2,0x00,0x00,0x04,0xBC,0x00,0x00,0x0B,0xB8,0x01};
	BMOCK_EXPECT(AmsQueue::GetInstance()->PostPayload(buffer,sizeof(buffer)));

	BMOCK_REPLAY;
	pAdpt->ProcessNotification(0,(void*)&ntParam);
	BMOCK_VERIFY;
}


BMOCK_TEST(playAdapterFixture,playAdaptProcNotifSpeed) {
	ntParam.reason = E_XPVR_NOTIFY_SPEED;
	ntParam.identifier = 5;

	XPROGRAM_ID progId = 1122;
	long chObjID = 1234; //0x4D2
	XBOOL is_review_buffer = XTRUE;
	long speed = 12000; //2EE0
	XTIME recPos;
	recPos.time = 1212;	//4BC
	recPos.milli = 0;

	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetProgramId(ntParam.identifier, &progId));
	progHandle_ = 21;
	BMOCK_EXPECT_RETURN(X_OK,XCATALOG_FindById(PlaycatHandle_ , &progHandle_ , progId));

	xconnection_ = ntParam.identifier;
	ntParam.result.signed_val = speed;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_GetPropBool(PlaycatHandle_, progHandle_, E_XCATALOG_PROP_REVIEW_BUFFER, &is_review_buffer));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetRecordTime(xconnection_ , &recPos ));
	BMOCK_EXPECT_RETURN(chObjID,pscCat->GetCatChannelObjectId());
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FreeProgramHandle(PlaycatHandle_ , progHandle_));

	unsigned char buffer[]= {SPEED,0x00,0x00,0x04,0xD2,0x00,0x00,0x04,0xBC,0x00,0x00,0x2E,0xE0,0x01};
	BMOCK_EXPECT(AmsQueue::GetInstance()->PostPayload(buffer,sizeof(buffer)));

	BMOCK_REPLAY;
	pAdpt->ProcessNotification(0,(void*)&ntParam);
	BMOCK_VERIFY;
}


BMOCK_TEST(playAdapterFixture,playAdaptProcNotifOffset) {
	ntParam.reason = E_XPVR_NOTIFY_OFFSET;
	ntParam.identifier = 5;

	XPROGRAM_ID progId = 1122;
	long chObjID = 1234; //0x4D2
	XBOOL is_review_buffer = XTRUE;
	long speed = 3000; //BB8
	XTIME recPos;
	recPos.time = 1212;	//4BC
	recPos.milli = 0;

	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetProgramId(ntParam.identifier, &progId));
	progHandle_ = 21;
	BMOCK_EXPECT_RETURN(X_OK,XCATALOG_FindById(PlaycatHandle_ , &progHandle_ , progId));

	xconnection_ = ntParam.identifier;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_GetPropBool(PlaycatHandle_, progHandle_, E_XCATALOG_PROP_REVIEW_BUFFER, &is_review_buffer));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetSpeed(xconnection_ , &speed ));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetRecordTime(xconnection_ , &recPos ));
	BMOCK_EXPECT_RETURN(chObjID,pscCat->GetCatChannelObjectId());
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FreeProgramHandle(PlaycatHandle_ , progHandle_));

	unsigned char buffer[]= {OFFSET,0x00,0x00,0x04,0xD2,0x00,0x00,0x04,0xBC,0x00,0x00,0x0B,0xB8,0x01};
	BMOCK_EXPECT(AmsQueue::GetInstance()->PostPayload(buffer,sizeof(buffer)));

	BMOCK_REPLAY;
	pAdpt->ProcessNotification(0,(void*)&ntParam);
	BMOCK_VERIFY;
}



BMOCK_TEST(playAdapterFixture,playAdaptProcNotifReachEnd) {
	ntParam.reason = E_XPVR_NOTIFY_REACHED_END;
	ntParam.identifier = 5;

	XPROGRAM_ID progId = 1122;
	long chObjID = 1234; //0x4D2		 
	XBOOL is_review_buffer = XTRUE;
	XTIME recPos;
	recPos.time = 1212;	//4BC
	recPos.milli = 0;

	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetProgramId(ntParam.identifier, &progId));
	progHandle_ = 21;
	BMOCK_EXPECT_RETURN(X_OK,XCATALOG_FindById(PlaycatHandle_ , &progHandle_ , progId));

	xconnection_ = ntParam.identifier;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_GetPropBool(PlaycatHandle_, progHandle_, E_XCATALOG_PROP_REVIEW_BUFFER, &is_review_buffer));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetRecordTime(xconnection_ , &recPos ));
	BMOCK_EXPECT_RETURN(chObjID,pscCat->GetCatChannelObjectId());
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FreeProgramHandle(PlaycatHandle_ , progHandle_));

	unsigned char buffer[]= {PLAY_EOF,0x00,0x00,0x04,0xD2,0x00,0x00,0x04,0xBC,0x01};
	BMOCK_EXPECT(AmsQueue::GetInstance()->PostPayload(buffer,sizeof(buffer)));

	BMOCK_REPLAY;
	pAdpt->ProcessNotification(0,(void*)&ntParam);
	BMOCK_VERIFY;
}
