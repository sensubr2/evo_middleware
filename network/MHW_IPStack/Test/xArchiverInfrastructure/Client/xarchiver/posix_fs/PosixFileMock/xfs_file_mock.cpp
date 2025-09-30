#include "stdafx.h"

using namespace xArchiver;

BMOCK_CONSTRUCTOR(XFSFile, 2, (IN(const char*, filename), IN(xtvfsMode, mode)));
//BMOCK_DESTRUCTOR(XFSFile);
XFSFile::~XFSFile() {}

BMOCK_FUNCTION(int, XFSFile::open, 0, ());
BMOCK_FUNCTION(int, XFSFile::close, 0, ());

BMOCK_FUNCTION(__int64, XFSFile::lseek, 2, (IN(__int64, offset), IN(int, origin)));
BMOCK_FUNCTION(__int64, XFSFile::tell, 0, ());
BMOCK_FUNCTION(int, XFSFile::eof, 0, ());
