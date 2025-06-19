#include "type.h"
#include "apitype.h"
//#include "apigui.h"
//#include "apigui32.h"
//#include "ucos.h"
//#include "malloc.h"

#ifdef __cplusplus
extern "C"
{
#endif  /* __cplusplus */

void PDdbg_msg(const char *msg, ...);
const char *GetAnimagikRcsId(void);
STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);
STATUS APIRegisterCompXDebug (const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb);
STATUS APIDebug(UBYTE comp_id, char * file_name, char * func_name, ULONG line, ULONG flags, const char *format, ...);
#ifdef __cplusplus
}
#endif  /* __cplusplus */