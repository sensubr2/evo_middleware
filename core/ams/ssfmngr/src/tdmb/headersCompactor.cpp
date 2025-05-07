#include <SsfMngr\headersCompactor.h>
#include <AmsPortingLayer\Timer.h>
#include <Framework\outBuffer.h>
#include <Config\config.h>
#include <SsfMngr\VerifierAdapter.h>


/****************************************************
*
****************************************************/
void HeaderCompactor::Send(const char *des)
{
	Store(des);
}

/****************************************************
*
****************************************************/
void HeaderCompactor::WriteData(OutBufferBe &b)
{
	switch(recType_){
		case EV_EOF:
			b << (unsigned char)EV_EOF << timeStamp_;
			break;
		case DATE_TIME:
			b << (unsigned char)DATE_TIME 
			  << timeStamp_
			  << (unsigned char)EV_STANDBY_OUT 
			  << (unsigned short)0;
			sysState = 1; //Starting AMS
			lastDateTimeRec_ = timeStamp_;
			break;
	case HEADER:
		b << (unsigned char)HEADER  
			<< (unsigned char)LOG_FORMAT_VERSION  
			<< (unsigned char)HEADER_FLAG
			<< VerifierAdapter::GetInstance()->GetCardId()
			<< (unsigned char)CLIENT
			<< timeStamp_ 
			<< Config::GetInstance()->GetPanelId() 
			<< Config::GetInstance()->GetEventClass()
		  << (unsigned char)DATE_TIME             
		  << timeStamp_;
		  lastDateTimeRec_ = timeStamp_;

			//TDMB: When starting AMS, the first open file should also write a standby out event
			if (0 == sysState) 
			{
					b << (unsigned char)EV_STANDBY_OUT << (unsigned short)0;
				sysState = 1;
			}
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
	OutBufferBe b(record_);

	unsigned char ev = (unsigned char)(des[0] & 0xff);
	switch(ev){
		case CLOSE_FILE:
			recType_ = EV_EOF;
          	timeStamp_ = AmsTimer::GetCurrTime();
			WriteData(b);
			break;
		case OPEN_FILE:
			timeStamp_ = AmsTimer::GetCurrTime();
			recType_   = HEADER;
			WriteData(b);
			break;
		case OPEN_FILE_WITHOUT_HEADER:
			timeStamp_ = AmsTimer::GetCurrTime();
			recType_   = DATE_TIME;
			WriteData(b);
			break;
		default:
			break;
	}
}

