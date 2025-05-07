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
	unsigned long GetNetworkId()     {return networkId_;}
	unsigned long  GetTransponderId() {return transponderId_;}
	unsigned long  GetServiceId()     {return serviceId_;}

	void SetTunerId      (unsigned long tId)   {tunerId_ = tId;} 
	void SetNetworkId    (unsigned long nId)   {networkId_ = nId;}
	void SetTransponderId(unsigned long tsId)  {transponderId_   = tsId;}
	void SetServiceId    (unsigned long coId)  {serviceId_ = coId;}
	

private:
	unsigned long  tunerId_;
	unsigned long networkId_;
	unsigned long  transponderId_;
	unsigned long  serviceId_;

};


#endif
