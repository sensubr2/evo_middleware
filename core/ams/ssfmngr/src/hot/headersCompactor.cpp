#include <ssfmngr/inc/headersCompactor.h>
#include <amsportinglayer/inc/Timer.h>
#include <framework/inc/outBuffer.h>
#include <config/inc/config.h>
#include <ssfmngr/inc/VerifierAdapter.h>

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

	switch(recType_){
	case EV_EOF:
		b << (unsigned char)EV_EOF << timeStamp_;
		break;
	case HEADER:
		b << (unsigned char)HEADER  
			<< (unsigned char)LOG_FORMAT_VERSION 
			<< (unsigned char)HEADER_FLAG
			<< VerifierAdapter::GetInstance()->GetCardId();
		b<< (unsigned char)CLIENT
			<< timeStamp_ 
			<< Config::GetInstance()->GetPanelId() ;
		b<< Config::GetInstance()->GetEventClass();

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
				b << (unsigned char)EV_POWER_UP << (unsigned short)0;
			}

			sysState =  1;
		}

		break;
	default:
		break;
	}


	if (b.GetBufLength())
		WriteToMngr(b.GetBufLength(), false);
}

/****************************************************
*
****************************************************/
void HeaderCompactor::Store(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("HeaderCompactor::Store");

	OutBufferBe b(record_);

    recType_ = NO_CHANGE;

	unsigned char ev = (unsigned char)(des[0] & 0xff);
	switch(ev){
		case OPEN_FILE:
			SetRecordType(HEADER);
			timeStamp_ = AmsTimer::GetCurrTime();
			WriteData(b);
			break;
		case CLOSE_FILE:
			SetRecordType(EV_EOF);
			timeStamp_ = AmsTimer::GetCurrTime();
			WriteData(b);
			break;
		default:
			break;
	}
}

