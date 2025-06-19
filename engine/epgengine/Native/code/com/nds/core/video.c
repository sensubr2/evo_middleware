#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif

#if API >= 40
#include "xtvtypes.h"
#endif

#include "type.h"
#include "apitype.h"
#include "natdata.h"
#include "com_nds.h"

#include "apigui.h"
#include "apigfx.h"
#include "nat.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "applog.h"



#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_VIDEO_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

NATEXPORT void NATCALL Java_com_nds_core_VideoPlane_changeState( NatEnv *env , jclass thisClass, jboolean state )
{
	APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;
	STATUS status =	ERROR;

	EPGE_ENTRY_DBG(("VideoPlane_changeState"));
	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_PLANE;

	if ( state == 0 )
	{
		EPGE_DBG(("VideoPlane_changeState -> Disable"));
		control_info.control_param.enable_plane_info =FALSE;

	} else {
		EPGE_DBG(("VideoPlane_changeState -> Enable"));
		control_info.control_param.enable_plane_info =TRUE;
	}
       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);

	EPGE_EXIT_DBG(("VideoPlane_changeState"));
}

NATEXPORT jboolean NATCALL Java_com_nds_core_VideoPlane_setVideoInputWindow(NatEnv *env , jclass thisClass, jint x, jint y, jint w, jint h )
{
    jboolean rc = (jboolean)0;
    STATUS status =	ERROR;
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;
    BOOLEAN enable_input_window = FALSE;
    BOOLEAN enable_output_window = FALSE;

    EPGE_ENTRY_DBG(("VideoPlane_setVideoInputWindow"));

    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS;
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
        enable_output_window = control_info.control_param.enable_IO_window_info.output_win_enable;

        control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_INPUT_WINDOW;
        control_info.control_param.input_window_info.x = (USHORT)x;
        control_info.control_param.input_window_info.y = (USHORT)y;
        control_info.control_param.input_window_info.width= (USHORT)w;
        control_info.control_param.input_window_info.height= (USHORT)h;
        status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);

            if(status == OK)
                enable_input_window = TRUE;

        EPGE_DBG(("VideoPlane_setVideoInputWindow: Enabling Input Video Window\n"));
        
        if ( status == OK )
        {
            control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
            control_info.control_param.enable_IO_window_info.input_win_enable = enable_input_window;
            control_info.control_param.enable_IO_window_info.output_win_enable = enable_output_window;
            status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
        }
    }
    if ( status == OK )
    {
        rc = (jboolean)1;
    }
    EPGE_DBG(("VideoPlane_setVideoInputWindow -> status = %d", status));
    EPGE_EXIT_DBG(("VideoPlane_setVideoInputWindow"));

    return rc;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_VideoPlane_setVideoOutputWindow(NatEnv *env , jclass thisClass, jint x, jint y, jint w, jint h )
{
	jboolean rc = (jboolean)0;
	STATUS status =	ERROR;
	APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;
    BOOLEAN enable_input_window = FALSE;

	EPGE_ENTRY_DBG(("VideoPlane_setVideoOutputWindow"));

    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS;
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
        enable_input_window = control_info.control_param.enable_IO_window_info.input_win_enable;
    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_OUTPUT_WINDOW;
    	control_info.control_param.output_window_info.x = (USHORT)x;
    	control_info.control_param.output_window_info.y = (USHORT)y;
    	control_info.control_param.output_window_info.width= (USHORT)w;
    	control_info.control_param.output_window_info.height= (USHORT)h;
       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);

    	if ( status == OK )
    	{
	    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
	    	control_info.control_param.enable_IO_window_info.input_win_enable = enable_input_window;
	    	control_info.control_param.enable_IO_window_info.output_win_enable = TRUE;
	        status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    	}
    }

	if ( status == OK )
	{
		rc = (jboolean)NAT_TRUE;
	}
	EPGE_DBG(("VideoPlane_setVideoOutputWindow -> status = %d", status));
	EPGE_EXIT_DBG(("VideoPlane_setVideoOutputWindow"));

	return rc;
}

