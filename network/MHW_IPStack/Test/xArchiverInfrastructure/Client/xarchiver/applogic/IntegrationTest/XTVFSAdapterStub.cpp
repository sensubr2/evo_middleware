#include "stdafx.h"

using namespace xArchiver;

static char CONTENT_FILE_NAME[] = "stub.str";
static char METADATA_FILE_NAME[] = "stub.xmi";


bool XTVFSAdapter::changeDirectory(char* dir) {
	return true;
}

bool XTVFSAdapter::getContentFilename(char** contentFilename) {
	*contentFilename = CONTENT_FILE_NAME;
	return true;
}

bool XTVFSAdapter::getNextMetadataFilename(char** metadataFilename) {
	static bool isLast = false;
	if (!isLast) *metadataFilename = METADATA_FILE_NAME;
	isLast = !isLast;
	return isLast;
}

bool XTVFSAdapter::isContentFile(const char* filename) {
	return true;
}

