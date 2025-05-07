#include <stdafx.h>
#define __wtypes_h__
#include "Config.h"
#include "ssfMngr.h"
#include "ssfAdapter.h"
#include "SsfMngrTest.h"
#include "Timer.h"
#include "VerifierAdapter.h"
#include "utils.h"
#include "ssfapi.h"
#include "amsQueue.h"
#include "ssfnc.h"

/* main() { */
/*
BMOCK_TEST(SsfMngrFixture,TestfreeMemory) {
	Ssf_->fileName_ = 1;
	//BMOCK_EXPECT_RETURN(0,ssfAdapt->delete(0));
	BMOCK_REPLAY;
	Ssf_->freeMemory();
	BMOCK_VERIFY;
}*/


static unsigned char buffer[15];
static const char EvImmediateCallback[]= {IMMEDIATE_CALLBACK};
static const char EvInit[]     = {INIT_SYSTEM};
static unsigned char ForwardData[15] = {SSF_NC_GROUP_ID_DESC_TAG,0x04,0x00,0x00,0x00,0x01,SSF_NC_SESSION_INFO_DESC_TAG,0x1,0x1,SSF_NC_SESSION_FORWARD_STATUS_DESC_TAG,0x4,0x00,0x00,0x00,0x01};

static char buff1[] = " AMS Status = [OFF] Last Forward Time = [100] Forward Status  = [1]";
static char buff2[100] ;

BMOCK_TEST(SsfMngrFixture,TestForwardStatus) {

	int handle = 1;
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->RegisterForwardCallback((void*)SsfMngr::forwardCallback, &handle));
	BMOCK_REPLAY;

	cfg_->SetAmsForwardParams( true );
	cfg_->SetPanelId(0); 
	Ssf_->Init();
	BMOCK_VERIFY;

//	Ssf_->forwardCallback(handle,SSF_NC_OPEN_SESSION_STATE,ForwardData,6);

	//BOOST_CHECK_EQUAL(AmsQueue::GetInstance()->GetLastForwardTime(),100);
	//BOOST_CHECK_EQUAL(AmsQueue::GetInstance()->GetLastForwardStatus(),0);

	Ssf_->forwardCallback(handle,SSF_NC_CLOSE_SESSION_STATE,ForwardData,15);
	BOOST_CHECK_EQUAL(AmsQueue::GetInstance()->GetLastForwardTime(),100);
	BOOST_CHECK_EQUAL(AmsQueue::GetInstance()->GetLastForwardStatus(),1);

	//AMS_GetAMSDiagnosticsInfo(sizeof(buff1), (unsigned char*)buff2);
	//BOOST_CHECK_EQUAL(compareBuffer((unsigned char*)buff1,(unsigned char*) buff2, sizeof(buff1)), 0);

	
}


#if 0
/* L.R. */
BMOCK_TEST(SsfMngrFixture,TestSystemInit) {
	int handle;
	
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->RegisterForwardCallback((void*)SsfMngr::forwardCallback, &handle));
	BMOCK_EXPECT_RETURN((long)1180000000,AmsTimer::GetCurrTime());
	BMOCK_REPLAY;
	cfg_->SetAmsForwardParams( true ); /* Permanent solution */
	cfg_->SetPanelId(0); 
	Ssf_->Init();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestInitFilesPanelZero) {

	for (int k = 1; k <= MAXFILENAME ; k ++){
		BMOCK_EXPECT_RETURN(0,ssfAdapt->Delete(k));
	}

	BMOCK_EXPECT(PerData_->SaveFileName(1));
	BMOCK_REPLAY;
	Config::GetInstance()->SetAmsForwardParams( true ); // Permanent solution
	Config::GetInstance()->SetPanelId(0);
	Ssf_->InitFiles();
	BMOCK_VERIFY;
}
/* ======= */

BMOCK_TEST(SsfMngrFixture,TestOpenPanelNotZero) {
	int     fHdl;
#ifdef AMS_DEBUG
	int		len;
	char	buf[128];
#endif
	//Get Card
	BMOCK_EXPECT_RETURN((long)1234,VerifierAdapter::GetInstance()->GetCardId());	
	//Read File Name
	BMOCK_EXPECT_RETURN((long)1, PerData_->ReadFileName());
	//Open a real file
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Open(1, SSF_OPEN_EXISTING,&fHdl));
	// File size
	BMOCK_EXPECT_RETURN(21,ssfAdapt->FileSize(fHdl));
	//Save file to persistency
	BMOCK_EXPECT(PerData_->SaveFileName(2));
