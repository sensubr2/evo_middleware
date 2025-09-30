#include "stdafx.h"

using namespace xArchiver;

static PosixFileTable fileTable_;
static const char EXTENSION_DELIMITER = '.';
static const char CONTENT_EXTENSION1[] = "STR";
static const char CONTENT_EXTENSION2[] = "str";

void resetXtvfs() {
	fileTable_.reset();
}

PosixFile* getFile(int handle) {
	PosixFile* file = fileTable_.get(handle);
	if (0 == file) {
		errno = EBADF;
		return 0;
	}
	return file;
}

static int addToFileTable(PosixFile* file) {
	int handle = fileTable_.add(file);
	if (-1 == handle) {
		errno = EMFILE;
		return -1;
	} else {
		return handle;
	}
}

PosixFile* createFileInstance(const char *filename, int oflag) {
	PosixFile* file = 0;
	if (strrchr(filename, FileSegment::SEGMENT_DELIMITER)) {
		file = new FileSegment(filename, oflag);
	} else {
		const char* pos = strrchr(filename, EXTENSION_DELIMITER);
		if (pos && !strcmp(pos+1, CONTENT_EXTENSION1) || !strcmp(pos+1, CONTENT_EXTENSION2)) {
			file = new VFSFile(filename, oflag);
		} else {
			file = new DFSFile(filename, oflag);
		}
	}
	return file;
}

int xar_open(const char *filename, int oflag) {
	PosixFile* file = createFileInstance(filename, oflag);
	if (-1 == file->open()) {
		delete file;
		return -1;
	}
	return addToFileTable(file);
}

int xar_close(int handle) {
	PosixFile* file = getFile(handle);
	if (0 == file) return -1;
	fileTable_.erase(handle);
	int ret = file->close();
	delete file;
	return ret;
}

int xar_read(int handle, void *buffer, unsigned int count) {
	PosixFile* file = getFile(handle);
	if (0 == file) return -1;
	return file->read(buffer, count);
}

int xar_write(int handle, const void *buffer, unsigned int count) {
	PosixFile* file = getFile(handle);
	if (0 == file) return -1;
	return file->write(buffer, count);
}

__int64 xar_lseek(int handle, __int64 offset, int origin) {
	PosixFile* file = getFile(handle);
	if (0 == file) return -1;
	return file->lseek(offset, origin);
}

__int64 xar_tell(int handle) {
	PosixFile* file = getFile(handle);
	if (0 == file) return -1;
	return file->tell();
}

int xar_eof(int handle) {
	PosixFile* file = getFile(handle);
	if (0 == file) return -1;
	return file->eof();
}
