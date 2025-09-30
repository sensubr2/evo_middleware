#pragma once

#include "messageSM.h"
#include "uploadModel.h"
#include "uploadView.h"

namespace xArchiver {

	class UploadModel;

	class XarchiverController : public MessageSM {
	public:
		XarchiverController(MessageState& initState, UploadModel& model, UploadView& view) :
		MessageSM(initState), model_(model), view_(view) {
		}

		UploadModel& getModel() {
			return model_;
		}

		UploadView& getView() {
			return view_;
		}

	private:
		UploadModel& model_;
		UploadView& view_;
	};

};
