#include "stdafx.h"

using namespace xArchiver;

namespace std {
	ostream& operator<<(ostream& s, TFTPProgressListener& l) {
		s << typeid(l).name();
		return s;
	}
}

BMOCK_CONSTRUCTOR(TFTPAdapter, 2, (IN(const char*, serverAddress), IN(int, serverPort)));

BMOCK_DESTRUCTOR(TFTPAdapter);

BMOCK_FUNCTION(bool, TFTPAdapter::sendfile, 2, (IN(const char*, filename), IN(const char*, targetdir)));

BMOCK_FUNCTION(bool, TFTPAdapter::recvfile, 2, (IN(const char*, filename), IN(const char*, sourcepath)));

BMOCK_VOID_FUNCTION(TFTPAdapter::getTargetFilename, 3, 
					(IN(const char*, filename), 
					 IN(const char*, targetdir), 
					 OUT(char*, targetFilename))
					 );

// TODO: temporary stub - change to mock
//void TFTPAdapter::setProgressListener(TFTPProgressListener* listener) {
//}

namespace std {
	ostream &operator<<(ostream &os,const TFTPProgressListener *l) {
		//if(NULL==l) return os;
		//try {
		//	os << typeid(l).name();
		//} catch (...) {
		//	int i = 0;//
		//}
		return os;
	}
}

BMOCK_VOID_FUNCTION(TFTPAdapter::setProgressListener, 1,
					(IN_PTR(TFTPProgressListener*, listener)));

