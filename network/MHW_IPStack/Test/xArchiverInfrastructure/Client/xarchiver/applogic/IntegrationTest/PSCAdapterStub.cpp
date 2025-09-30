#include "stdafx.h"

using namespace xArchiver;

bool PscAdapter::notifyReady() {
	return true;
}

bool PscAdapter::setArchiveStatus(tXCatalogHandle hCat, 
								  tXProgramHandle hProg, 
								  unsigned short status,
								  unsigned short msgCode) {
	return true;
}

bool PscAdapter::getArchiveStatus(tXCatalogHandle hCat, 
								  tXProgramHandle hProg, 
								  unsigned short* status) {
	return true;
}

bool PscAdapter::setProgress(tXCatalogHandle hCat, 
							 tXProgramHandle hProg,
							 unsigned short percent) {
	return true;
}


bool PscAdapter::getFileSize(tXCatalogHandle hCat, 
							 tXProgramHandle hProg, 
							 unsigned long* fsize) {
	return true;
}