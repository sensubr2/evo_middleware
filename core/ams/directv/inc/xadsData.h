#ifndef XADS_DATA_H
#define XADS_DATA_H

#include "System.h"

#define MAX_ADN_DATA_LEN 40

class XadsData : public AmsData{
public:
	XadsData() : AmsData( /* bit 12*/ 0x00000800 ),AdnDataLen_(0){}
	unsigned char* GetAdnData(){return AdnData_;}
    unsigned short GetAdnDataLen(){return AdnDataLen_;} 
	void SetAdnData(const unsigned char *data){AMS_Memcpy(AdnData_, (void*)data, MAX_ADN_DATA_LEN);}
	void SetAdnDataLen(unsigned short len){AdnDataLen_ = len;}
	void Reset(){AdnDataLen_ = 0; }

	
private:
	unsigned short AdnDataLen_;
	unsigned char AdnData_[MAX_ADN_DATA_LEN];
};

class DVRxadsData : public AmsData{
public:
	DVRxadsData() : AmsData( /* bit 15*/ 0x00004000 ), adsInstanceID_(0){}
	unsigned long  GetAdInstancesId()	  {return adsInstanceID_;}
	void SetAdInstanceId(unsigned long xadsID)  {adsInstanceID_ = xadsID;}
	void Reset(){adsInstanceID_ = 0;}


private:
	unsigned long adsInstanceID_;
};

#endif /* XADS_DATA_H */
