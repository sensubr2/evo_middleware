#ifndef _INCLUDE_OUTSTREAM_HPP_
#define _INCLUDE_OUTSTREAM_HPP_

#include "Buffer.hpp"

namespace NDS_NS {

	class OutStream {
	public:
		OutStream(char* buff, unsigned int length);
		OutStream(char* buff, unsigned int length, bool bigEndian);

		OutStream& operator<<(char v);
		OutStream& operator<<(unsigned char v);
		OutStream& operator<<(short v);
		OutStream& operator<<(unsigned short v);
		OutStream& operator<<(int v);
		OutStream& operator<<(unsigned int v);
		OutStream& operator<<(long v);
		OutStream& operator<<(unsigned long v);
		OutStream& operator<<(char* v);
		OutStream& operator<<(unsigned char* v);
		
		bool isEOF() { return buff_.isEOF(); }
		unsigned int pos() { return buff_.currPos(); }
	
	private:
		void writeBytes(const unsigned char* buff, unsigned int count);

	private:
		OutputBuff buff_;
		bool bigEndian_;
	};
}

#endif /* _INCLUDE_OUTSTREAM_HPP_ */
