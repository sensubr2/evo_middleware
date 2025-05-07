#ifndef SIGNAL_DATA_H
#define SIGNAL_DATA_H

#include <framework/inc/amsData.h>

class SignalData  : public AmsData{
public:
	SignalData() : AmsData(128), 
		tunerId_(0),
		channelObjectId_(0),
		transponderId_(0)
	    {}
	unsigned long GetTunerId()       {return tunerId_;}
	unsigned long GetChannelObgect() {return channelObjectId_;}
	unsigned char GetTransponderId() {return transponderId_;}
	void SetTunerId      (unsigned long tId)	 {tunerId_ = tId;}    
	void SetChannelObject(unsigned long coId) {channelObjectId_ = coId;}
	void SetTransponderId(unsigned char tsId) {transponderId_   = tsId;}

private:
	unsigned long  tunerId_;
	unsigned long  channelObjectId_;
	unsigned char  transponderId_;
};





#endif
