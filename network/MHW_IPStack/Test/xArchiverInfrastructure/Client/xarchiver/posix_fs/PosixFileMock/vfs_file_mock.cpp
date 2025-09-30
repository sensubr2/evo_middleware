#include "stdafx.h"

using namespace xArchiver;

VFSFile::VFSFile(const char* fname, int flags)
: XFSFile(fname, 0) {
}

BMOCK_DESTRUCTOR(VFSFile);

BMOCK_FUNCTION(int, VFSFile::read, 2, (RAW_MEM(OUT, void*, buffer, count), IN(unsigned int, count)));
BMOCK_FUNCTION(int, VFSFile::write, 2, (RAW_MEM(IN, const void*, buffer, count), IN(unsigned int, count)));
