#ifndef _INCLUDE_IMPEXPFITNOTIFIER_HPP_
#define _INCLUDE_IMPEXPFITNOTIFIER_HPP_

#include "ImpExpAdapter.hpp"

namespace NDS_NS {

	class ImpExpFitNotifier {
	private:
		ImpExpFitNotifier () {}
		ImpExpFitNotifier(const ImpExpFitNotifier&) {}
		ImpExpFitNotifier& operator=(const ImpExpFitNotifier&) {
			return *this;
		}

	public:
		static ImpExpFitNotifier* getInstance() {
			static ImpExpFitNotifier inst;
			return &inst;
		}

		void registerListener(ImpExpListener* l) {
			listener_ = l;
		}

		void postProcessComplete() {
			static ImpExpEvent ev = {IE_EVT_POSTPROCESS_COMPLETE, 0};
			listener_->notify(ev);
		}

	private:
		ImpExpListener* listener_;

	};

}

#endif /* _INCLUDE_IMPEXPFITNOTIFIER_HPP_ */
