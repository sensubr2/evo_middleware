#include "HttpTypesBase.h"

void MS_RegisterGetResponseHeaderFn(ABR_HEADER_PARSE_STATUS (*fn)(ABR_HTTP_HANDLE handle, const char *const responseHeader, const char **const responseValue));

