#pragma once

#include <posix_xtvfs.h>
#include <indexBag.h>

namespace xArchiver {
	const int MIN_HANDLE = 3;
	const int FILE_TABLE_SIZE = 64;

	class PosixFileTable : public IndexBag<PosixFile*, FILE_TABLE_SIZE> {
	public:
		PosixFileTable(bool release = true);
		virtual ~PosixFileTable();
		
		int add(PosixFile* file);
		void remove(const int handle);
		PosixFile* get(const int handle);
	
		void reset();
	private:
		int nextIdx_;
		bool release_;

	private:
		int findNextFreeIndex();
	};

}

