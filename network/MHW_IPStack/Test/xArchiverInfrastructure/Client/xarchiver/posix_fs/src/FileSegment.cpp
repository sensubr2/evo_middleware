#include "stdafx.h"
#include <ctype.h>

using namespace xArchiver;

FileSegment::FileSegment(const char *filename, int oflag) 
: offset_(0), size_(0), handle_(-1), oflag_(oflag) {
	filename_[0] = '\0';
	init(filename);
}

FileSegment::~FileSegment() {
}

const char* FileSegment::getFilename() { 
	return filename_; 
}

__int64 FileSegment::getOffset() {
	return offset_; 
}

__int64 FileSegment::getSize() {
	return size_; 
}

bool FileSegment::check() {
	if (-1 == handle_) {
		errno = EBADF;
		return false;
	}
	return true;
}

bool FileSegment::isNumber(const char* str) {
	for (unsigned int i = 0; i < strlen(str); i++)
		if (!isdigit(str[i])) return false;
	return true;
}

bool FileSegment::init(const char *filename) {
	const char* posSegment = 0;
	if (0 == (posSegment = strrchr(filename, SEGMENT_DELIMITER))) {
		errno = ENOENT;
		return false;
	}
	strncpy(filename_, filename, posSegment-filename);
	filename_[posSegment-filename] = '\0';
	const char* posOffset = strrchr(++posSegment, OFFSET_DELIMITER);
	if (0 == posOffset) return false;
	char offset[32];
	strncpy(offset, posSegment, posOffset-posSegment);
	offset[posOffset-posSegment] = '\0';
	if (isNumber(offset))
		offset_ = _atoi64(offset);
	if (isNumber(posOffset+1))
		size_ = _atoi64(posOffset+1);
	return true;
}

int FileSegment::open() {
	if (!size_) return -1;
	handle_ = xar_open(filename_, oflag_);
	if (-1 == handle_) return -1;
	if (-1 == xar_lseek(handle_, offset_, SEEK_SET)) return -1;
	return 0;
}

int FileSegment::close() {
	if (!check()) return -1;
	return xar_close(handle_);
}

int FileSegment::read(void *buffer, unsigned int count) {
	if (!check()) return -1;
	__int64 pos = pos = innerTell();
	__int64 bytes = (pos + (__int64)count > size_) ? size_ - pos : (__int64)count;
	bytes = xar_read(handle_, buffer, (int)bytes);
	if (-1 == bytes) return -1;
	return (int)bytes;
}

int FileSegment::write(const void *buffer, unsigned int count) {
	if (!check()) return -1;
	__int64 pos = pos = innerTell();
	__int64 bytes = (pos + (__int64)count > size_) ? size_ - pos : (__int64)count;
	bytes = xar_write(handle_, buffer, (int)bytes);
	if (-1 == bytes) return -1;
	return (int)bytes;
}

bool FileSegment::checkLseek(__int64 pos) {
	if (pos < 0 || pos > size_) {
		errno = EINVAL;
		return false;
	}
	return true;
}

__int64 FileSegment::lseek(__int64 offset, int origin) {
	if (!check()) return -1;
	__int64 pos;
	switch(origin) {
	case SEEK_SET:
		if (!checkLseek(offset)) return -1;
		pos = xar_lseek(handle_, offset_ + offset, SEEK_SET);
		break;
	case SEEK_CUR:
		if (!checkLseek(offset+innerTell())) return -1;
		pos = xar_lseek(handle_, offset, SEEK_CUR);
		break;
	case SEEK_END:
		if (!checkLseek(offset+size_)) return -1;
		pos = xar_lseek(handle_, offset, SEEK_END);
		break;
	default: 
		errno = EINVAL;
		return -1;
	}
	return (-1 == pos) ? -1 : pos - offset_;
}

__int64 FileSegment::tell() {
	if (!check()) return -1;
	return innerTell();
}

int FileSegment::eof() {
	if (!check()) return -1;
	return innerTell() == size_;
}

__int64 FileSegment::innerTell() {
	return xar_tell(handle_) - offset_;
}