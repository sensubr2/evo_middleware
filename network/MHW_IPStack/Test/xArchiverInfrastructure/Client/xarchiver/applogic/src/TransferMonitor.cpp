#include "stdafx.h"


using namespace xArchiver;

TransferMonitor::TransferMonitor(unsigned long totalSize, 
								 int step,
								 unsigned long hCatalog, 
								 unsigned short hProgram) :
totalSize_(totalSize), step_(step), reported_(-100),
hCatalog_(hCatalog), hProgram_(hProgram) {
}

TransferMonitor::TransferMonitor(int step,unsigned long hCatalog,unsigned short hProgram)
	:step_(step)
	,reported_(-100)
	,hCatalog_(hCatalog)
	,hProgram_(hProgram) 
{
	PscAdapter::getFileSize((tXCatalogHandle)hCatalog, hProgram, &totalSize_);
}

void TransferMonitor::notify(unsigned long byteCount) {
	int percentage = (byteCount*100)/totalSize_;
	bool toNotify = false;
	for( ; percentage - reported_ >= step_; reported_ += step_ )
		toNotify = true;
	
	if (toNotify) notifyApp();
}


void TransferMonitor::notifyApp() {
	PscAdapter::setProgress((tXCatalogHandle)hCatalog_, hProgram_, reported_);
}
