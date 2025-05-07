#include "barbMngr.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("barbData.cpp");
/***********************************************************
*
***********************************************************/
void BarbLiveData::operator= (BarbLiveData & other)
{
	this->networkId_     = other.networkId_;
	this->transponderId_ = other.transponderId_;
	this->serviceId_     = other.serviceId_;
}

/***********************************************************
*
***********************************************************/
bool BarbLiveData::operator == (BarbLiveData & other)
{  
	if ((this->networkId_     == other.networkId_)     &&
	   (this->transponderId_ == other.transponderId_) &&
	   (this->serviceId_     == other.serviceId_))
	{
		return true;
	}
	return false;
}

/***********************************************************
*
***********************************************************/
void BarbLiveData::Write(OutBufferLe &b)
{
	static const unsigned char LENGTH            = 0x08;
	static const unsigned char MESSAGE_TYPE      = 0x00;
	static const unsigned char PLAYING_FROM_DISK = 0x00;
	static const unsigned char SYNTAX_VERSION    = 0x80;
	static const unsigned char LENGTH_HDR        = (SYNTAX_VERSION | LENGTH);
	static const unsigned char TYPE_HDR          = (MESSAGE_TYPE | PLAYING_FROM_DISK);

	 b  << LENGTH_HDR 
		<< TYPE_HDR
		<< GetNetwork()
		<< GetTransponder()
		<< GetService();
}

/***********************************************************
*
***********************************************************/
void BarbPlayData::operator = (BarbPlayData & other)
{
	this->serviceKey_     = other.serviceKey_;
	this->recordedTime_   = other.recordedTime_;
	this->speed_          = other.speed_;
}

/***********************************************************
*
***********************************************************/
bool BarbPlayData::operator == (BarbPlayData & other)
{  
	if ((this->serviceKey_   == other.serviceKey_)   &&
		(this->recordedTime_ == other.recordedTime_) &&
		(this->speed_        == other.speed_))
	{
		return true;
	}
	return false;
}

/***********************************************************
*
***********************************************************/
void BarbPlayData::Write(OutBufferLe &b)
{
	static const unsigned char LENGTH            = 0x09 ;
	static const unsigned char MESSAGE_TYPE      = 0x02;
	static const unsigned char PLAYING_FROM_DISK = 0x01;
	static const unsigned char SYNTAX_VERSION    = 0x80;
	static const unsigned char LENGTH_HDR        = (SYNTAX_VERSION | LENGTH);
	static const unsigned char TYPE_HDR          = (MESSAGE_TYPE | PLAYING_FROM_DISK);

	
	b   << LENGTH_HDR 
		<< TYPE_HDR
		<< GetServiceKey()   
		<< GetSpeed()
		<< GetRecordedTime();
}

/***********************************************************
*
***********************************************************/
char BarbPlayData::getSpeedChar(long speed)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("BarbPlayData::getSpeedChar");

	if (speed > 0 && speed < 900) /* slow motion */
		return 1;

	if (speed == 1500) 
		speed = 2000;
	if (speed == -1500)
		speed = -2000;

	AMS_DEBUG_TRACE(("speed = %d\n", (char)speed ));

	return (char)(speed/500);
}
