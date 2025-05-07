#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <grp.h>
#include <strings.h>
#include <cutils/atomic.h>
#include <utils/Errors.h>
#include <binder/IServiceManager.h>
#include <utils/String16.h>
#include <binder/IPCThreadState.h>
#include <binder/ProcessState.h>
#include <utils/Log.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <surfaceflinger/SurfaceComposerClient.h>
#include "blitter.h"
#include <surface.h>
#include "type.h"
#include "hditype.h"
#include "graphics_android_if.h"
#include "cdi.h"

extern "C" int32_t Blitter_GetBlitterDeviceFD(void);
extern "C" int32_t cdisurface_identify(SurfaceList *surfaceList, int surfaceFeature, int32_t width, int32_t height, ViewportInfo *viewport);
extern "C" int32_t cdisurface_publishAll(SurfaceList *surfaceList, ViewportList *viewportList);
extern "C" int32_t surface_getInfo(int32_t fd, uint32_t *pPixelFormats, uint32_t *pClutFormats, 
            Dimension *pMaxDimension, uint32_t *functionalityMask, BOOLEAN *pReadWrite);
android::sp<android::Surface> mSurface;
extern "C" BlitterBufferEx* init_getPointerToBackbuffEx(void);

/*Flags to Control Rendering and Key Handling of Evolution in Multi process Env */
	BOOLEAN fEPGRenderingFlag = FALSE;

