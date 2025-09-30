#include "stdafx.h"


using namespace xArchiver;

BMOCK_CONSTRUCTOR(TransferMonitor, 4,
				  (IN(unsigned long, totalSize),
				  IN(int, step),
				  IN(unsigned long, hCatalog),
				  IN(unsigned short, hProgram)));

BMOCK_CONSTRUCTOR(TransferMonitor, 3,
				  (IN(int, step),
				  IN(unsigned long, hCatalog),
				  IN(unsigned short, hProgram)));

BMOCK_VOID_FUNCTION(TransferMonitor::notify, 1, 
					(IN(unsigned long, byteCount)));


BMOCK_VOID_FUNCTION(TransferMonitor::notifyApp, 0,());
