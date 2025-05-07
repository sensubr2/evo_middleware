#ifndef LIVE_DATA_H
#define LIVE_DATA_H

#include <framework/inc/amsData.h>
#include <amsportinglayer/inc/System.h>

class LiveData  : public AmsData{
public:
	LiveData() : AmsData(1){
		_SCIdS='0';
		AMS_Memset(_sid, '0' ,4);
	}

	unsigned char  GetSCIds()    {return _SCIdS;}
	unsigned char* GetSid()        {return _sid;}

	void  SetSCIds(unsigned char SCids)              {_SCIdS= SCids;}
	void  SetSid(unsigned char * sid)	{ AMS_Memcpy(_sid, sid,4);}
	void  SetSid(char c)	{AMS_Memset(_sid, c ,4);}

private:
	unsigned char _sid[4];				/*!< Service Identifier */
	unsigned char _SCIdS;				/*!< Service Component Identifier within Service */
};


#endif


