#include "stdafx.h"

using namespace xArchiver;

#ifdef __ghs__
#pragma instantiate IndexBag<PosixFile*, FILE_TABLE_SIZE>
#endif

PosixFileTable::PosixFileTable(bool release) 
: nextIdx_(MIN_HANDLE), release_(release) {
}

PosixFileTable::~PosixFileTable() {
	if (release_) reset();
}

void PosixFileTable::reset() {
	Iterator it(*this);
	PosixFile* file;
	while(it.nextProperty(file)) {
		delete file;
		erase(it.getIndex());
	}
}

int PosixFileTable::add(PosixFile* file) {
	int idx = findNextFreeIndex();
	if (-1 == idx) return -1;
	set(idx, file);
	return idx;
}

void PosixFileTable::remove(int handle) {
	erase(handle);
}

PosixFile* PosixFileTable::get(int handle) {
	PosixFile* file;
	if (false == IndexBag<PosixFile*, FILE_TABLE_SIZE>::get(handle, file))
		return 0;
	else return file;
}

int PosixFileTable::findNextFreeIndex() {
	int stored = nextIdx_;
	while(is_set(nextIdx_)) {
		nextIdx_++;
		if (FILE_TABLE_SIZE == nextIdx_) nextIdx_ = MIN_HANDLE;
		if (stored == nextIdx_) return -1;
	}
	return nextIdx_;
}
