
/* Next 2 lines must appear before ft_common.h include, because it is used also by FTEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("FTEvent.cpp", CTM_FT)

#include "ft_common.h"
#include "OutStream.hpp"
#include "InStream.hpp"

using namespace NDS_NS;
using namespace FT_NS;

#ifndef _MSC_VER
#pragma instantiate Tuple_2<XLONG, XULONG> NDS_NS::makeTuple(XLONG, XULONG)
#pragma instantiate Tuple_3<FTSource*, FTSink*, XCONNECTION> NDS_NS::makeTuple(FTSource*, FTSink*, XCONNECTION)
#pragma instantiate Tuple_4<XULONG, XLONG, XULONG, XULONG> NDS_NS::makeTuple(XULONG, XLONG, XULONG, XULONG)
#pragma instantiate Tuple_4<FTListener*, XULONG, XDURATION, XDURATION> NDS_NS::makeTuple(FTListener*, XULONG, XDURATION, XDURATION)
#pragma instantiate Tuple_4<XULONG, XULONG, XDURATION, XDURATION> NDS_NS::makeTuple(XULONG, XULONG, XDURATION, XDURATION)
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
	STREAM_READ_WRITE(MS_STATUS, char)
	//STREAM_READ_WRITE(XCONNECTION, )
	STREAM_READ_WRITE_PTR(FT_NS::FTListener*)
	STREAM_READ_WRITE_PTR(FT_NS::FTSource*)
	STREAM_READ_WRITE_PTR(FT_NS::FTSink*)
}

