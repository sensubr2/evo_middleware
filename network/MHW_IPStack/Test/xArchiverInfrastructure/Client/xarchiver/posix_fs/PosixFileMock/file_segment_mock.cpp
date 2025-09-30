#include "stdafx.h"

using namespace xArchiver;


BMOCK_CONSTRUCTOR(FileSegment, 2, (IN(const char*, filename), IN(int, oflag)));
BMOCK_DESTRUCTOR(FileSegment);

BMOCK_FUNCTION(int, FileSegment::open, 0, ());
BMOCK_FUNCTION(int, FileSegment::close, 0, ());

BMOCK_FUNCTION(int, FileSegment::read, 2, (RAW_MEM(OUT, void*, buffer, count), IN(unsigned int, count)));
BMOCK_FUNCTION(int, FileSegment::write, 2, (RAW_MEM(IN, const void*, buffer, count), IN(unsigned int, count)));

BMOCK_FUNCTION(__int64, FileSegment::lseek, 2, (IN(__int64, offset), IN(int, origin)));
BMOCK_FUNCTION(__int64, FileSegment::tell, 0, ());
BMOCK_FUNCTION(int, FileSegment::eof, 0, ());

BMOCK_FUNCTION(const char*, FileSegment::getFilename, 0, ());
BMOCK_FUNCTION(__int64, FileSegment::getOffset, 0, ());
BMOCK_FUNCTION(__int64, FileSegment::getSize, 0, ());
