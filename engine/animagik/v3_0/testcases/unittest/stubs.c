#include "stubs.h"
#include "mocks.h"


void PDdbg_msg(const char *msg, ...)
{
	/*Stub function*/
}

STATUS APIRegisterCompXDebug (const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb)
{
	return OK;
}

STATUS APIDebug(UBYTE comp_id, char * file_name, char * func_name, ULONG line, ULONG flags, const char *format, ...)
{
	return OK;
}

STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
	return OK;
}

const char *GetAnimagikRcsId(void)
{
	return "ANIMAGIK";
}