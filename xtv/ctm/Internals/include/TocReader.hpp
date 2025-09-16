#ifndef _INCLUDE_TOCREADER_HPP_
#define _INCLUDE_TOCREADER_HPP_

#include "InStream.hpp"
#include "TocData.hpp"
#include "x37_common.h"

#define TOC_ERROR_MSG_SIZE	500	

namespace NDS_NS
{
	class TocReader
	{
	public:
		TocReader(TocData* tocdata);

		XSTATUS parse(InStream* stream);
		bool	getErrorMsg(char* msg);

	private:

		XSTATUS parseMPEGNullPacket();
		XSTATUS parseFileHeader();
		XSTATUS parseToc();
		XSTATUS parseAssetDescriptor();
		XSTATUS parseMediaDescriptor();
		XSTATUS parseIndexDescriptor();

		TocData* TocData_;
		InStream* stream_;
		char	lastErrorMsg[TOC_ERROR_MSG_SIZE];
	};
}

#endif /* _INCLUDE_TOCREADER_HPP_ */
