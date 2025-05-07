#include <stdafx.h>
#define __wtypes_h__
#include "pscAdapterFixture.h"


BMOCK_TEST(pscAdapterFixture,PscAdapterOpenCatNoFilter) {	
	XSTATUS res = 0;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_Open( &catHandle_ , (unsigned char*)CLIENT_NAME));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_SetClient(catHandle_ , clientId_));
	BMOCK_REPLAY;
	res = pscCat->OpenCatalog(E_XFILTER_NONE);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res, XSTATUS_OK);
}


BMOCK_TEST(pscAdapterFixture,PscAdapterOpenFailed) {
	XSTATUS res = 0;
	BMOCK_EXPECT_RETURN(XSTATUS_ERROR,XCATALOG_Open( &catHandle_ , (unsigned char*)CLIENT_NAME));
	BMOCK_REPLAY;
	res = pscCat->OpenCatalog(E_XFILTER_NONE);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res, XSTATUS_ERROR);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterOpenCatSetFailed) {
	XSTATUS res = 0;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_Open( &catHandle_ , (unsigned char*)CLIENT_NAME));
	BMOCK_EXPECT_RETURN(XSTATUS_ERROR,XCATALOG_SetClient(catHandle_ , clientId_));
	BMOCK_REPLAY;
	res = pscCat->OpenCatalog(E_XFILTER_NONE);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res, XSTATUS_ERROR);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterOpenCat) {
	XCATHANDLE catHandle_= pscCat->GetCatalogHandle();
	XCLIENT_ID clientId_ = pscCat->GetClientId();
	XSTATUS res = 0;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_Open( &catHandle_ , (unsigned char*)CLIENT_NAME));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FilterSortType (catHandle_, E_XFILTER_TUNER, E_XSORT_TIME));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_SetClient(catHandle_ , clientId_));
	BMOCK_REPLAY;
	res = pscCat->OpenCatalog(E_XFILTER_TUNER);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res, XSTATUS_OK);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterOpenCatFilterFailed) {
	XSTATUS res = 0;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_Open( &catHandle_ , (unsigned char*)CLIENT_NAME));
	BMOCK_EXPECT_RETURN(XSTATUS_ERROR,XCATALOG_FilterSortType (catHandle_, E_XFILTER_TUNER, E_XSORT_TIME));
	BMOCK_REPLAY;
	res = pscCat->OpenCatalog(E_XFILTER_TUNER);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res, XSTATUS_ERROR);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterIsReviewBufferFalse) {
	XBOOL is_review_buffer = XFALSE;
	unsigned char res;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_GetPropBool(catHandle_, progHandle_, E_XCATALOG_PROP_REVIEW_BUFFER, &is_review_buffer));
	BMOCK_REPLAY;
	res = pscCat->IsReviewBuffer();
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res, 0);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterIsReviewBufferTrue) {
	XBOOL is_review_buffer = XTRUE;
	unsigned char res;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_GetPropBool(catHandle_, progHandle_, E_XCATALOG_PROP_REVIEW_BUFFER, &is_review_buffer));
	BMOCK_REPLAY;
	res = pscCat->IsReviewBuffer();
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res, 1);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterRecTime) {
	XULONG recTime = 11223344;
	long res;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_GetPropNumber(catHandle_ , progHandle_ , E_XCATALOG_PROP_RECORD_TIME, &recTime));
	BMOCK_REPLAY;
	res = pscCat->GetCatRecordedTime();
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,recTime);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterRecPos) {
	long res = 0;
	XTIME recPos;

	recPos.time = 12341234;
	recPos.milli = 0;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetRecordTime(xconnection_ , &recPos ));
	BMOCK_REPLAY;
	res = pscCat->GetCatRecordedPosition();
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,(long)recPos.time);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterGetSpeed) {
	long speed;
	long res;
	speed = 2000;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetSpeed(xconnection_ , &speed ));
	BMOCK_REPLAY;
	res = pscCat->GetCatSpeed();
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,speed);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterGetSpeedToobig) {
	long speed;
	long res;
	speed = 120001; //Wrong value
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetSpeed(xconnection_ , &speed ));
	BMOCK_REPLAY;
	res = pscCat->GetCatSpeed();
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,0);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterGetSpeedToosmall) {
	long speed;
	long res;
	speed = -120001; //Wrong value
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetSpeed(xconnection_ , &speed ));
	BMOCK_REPLAY;
	res = pscCat->GetCatSpeed();
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,0);
}


