#ifndef AMS_DATA_H
#define AMS_DATA_H


class AmsData{
public:
	AmsData(int c) : dataClass_(c){}
	unsigned short  GetDataClass()       {return dataClass_;}
		
private:
	unsigned short         dataClass_;
};

#endif