extern "C" 
{
     int APIGetRenderingState();
	/* Copy the output of EVO on to android surface for dispaly */
	void BlitBackbufferOnSurface(uint8_t *bckbuffer_data)
	{

        /* APIGetRenderingState returns TRUE if Evolution is active 
           Refresh task is triggered at every 3 ticks 
           when EPG update happens under APP_TASK context Evolution might be active 
           but by the time Referesh task is triggered at 3 ticks interval 
           Evolution might be in-active 
           Under In-active state accessing mSurface leads to crash 
           Hence check in refresh task context as well , is Evoluton active 
           If active copy to backbuffer else return */
           
        if (!APIGetRenderingState())
        {
            LOGE( "BlitBackbufferOnSurface rendering is deactivated ");		
			return;
        }

		if(mSurface->isValid() == false)
		{
			LOGE( "BlitBackbufferOnSurface mSurface is not valid ");		
			return;
		}
		android::Region dirtyRegion;
		android::Rect dirty;
		dirty.left  = 0;
		dirty.top   = 0;
		dirty.right = 1280;
		dirty.bottom= 720;

		if (!dirty.isEmpty()) 
		{
			dirtyRegion.set(dirty);
		}

		android::Surface::SurfaceInfo info;
		if(mSurface.get() != NULL)
		{
			mSurface->lock(&info, &dirtyRegion);
			BlitterOperationList op_list;
			BlitterOperation blit_op;
			BlitterCopyAreaOperation copy_op;
			int bpp = 4;

			copy_op.dst.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
			copy_op.dst.buffer.bitmap.data = (uint8_t *)info.bits;
			copy_op.srcArea.dimension.height =  copy_op.src.buffer.bitmap.dimension.height = copy_op.dst.buffer.bitmap.dimension.height = 720;
			copy_op.srcArea.dimension.width = copy_op.src.buffer.bitmap.dimension.width = copy_op.dst.buffer.bitmap.dimension.width = 1280;
			copy_op.src.buffer.bitmap.numBytesPerLine = copy_op.dst.buffer.bitmap.numBytesPerLine = 1280*bpp;
			copy_op.src.buffer.bitmap.pixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT;//PIXEL_FORMAT_ABGR_8888_PACKED_PREMULT;
			copy_op.dst.buffer.bitmap.pixelFormat = PIXEL_FORMAT_ABGR_8888_PACKED_PREMULT;
			copy_op.src.buffer.bitmap.clut = copy_op.dst.buffer.bitmap.clut = NULL;
			copy_op.src.buffer.bitmap.clutPixelFormat = copy_op.dst.buffer.bitmap.clutPixelFormat = 0;

			copy_op.dstPosition.x = 0;
			copy_op.dstPosition.y = 0;

			copy_op.src.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
			copy_op.src.buffer.bitmap.data = (uint8_t *)bckbuffer_data;
			copy_op.srcArea.position.x = 0;
			copy_op.srcArea.position.y = 0;
			copy_op.globalBlendingFactor = 0xFF;

			blit_op.operation = BLITTER_OPERATION_COPY_AREA;
			blit_op.parameters = (void *)&copy_op;

			op_list.operationList = &blit_op;
			op_list.operationListLength = 1;

			if( ioctl(Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &op_list) < 0 )
			{
				DBG((CVR_ERR, MOD_DAL,"copy_blt: BLITTER_EXECUTE_OPERATION_LIST failed: %d\n", errno));
				return;
			}


			mSurface->unlockAndPost();

		}
		else
		{
			DBG((CVR_ERR, MOD_DAL,"mSurface is NULL!! APP exited"));
		}
	}
	int32_t openBlitterDevice(void)
	{

		/*Getting Blitter fd from Contig Wrapper*/
		/* Note: Currently it is opened in share mode , that is EVO and Android process 
		   uses it in share mode , once CDI Spec gets approved Blitter handling 
		   can be changed accordingly 
		   Blitter device is opened with the help of Wrapper device */
		int blitterFd = 0;
	    int cwrapper_fd = open(CONTIG_WRAPPER_PATH, O_RDWR);
	    if(cwrapper_fd < 0)
		{     
		    DBG((CVR_ERR, MOD_DAL,"openBlitterDevice cwrapper_fd is NULL!!"));
	        return blitterFd;
	    }

		blitterFd = ioctl(cwrapper_fd,CONTIG_WRAPPER_GET_BLITTER_FD);
		DBG((CVR_ERR, MOD_DAL,"openBlitterDevice blitterFd is %d \n",blitterFd));
	    return blitterFd;
	}

    /* Graphics surfaces are opened and manged by Surface Flinger 
       EVO needs only Iframe surface , since all othere 
       surafces are already opened , only Iframe surfce is opened 
       Since Openining a opened surafce is not allowed as per CDI */
	int32_t cdisurface_getAllSurfacesCapabilities(SurfaceList *surfaceList)
	{
	    int32_t retval = ERR_DAVINCI_OK;
	    uint8_t i = 0;
	    char surfaceName[NDS_MAX_DEV_LENGTH] = {0};
	    uint32_t pixelFormats = 0, clutFormats = 0, functionalityMask = 0; 
	    Dimension maxDimension = {0,0};
	    BOOLEAN readwrite = FALSE;
		int32_t fd = CDI_INVALID_SURFACE;
	    DBG((CVR_MJR, MOD_DAL, ">>"));
	    if (surfaceList == NULL)
	    {
	        DBG((CVR_ERR, MOD_DAL, "surfaceList is NULL  ERR_DAVINCI_BADPARAM"));
	        return ERR_DAVINCI_BADPARAM;
	    }
	    surfaceList->size = 0;
		/*Only I-Frame Capabilities are Provided, Magic numbers needs 
		to be replaced, currently surafce 7 is for Iframe*/
	        
        sprintf(surfaceName, "%s%u", SURFACE_PATH_X, 7);

        fd = open(surfaceName, O_RDWR);
        DBG((CVR_MJR, MOD_DAL, "open(%s) - O_RDWR",surfaceName));
        if(fd == CDI_INVALID)
        {
            DBG((CVR_ERR, MOD_DAL, "Failed to open surface %d retval=%d",i,retval));
            return ERR_DAVINCI_FAILED;
        }

        retval = surface_getInfo(fd, &pixelFormats, &clutFormats,
                &maxDimension, &functionalityMask, &readwrite);
                
        if(retval != CDI_OK)
        {
            DBG((CVR_FTL, MOD_DAL, "Failed to get CAPS: %s, error:0x%x \n",surfaceName,retval));
            close(fd);
            return ERR_DAVINCI_FAILED;
        }

        surfaceList->surface[surfaceList->size].id = 7;
        strcpy(surfaceList->surface[surfaceList->size].path, surfaceName);
        surfaceList->surface[surfaceList->size].fd = fd;
        surfaceList->surface[surfaceList->size].functionalityMask = functionalityMask;
        surfaceList->surface[surfaceList->size].maxWidth = maxDimension.width;
        surfaceList->surface[surfaceList->size].maxHeight = maxDimension.height;

        surfaceList->size ++;
	    
	    if (surfaceList->size == 0)
	    {
	        DBG((CVR_FTL, MOD_DAL, "<<No valid surfaces present. None of the surfaces could be opened"));
	        return ERR_DAVINCI_FAILED; /* No valid surfaces present */
	    }
	    else
	    {
	        DBG((CVR_MJR, MOD_DAL, "<<%d surfaces were opened\n", surfaceList->size));
	        return ERR_DAVINCI_OK;
	    }
	}

    /* Identify Iframe surface and publish it 
	   Since viewport and Gfx surfaces are owened by Surafce Flinger 
	   EVO dont have to open configure close Blender , viewport and Gfx surfaces*/
	int32_t identifyGfxSurfacesAndGfxViewports()
	{
		int32_t ret = ERR_DAVINCI_OK;
	   	SurfaceList surfaceList = {0};
		ret = cdisurface_getAllSurfacesCapabilities(&surfaceList);
		ret = cdisurface_identify(&surfaceList, SURFACE_FEATURE_IFRAME, SURFACE_IFRAME_HD_WIDTH, SURFACE_IFRAME_HD_HEIGHT, NULL);
		ret = cdisurface_publishAll(&surfaceList, NULL);
	    return ret;
	}

	/* Flag is set by Android indicating Evolution is active and 
	   EPG output should be composed and fed to surface flinger for display 
	   This API is called through Binder interface */
	void APIEnableRendering()
	{
		fEPGRenderingFlag = TRUE;
/* Update the display with current EPG contents */
		if((init_getPointerToBackbuffEx()->type)==BLITTER_BUFFER_TYPE_EX_BITMAP)
			BlitBackbufferOnSurface((init_getPointerToBackbuffEx()->buffer.bitmap.data));
	}
	/* Flag is set by Android indicating Evolution is in-active and 
	   EPG output should not be composed and fed to surface flinger for display 
	   This API is called through Binder interface */
	void APIDisableRendering()
	{
		fEPGRenderingFlag = FALSE;
	}
    /* Return state indicating active/inactive state of Evolution Process */
	int APIGetRenderingState()
	{
		return fEPGRenderingFlag;
	}

}
