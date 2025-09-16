#ifndef _INCLUDE_BUFFER_HPP_
#define _INCLUDE_BUFFER_HPP_

namespace NDS_NS {
	
	class BaseBuff {
	public:
		BaseBuff(char* buff, unsigned int length)
			: buff_(buff), currPos_(buff), endPos_(buff+length) {
		}

		char* getBuff() { return buff_; }
		unsigned int getBuffLength() { return PtrToUlong(endPos_) - PtrToUlong(buff_); }
		bool isEOF() { return currPos_ >= endPos_; }
		unsigned int bytesLeft() { return PtrToUlong(endPos_) - PtrToUlong(currPos_); }
		unsigned int currPos() { return PtrToUlong(currPos_) - PtrToUlong(buff_); }
	
	protected:
		char* const buff_;
		char* currPos_;
		char* const endPos_;
	};

	class InputBuff : public BaseBuff {
	public:
		InputBuff(char* buff, unsigned int length)
			: BaseBuff(buff, length) {
		 }
		
		bool getByte(unsigned char& bt);
		bool canRead(unsigned int byteCount) { return byteCount <= bytesLeft(); }
		bool skip(unsigned int numOfBytes);
	};

	class OutputBuff : public BaseBuff {
	public:
		OutputBuff(char* buff, unsigned int length) 
			: BaseBuff(buff, length) {
		}

		bool putByte(unsigned char bt);
		bool canWrite(unsigned int byteCount){ return byteCount <= bytesLeft(); }
	};
}

#endif /* _INCLUDE_BUFFER_HPP_ */
