#ifndef _XTVFSENUMERATE_XTVFSENUMERATE_HPP_
#define _XTVFSENUMERATE_XTVFSENUMERATE_HPP_

#include "xtvfsapi.h"
#include "ImpExpAdapter.hpp"

typedef struct _xtvfsStatusObject xtvfsStatusObject;

namespace NDS_NS {
	class XTVFSEnumerate {
	public:
		static int XTVFSEnumerate_FileEnum(char *path, xtvfsStatusObject *pstat);
		static bool next(char** path, IMPEXP_AssetFileType* type);
		static bool enumerate(char* dir);

	private:
		static const int MAX_FILES_IN_DIRECTORY = 20;
		static const char CONTENT_EXTENSION1[];
		static const char CONTENT_EXTENSION2[];

		static char filenames_[MAX_FILES_IN_DIRECTORY][IP_DEFS_MAX_HTTP_URL_LEN];
		static unsigned int counter_;
		static unsigned int iterCounter_;
		static bool isErrorOccur_;

		static bool isContentFile(const char* filename); 
		static void clear();
	};
}
#endif /* _XTVFSENUMERATE_XTVFSENUMERATE_HPP_ */
