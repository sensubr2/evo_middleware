#ifndef _INCLUDE_TRANFERADAPTER_HPP_
#define _INCLUDE_TRANFERADAPTER_HPP_

#include "ct_types.h"

namespace NDS_NS {

	class TransferListener {
	public:
		virtual ~TransferListener() {}
		virtual void progress(CT_size_t byteCount) = 0;
		virtual void complete(CT_size_t byteCount) = 0;
		virtual void failure(CT_size_t byteCount, int reason) = 0;
	};

	class TransferAdapter {
	private:
		// private copy constructor and assignment operator to avoid object copying
		TransferAdapter();
		TransferAdapter(const TransferAdapter&);
		TransferAdapter& operator= (const TransferAdapter&);
	public:
		static TransferAdapter* getInstance();
		void registry(char* url, TransferListener* listener);
		void unregistry(char* url);
		void progress(char* url, CT_size_t byteCount);
		void complete(char* url, CT_size_t byteCount);
		void failure(char* url, CT_size_t byteCount, int reason);
	public:
		TransferListener* listener_;
	};

}
#endif /* _INCLUDE_TRANFERADAPTER_HPP_ */

