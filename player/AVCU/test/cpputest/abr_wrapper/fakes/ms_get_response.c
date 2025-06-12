#include "ms_get_response.h"


void MS_RegisterGetResponseHeaderFn(ABR_HEADER_PARSE_STATUS (*fn)(ABR_HTTP_HANDLE handle, char const* responseHeader, char const** responseValue))
{
	fn = fn;
}
