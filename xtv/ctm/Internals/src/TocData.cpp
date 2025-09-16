#include "config.h"

#include "InStream.hpp"
#include "TocReader.hpp"
#include "TocData.hpp"

using namespace NDS_NS;

void TocData::SetIndexObjectInfo(unsigned long highOffset, unsigned long lowOffset, unsigned long highLength, unsigned long lowLength)
{
	XI64SetLong(&indexObjOffset_, highOffset, lowOffset);
	XI64SetLong(&indexObjLength_, highLength, lowLength);
}
void TocData::GetIndexObjectInfo(XI64& offset,XI64& len)
{
	XI64Set(&offset, &indexObjOffset_);
	XI64Set(&len, &indexObjLength_);
}
void TocData::SetMediaObjectInfo(unsigned long highOffset, unsigned long lowOffset, unsigned long highLength, unsigned long lowLength)
{
	XI64SetLong(&mediaObjOffset_, highOffset, lowOffset);
	XI64SetLong(&mediaObjLength_, highLength, lowLength);
}
void TocData::GetMediaObjectInfo(XI64& offset,XI64& len)
{
	XI64Set(&offset, &mediaObjOffset_);
	XI64Set(&len, &mediaObjLength_);
}