#ifdef AMS_DEBUG
	BMOCK_EXPECT_RETURN(21,ssfAdapt->FileSize(fHdl));
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->Seek(fHdl, 0, SSF_SEEK_SET));
	len = 21;
	memset( buf, 0, 128);
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->Read(fHdl,buf,&len));
#endif
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Close(fHdl, SSF_CLOSE));
	BMOCK_EXPECT_RETURN((long)2,PerData_->ReadFileName());
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Open(2, SSF_CREATE_ALWAYS,&fHdl));
	BMOCK_EXPECT_RETURN(21,ssfAdapt->FileSize(fHdl));
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Flush(fHdl));
	BMOCK_REPLAY;
	Config::GetInstance()->SetPanelId(1);
	Ssf_->Open();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestOpenPanelZero) {

	BMOCK_REPLAY;
	Config::GetInstance()->SetPanelId(0);
	Ssf_->SetFileHandle(0);
	Ssf_->Open();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestOpenPanelNoCard) {
	BMOCK_EXPECT_RETURN((long)0,VerifierAdapter::GetInstance()->GetCardId());	
	BMOCK_REPLAY;
	Config::GetInstance()->SetPanelId(1);
	Ssf_->SetFileHandle(0);
	Ssf_->Open();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestOpenHeaderSizeFailed) {
	int     fHdl;
	//Get Card
	BMOCK_EXPECT_RETURN((long)1234,VerifierAdapter::GetInstance()->GetCardId());	
	//Read File Name
	BMOCK_EXPECT_RETURN((long)1, PerData_->ReadFileName()); // from prepareOpenFile() 
	//Read File Name 
	BMOCK_EXPECT_RETURN((long)1, PerData_->ReadFileName()); // from openNew()() 
	//Open a real file
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Open(1, SSF_CREATE_ALWAYS,&fHdl));
	// Error!!!!!!!  File size
	BMOCK_EXPECT_RETURN(11,ssfAdapt->FileSize(fHdl));
	// Close if Error File size
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Close(fHdl, SSF_CLOSE_AND_DELETE));

	BMOCK_REPLAY;
	Config::GetInstance()->SetPanelId(1);
	Ssf_->SetFileHandle(0);
	Ssf_->Open();
	BMOCK_VERIFY;
}


BMOCK_TEST(SsfMngrFixture,TestOpen) {
	int fHdl;
	//prepareOpenFile()
	//Get Card
	BMOCK_EXPECT_RETURN((long)1234,VerifierAdapter::GetInstance()->GetCardId());	
	//Read File Name
	BMOCK_EXPECT_RETURN((long)5, PerData_->ReadFileName());
	//Open a real file
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Open(6, SSF_CREATE_ALWAYS, &fHdl));
	//Save file to persistency
	BMOCK_EXPECT(PerData_->SaveFileName(6));
    BMOCK_EXPECT_RETURN(21,ssfAdapt->FileSize(fHdl));
	BMOCK_REPLAY;
	Ssf_->SetInitTimeStamp(1180000000);
	Ssf_->Open();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestOpenHeaderFailed) {
	int fHdl;
	//prepareOpenFile()
	//Get Card
	BMOCK_EXPECT_RETURN((long)1234,VerifierAdapter::GetInstance()->GetCardId());	
	//Read File Name
	BMOCK_EXPECT_RETURN((long)5, PerData_->ReadFileName());
	//Open a real file
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Open(6, SSF_CREATE_ALWAYS, &fHdl));
	//Save file to persistency
	BMOCK_EXPECT(PerData_->SaveFileName(6));

	// If file size < header size open failed
	BMOCK_EXPECT_RETURN(20,ssfAdapt->FileSize(fHdl));
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Close(fHdl, SSF_CLOSE_AND_DELETE));
	BMOCK_REPLAY;
	Ssf_->SetInitTimeStamp(1180000000);
	Ssf_->Open();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestOpenFailed) {
	int fHdl;
	//prepareOpenFile()
	//Get Card
	BMOCK_EXPECT_RETURN((long)1234,VerifierAdapter::GetInstance()->GetCardId());	
	//Read File Name
	BMOCK_EXPECT_RETURN((long)5, PerData_->ReadFileName());
	//Open a real file
	BMOCK_EXPECT_RETURN((int)SSFAPI_BAD_CERTIFICATE,ssfAdapt->Open(6, SSF_CREATE_ALWAYS, &fHdl));
	BMOCK_REPLAY;
	Ssf_->Open();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestOpenFailedNoResources) {
	int fHdl;
	//prepareOpenFile()
	//Get Card
	BMOCK_EXPECT_RETURN((long)1234,VerifierAdapter::GetInstance()->GetCardId());	
	//Read File Name
	BMOCK_EXPECT_RETURN((long)9, PerData_->ReadFileName());
	//Open a real file
	BMOCK_EXPECT_RETURN((int)SSFAPI_OUT_OF_RESOURCES,ssfAdapt->Open(10, SSF_CREATE_ALWAYS, &fHdl));
	//Delete oldest file
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Delete(1));
	BMOCK_REPLAY;
	Ssf_->Open();
	BMOCK_VERIFY;
}

