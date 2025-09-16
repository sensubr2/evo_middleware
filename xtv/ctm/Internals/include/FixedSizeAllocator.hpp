#ifndef _INCLUDE_FIXEDSIZEALLOCATOR_HPP_
#define _INCLUDE_FIXEDSIZEALLOCATOR_HPP_

#include "BitMap.h"

namespace NDS_NS {

	template<int ObjSize, int MaxCount>
	class FixedSizeAllocator {
	public:
		void* allocateBlock();
		bool freeBlock(void* memPtr);
	private:
		char memPool_[ObjSize * MaxCount];
		BitMap<MaxCount> allocMap_;
	};
}
#endif /* _INCLUDE_FIXEDSIZEALLOCATOR_HPP_ */
