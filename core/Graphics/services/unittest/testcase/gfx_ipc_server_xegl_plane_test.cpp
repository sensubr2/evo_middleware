#include "stdafx.h"
#include "testcases.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "davinciapi_type.h"
#include "plane.h"
#include "xeglplane.h"

extern "C" 
{
	extern int32_t createXEGLStreamPlane(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane);
	extern int32_t destroyXEGLStreamPlane(DavinciDynamicPlaneNode *plane);
	extern int32_t setXEGLStreamPlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility);
}


struct XEGLPlane 
{
	public:
	XEGLPlane():retSuccess(ERR_DAVINCI_OK), retFailure(ERR_DAVINCI_FAILED), status(CLIENT_ERROR_UNKNOWN)
	{

	}

	~XEGLPlane()
	{
		
	}

	int32_t retSuccess;
	int32_t retFailure, status;
};

/*int32_t createXEGLStreamPlane(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane)*/
/* Create Plane: When all the input params are invalid  */
BMOCK_TEST(XEGLPlane, createXEGLStreamPlaneWithBadParam)
{
	DavinciPlaneParams *planeParams = NULL;
	DavinciDynamicPlaneNode *plane  = NULL;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = createXEGLStreamPlane(planeParams, plane));
	BOOST_CHECK_EQUAL(status,ERR_DAVINCI_BADPARAM);
	BMOCK_VERIFY;
}


BMOCK_TEST(XEGLPlane, createXEGLStreamPlaneWithBadParam1)
{
	DavinciPlaneParams *planeParams = (DavinciPlaneParams*)malloc(sizeof(DavinciPlaneParams));
	DavinciDynamicPlaneNode *plane  = NULL;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = createXEGLStreamPlane(planeParams, plane));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_BADPARAM);
	BMOCK_VERIFY;

	if(NULL != planeParams)
		free(planeParams);
}

BMOCK_TEST(XEGLPlane, createXEGLStreamPlaneWithBadParam2)
{
	DavinciPlaneParams *planeParams = NULL;
	DavinciDynamicPlaneNode *plane  = (DavinciDynamicPlaneNode*)malloc(sizeof(DavinciDynamicPlaneNode));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = createXEGLStreamPlane(planeParams, plane));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_BADPARAM);
	BMOCK_VERIFY;

	if(NULL != plane)
		free(plane);
}

BMOCK_TEST(XEGLPlane, createXEGLStreamPlaneWithValidInput)
{
	DavinciPlaneParams *planeParams = (DavinciPlaneParams*)malloc(sizeof(DavinciPlaneParams));
	DavinciDynamicPlaneNode *plane  = (DavinciDynamicPlaneNode*)malloc(sizeof(DavinciDynamicPlaneNode));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = createXEGLStreamPlane(planeParams, plane));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_FAILED);
	BMOCK_VERIFY;

	if(NULL != planeParams)
		free(planeParams);
	
	if(NULL != plane)
		free(plane);
}


/* int32_t destroyXEGLStreamPlane(DavinciDynamicPlaneNode *plane)*/
BMOCK_TEST(XEGLPlane, destroyXEGLStreamPlaneWithBadParam)
{
	DavinciDynamicPlaneNode *plane  = NULL;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = destroyXEGLStreamPlane(NULL));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_BADPARAM);
	BMOCK_VERIFY;
}

BMOCK_TEST(XEGLPlane, destroyXEGLStreamPlaneWithValidInput)
{
	DavinciDynamicPlaneNode *plane  = (DavinciDynamicPlaneNode*)malloc(sizeof(DavinciDynamicPlaneNode));
	plane->type = PLANE_TYPE_XEGL_STREAM;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = destroyXEGLStreamPlane(plane));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_OK);
	BMOCK_VERIFY;

	if(NULL != plane)
		free(plane);
}

/* int32_t setXEGLStreamPlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility) */
BMOCK_TEST(XEGLPlane, setXEGLStreamPlaneVisibilityWithInvalidPlane)
{
	DavinciDynamicPlaneNode *plane  = NULL;
	
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = setXEGLStreamPlaneVisibility(plane, FALSE));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_BADPARAM);
	BMOCK_VERIFY;
}

BMOCK_TEST(XEGLPlane, setXEGLStreamPlaneVisibilityWithValidInputs)
{
	DavinciDynamicPlaneNode *plane  = (DavinciDynamicPlaneNode*)malloc(sizeof(DavinciDynamicPlaneNode));
	plane->type = PLANE_TYPE_XEGL_STREAM;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = setXEGLStreamPlaneVisibility(plane,FALSE));
	BOOST_CHECK_EQUAL(status, ERR_DAVINCI_OK);
	BMOCK_VERIFY;

	if(NULL != plane)
		free(plane);
}