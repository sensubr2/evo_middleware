#ifndef SIGNAL_DATA_H
#define SIGNAL_DATA_H

#include <framework/inc/amsData.h>
#include <amsportinglayer/inc/System.h>

class SignalData  : public AmsData{
public:
	SignalData() : AmsData(128)
				,networkId_(0)
				,transportStreamId_(0)
				,serviceId_(0)
				,componenTag_(0)
				,IP_SrcAddressType_(0)
				,IP_DestAddressType_(0){}
			
	unsigned short GetNetworkId()          {return networkId_;}
	unsigned short GetTransportStreamId()  {return transportStreamId_;}
	unsigned short GetServiceId()          {return serviceId_;}
	unsigned char  GetComponentTag()     {return componenTag_;}
	unsigned char  GetSrcAddressType()     {return IP_SrcAddressType_;}
	unsigned char* GetSrcAddress()         {return IP_SrcAddress_;}
	unsigned char  GetDestAddressType()    {return IP_DestAddressType_;}
	unsigned char* GetDestAddress()        {return IP_DestAddress_;}

	void  SetNetworkId(unsigned short network)             {networkId_ = network;}
	void  SetTransportStreamId(unsigned short transportId)  {transportStreamId_ = transportId;}
	void  SetServiceId(unsigned short service)              {serviceId_ = service;}
	void  SetComponentTag(char ComponentTag)     {componenTag_ = ComponentTag;}
	void  SetSrcAddressType(char type)     {IP_SrcAddressType_ = type;}
	void  SetSrcAddress(char* address)     {AMS_Memcpy(IP_SrcAddress_,(void*)address,6);}
	void  SetDestAddressType(char type)    {IP_DestAddressType_ = type;}
	void  SetDestAddress(char* address)    {AMS_Memcpy(IP_DestAddress_,(void*)address,6);}

private:
	unsigned short        networkId_;
	unsigned short		  transportStreamId_;
	unsigned short         serviceId_;
	unsigned char         componenTag_;
	unsigned char         IP_SrcAddressType_;
	unsigned char         IP_SrcAddress_[6];
	unsigned char         IP_DestAddressType_;
	unsigned char         IP_DestAddress_[6];
};


#endif


