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

void ImageTestFunction_WM_ip_Plane(UBYTE *FileNameParam )
{
    STATUS status = ERROR;
    UBYTE    *ByteArray = NULL;
    UBYTE   *FileName = FileNameParam;
    void    *file = NULL;
    ULONG   filesize = 446655,
            CanvasWidth = 0,
            CanvasHeight = 0;
    DavinciCanvas *ImageCanvas = NULL,
                    *OnscreenCanvas = NULL;
    UBYTE * PlaneName = "DCM_PLANE";
    void    *plane_ID = NULL;

    DBG_DCM(("Entry [%s]",FileName));

    do
    {
        file = fopen( FileName, "r" );

        if ( file == NULL )
        {
            ERR_DCM(("Fopen Failed [%s]",FileName));
            break;
        }
        DBG_DCM(("Fopen Success [%s]file[%x]",FileName, file));
        if ( 0 != fseek(file, 0L, SEEK_END) )
        {


            ERR_DCM(("fseek Failed SEEK_END [%s]",FileName));
            break;
        }
        if ( -1 == ( filesize = ftell(file)))
        {
            ERR_DCM(("ftell Failed [%s]",FileName));
            break;
        }
        if ( 0 != fseek(file, 0L, SEEK_SET) )
        {


            ERR_DCM(("fseek Failed SEEK_SET [%s]",FileName));
            break;
        }

        DBG_DCM(("File[%s]filesize[%lu]",FileName, filesize));

        ByteArray = malloc ( filesize );

        if ( NULL == ByteArray )
        {
            ERR_DCM(("Malloc Failed [%lu]",filesize));
            break;
        }

        TestCreatePlane ( PlaneName,&plane_ID);
        DBG_DCM(("PlaneName[%s]plane_ID[%lu]",PlaneName, plane_ID));

        if ( 0 < fread ( ByteArray, filesize,1, file ) )
        {
            //read success
            DBG_DCM(("Fread Success [%lu]",filesize));
            ULONG time_taken = OSTimeGet();

            status  = APIDavinci_CreateCanvasFromImageData(PlaneName/*"DYNAMIC_MEMORY"*/, ByteArray, filesize, &ImageCanvas);
            time_taken = OSTimeGet() - time_taken;

            if(status == OK)
            {
                DBG_DCM(("APIDavinci_CreateCanvasFromImageData PlaneName[%s] Success [0x%X]time_taken[%lu]",PlaneName,ImageCanvas, time_taken));
                time_taken = OSTimeGet();

                status = APIDavinci_GetRealCanvasDimensions(ImageCanvas, &CanvasWidth, &CanvasHeight);
                time_taken = OSTimeGet() - time_taken;

                DBG_DCM(("APIDavinci_GetRealCanvasDimensions CanvasWidth[%u]CanvasHeight[%u]status[%u]time_taken[%lu]",CanvasWidth, CanvasHeight, status, time_taken));

                time_taken = OSTimeGet();

                status |= APIDavinci_CreateCanvas(PlaneName/*"VISIBLE_SCREEN"*/, 0, 0, CanvasWidth ,CanvasHeight , &OnscreenCanvas);
                time_taken = OSTimeGet() - time_taken;

                if(status == OK)
                {
                    DBG_DCM(("APIDavinci_CreateCanvas VISIBLE_SCREEN Success [0x%X]time_taken[%lu]",OnscreenCanvas, time_taken));
                    time_taken = OSTimeGet();

                    status = APIDavinci_Blit( OnscreenCanvas, 0,
                                            0,
                                            CanvasWidth,
                                            CanvasHeight,
                                            ImageCanvas, 0,
                                            0,
                                            CanvasWidth,
                                            CanvasHeight,
                                            0,
                                            0);
                    time_taken = OSTimeGet() - time_taken;

                    if(status == OK)
                    {
                        DBG_DCM(("APIDavinci_Blit Success time_taken[%lu]", time_taken));
                    }
                    else
                    {
                        ERR_DCM(("APIDavinci_Blit Failed status[%u]", status));
                    }
                }
                else
                {
                    ERR_DCM(("APIDavinci_CreateCanvas VISIBLE_SCREEN Failed [0x%X]status[%u]",OnscreenCanvas, status));

                    if(OnscreenCanvas != NULL)
                    {
                        APIDavinci_DestroyCanvas(&OnscreenCanvas);
                    }

                    if(ImageCanvas != NULL)
                    {
                        APIDavinci_DestroyCanvas(&ImageCanvas);
                    }
                    OnscreenCanvas = NULL;
                    ImageCanvas   = NULL;
                }
            }
            else
            {
                ERR_DCM(("APIDavinci_CreateCanvasFromImageData DYNAMIC_MEMORY Failed [0x%X]",status));
            }
        }
        else
        {
            ERR_DCM(("Fread Failed [%lu]",filesize));
        }
    }while ( 0 );

    if ( file )
        fclose(file);

    if ( ByteArray )
        free (ByteArray);
    ByteArray = NULL;
}

void TestCreatePlane ( UBYTE *PlaneName, void **plane_ID)
{
    DavinciPlaneParams plane_params = {0};
    USHORT cur_osd_width;
    USHORT cur_osd_height;
    STATUS davinci_status = ERR_DAVINCI_FAILED;
    LONG    rect_x, rect_y, rect_h, rect_w,
            canvas_x_axis=0,canvas_y_axis=0;

    /* InitGraphicsPlaneParams */
    cur_osd_width = APIDavinci_GetCurrentOSDWidth();
    cur_osd_height = APIDavinci_GetCurrentOSDHeight();

    DBG_DCM(("cur_osd_width[%u]cur_osd_height[%u]",cur_osd_width, cur_osd_height ));

    do
    {
        plane_params.size.width = cur_osd_width;
        plane_params.size.height = cur_osd_height;
        plane_params.inputWindow.width = cur_osd_width;
        plane_params.inputWindow.height = cur_osd_height;

        plane_params.outputWindow.width = cur_osd_width;
        plane_params.outputWindow.height = cur_osd_height;

        plane_params.zOrder = DAVINCI_APP_ZORDER_EPG;
        plane_params.visible = TRUE;
        plane_params.globalAlpha = 255;
        plane_params.type = PLANE_TYPE_SURFACE;
        plane_params.name = (UBYTE *)PlaneName;//"WM_ONSCREEN_PLANE";
        plane_params.appID = (void *)DAVINCI_APP_ID_EPG;

        davinci_status = APIDavinci_CreatePlane(&plane_params, plane_ID);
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
        davinci_status = APIDavinci_SetVisibility(*plane_ID, TRUE);
        if (ERR_DAVINCI_OK != davinci_status)
        {
            ERR_DCM(("APIDavinci_SetVisibility Failed status =0x%X",davinci_status));
            break;
        }
        else
        {
            DBG_DCM(("APIDavinci_SetVisibility Success plane_ID =0x%X\n",plane_ID));
        }
    }while ( 0 );
}


