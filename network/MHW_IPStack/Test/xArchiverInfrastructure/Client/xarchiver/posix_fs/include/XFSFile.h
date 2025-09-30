#pragma once

#include "posix_file.h"
#include <xtvfsapi.h>

namespace xArchiver {

	class XFSFile: public PosixFile {
	public:
		XFSFile(const char* fname, xtvfsMode mode);
		virtual ~XFSFile();

		virtual int open();
		virtual int close();

		virtual __int64 lseek(__int64 offset, int origin);
		virtual __int64 tell();

		virtual int eof();

	protected:
		xtvfsFile handle_;
		char filename_[MAX_FILE_NAME_LENGTH];
		xtvfsMode mode_;
	};
}
