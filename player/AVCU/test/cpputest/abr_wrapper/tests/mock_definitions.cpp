#include "ABR.h"
#include "HttpTypesBase.h"

#if 0
typedef ABR_HEADER_PARSE_STATUS (*avcu_callback)(void*, char const*, char const**);

void MS_RegisterGetResponseHeaderFn(avcu_callback cb)
{
 
}
void MS_RegisterGetResponseHeaderFn(ABR_HTTP_HANDLE handle, const char *const responseHeader, const char **const responseValue);

#endif

extern void MS_RegisterGetResponseHeaderFn(ABR_HEADER_PARSE_STATUS (*fn)(ABR_HTTP_HANDLE handle, const char *const responseHeader, const char **const responseValue));

void MS_RegisterGetResponseHeaderFn(ABR_HEADER_PARSE_STATUS (*fn)(ABR_HTTP_HANDLE handle, const char *const responseHeader, const char **const responseValue) )
{

}

