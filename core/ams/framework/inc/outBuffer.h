#ifndef OUT_BUFFER_H
#define OUT_BUFFER_H

#include <amsportinglayer/inc/System.h>

/******************************************************
*
******************************************************/
class OutBuffer{
public:
	unsigned char *end() const {
		return current_;
	}

    OutBuffer & operator << (const unsigned char v) {
		*current_++ = v;
		return *this;
	}
	OutBuffer & operator << (const char v) {
		*current_++ = v;
		return *this;
	}
	void SetIdx (short idx){idx_ = idx;}
	OutBuffer & operator << ( const char *v) {
		int i;
		for(i = 0 ; i < idx_ ; i++)
		*current_++ = *v++;
		return *this;
	}
	
	OutBuffer & operator << (const short v) {
		return *this << GetByte(firstByteShift_,v) << GetByte(secondByteShift_,v);
	}

	OutBuffer & operator << (const unsigned short v) {
		return *this << GetByte(firstByteShift_,v) << GetByte(secondByteShift_,v);
	}

	OutBuffer & operator << (const long v) {
		return *this << GetShort(firstShortShift_,v) << GetShort(secondShortShift_,v);
	}

	OutBuffer & operator << (const unsigned long v) {
		return *this << GetShort(firstShortShift_,v) << GetShort(secondShortShift_,v);
	}
	unsigned short GetBufLength(){ return (short)(current_ - start_);}
	
	typedef enum {LITTLE_ENDIAN_=0,BIG_ENDIAN_=8} StreamType;

	OutBuffer(unsigned char *p,unsigned int len,StreamType t)
		:current_(p)
		,start_(p)
		,firstByteShift_(t)
		,secondByteShift_(BIG_ENDIAN_-firstByteShift_)
		,firstShortShift_(2*firstByteShift_)
		,secondShortShift_(2*secondByteShift_)
	{
		AMS_Memset(p,0,len);
	}
	
private:
	static unsigned char  GetByte(const unsigned int shift,const unsigned short v); 
	static unsigned char  GetByte(const unsigned int shift,const short v); 
	static unsigned short GetShort(unsigned int shift,const unsigned long v); 
	static unsigned short GetShort(unsigned int shift,const long v); 


	unsigned char *current_;
	unsigned char *start_;
	const unsigned int   firstByteShift_;
	const unsigned int   secondByteShift_;
	const unsigned int   firstShortShift_;
	const unsigned int   secondShortShift_;
	short          idx_;
};
class OutBufferLe : public OutBuffer {
public:
	OutBufferLe(unsigned char *p,unsigned int len=0)
		:OutBuffer(p,len,OutBuffer::LITTLE_ENDIAN_)
	{}
};
class OutBufferBe : public OutBuffer {
public:
	OutBufferBe(unsigned char *p,unsigned int len=0)
		:OutBuffer(p,len,OutBuffer::BIG_ENDIAN_)
	{}
};

#endif


