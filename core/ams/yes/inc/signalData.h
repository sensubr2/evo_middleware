#ifndef SIGNAL_DATA_H
#define SIGNAL_DATA_H

#include <framework/inc/amsData.h>

class SignalData  : public AmsData{
public:
	SignalData() : AmsData(128), 
		tunerId_(0),
		networkId_(0),
		transponderId_(0),
		serviceId_(0)
		{}
	unsigned long  GetTunerId()       {return tunerId_;}
	unsigned short GetNetworkId()     {return networkId_;}
	unsigned char  GetTransponderId() {return transponderId_;}
	unsigned long  GetServiceId()     {return serviceId_;}

	void SetTunerId      (unsigned long tId)   {tunerId_ = tId;} 
	void SetNetworkId    (unsigned short nId)  {networkId_ = nId;}
	void SetTransponderId(unsigned char tsId)  {transponderId_   = tsId;}
	void SetServiceId    (unsigned long coId)  {serviceId_ = coId;}
	

private:
	unsigned long  tunerId_;
	unsigned short networkId_;
	unsigned char  transponderId_;
	unsigned long  serviceId_;

};


#endif