//BMOCK_TEST(SsfMngrFixture,TestOpenFillFileToMax) {
//	int fHdl;
//	//prepareOpenFile()
//	
//	//Get Card
//	BMOCK_EXPECT_RETURN((long)1234,VerifierAdapter::GetInstance()->GetCardId());	
//	//Read File Name
//	BMOCK_EXPECT_RETURN((long)5, PerData_->ReadFileName());
//	//Open a real file
//	BMOCK_EXPECT_RETURN(0,ssfAdapt->Open(5, SSF_OPEN_ALWAYS, &fHdl));
//	//Continue writting
//	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->Seek(fHdl, 0, SSF_SEEK_END));
//	//Save file to persistency
//	BMOCK_EXPECT(PerData_->SaveFileName(5));
//	//Check if file is not empty (and need to continue written)
//	BMOCK_EXPECT_RETURN(21,ssfAdapt->FileSize(fHdl));
//	//Check if header was written
//	BMOCK_EXPECT_RETURN(21,ssfAdapt->FileSize(fHdl));
//	BMOCK_REPLAY;
//	cfg_->SetFillFileToMaxSize(1);
//	Ssf_->SetInitTimeStamp(1180000000);
//	Ssf_->Open();
//	cfg_->SetFillFileToMaxSize(0);
//	BMOCK_VERIFY;
//}


BMOCK_TEST(SsfMngrFixture,TestOpenOncePerConnWin) {
	int fHdl;
	//prepareOpenFile()
	
	//Get Card
	BMOCK_EXPECT_RETURN((long)1234,VerifierAdapter::GetInstance()->GetCardId());	
	//Read File Name
	BMOCK_EXPECT_RETURN((long)5, PerData_->ReadFileName());
	//Open a real file
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Open(6, SSF_CREATE_ALWAYS, &fHdl));
	//Set mode
	BMOCK_EXPECT_RETURN(0,ssfAdapt->SetForwardMode(fHdl,SSF_DO_NOT_FORWARD, SSF_FLAGS_UNCHANGED));
	//Save file to persistency
	BMOCK_EXPECT(PerData_->SaveFileName(6));
	BMOCK_EXPECT_RETURN(21,ssfAdapt->FileSize(fHdl));
	BMOCK_REPLAY;
	cfg_->SetOnceCallback(1);
	Ssf_->SetInitTimeStamp(1180000000);
	Ssf_->Open();
	cfg_->SetOnceCallback(0);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestUpdateConnectionWinFailed) {
	int            propertyLen = 12;
	BMOCK_EXPECT_RETURN(1,ssfAdapt->FileProperty(0,SSF_FILE_NEXT_FORWARD_WINDOW_PROPERTY,&propertyLen,bmock::out_raw_mem((unsigned char *)NULL,0)));
 	BMOCK_REPLAY;
	Ssf_->UpdateForwardTime();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestUpdateConnectionWin) {
	int            propertyLen = 12;
	BMOCK_EXPECT_RETURN(0,ssfAdapt->FileProperty(0,SSF_FILE_NEXT_FORWARD_WINDOW_PROPERTY,&propertyLen, bmock::out_raw_mem((unsigned char *)NULL,0)));
	BMOCK_REPLAY;
	Ssf_->UpdateForwardTime();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestCallbackTimerArrivedPanelZero) {
	cfg_->SetPanelId(0);
	BMOCK_REPLAY;
	Ssf_->CallbackTimerArrived(NULL);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestCallbackTimerArrivedFileNotOpen) {
	cfg_->SetPanelId(1);
	//Open
	BMOCK_EXPECT_RETURN((long)0,VerifierAdapter::GetInstance()->GetCardId());	
	//Close-->Open
	BMOCK_EXPECT_RETURN((long)0,VerifierAdapter::GetInstance()->GetCardId());	
	BMOCK_REPLAY;
	Ssf_->CallbackTimerArrived(NULL);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestCallbackTimerArrivedFileHandlelegal) {
	// Don't Open, fileHandle != 0
	//Close-->Open
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Close(2,SSF_CLOSE));
	BMOCK_EXPECT_RETURN((long)0,VerifierAdapter::GetInstance()->GetCardId());	
	BMOCK_REPLAY;
	Ssf_->SetFileHandle(2);
	Ssf_->CallbackTimerArrived(NULL);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestImmediateCallback) {
	//Close-->Open
	cfg_->SetPanelId(0); 
	//Not Forward
//	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->RequestImmediateForward(9, 0));
	BMOCK_REPLAY;
// Hmm...	Ssf_->ImmediateCallback();
	BMOCK_VERIFY;
}

