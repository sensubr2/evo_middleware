#pragma once

#include "XFSFile.h"

namespace xArchiver {

	class DFSFile: public XFSFile {
	public:
		DFSFile(const char* fname, int flags);
		virtual ~DFSFile();

		virtual int read(void *buffer, unsigned int count);
		virtual int write(const void *buffer, unsigned int count);

	};

}
