#include "stdafx.h"

using namespace xArchiver;

namespace std {

	istream &operator >>(istream &is,UploadDetails &details) {
		is >> ws >> details.clientId 
		   >> ws >> details.nominalTime
		   >> ws >> details.serviceKey
		   >> ws >> details.startGuardTime
		   >> ws >> details.endGuardTime
		   >> ws >> details.title;
		return is;
	}
	ostream &operator <<(ostream &os,const UploadDetails &details) {
		os <<        details.clientId 
		   << ' ' << details.nominalTime
		   << ' ' << details.serviceKey
		   << ' ' << details.startGuardTime
		   << ' ' << details.endGuardTime
		   << ' ' << details.title;
		return os;
	}
}

BMOCK_METHOD(bool,PscAdapter,notifyReady,0,());

BMOCK_FUNCTION(bool, PscAdapter::setArchiveStatus, 4,
			   (IN_PTR(tXCatalogHandle, hCat), 
			    IN(tXProgramHandle, hProg),
				IN(unsigned short, status),
				IN(unsigned short, msgCode)));

BMOCK_FUNCTION(bool, PscAdapter::setProgress, 3,
			   (IN_PTR(tXCatalogHandle, hCat), 
			   IN(tXProgramHandle, hProg),
			   IN(unsigned short, percent)));


BMOCK_FUNCTION(bool, PscAdapter::getArchiveStatus, 3,
			   (IN_PTR(tXCatalogHandle, hCat), 
 			   IN(tXProgramHandle, hProg),
			   OUT(unsigned short*, status)));

BMOCK_FUNCTION(bool, PscAdapter::getFileSize, 3,
			   (IN_PTR(tXCatalogHandle, hCat), 
			   IN(tXProgramHandle, hProg),
			   OUT(unsigned long*, fsize)));

BMOCK_FUNCTION(bool, PscAdapter::getUploadDetails, 3 , 
			   (IN_PTR(tXCatalogHandle, hCat), 
			   IN(tXProgramHandle, hProg),
			   OUT(UploadDetails&, details)));

BMOCK_FUNCTION(bool, PscAdapter::getDirectory, 3,
			   (IN_PTR(tXCatalogHandle, hCat), 
			   IN(tXProgramHandle, hProg),
			   OUT(unsigned char*, dir)));

BMOCK_FUNCTION(bool, PscAdapter::setOpCode, 3,
			   (IN_PTR(tXCatalogHandle, hCat),
			   IN(tXProgramHandle, hProg),
			   IN(unsigned short, opCode)));

BMOCK_FUNCTION(bool, PscAdapter::getOpCode, 3,
			   (IN_PTR(tXCatalogHandle, hCat),
			   IN(tXProgramHandle, hProg),
			   OUT(unsigned short*, opCode)));
