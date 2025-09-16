#ifndef _INCLUDE_MSADAPTERFITNOTIFIER_HPP_
#define _INCLUDE_MSADAPTERFITNOTIFIER_HPP_

#include "MSAdapter.hpp"

namespace NDS_NS {

	class MSAdapterFitNotifier {
	private:
		MSAdapterFitNotifier () {}
		MSAdapterFitNotifier(const MSAdapterFitNotifier&) {}
		MSAdapterFitNotifier& operator=(const MSAdapterFitNotifier&) {
			return *this;
		}

	public:
		static MSAdapterFitNotifier* getInstance() {
			static MSAdapterFitNotifier inst;
			return &inst;
		}

		void registerListener(MSAdapterListener* l) {
			listener_ = l;
		}

		void complete(unsigned int byteCount) {
			listener_->complete(byteCount);
		}

		void progress(int byteCount) {
			//listener_->progress(byteCount);
		}

	private:
		MSAdapterListener* listener_;
	};

}

#endif /* _INCLUDE_MSADAPTERFITNOTIFIER_HPP_ */
