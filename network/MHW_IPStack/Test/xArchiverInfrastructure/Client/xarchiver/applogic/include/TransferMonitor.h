#pragma once

#include <TFTPAdapter.h>

namespace xArchiver {

class TransferMonitor: public TFTPProgressListener {
public:
	TransferMonitor(unsigned long totalSize, int step, 
		unsigned long hCatalog, unsigned short hProgram);
	TransferMonitor(int step, 
		unsigned long hCatalog, unsigned short hProgram);
	virtual void notify(unsigned long byteCount);
private:
	unsigned long totalSize_;
	int step_;
	int reported_;

	unsigned long hCatalog_;
	unsigned short hProgram_;

	void notifyApp();
};

}
