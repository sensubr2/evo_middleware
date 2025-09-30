#pragma once

#include "messageSM.h"

namespace xArchiver {

	class UploadModel;

	class UploadRequestController : public XarchiverController {
	public:
		UploadRequestController(UploadModel& model, UploadView& view);
	};

}
