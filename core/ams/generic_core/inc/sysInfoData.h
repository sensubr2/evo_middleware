#ifndef SYSINFO_DATA_H
#define SYSINFO_DATA_H

#include <framework/inc/amsData.h>
#include <string.h>

class SysInfoData  : public AmsData{
public:
	SysInfoData() : AmsData(128), deleteReason_(0){}
	unsigned char GetDeleteReason() {return deleteReason_;}
	void SetDeleteReason(unsigned char reason) {deleteReason_   = reason;}
	char* GetCompData() {return compData_;}
	void  SetCompData(const char *data, char data_size)  {memcpy(compData_, data, data_size);}
	
	unsigned char GetCompId()    {return compId_;}
	void  SetCompId(unsigned char comp_id) {compId_ = comp_id;}
	unsigned char GetDataType()  {return dataType_;}
	void  SetDataType(unsigned char data_type) {dataType_ = data_type;}

	unsigned char GetDataSize()  {return dataSize_;}
	void  SetDataSize(unsigned char data_size) {dataSize_ = data_size;}

	void Reset(){deleteReason_ = 0;}

private:
	unsigned char  deleteReason_;
	char           compData_[255];
	unsigned char  compId_;
	unsigned char  dataType_;
	unsigned char  dataSize_;
};

#endif

