#include "davinciapi.h"
#include "davinciapi_type.h"

#define ENABLE_DBG
#define ENABLE_ERR

#ifdef ENABLE_DBG
#define DBG_DCM(MSG)				printf("[Durai]%s:%d>",__FUNCTION__,__LINE__);printf MSG ;printf("\n");
#else
#define DBG_DCM(MSG)
#endif

#ifdef ENABLE_ERR
#define ERR_DCM(MSG)				printf("[Durai]%s:%d>ERR ",__FUNCTION__,__LINE__);printf MSG ;printf("\n");
#else
#define ERR_DCM(MSG)
#endif

//GraphicsPlaneInit()
void PlaneTestFunction ( LONG rgbaParam )
{
    //ConfigureWaterMark()
    DavinciPlaneParams plane_params = {0};
    DavinciCanvas              *destCanvas;    /* destination canvas */
    USHORT cur_osd_width;
    USHORT cur_osd_height;
    STATUS davinci_status = ERR_DAVINCI_FAILED;
    void *plane_ID  = NULL;
    LONG    rect_x, rect_y, rect_h, rect_w,
			canvas_x_axis=0,canvas_y_axis=0;
	ULONG rgba = rgbaParam;

    /* InitGraphicsPlaneParams */
    cur_osd_width = APIDavinci_GetCurrentOSDWidth();
    cur_osd_height = APIDavinci_GetCurrentOSDHeight();

    DBG_DCM(("cur_osd_width[%u]cur_osd_height[%u]",cur_osd_width, cur_osd_height ));

    do
    {
        plane_params.size.width = cur_osd_width;//TODO check
        plane_params.size.height = cur_osd_height;
        plane_params.inputWindow.width = cur_osd_width;
        plane_params.inputWindow.height = cur_osd_height;

        plane_params.outputWindow.width = cur_osd_width;//TODO check
        plane_params.outputWindow.height = cur_osd_height;

        plane_params.zOrder = DAVINCI_APP_ZORDER_EPG;
        plane_params.visible = TRUE;
        plane_params.globalAlpha = 255;
        plane_params.type = PLANE_TYPE_SURFACE;
        plane_params.name = (UBYTE *)"RWM_ONSCREEN_PLANE";
        plane_params.appID = (void *)DAVINCI_APP_ID_EPG;

        davinci_status = APIDavinci_CreatePlane(&plane_params, &plane_ID);
        if (ERR_DAVINCI_OK != davinci_status)
        {
            ERR_DCM(("APIDavinci_CreatePlane Failed status =0x%X",davinci_status));
            break;
        }
        else
        {
            DBG_DCM(("APIDavinci_CreatePlane Success plane_ID =0x%X\n",plane_ID));
        }

        /* sets plane visibility */
        davinci_status = APIDavinci_SetVisibility(plane_ID, TRUE);
        if (ERR_DAVINCI_OK != davinci_status)
        {
            ERR_DCM(("APIDavinci_SetVisibility Failed status =0x%X",davinci_status));
            break;
        }
        else
        {
            DBG_DCM(("APIDavinci_SetVisibility Success plane_ID =0x%X\n",plane_ID));
        }

        davinci_status = APIDavinci_CreateCanvas((UBYTE *)plane_params.name, canvas_x_axis, canvas_y_axis,
                                        cur_osd_width, cur_osd_height, &destCanvas);
        if (ERR_DAVINCI_OK != davinci_status)
        {
            ERR_DCM(("APIDavinci_CreateCanvas Failed status =0x%X",davinci_status));
            break;
        }
        else
        {
            DBG_DCM(("APIDavinci_CreateCanvas Success plane[%s]destCanvas=0x%X\n",(UBYTE *)plane_params.name, destCanvas));
        }

        davinci_status = APIDavinci_SetBrushColorRGBA(destCanvas, rgba);
        if (ERR_DAVINCI_OK != davinci_status)
        {
            ERR_DCM(("APIDavinci_SetBrushColorRGBA Failed status =0x%X",davinci_status));
            break;
        }
        else
        {
            DBG_DCM(("APIDavinci_SetBrushColorRGBA Success color =0x%X\n",rgba));
        }
        
        rect_h = cur_osd_height/4;
        rect_w = cur_osd_width/4;

        rect_x = ( cur_osd_width/2 ) - (rect_w/2);
        rect_y = ( cur_osd_height/2 ) - (rect_h/2);

/*        rect_h = cur_osd_height;
        rect_w = cur_osd_width;

        rect_x = 0;
        rect_y = 0;
*/
        davinci_status = APIDavinci_FillRect( destCanvas, rect_x, rect_y, rect_w, rect_h );
        if (ERR_DAVINCI_OK != davinci_status)
        {
            ERR_DCM(("APIDavinci_FillRect Failed status =0x%X",davinci_status));
            break;
        }
        else
        {
            DBG_DCM(("APIDavinci_FillRect Success rect_x[%u], rect_y[%u], rect_h[%u], rect_w[%u]\n",rect_x, rect_y, rect_h, rect_w));
        }
    }while (0);
}

