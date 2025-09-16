#ifndef _INCLUDE_FTLISTENERADAPTER_HPP_
#define _INCLUDE_FTLISTENERADAPTER_HPP_

#include <Singleton.hpp>
#include "ft.h"
#include "FTImp.hpp"

namespace FT_NS {

    using namespace NDS_NS;
/*
    class FTProgressListenerImp : public FTProgressListener {
		friend class FTListenerAdapterClass;
	public:
		void init(FT_ProgressListener* listener);
		void notify(const FTTransfer* transfer, FT_TriggerEvent event, 
			CT_size_t currByteCount);
	private:
		FT_ProgressListener* listener_;
	};

	class FTListenerAdapterClass : public StoragePool<FTProgressListenerImp, FT_TRANSFER_TABLE_SIZE> {
	protected:
		// private copy constructor and assignment operator to avoid object copying
		FTListenerAdapterClass();

	public:
		FT_STATUS addListener(FT_ProgressListener* listener, FTProgressListener** adaptor);
		FT_STATUS releaseListener(FTProgressListener* adaptor);
	};
	typedef Singleton<FTListenerAdapterClass> FTListenerAdapter;
	*/
}
#endif /* _INCLUDE_FTLISTENERADAPTER_HPP_ */

