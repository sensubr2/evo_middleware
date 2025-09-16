#include "stdafx.h"

using namespace NDS_NS;

namespace std {

#define STREAM_READ(T, ST)\
	istream &operator>>(istream &is, T &t) {\
	ST st; \
	is >> st; \
	t = (T)st; \
	return is; \
}

	STREAM_READ(IMPEXP_AssetFileType, int)		
}

BMOCK_METHOD(bool, XTVFSEnumerate, enumerate, 1,
	(IN(char*, dir))
);

BMOCK_METHOD(bool, XTVFSEnumerate, next, 2,
	(OUT(char**, path),
	OUT(IMPEXP_AssetFileType*, type))
);


