#include <ssfmngr/inc/headersCompactor.h>
#include <amsportinglayer/inc/Timer.h>
#include <framework/inc/outBuffer.h>
#include <config/inc/config.h>
#include <ssfmngr/inc/VerifierAdapter.h>
#include "StbHistoryData.h"

AMS_DEBUG_DEFINE_FILE_INFO("headersCompactor.cpp");
/****************************************************
*
****************************************************/
void HeaderCompactor::Send(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("HeaderCompactor::Send");

	Store(des);
}

/****************************************************
*
****************************************************/
void HeaderCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("HeaderCompactor::WriteData");
	unsigned char EndOfFile = 0;

	switch(recType_){
	case EV_EOF:
		b << EndOfFile << timeStamp_;
		break;
	case HEADER:
		b << (unsigned char)HEADER  
		<< (unsigned char)LOG_FORMAT_VERSION 
		<< (unsigned char)HEADER_FLAG
		<< VerifierAdapter::GetInstance()->GetCardId()
		<< (unsigned char)CLIENT
		<< timeStamp_ 
		<< Config::GetInstance()->GetPanelId() 
		<< Config::GetInstance()->GetEventClass();

		if (sysState == 0)
			lastDateTimeRec_ = SsfMngr::GetInstance()->GetInitTimeStamp();
		else
			lastDateTimeRec_ =  timeStamp_;

		b << (unsigned char)DATE_TIME             
		  << lastDateTimeRec_;

		
		if (sysState == 0) 
		{
			if (historyData_.GetDataClass() & Config::GetInstance()->GetEventClass())
			{
				/* When reboot reason is 'AMS_REBOOT_AUTOMATIC' then the power up
				event should not be logged to server as per project requirements */
				if (SsfMngr::GetInstance()->GetPreviousRebootReason() != 1)
				{
					b << (unsigned char)EV_POWER_UP << (unsigned short)0;
				}
			}

			sysState =  1;
		}

		break; 
	case EV_POWER_UP:

		lastDateTimeRec_ = SsfMngr::GetInstance()->GetInitTimeStamp();

		b << (unsigned char)DATE_TIME << lastDateTimeRec_;
		
		if (historyData_.GetDataClass() & Config::GetInstance()->GetEventClass())
		{
			b << (unsigned char)EV_POWER_UP << (unsigned short)0;
		}

		sysState =  1;
		break;

	default:
		break;
	}

	if (b.GetBufLength())
		WriteToMngr(b.GetBufLength(),false);
}

/****************************************************
*
****************************************************/
void HeaderCompactor::Store(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("HeaderCompactor::Store");

	OutBufferBe b(record_);
  
	unsigned char ev = (unsigned char)(des[0] & 0xff);
	switch(ev){
		case CLOSE_FILE:
			recType_ = EV_EOF;
          	timeStamp_ = AmsTimer::GetCurrTime();
			WriteData(b);
			break;
		case OPEN_FILE:
			recType_   = HEADER;
			timeStamp_ = AmsTimer::GetCurrTime();
			WriteData(b);
			break;
		case OPEN_EXISTING_FILE:
			recType_   = EV_POWER_UP;
			timeStamp_ = AmsTimer::GetCurrTime();
			WriteData(b);
	        break;
		default:
			break;
	}
}

