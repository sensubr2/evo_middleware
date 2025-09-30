#pragma once

#include "xarController.h"

namespace xArchiver {

	class UploadModel;
	class UploadView;

	class UploadController : public XarchiverController {
	public:
		UploadController(UploadModel& model, UploadView& view);
	};

}