/*BMOCK_TEST(SsfMngrFixture,TestForwardFailed) {

	//////////////////////////////////////////////////////////////////////////
	// TODO: Infinite loop bug!!!!!                                         //
	//////////////////////////////////////////////////////////////////////////
	int i;
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->RequestImmediateForward(9, 0));
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->RequestImmediateForward(8, 0));
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->RequestImmediateForward(7, 0));
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->RequestImmediateForward(6, 0));
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->RequestImmediateForward(5, 0));
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->RequestImmediateForward(4, 0));
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->RequestImmediateForward(3, 0));
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->RequestImmediateForward(2, 0));
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->RequestImmediateForward(1, 0));
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->RequestImmediateForward(10, 0));
	BMOCK_REPLAY;
	Ssf_->Forward();
	BMOCK_VERIFY;
}*/

BMOCK_TEST(SsfMngrFixture,TestSetDoForward) {
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->RequestImmediateForward(5, 0));
	BMOCK_REPLAY;
	Ssf_->Forward();
	BMOCK_VERIFY;
}


BMOCK_TEST(SsfMngrFixture,TestWriteSize) {
	unsigned char buf[2];
	int size =100;
	BMOCK_EXPECT_RETURN(size,ssfAdapt->FileSize(0));
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->Seek(0, HEADER_SIZE_OFFSET, SSF_SEEK_SET));
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->Write(0, (char*)Char((short)size, buf), 2));
	/*(char*)Char((short)size, buf)*/
	BMOCK_REPLAY;
	Ssf_->WriteSize();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestFreeMemory2files) {
	int fHdl;
	//prepareOpenFile()
	//Get Card
	cfg_->SetPanelId(1); 
	BMOCK_EXPECT_RETURN((long)1234,VerifierAdapter::GetInstance()->GetCardId());	
	//Read File Name
	BMOCK_EXPECT_RETURN((long)9, PerData_->ReadFileName());
	//Open a real file
	BMOCK_EXPECT_RETURN((int)SSFAPI_OUT_OF_RESOURCES,ssfAdapt->Open(10, SSF_CREATE_ALWAYS, &fHdl));
	//Delete oldest file --> FAILED all
	BMOCK_EXPECT_RETURN(1,ssfAdapt->Delete(1));
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Delete(2));
	BMOCK_REPLAY;
	Ssf_->Open();
	BMOCK_VERIFY;
}


BMOCK_TEST(SsfMngrFixture,TestFreeMemory) {
	int i,fHdl;
	//prepareOpenFile()
	//Get Card
	BMOCK_EXPECT_RETURN((long)1234,VerifierAdapter::GetInstance()->GetCardId());	
	//Read File Name
	BMOCK_EXPECT_RETURN((long)9, PerData_->ReadFileName());
	//Open a real file
	BMOCK_EXPECT_RETURN((int)SSFAPI_OUT_OF_RESOURCES,ssfAdapt->Open(10, SSF_CREATE_ALWAYS, &fHdl));
	//Delete oldest file --> FAILED all
	for (i=0; i<10; i++) {
		BMOCK_EXPECT_RETURN(1,ssfAdapt->Delete(i+1));
	}
	BMOCK_REPLAY;
	Ssf_->Open();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestWrite) {
	char buf[15] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14};
	int len = 15;
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->Write(1, buf, len));
	BMOCK_REPLAY;
	Ssf_->SetFileHandle(1);
	Ssf_->Write(15,buf,false);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestWritePanelZero) {
	char buf[15] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14};
	BMOCK_REPLAY;
	cfg_->SetPanelId(0); 
	Ssf_->Write(15,buf,false);
	BMOCK_VERIFY;
}


