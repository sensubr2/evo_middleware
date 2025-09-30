#pragma once

#include "posix_xtvfs.h"

namespace xArchiver {

class PosixFile {
public:
	virtual ~PosixFile() {};

	virtual int open() = 0;
	virtual int close() = 0;

	virtual int read(void *buffer, unsigned int count) = 0;
	virtual int write(const void *buffer, unsigned int count) = 0;

	virtual __int64 lseek(__int64 offset, int origin) = 0;
	virtual __int64 tell() = 0;

	virtual int eof() = 0;
};

}
