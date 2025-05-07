#include "stdafx.h"
#include "testcases.h"
extern "C" 
{
	extern BOOLEAN succ_flag;
}

struct EGLPlane 
{
	public:
	EGLPlane():retSuccess(CLIENT_ERROR_OK), retFailure(CLIENT_ERROR_UNKNOWN), status(CLIENT_ERROR_UNKNOWN), gfxStatusSuccess(TRUE), gfxStatusFailure(FALSE)
	{

	}

	~EGLPlane()
	{
		
	}

	int32_t retSuccess;
	int32_t retFailure, status;
	BOOLEAN gfxStatusSuccess, gfxStatusFailure;

};

/*SYSTEM_STATUS DavinciService_createPlane(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)*/
/* Create Plane: When all the input params are invalid  */
BMOCK_TEST(EGLPlane, CreatePlaneWithBadParam)
{
	uint8_t *payload = NULL;
	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE) - 1 ;
	IPCUtil_Message *msg = NULL;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_createPlane(payload, payloadSize, msg));
	BOOST_CHECK_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_PARAMETER);
	BMOCK_VERIFY;

	if(NULL != msg)
		free(msg);
}

BMOCK_TEST(EGLPlane, CreatePlaneWithInvalidPayload)
{
	uint8_t *payload = NULL;
	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE);
	IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));

	succ_flag = TRUE;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_createPlane(payload, payloadSize, msg));
	//BOOST_CHECK_EQUAL(status, CLIENT_ERROR_UNKNOWN);
	BOOST_CHECK_EQUAL(succ_flag, gfxStatusFailure);
	BMOCK_VERIFY;

	if(NULL != msg)
	{
		IPCUtil_FreeMessage(msg);
		free(msg);
	}
}

BMOCK_TEST(EGLPlane, CreatePlaneWithInvalidPayloadSize)
{
	uint8_t *payload = (uint8_t*)malloc(sizeof(uint8_t));
	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE) - 1;
	IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_createPlane(payload, payloadSize, msg));
	//BOOST_CHECK_EQUAL(status, CLIENT_ERROR_UNKNOWN);
	BOOST_CHECK_EQUAL(succ_flag, gfxStatusFailure);
	BMOCK_VERIFY;

	if(NULL != msg)
	{
		IPCUtil_FreeMessage(msg);
		free(msg);
	}

	if(NULL != payload)
		free(payload);
}

BMOCK_TEST(EGLPlane, CreatePlaneWithInValidPlaneType)
{
	int32_t handle;
	GFX_IPC_FN_TYPE_CREATE_PLANE *input = NULL;	

	input = (GFX_IPC_FN_TYPE_CREATE_PLANE *)malloc(sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE));

	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE);
	IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));

	createNewClient(&handle);

	input->clientID  = handle;
	input->planeType = GFX_IPC_PLANE_TYPE_2D_BUFFER;	

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_createPlane((uint8_t *)input, payloadSize, msg));
	BOOST_CHECK_EQUAL(succ_flag, gfxStatusFailure);
	BMOCK_VERIFY;
	
    DavinciService_destroyClient(handle,TRUE);

	if(NULL != msg)
	{
		IPCUtil_FreeMessage(msg);
		free(msg);
	}

	if(NULL != input)
		free(input);
}

BMOCK_TEST(EGLPlane, CreatePlaneWithInValidPlaneType1)
{
	int32_t handle;
	GFX_IPC_FN_TYPE_CREATE_PLANE *input = NULL;	

	input = (GFX_IPC_FN_TYPE_CREATE_PLANE *)malloc(sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE));

	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE);
	IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));

	createNewClient(&handle);

	input->clientID  = handle;
	input->planeType = GFX_PLANE_TYPE_CLIENT_MAX;	

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_createPlane((uint8_t *)input, payloadSize, msg));
	BOOST_CHECK_EQUAL(succ_flag, gfxStatusFailure);
	BMOCK_VERIFY;

	DavinciService_destroyClient(handle,TRUE);

	if(NULL != msg)
	{
		IPCUtil_FreeMessage(msg);
		free(msg);
	}

	if(NULL != input)
		free(input);
}