/*****************************************************************************
*
* Description   : Set the size and position of the Video output Window, and move there in steps:
*                 if the output video window is enabled, move the window linearly from the current
*                 position towards the specified position and size in the specified number of steps
*                 and apply scaling as appropriate.  If the output video window is disabled, just
*                 set the output window coordinates and size.
*
*                 If width and height are 0, the window will be full-screen.
*
* Parameters    : env   java environment
*                 x     horizontal value of top left corner of output window in pixels
*                 y     vertical value of top left corner of output window in pixels
*                 w     width of output window in pixels
*                 h     height of output window in pixels
*                 steps number of steps taken to move the window
*
* Returns       : MC_TRUE if the Window position is valid and output is set, MC_FALSE if the window output could not be set.
*
*****************************************************************************/
NATEXPORT jboolean NATCALL Java_com_nds_core_VideoPlane_moveVideoOutputWindow(NatEnv *env , jclass thisClass, jint x, jint y, jint w, jint h, jint steps )
{
	jboolean rc = NAT_FALSE;
	STATUS status =	ERROR;
	APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;
    BOOLEAN enable_input_window = FALSE;

	EPGE_ENTRY_DBG(("VideoPlane_moveVideoOutputWindow"));

    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS;
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
        enable_input_window = control_info.control_param.enable_IO_window_info.input_win_enable;
    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_MOVE_OUTPUT_WINDOW;
    	control_info.control_param.move_output_window_info.out_win.x = (USHORT)x;
    	control_info.control_param.move_output_window_info.out_win.y = (USHORT)y;
    	control_info.control_param.move_output_window_info.out_win.width= (USHORT)w;
    	control_info.control_param.move_output_window_info.out_win.height= (USHORT)h;
    	control_info.control_param.move_output_window_info.steps= (USHORT)steps;
        status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);

    	if (status == OK)
    	{
        	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
        	control_info.control_param.enable_IO_window_info.input_win_enable = enable_input_window;
        	control_info.control_param.enable_IO_window_info.output_win_enable = TRUE;
            status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    	}
	}

	if (status == OK)
	{
		EPGE_DBG(("VideoPlane_moveVideoOutputWindow -> Window position is set"));
		rc = (jboolean)NAT_TRUE;
	}
	else
	{
		EPGE_DBG(("VideoPlane_moveVideoOutputWindow -> Window position could not be set !"));
	}

	EPGE_EXIT_DBG(("VideoPlane_moveVideoOutputWindow"));

	return rc;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_VideoPlane_setVideoOutputWindowFullScreen( NatEnv *env, jclass thisClass )
{
jboolean rc = NAT_FALSE;
	APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;
	STATUS status =	ERROR;

    EPGE_ENTRY_DBG(("VideoPlane_setVideoOutputWindowFullScreen"));

    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS;
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
    	control_info.control_param.enable_IO_window_info.output_win_enable = FALSE;
       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    }

    if (status == OK)
    {
		rc = (jboolean)NAT_TRUE;
	} else {
		rc = (jboolean)NAT_FALSE;
    }

EPGE_DBG(("VideoPlane_setVideoOutputWindowFullScreen -> status = %d", (rc == NAT_FALSE)? 0 : 1));

    EPGE_EXIT_DBG(("VideoPlane_setVideoOutputWindowFullScreen"));
    return rc;
}


NATEXPORT jboolean NATCALL Java_com_nds_core_VideoPlane_setVideoInputWindowFullScreen( NatEnv *env, jclass thisClass )
{
	jboolean rc = NAT_FALSE;
	APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;
	STATUS status =	ERROR;

    EPGE_ENTRY_DBG(("VideoPlane_setVideoInputWindowFullScreen"));

    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS;
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
    	control_info.control_param.enable_IO_window_info.input_win_enable = FALSE;
        status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    }

    if (status == OK)
    {
		rc = (jboolean)1;
	} else {
		rc = (jboolean)0;
    }

    EPGE_DBG(("VideoPlane_setVideoInputWindowFullScreen -> status = %d", (rc == NAT_FALSE)? 0 : 1));

    EPGE_EXIT_DBG(("VideoPlane_setVideoInputWindowFullScreen"));
    return rc;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_VideoPlane_natGetVideoPlaneState(NatEnv *env , jclass thisClass)
{
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info = {0};

    EPGE_ENTRY_DBG(("VideoPlane_natGetVideoPlaneState"));
    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_ENABLE_STATUS;
    APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    EPGE_DBG(("VideoPlane_natGetVideoPlaneState -> State = %d", control_info.control_param.enable_plane_info));
    EPGE_EXIT_DBG(("VideoPlane_natGetVideoPlaneState"));

    return (control_info.control_param.enable_plane_info);
}