BMOCK_TEST(pscAdapterFixture,PscAdapterGetSpeedWithParam) {
	long speed;
	long res;
	speed = 2000;
	BMOCK_REPLAY;
	res = pscCat->GetCatSpeed(speed);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,speed);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterGetprgId) {
	XULONG identifier = 54321;
	XPROGRAM_ID progId = 1122;
	XPROGRAM_ID res;
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XPVR_GetProgramId(identifier, &progId));
	BMOCK_REPLAY;
	res = pscCat->GetCatProgramId(identifier);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,progId);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterGetprgIdFailed) {
	XULONG identifier = 54321;
	XPROGRAM_ID progId = 1122;
	XPROGRAM_ID res;
	BMOCK_EXPECT_RETURN(XSTATUS_ERROR,XPVR_GetProgramId(identifier, &progId));
	BMOCK_REPLAY;
	res = pscCat->GetCatProgramId(identifier);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,0);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterFindPrgHdl) {
	XPROGRAM_ID prgId = 4534;
	XSTATUS res;
	progHandle_ = 2;
	BMOCK_EXPECT_RETURN(X_OK,XCATALOG_FindById(catHandle_ , &progHandle_ , prgId));
	BMOCK_REPLAY;
	res = pscCat->FindCatProgHandle(prgId);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,X_OK);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterFindPrgHdlZeroId) {
	XSTATUS res;
	res = pscCat->FindCatProgHandle(0);
	BOOST_CHECK_EQUAL(res,X_ERROR);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterFindPrgHdlFailed) {
	XPROGRAM_ID prgId = 4534;
	XSTATUS res;
	progHandle_ = 0; //Program Handle is zero
	BMOCK_EXPECT_RETURN(X_OK,XCATALOG_FindById(catHandle_ , &progHandle_ , prgId));
	BMOCK_REPLAY;
	res = pscCat->FindCatProgHandle(prgId);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,X_ERROR);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterFindPrgHdlFailedStatus) {
	XPROGRAM_ID prgId = 4534;
	XSTATUS res;
	progHandle_ = 3;
	BMOCK_EXPECT_RETURN(X_ERROR,XCATALOG_FindById(catHandle_ , &progHandle_ , prgId));
	BMOCK_REPLAY;
	res = pscCat->FindCatProgHandle(prgId);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,X_ERROR);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterFindPrgHdlFailedStatusZeroPrg) {
	XPROGRAM_ID prgId = 4534;
	XSTATUS res;
	progHandle_ = 0; //Program Handle is zero
	BMOCK_EXPECT_RETURN(X_ERROR,XCATALOG_FindById(catHandle_ , &progHandle_ , prgId));
	BMOCK_REPLAY;
	res = pscCat->FindCatProgHandle(prgId);
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,X_ERROR);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterFreePrgHdl) {
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_FreeProgramHandle(catHandle_ , progHandle_));
	BMOCK_REPLAY;
	pscCat->FreeProgramHandle();
	BMOCK_VERIFY;
}

BMOCK_TEST(pscAdapterFixture,PscAdapterSetCatHdl) {
	pscCat->SetCatalogHandle(catHandle_);
}

BMOCK_TEST(pscAdapterFixture,PscAdapterSetClientId) {
	XCLIENT_ID NewclientId_ = 4455;
	pscCat->SetClientId(NewclientId_);
	BOOST_CHECK_EQUAL(NewclientId_,pscCat->GetClientId());
}

BMOCK_TEST(pscAdapterFixture,PscAdapterSetXConneciton) {
	XCONNECTION Newcon = 1245;
	pscCat->SetXconnection(Newcon);
	BOOST_CHECK_EQUAL(Newcon,pscCat->GetXconnection());
}

/*BMOCK_TEST(pscAdapterFixture,PscAdapterGetChanObjId) {
	XBOOL b = XTRUE;
	long res;
	MW_EVENT_REF locator_event;
	XLOCATOR_EVENT xlocator;
	XDATA locator;

	xlocator.channel_object_id = 432;
	xlocator.frequency_index = 222;
	xlocator.network = 4;
	xlocator.prog_object_id = 55;
	xlocator.start_time = 1234;
	xlocator.tag = 1;

	locator.data = (XUCHAR *)&xlocator ;
	locator.length = sizeof(XLOCATOR_EVENT);

	locator_event.channel_object_id = xlocator.channel_object_id;

	BMOCK_EXPECT_RETURN(XSTATUS_OK,XCATALOG_GetPropData(catHandle_ , progHandle_ , E_XCATALOG_PROP_LOCATOR_EVENT, bmock::out_raw_mem((XDATA *)&locator,sizeof(XLOCATOR_EVENT))));
	BMOCK_EXPECT_RETURN(XSTATUS_OK,XMW_LOCATOR_EVENT_Read( (XLOCATOR_EVENT*)locator.data, &b , &locator_event));
	BMOCK_REPLAY;
	res = pscCat->GetCatChannelObjectId();
	BMOCK_VERIFY;
	BOOST_CHECK_EQUAL(res,locator_event.channel_object_id);
}*/

