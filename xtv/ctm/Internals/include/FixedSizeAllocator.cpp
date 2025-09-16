#pragma once

namespace NDS_NS {

	template<int ObjSize, int MaxCount>
	void* FixedSizeAllocator<ObjSize, MaxCount>::allocateBlock() {
		int freeBlockIdx = allocMap_.getZeroBit();
		if (freeBlockIdx < 0)
			return 0;
		allocMap_.setBit(freeBlockIdx, true);
		return memPool_+ (ObjSize * freeBlockIdx);
	}
	
	template<int ObjSize, int MaxCount>
	bool FixedSizeAllocator<ObjSize, MaxCount>::freeBlock(void* memPtr) {
		int byteOffset = (char*)memPtr - memPool_;
		if (byteOffset < 0) return false;
		if (byteOffset % ObjSize != 0) return false;
		int blockIdx = byteOffset / ObjSize;
		if (blockIdx >= MaxCount) return false;
		if (!allocMap_.getBit(blockIdx)) return false;
		allocMap_.setBit(blockIdx, false);
		return true;
	}

}
