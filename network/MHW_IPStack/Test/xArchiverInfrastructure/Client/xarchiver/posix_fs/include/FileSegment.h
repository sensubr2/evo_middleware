#pragma once

#include "posix_file.h"

namespace xArchiver {

	class FileSegment : public PosixFile {
	public:
		static const char SEGMENT_DELIMITER = '#';
		static const char OFFSET_DELIMITER = ',';

		FileSegment(const char *filename, int oflag);
		virtual ~FileSegment();

		virtual int open();
		virtual int close();

		virtual int read(void *buffer, unsigned int count);
		virtual int write(const void *buffer, unsigned int count);

		virtual __int64 lseek(__int64 offset, int origin);
		virtual __int64 tell();

		virtual int eof();

		const char* getFilename();
		__int64 getOffset();
		__int64 getSize();

	private:
		char filename_[MAX_FILE_NAME_LENGTH];
		int oflag_;
		__int64 offset_;
		__int64 size_;
		int handle_;

	private:
		bool init(const char *filename);
		bool check();
		bool isNumber(const char* str);
		__int64 innerTell();
		bool checkLseek(__int64 pos);
	};

}