BMOCK_TEST(EGLPlane, CreatePlaneWithValidInputs)
{
	int32_t handle;
	GFX_IPC_FN_TYPE_CREATE_PLANE *input = NULL;	

	input = (GFX_IPC_FN_TYPE_CREATE_PLANE *)malloc(sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE));

	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE);
	IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));

	createNewClient(&handle);

	input->clientID  = handle;
	input->planeType = GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE;	

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_createPlane((uint8_t *)input, payloadSize, msg));
	BOOST_CHECK_EQUAL(succ_flag, gfxStatusSuccess);
	BMOCK_VERIFY;

	DavinciService_destroyClient(handle,TRUE);

	if(NULL != msg)
	{
		IPCUtil_FreeMessage(msg);
		free(msg);
	}

	if(NULL != input)
		free(input);
}


/*SYSTEM_STATUS DavinciService_destroyPlane(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)*/
/* Destroy Plane: When all the input params are invalid  */
BMOCK_TEST(EGLPlane, DestroyPlaneWithBadParam)
{
	uint8_t *payload = NULL;
	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_DESTROY_PLANE) - 1 ;
	IPCUtil_Message *msg = NULL;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_destroyPlane(payload, payloadSize, msg));
	BOOST_CHECK_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_PARAMETER);
	BMOCK_VERIFY;


	if(NULL != msg)
	{
		IPCUtil_FreeMessage(msg);
		free(msg);
	}
}
#if 1
BMOCK_TEST(EGLPlane, DestroyPlaneWithInvalidPayload)
{
	uint8_t *payload = NULL;
	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_DESTROY_PLANE);
	IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_destroyPlane(payload, payloadSize, msg));
	BOOST_CHECK_EQUAL(succ_flag, gfxStatusFailure);
	BMOCK_VERIFY;

	if(NULL != msg)
	{
		IPCUtil_FreeMessage(msg);
		free(msg);
	}
}

BMOCK_TEST(EGLPlane, DestroyPlaneWithInvalidPayloadSize)
{
	uint8_t *payload = (uint8_t*)malloc(sizeof(uint8_t));
	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_DESTROY_PLANE) - 1;
	IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_destroyPlane(payload, payloadSize, msg));
	BOOST_CHECK_EQUAL(succ_flag, gfxStatusFailure);
	BMOCK_VERIFY;

	if(NULL != msg)
	{
		IPCUtil_FreeMessage(msg);
		free(msg);
	}

	if(NULL != payload)
		free(payload);
}

BMOCK_TEST(EGLPlane, DestroyPlaneWithValidInputs)
{
	int32_t handle;
	int32_t status;
	GFX_IPC_FN_TYPE_CREATE_PLANE *input = NULL;	
	input = (GFX_IPC_FN_TYPE_CREATE_PLANE *)malloc(sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE));
	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE);
	IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));
	createNewClient(&handle);
	input->clientID  = handle;
	input->planeType = GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE;	
	status = DavinciService_createPlane((uint8_t *)input, payloadSize, msg);
	if (status == SYSTEMUTIL_STATUS_OK)
	{
		GFX_IPC_FN_TYPE_DESTROY_PLANE *input = NULL;	
		input = (GFX_IPC_FN_TYPE_DESTROY_PLANE *)malloc(sizeof(GFX_IPC_FN_TYPE_DESTROY_PLANE));

		uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_DESTROY_PLANE);
		IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));
		
		input->clientID = handle;

		BMOCK_REPLAY;
		BOOST_CHECK_NO_THROW(status = DavinciService_destroyPlane((uint8_t *)input, payloadSize, msg));
		BOOST_CHECK_EQUAL(succ_flag, gfxStatusSuccess);
		BMOCK_VERIFY;

		if(NULL != msg)
		{
			IPCUtil_FreeMessage(msg);
			free(msg);
		}

		if(NULL != input)
			free(input);
	}

	DavinciService_destroyClient(handle,TRUE);
	if(NULL != msg)
		{
			IPCUtil_FreeMessage(msg);
			free(msg);
		}

		if(NULL != input)
			free(input);
}

