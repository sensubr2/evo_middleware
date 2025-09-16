#ifndef _INCLUDE_FTURLSOURCESINK_HPP_
#define _INCLUDE_FTURLSOURCESINK_HPP_

#include "FTSourceSink.hpp"

namespace FT_NS {

	class FTUrlSource : public FTSource {
	public:
		FT_STATUS open(const char* url, XI64 offset, XI64 length);
		FT_STATUS close();
		FT_SourceHandle getHandle();
		const char* getUrl();
		void getOffset(XI64 &offset);
		void getLength(XI64 &length);

	private:
		char url_[IP_DEFS_MAX_HTTP_URL_LEN];
		XI64 offset_;
		XI64 length_;
	};

	class FTUrlSink : public FTSink {
	public:
		FT_STATUS open(const char* url, XI64 offset,SinkFS fsType);
		FT_STATUS close();
		FT_SinkHandle getHandle();
		const char* getUrl();
		void getOffset(XI64 &offset);
		SinkFS getFSType();

	private:
		char url_[IP_DEFS_MAX_HTTP_URL_LEN];
		SinkFS fsType_;
		XI64 offset_;
	};
}
#endif /* _INCLUDE_FTURLSOURCESINK_HPP_ */
