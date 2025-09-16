#ifndef _INCLUDE_TOCDATA_HPP_
#define _INCLUDE_TOCDATA_HPP_

#include "xtvtypes.h"

namespace NDS_NS
{
	class TocData
	{
	public:
		friend class TocReader;
		
		void GetIndexObjectInfo(XI64& offset,XI64& len);
		void GetMediaObjectInfo(XI64& offset,XI64& len);				
		
	private:
		void SetIndexObjectInfo(unsigned long highOffset, unsigned long lowOffset, unsigned long highLength, unsigned long lowLength);
		void SetMediaObjectInfo(unsigned long highOffset, unsigned long lowOffset, unsigned long highLength, unsigned long lowLength);

		XI64 indexObjOffset_;
		XI64 indexObjLength_;

		XI64 mediaObjOffset_;
		XI64 mediaObjLength_;

	};
}

#endif /* _INCLUDE_TOCDATA_HPP_ */
