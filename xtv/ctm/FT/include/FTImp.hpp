#ifndef _INCLUDE_FTIMP_HPP_
#define _INCLUDE_FTIMP_HPP_

#include "FT.hpp"
#include "FTTransferProxy.hpp"
#include "storagepool.h"

namespace FT_NS {

    using namespace NDS_NS;

    enum FTTransferDefs {
		FT_TRANSFER_TABLE_SIZE = 4,
	};

	class FTImp : public FT, public StoragePool<FTTransferProxy, FT_TRANSFER_TABLE_SIZE> {
	private:
		friend class FT;
		// private copy constructor and assignment operator to avoid object copying
		FTImp();
		FTImp(const FTImp&);
		FTImp& operator= (const FTImp&);

	public:
		FT_STATUS init(Queue* queue);
		FT_STATUS shutdown();
		Queue* getQueue(){return queue_;}

		FT_STATUS createTransfer(FTTransfer** transfer);
		FTTransfer* getTransferByHandle(const FT_TransferHandle handle);
		FT_TransferHandle getHandleByTransfer(FTTransfer* transfer);
		FT_STATUS releaseTransfer(FTTransfer* transfer);

	private:
		void clear();
		bool eventRegistration();

		Queue* queue_;
	};
}
#endif /* _INCLUDE_FTIMP_HPP_ */
