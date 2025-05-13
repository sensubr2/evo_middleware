#ifndef DISK_MANAGMENT_H
#define DISK_MANAGMENT_H

#include <framework/inc/compactor.h>
#include <diskMngData.h>

class DiskMngCompactor :public Compactor{
public:
	DiskMngCompactor(EventProcessor *e):
				Compactor(e), networkPartitionID_((unsigned char)XQUOTA_ID_NETWORK){}
	DiskMngCompactor(EventProcessor *e, unsigned char networkPartitionID):
				Compactor(e), networkPartitionID_(networkPartitionID){}
	virtual void Store(const char *descriptor);
	virtual void WriteData(OutBufferBe &b);
private:
	DiskMngData  diskData_;
	unsigned char networkPartitionID_;
	unsigned long forwardRecurrenceCheck_;
	unsigned long networkQuotaFreeSize_;
	unsigned long userQuotaFreeSize_;
	bool isHDDDataReadyToSend();
	static const unsigned char AMS_NETWORK_PARTITION_ID = 0;
	static const unsigned char AMS_USER_PARTITION_ID = 1;
	static const unsigned char AMS_XADS_PARTITION_ID = 2;
};


#endif

