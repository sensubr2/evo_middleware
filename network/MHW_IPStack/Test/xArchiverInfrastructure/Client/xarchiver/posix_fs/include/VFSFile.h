#pragma once

#include "XFSFile.h"

namespace xArchiver {

	class VFSFile: public XFSFile {
	public:
		VFSFile(const char* fname, int flags);
		virtual ~VFSFile();

		virtual int read(void *buffer, unsigned int count);
		virtual int write(const void *buffer, unsigned int count);

	protected:
		LBA lba;
		int block;

	};

}

