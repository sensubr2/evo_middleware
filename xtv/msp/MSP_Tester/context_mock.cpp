#ifdef __cplusplus
extern "C" {
#endif
#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "apicontext.h"
#ifdef __cplusplus
}
#endif

#include "stdafx.h"

unsigned short APICreateContext (FEATURE_ID feature_id, ULONG reserved_1,unsigned short *context_id)
{
	MOCK(2, (IN(feature_id), IN(reserved_1), IGN(context_id)));
	return 0;
}

unsigned short APIUpdateContext (unsigned short context_id, CONTEXT *context, ULONG context_type_mask)
{
	MOCK(3, (IGN(context_id), IGN(context), IN(context_type_mask))) ;
	return 0;
}

unsigned short APIDestroyContext (unsigned short contextId)
{
	MOCK(1, (IGN(contextId)));
	return 0;
}
