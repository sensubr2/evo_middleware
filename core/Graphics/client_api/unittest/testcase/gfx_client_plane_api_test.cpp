#include "stdafx.h"
#include "testcases.h"


struct EGLPlane
{
	public:
	EGLPlane():retSuccess(CLIENT_ERROR_OK), retFailure(CLIENT_ERROR_UNKNOWN), status(CLIENT_ERROR_UNKNOWN)
	{

	}

	~EGLPlane()
	{

	}

	int32_t retSuccess;
	int32_t retFailure, status;
};

/* GFX_createPlane(int32_t clientID, const GFXPlaneParams *inputPlaneParams, void **planeHandle, GFXPlaneDescription *outputPlaneDescription)*/

/* Create Plane: When all the input params are invalid  */
BMOCK_TEST(EGLPlane, CreatePlaneWithBadParam)
{
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_createPlane(0, NULL, NULL, NULL));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_BAD_PARAM);
	BMOCK_VERIFY;
}

/* Create Plane: When client is invalid */
BMOCK_TEST(EGLPlane, CreatePlaneInvalidClientID)
{
	GFXPlaneParams inputPlaneParams;
	int32_t clientId = 0;
	void *planeHandle = malloc(sizeof(int));
	GFXPlaneDescription outputPlaneDescription;

	inputPlaneParams.type = GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_createPlane(clientId, &inputPlaneParams, &planeHandle, &outputPlaneDescription));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_BAD_PARAM);
	BMOCK_VERIFY;

	free(planeHandle);
}

BMOCK_TEST(EGLPlane, CreatePlaneInvalidPlaneParamsType)
{
	GFXPlaneParams inputPlaneParams;
	int32_t clientId = 1;
	void *planeHandle = malloc(sizeof(int));
	GFXPlaneDescription outputPlaneDescription;

	inputPlaneParams.type = (GFX_PLANE_TYPE)1 ;

    /* Initialize the GFX client */
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_createPlane(clientId, &inputPlaneParams, &planeHandle, &outputPlaneDescription));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_UNIMPLEMENTED);
	BMOCK_VERIFY;
	free(planeHandle);
}

BMOCK_TEST(EGLPlane, CreatePlaneInvalidPlaneParamsType1)
{
	GFXPlaneParams inputPlaneParams;
	int32_t clientId = 1;
	void *planeHandle = malloc(sizeof(int));
	GFXPlaneDescription outputPlaneDescription;

	inputPlaneParams.type = (GFX_PLANE_TYPE)-1;

    /* Initialize the GFX client */
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_createPlane(clientId, &inputPlaneParams, &planeHandle, &outputPlaneDescription));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_BAD_PARAM);
	BMOCK_VERIFY;
	free(planeHandle);
}

BMOCK_TEST(EGLPlane, CreatePlaneInvalidOutputPlaneDescription)
{
	GFXPlaneParams inputPlaneParams;
	int32_t clientId = 1;
	void *planeHandle = malloc(sizeof(int));

	inputPlaneParams.type = GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE;

    /* Initialize the GFX client */
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_createPlane(clientId, &inputPlaneParams, &planeHandle, NULL));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_BAD_PARAM);
	BMOCK_VERIFY;
	free(planeHandle);
}

BMOCK_TEST(EGLPlane, CreatePlaneInvalidPlaneHandle)
{
	GFXPlaneParams inputPlaneParams;
	int32_t clientId = 1;
	GFXPlaneDescription outputPlaneDescription;

	inputPlaneParams.type = GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE;

    /* Initialize the GFX client */
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_createPlane(clientId, &inputPlaneParams, NULL, &outputPlaneDescription));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_BAD_PARAM);
	BMOCK_VERIFY;
}

BMOCK_TEST(EGLPlane, CreatePlaneValidParams)
{
	GFXPlaneParams inputPlaneParams;
	int32_t clientId = 1;
	void *planeHandle = malloc(sizeof(int));
	GFXPlaneDescription outputPlaneDescription;

	inputPlaneParams.type = GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE;

    /* Initialize the GFX client */
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_createPlane(clientId, &inputPlaneParams, &planeHandle, &outputPlaneDescription));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_OK);
	BMOCK_VERIFY;
	GFX_destroyPlane(clientId, planeHandle);
	free(planeHandle);
}



/*Destroy Plane*/
BMOCK_TEST(EGLPlane, DestroyPlaneWithInvalidClientId)
{
	void *planeHandle = malloc(sizeof(int));
	int32_t clientId = 0;
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_destroyPlane(clientId, planeHandle));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_BAD_PARAM);
	BMOCK_VERIFY;
	free(planeHandle);
}

BMOCK_TEST(EGLPlane, DestroyPlaneWithInvalidPlaneHandle)
{
	void *planeHandle = NULL;
	int32_t clientId = 1;
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_destroyPlane(clientId, planeHandle));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_BAD_PARAM);
	BMOCK_VERIFY;
}

BMOCK_TEST(EGLPlane, DestroyPlaneWithValidParams)
{
	void *planeHandle = malloc(sizeof(int));
	int32_t clientId = 1;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_destroyPlane(clientId, planeHandle));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_OK);
	BMOCK_VERIFY;
	free(planeHandle);
}

/*Show Plane*/
/* int32_t GFX_showPlane(int32_t clientID, void *planeHandle)*/
BMOCK_TEST(EGLPlane, showPlaneInvalidClientId)
{
	int32_t clientId = 0;
	void *planeHandle = malloc(sizeof(int));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_showPlane(0, planeHandle));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_BAD_PARAM);
	BMOCK_VERIFY;
	free(planeHandle);
}

BMOCK_TEST(EGLPlane, showPlaneInvalidPlaneHandle)
{
	int32_t clientId = 1;
	int *planeHandle = NULL;
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_showPlane(1, planeHandle));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_BAD_PARAM);
	BMOCK_VERIFY;
}

BMOCK_TEST(EGLPlane, showPlaneValidParams)
{
	int32_t clientId = 1;
	void *planeHandle = malloc(sizeof(int));
	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_showPlane(1, planeHandle));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_OK);
	BMOCK_VERIFY;
	free(planeHandle);
}

/*Hide Plane*/
BMOCK_TEST(EGLPlane, hidePlaneInValidClientId)
{
	int32_t clientId = 0;
	void *planeHandle = malloc(sizeof(int));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_hidePlane(clientId, planeHandle));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_BAD_PARAM);
	BMOCK_VERIFY;
	free(planeHandle);
}

BMOCK_TEST(EGLPlane, hidePlaneInvalidPlaneHandle)
{
	int32_t clientId = 1;
	int *planeHandle = NULL;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_hidePlane(clientId, planeHandle));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_BAD_PARAM);
	BMOCK_VERIFY;

}

BMOCK_TEST(EGLPlane, hidePlaneValidParams)
{
	int32_t clientId = 1;
	void *planeHandle = malloc(sizeof(int));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = GFX_hidePlane(1, planeHandle));
	BOOST_CHECK_EQUAL(status, CLIENT_ERROR_OK);
	BMOCK_VERIFY;
	free(planeHandle);
}