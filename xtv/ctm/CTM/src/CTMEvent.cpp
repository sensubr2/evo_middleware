/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMEvent.cpp", CTM_FT)

#include "ctm_common_int.h"
#include "OutStream.hpp"
#include "InStream.hpp"

using namespace NDS_NS;
using namespace CTM_NS;

#ifndef _MSC_VER
#pragma instantiate Tuple_3<CTM_CONTENT_TYPE, XLONG, XULONG> NDS_NS::makeTuple(CTM_CONTENT_TYPE, XLONG, XULONG)
#pragma instantiate Tuple_2<CTM_CONTENT_TYPE, XSTATUS> NDS_NS::makeTuple(CTM_CONTENT_TYPE, XSTATUS)
#pragma instantiate Tuple_7<CTM_CONTENT_TYPE, XULONG, XLONG, XULONG, XULONG, XLONG, XULONG> NDS_NS::makeTuple(CTM_CONTENT_TYPE, XULONG, XLONG, XULONG, XULONG, XLONG, XULONG)
#endif


#define STREAM_READ_WRITE(T, Tcast) \
InStream& operator>>(InStream& is, T& t) { \
	Tcast v; \
	is >> v; \
	t = (T)v; \
	return is; \
}\
OutStream& operator<<(OutStream& os, T t) { \
	os << (Tcast)t; \
return os; \
}

#define STREAM_READ_WRITE_PTR(T) \
InStream& operator>>(InStream& is, T& t) { \
	unsigned long v; \
	is >> v; \
	t = (T)ULongToPtr(v); \
	return is; \
} \
OutStream& operator<<(OutStream& os, T t) { \
	os << PtrToUlong(t); \
	return os; \
}

namespace NDS_NS {
	STREAM_READ_WRITE(CTM_CONTENT_TYPE, char)
	STREAM_READ_WRITE(FT_STATUS, char)
	STREAM_READ_WRITE(IMPEXP_CALLBACK_EVENT, char)
	STREAM_READ_WRITE_PTR(CTM_NS::CTMListener*)
}

