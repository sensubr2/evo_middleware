#ifndef _INCLUDE_FTSOURCESINK_HPP_
#define _INCLUDE_FTSOURCESINK_HPP_

#include "ft.h"

namespace FT_NS {
	class FTSource {
	public:
		virtual FT_STATUS close() = 0;
		virtual FT_SourceHandle getHandle() = 0;
	};

	class FTSink {
	public:
		virtual FT_STATUS close() = 0;
		virtual FT_SinkHandle getHandle() = 0;
	};
}

#endif /* _INCLUDE_FTSOURCESINK_HPP_ */
