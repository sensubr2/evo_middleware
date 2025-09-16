#ifndef _INCLUDE_HTTPFSENUMERATE_HPP_
#define _INCLUDE_HTTPFSENUMERATE_HPP_

#include "ImpExpAdapter.hpp"

namespace NDS_NS {
	class HTTPFSEnumerate 
	{
	public:
		static bool next(char** path, IMPEXP_AssetFileType* type);
		static bool enumerate(char* dir);

	private:
		

		enum {MAX_FILES_IN_DIRECTORY = 8};
		static const char CONTENT_EXTENSION1[];
		static const char CONTENT_EXTENSION2[];

		static const char FILES[][IP_DEFS_MAX_HTTP_URL_LEN];
		static const int NUM_OF_FILES;

		static char filenames_[MAX_FILES_IN_DIRECTORY][IP_DEFS_MAX_HTTP_URL_LEN];
		static unsigned int counter_;
		static unsigned int iterCounter_;
		static bool isErrorOccur_;

		static void init(char* dir);
		static void clear();
	};
}
#endif /* _INCLUDE_HTTPFSENUMERATE_HPP_ */
