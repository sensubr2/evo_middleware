#include "stdafx.h"

using namespace xArchiver;

BMOCK_FUNCTION(bool, XTVFSAdapter::changeDirectory, 1 , (IN(char*, dir)));
BMOCK_FUNCTION(bool, XTVFSAdapter::getContentFilename, 1, (OUT(char**, contentFilename)));
BMOCK_FUNCTION(bool, XTVFSAdapter::getNextMetadataFilename, 1, (OUT(char**, metadataFilename)));
BMOCK_FUNCTION(bool, XTVFSAdapter::openFile, 2, (IN(char*, filename), OUT(tFileHandle*, handle)));
BMOCK_FUNCTION(bool, XTVFSAdapter::openCreateFile, 2, (IN(char*, filename), OUT(tFileHandle*, handle)));
BMOCK_FUNCTION(bool, XTVFSAdapter::closeFile, 1, (IN(tFileHandle, handle)));
BMOCK_FUNCTION(bool, XTVFSAdapter::isContentFile, 1, (IN(const char*, filename)));