BMOCK_TEST(SsfMngrFixture,TestWriteFailedOnce) {
	char buf[15] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14};
	int len = 15;
	cfg_->SetPanelId(1); 
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->Write(1, buf, len));
	//Free Memory
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Delete(1));
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->Write(1, buf, len));
	BMOCK_REPLAY;
	Ssf_->SetFileHandle(1);
	Ssf_->Write(15,buf,false);
	BMOCK_VERIFY;
}


BMOCK_TEST(SsfMngrFixture,TestWriteFailedTenTimes) {
	char buf[15] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14};
	int len = 15;
	int i;
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->Write(1, buf, len));
	//Free Memory
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Delete(1));
	BMOCK_EXPECT_RETURN((int)1,ssfAdapt->Write(1, buf, len));
	cfg_->SetPanelId(1); 
	for (i=1; i<MAXFILENAME-1; i++) {
		BMOCK_EXPECT_RETURN(1,ssfAdapt->Delete(i));
	}
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Delete(i));
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->Write(1, buf, len));

	BMOCK_REPLAY;
	Ssf_->SetFileHandle(1);
	Ssf_->Write(15,buf,false);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestWriteFailedMediaBusy) {
	char buf[15] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14};
	int len = 15;
	// If Media Busy return
	BMOCK_EXPECT_RETURN((int)SSFAPI_MEDIA_BUSY,ssfAdapt->Write(1, buf, len));
	BMOCK_REPLAY;
	Ssf_->SetFileHandle(1);
	Ssf_->Write(15,buf,false);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestWriteLengthZero) {
	BMOCK_REPLAY;
	Ssf_->SetFileHandle(1);
	Ssf_->Write(0,NULL,false);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestWritecheckFileState) {
	char buf[15] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14};
	int len = 15;
	cfg_->SetPanelId(2); 
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->Write(2, buf, len));
	//CheckFileState
	BMOCK_EXPECT_RETURN(1000,ssfAdapt->FreeSpace(2));
	BMOCK_EXPECT_RETURN(5000,ssfAdapt->FileSize(2));
	//Close-->Open
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Close(2,SSF_CLOSE));
	BMOCK_EXPECT_RETURN((long)0,VerifierAdapter::GetInstance()->GetCardId());	
	BMOCK_REPLAY;
	Ssf_->SetFileHandle(2);
	Ssf_->Write(15,buf,true);
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestWritecheckFileStateThreshold) {
	char buf[15] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14};
	int len = 15;
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->Write(2, buf, len));
	//CheckFileState
	//Threshold (Forward)
	BMOCK_EXPECT_RETURN(10,ssfAdapt->FreeSpace(2));
	BMOCK_EXPECT_RETURN((int)0,ssfAdapt->RequestImmediateForward(9, 0));
	//File too big (Close)
	BMOCK_EXPECT_RETURN(10000,ssfAdapt->FileSize(2));
	//close
	BMOCK_EXPECT_RETURN(0,ssfAdapt->Close(2,SSF_CLOSE));
	//Open
	cfg_->SetPanelId(1); 
	BMOCK_EXPECT_RETURN((long)0,VerifierAdapter::GetInstance()->GetCardId());	
	BMOCK_REPLAY;
	Ssf_->SetFileHandle(2);
	Ssf_->Write(15,buf,true);
	BMOCK_VERIFY;
}
/*
BMOCK_TEST(SsfMngrFixture,TestSystemInit) {
	cfg_->SetPanelId(0); 
	BMOCK_REPLAY;
	Ssf_->Init();
	BMOCK_VERIFY;
}
*/
BMOCK_TEST(SsfMngrFixture,testGetConnectionWin) {
	Ssf_->GetConnectionWin();
}

BMOCK_TEST(SsfMngrFixture,testIsFileOpenFileHandleNotZero) {	
	Ssf_->SetFileHandle(6);
	Ssf_->IsFileOpen();
}

BMOCK_TEST(SsfMngrFixture,testIsFileOpen) {
	BMOCK_REPLAY;
	Ssf_->IsFileOpen();
	BMOCK_VERIFY;
}

BMOCK_TEST(SsfMngrFixture,TestVerifierAdapter) {
	VerifierAdapter::GetInstance()->SetCardId(12);
}
#endif /* 0 */
/* } */
