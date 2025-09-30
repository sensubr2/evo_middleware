#include "stdafx.h"

using namespace xArchiver;

DFSFile::DFSFile(const char* fname, int flags)
: XFSFile(fname, 0) {
}

BMOCK_DESTRUCTOR(DFSFile);

BMOCK_FUNCTION(int, DFSFile::read, 2, (RAW_MEM(OUT, void*, buffer, count), IN(unsigned int, count)));
BMOCK_FUNCTION(int, DFSFile::write, 2, (RAW_MEM(IN, const void*, buffer, count), IN(unsigned int, count)));
