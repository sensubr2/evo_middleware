#ifndef XADS_DATA_H
#define XADS_DATA_H

/* hmm... #include "data.h" */

class XadsData : public AmsData{
public:
	XadsData() : AmsData( /* bit 12*/ 0x00000800 ), xadsID_(0), failureReason_(0), ADT_Version_(0), AttributeID_(){}
	unsigned char GetFailureReason()	{return failureReason_;}
	unsigned char GetADT_Version()		{return ADT_Version_;}
	unsigned short GetAttributeID()		{return AttributeID_;}
	unsigned long GetXadsId()			{return xadsID_;}
	unsigned long GetAdInstanceId()		{return adInstanceID_;}
	void SetXadsId(unsigned long xadsID)				{xadsID_ = xadsID;}
	void SetAdInstanceId(unsigned long adInstanceID)	{adInstanceID_ = adInstanceID;}
	void SetFailureReason(unsigned char failureReason)	{failureReason_ = failureReason;}
	void SetADT_Version( unsigned char ADT_Version)		{ADT_Version_ = ADT_Version;}
	void SetAttributeID( unsigned short AttributeID )	{AttributeID_ = AttributeID;}
	void Reset(){xadsID_ = 0; failureReason_ = 0; ADT_Version_ = 0; AttributeID_ = 0; adInstanceID_ = 0;}
	
private:
	unsigned long xadsID_;
	unsigned long adInstanceID_;
	unsigned char failureReason_;
	unsigned char ADT_Version_;
	unsigned short AttributeID_;

};

/* This class is not use on generic_core. It has been added to be generic with DTV. Maybe for future use */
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
