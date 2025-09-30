#pragma once

#include "messageSM.h"

namespace xArchiver {

	class UploadModel;
	class UploadView;

	class DownloadController : public XarchiverController {
	public:
		DownloadController(UploadModel& model, UploadView& view);

	};
}