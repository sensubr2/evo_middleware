#pragma once
#include "stdafx.h"

using namespace xArchiver;

struct ControllerTester {
	ControllerTester() {
		BMOCK_EXPECT(pm = new UploadModel()); 
		BMOCK_EXPECT(pv = new UploadView(NULL, NULL));

		BMOCK_REPLAY;

		BOOST_CHECK_NO_THROW(pModel = new UploadModel());
		BOOST_CHECK_NO_THROW(pView = new UploadView(NULL, NULL));

		BMOCK_VERIFY;

	}

	~ControllerTester() {
		BMOCK_EXPECT(delete pv);
		delete pm;

		BMOCK_REPLAY;

		BOOST_CHECK_NO_THROW(delete pView);
		BOOST_CHECK_NO_THROW(delete pModel);

		BMOCK_VERIFY;
	}

	UploadModel* pm;
	UploadView* pv;

	UploadModel* pModel;
	UploadView* pView;
};
