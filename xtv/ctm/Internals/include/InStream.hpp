#ifndef _INCLUDE_INSTREAM_HPP_
#define _INCLUDE_INSTREAM_HPP_

#include "Buffer.hpp"

namespace NDS_NS {

	class InStream {
	public:
		InStream(char* buff, unsigned int length);
		InStream(char* buff, unsigned int length, bool bigEndian);

		InStream& operator>>(char& v);
		InStream& operator>>(unsigned char& v);
		InStream& operator>>(short& v);
		InStream& operator>>(unsigned short& v);
		InStream& operator>>(int& v);
		InStream& operator>>(unsigned int& v);
		InStream& operator>>(long& v);
		InStream& operator>>(unsigned long& v);
		InStream& operator>>(char* v);
		InStream& operator>>(unsigned char* v);

		bool isEOF() { return buff_.isEOF(); }
		unsigned int pos() { return buff_.currPos(); }
		bool skip(unsigned int numOfBytes);

	private:
		void readBytes(unsigned char* buff, int count);

	private:
		InputBuff buff_;
		bool bigEndian_;
	};
}
#endif /* _INCLUDE_INSTREAM_HPP_ */