/*SYSTEM_STATUS DavinciService_setPlaneVisibility(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)*/
/* setPlaneVisibility Plane: When all the input params are invalid  */
BMOCK_TEST(EGLPlane, SetPlaneVisibilityWithBadParam)
{
	uint8_t *payload = NULL;
	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY) - 1 ;
	IPCUtil_Message *msg = NULL;

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_setPlaneVisibility(payload, payloadSize, msg));
	BOOST_CHECK_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_PARAMETER);
	BMOCK_VERIFY;

	if(NULL != msg)
	{
		IPCUtil_FreeMessage(msg);
		free(msg);
	}
}

BMOCK_TEST(EGLPlane, SetPlaneVisibilityWithInvalidPayload)
{
	uint8_t *payload = NULL;
	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY);
	IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_setPlaneVisibility(payload, payloadSize, msg));
	BOOST_CHECK_EQUAL(succ_flag, gfxStatusFailure);
	BMOCK_VERIFY;

	if(NULL != msg)
	{
		IPCUtil_FreeMessage(msg);
		free(msg);
	}
}

BMOCK_TEST(EGLPlane, SetPlaneVisibilityWithInvalidPayloadSize)
{
	uint8_t *payload = (uint8_t*)malloc(sizeof(uint8_t));
	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY) -1 ;
	IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));

	BMOCK_REPLAY;
	BOOST_CHECK_NO_THROW(status = DavinciService_setPlaneVisibility(payload, payloadSize, msg));
	BOOST_CHECK_EQUAL(succ_flag, gfxStatusFailure);
	BMOCK_VERIFY;

	if(NULL != msg)
	{
		IPCUtil_FreeMessage(msg);
		free(msg);
	}
	if(NULL != payload)
		free(payload);
}

BMOCK_TEST(EGLPlane, SetPlaneVisibilityWithValidInputs)
{
	int32_t handle;
	int32_t status;
	GFX_IPC_FN_TYPE_CREATE_PLANE *input = NULL;	
	input = (GFX_IPC_FN_TYPE_CREATE_PLANE *)malloc(sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE));
	uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE);
	IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));
	createNewClient(&handle);
	input->clientID  = handle;
	input->planeType = GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE;	
	status = DavinciService_createPlane((uint8_t *)input, payloadSize, msg);
	if (status == SYSTEMUTIL_STATUS_OK)
	{
		GFX_IPC_FN_TYPE_DESTROY_PLANE *input = NULL;	
		input = (GFX_IPC_FN_TYPE_DESTROY_PLANE *)malloc(sizeof(GFX_IPC_FN_TYPE_DESTROY_PLANE));	
		input->clientID = handle;

		uint32_t payloadSize = sizeof(GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY);
		IPCUtil_Message *msg = (IPCUtil_Message*)malloc(sizeof(IPCUtil_Message));

		BMOCK_REPLAY;
		BOOST_CHECK_NO_THROW(status = DavinciService_setPlaneVisibility((uint8_t *)input, payloadSize, msg));
		BOOST_CHECK_EQUAL(succ_flag, gfxStatusSuccess);
		BMOCK_VERIFY;

		if(NULL != msg)
		{
			IPCUtil_FreeMessage(msg);
			free(msg);
		}

		if(NULL != input)
			free(input);
	}
	DavinciService_destroyClient(handle,TRUE);
	if(NULL != msg)
		{
			IPCUtil_FreeMessage(msg);
			free(msg);
		}

		if(NULL != input)
			free(input);
}
#endif