#ifndef _INCLUDE_FTSOURCESINKFACTORYIMP_HPP_
#define _INCLUDE_FTSOURCESINKFACTORYIMP_HPP_

#include "FT.hpp"
#include "FTUrlSourceSink.hpp"

namespace FT_NS {

    using namespace NDS_NS;

    enum FTSourceSinkFactoryDefs {
		FT_SOURCE_SINK_TABLE_SIZE = 4
	};

	class FTSourceSinkFactoryImp : public FTSourceSinkFactory {
	private:
		friend class FTSourceSinkFactory;
		// private copy constructor and assignment operator to avoid object copying
		FTSourceSinkFactoryImp();
		FTSourceSinkFactoryImp(const FTSourceSinkFactoryImp&);
		FTSourceSinkFactoryImp& operator= (const FTSourceSinkFactoryImp&);

	public:
		FT_STATUS createUrlSource(const char* url, XI64 offset, 
			XI64 length, FTSource** source);
		FT_STATUS createUrlSink(const char* url, XI64 offset, 
			SinkFS fsType, FTSink** sink);

		FTSource* getUrlSourceByHandle(const FT_SourceHandle handle);
		FTSink* getUrlSinkByHandle(const FT_SinkHandle handle);
	
		FT_STATUS closeUrlSource(FTUrlSource* source);
		FT_STATUS closeUrlSink(FTUrlSink* sink);

		unsigned int getUrlSourceFreeCount();
		unsigned int getUrlSinkFreeCount();

		bool getIndexByUrlSource(FTUrlSource* source, int* idx);
		bool getIndexByUrlSink(FTUrlSink* sink, int* idx);

		void clear();
	private:
		StoragePool<FTUrlSource, FT_SOURCE_SINK_TABLE_SIZE> sourceUrl_;
		StoragePool<FTUrlSink, FT_SOURCE_SINK_TABLE_SIZE> sinkUrl_;
	};
}

#endif /* _INCLUDE_FTSOURCESINKFACTORYIMP_HPP_ */
