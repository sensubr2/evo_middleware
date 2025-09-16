#ifndef _INCLUDE_BITMAP_H_
#define _INCLUDE_BITMAP_H_

namespace NDS_NS {

	template <int Size>
	class BitMap {
	public:
		BitMap();
		int getZeroBit() const;
		bool getBit(int idx) const;
		void setBit(int idx, bool value);

		const unsigned char* getBits() const; 
	private:
		inline static bool idxToByteAndMask(int bitIdx, int& byteIdx, unsigned char& mask);
		enum { BYTE_COUNT = (Size + 7) / 8 };
		unsigned char bits_[BYTE_COUNT];
	};
}

#endif /* _INCLUDE_BITMAP_H_ */

