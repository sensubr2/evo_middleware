#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE

#include <string.h>
#include "config.h"
#include "HTTPFSEnumerate.hpp"

using namespace NDS_NS;

const char HTTPFSEnumerate::CONTENT_EXTENSION1[] = "STR";
const char HTTPFSEnumerate::CONTENT_EXTENSION2[] = "str";
char HTTPFSEnumerate::filenames_[MAX_FILES_IN_DIRECTORY][IP_DEFS_MAX_HTTP_URL_LEN];
unsigned int HTTPFSEnumerate::counter_;
unsigned int HTTPFSEnumerate::iterCounter_;
bool HTTPFSEnumerate::isErrorOccur_;


#if defined FIT_TESTING
const char HTTPFSEnumerate::FILES[][IP_DEFS_MAX_HTTP_URL_LEN] = {"/CONTENT.STR","/META_MAN.XMA","/META_MAN.XMB"};
#elif defined CTM_MW_OTV
const char HTTPFSEnumerate::FILES[][IP_DEFS_MAX_HTTP_URL_LEN] = {"/CONTENT.STR","/META_MAN.XMA","/META_MAN.XMB",
"/META_MAN.XMD","/META_MAN.XMI","/META_MAN.XMJ","/META_MAN.XMV","/META_MAN.XMW"};
#else /* MOR */
const char HTTPFSEnumerate::FILES[][IP_DEFS_MAX_HTTP_URL_LEN] = {"/STREAM.STR","/META_MAN.XMA","/META_MAN.XMD",
"/META_MAN.XMV", "/META_MAN.XMI"};
#endif /* FIT_TESTING */


const int HTTPFSEnumerate::NUM_OF_FILES= sizeof(HTTPFSEnumerate::FILES)/(sizeof(char)*IP_DEFS_MAX_HTTP_URL_LEN);

void HTTPFSEnumerate::clear()
{
    isErrorOccur_ = false;
    counter_ = 0;
    iterCounter_ = 0;
    filenames_[0][0] = '\0';
}

void HTTPFSEnumerate::init(char* dir)
{
    size_t dirLen =strlen(dir);
    for(int i=0;i<HTTPFSEnumerate::NUM_OF_FILES;i++)
    {
        strcpy(HTTPFSEnumerate::filenames_[i],dir);
        char* end = &HTTPFSEnumerate::filenames_[i][dirLen];
        strcpy(end,FILES[i]);
    }
}

bool HTTPFSEnumerate::enumerate(char* dir)
{
    clear();

    init(dir);

    return true;
}

bool HTTPFSEnumerate::next(char** path, IMPEXP_AssetFileType* type)
{
    if ((unsigned int)HTTPFSEnumerate::NUM_OF_FILES <= iterCounter_) return false;
    *path = HTTPFSEnumerate::filenames_[iterCounter_++];
    //*type = isContentFile(*path) ? IMPEXP_CONTENT : IMPEXP_METADATA;
    *type = (iterCounter_==1) ? IMPEXP_CONTENT : IMPEXP_METADATA;
    return true;
}
