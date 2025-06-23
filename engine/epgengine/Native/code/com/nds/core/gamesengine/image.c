#include "type.h"

#ifdef FEATURE_GAMESENGINE
#include <string.h>
#include <stdio.h>
#include <stdarg.h>


#include "vm_defs.h"

#include "mchai.h"
#include "load.h"
#include "nat.h"
#include "platform.h"

#include "apitype.h"
#include "nds_comm.h"

#include "image.h"
#include "collision.h"
#include "applog.h"

#define BLIT_COPY_MODE	4
#define BLIT_COPY_PARAM 0

/*Prototype*/
static void ImageFinalizer(void* env, jobject thisImg);

static void ImageFinalizer(void* env, jobject thisImg)
{
	GESTATUS errorVal = ERROR_OK;
	Image* pImage = GET_NATIVE_OBJECT(env, thisImg);
	DEBUG_INFO(("Image finalizer!"));

	errorVal = ImageModifyCount(pImage, FALSE);
	if(errorVal == ERROR_OK)
	{
		switch(errorVal)
		{
			case ERROR_OK:
				break;

			default:
				DEBUG_ERROR(("Image count not getting modified.(%d)", errorVal));
				break;
		}
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Image_constructor__Lcom_nds_core_CoreFile_2I(NatEnv *env, jobject THIS, jobject imageFile, jint jImageID)
{
	Image* pImage = NULL;
	void* pImageData = NULL;
	GESTATUS errorMsg = ERROR_OK;
	ULONG imageLen = 0;

	coreFileGetData(imageFile, (UBYTE**)&pImageData, &imageLen);
	if((pImageData == NULL) || (imageLen == 0))
	{
		errorMsg = ERROR_NULLPTR;
		DEBUG_ERROR(("Image is empty."));
		RaiseGamesEngineException(errorMsg);
	}
	else
	{
		errorMsg = CreateImage(pImageData, imageLen, &pImage, (ULONG)jImageID);
		if(errorMsg != ERROR_OK)
		{
			DEBUG_ERROR(("[GE]Image.createImage. Cant create image from corefile"));
			RaiseGamesEngineException(errorMsg);
		}
		else
		{
			/* TODO: Ensure that images are not created over and over again when its the same image.
			* DEBUG_PLAIN(("Created an image with the ID: %d!",pImage->ID));*/
			SET_NATIVE_OBJECT( env, THIS, pImage);
		    	uChaiSetFinalizeCallback( env, THIS, ImageFinalizer);
		}
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Image_constructor__Lcom_nds_core_daVinci_Canvas_2I(NatEnv *env, jobject jThis, jobject jCanvas, jint imageID)
{
	DavinciCanvas* pCanvas = NULL;
	Image* pImage = NULL;
	LONG width, height;
	GESTATUS errorVal;

	pCanvas = GET_NATIVE_OBJECT(env, jCanvas);
	pImage = GET_NATIVE_OBJECT(env, jThis);

	errorVal = GEGFX_GetRealCanvasDimensions(pCanvas, &width, &height);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Error collecting information from src canvas"));
		RaiseGamesEngineException(errorVal);
	}
	else
	{
		errorVal = CreateImageFromRect(&pImage, width, height, imageID);
		if(errorVal != ERROR_OK)
		{
			DEBUG_ERROR(("Error creating an image from rectangle."));
			RaiseGamesEngineException(errorVal);
		}
		else
		{
			errorVal = GEGFX_Blit(pImage->imageCanvas, 0, 0, pImage->width, pImage->height, pCanvas, 0, 0, pImage->width, pImage->height, BLIT_COPY_PARAM, BLIT_COPY_MODE);
			if(errorVal != ERROR_OK)
			{
				DEBUG_ERROR(("Error copying the canvas data to the image."));
				RaiseGamesEngineException(errorVal);
			}
			else
			{
				SET_NATIVE_OBJECT( env, jThis, pImage);
			    	uChaiSetFinalizeCallback( env, jThis, ImageFinalizer);
			}
		}
	}

}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Image_constructor___3BI(NatEnv *env, jobject THIS, jbyteArray jdata, jint jImageID)
{
	Image* pImage = NULL;
	void* pImageData = JARRAY_BYTE_DATA(env, jdata);
	GESTATUS errorMsg = ERROR_OK;
	ULONG imageLen = JARRAY_LEN(env, jdata);

	/* DEBUG_PLAIN(("[GE] Image.constructor3: error : implimentation not yet given")); */

	errorMsg = CreateImage(pImageData, imageLen, &pImage, (ULONG)jImageID);
	if(errorMsg != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]Image.createImage. Cant create image from corefile"));
		RaiseGamesEngineException(errorMsg);
	}
	else
	{
		/* DEBUG_PLAIN(("Created an image with the ID: %d!",pImage->ID));*/
		SET_NATIVE_OBJECT( env, THIS, pImage);
	    	uChaiSetFinalizeCallback( env, THIS, ImageFinalizer);
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_Image_getID(NatEnv *  env, jobject THIS)
{
	Image* pImage = GET_NATIVE_OBJECT(env, THIS);
	if(pImage == NULL)
	{
		DEBUG_ERROR(("[GE]Image.getID: image reference is null"));
		RaiseGamesEngineException(ERROR_NULLPTR);
	}else
	{
		return (jint)(pImage->ID);
	}
	return (jint)-1;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Image_getDimensionN(NatEnv * pEnv, jobject jThis, jobject jDimension)
{
	Image* pImage;
	LONG *pImgWidth, *pImgHeight;

	pImage = GET_NATIVE_OBJECT(pEnv, jThis);
	pImgWidth = &(((jint *)( GET_OBJPTR( pEnv, jDimension) ))[0]);
	pImgHeight = &(((jint *)( GET_OBJPTR( pEnv, jDimension) ))[1]);

	*pImgWidth = pImage->width;
	*pImgHeight = pImage->height;
}

/* TODO: Put the image allocator thingy in one place */

static GESTATUS ImageCreateJObj(NatEnv *env, Image* pImage, jobject* pObj)
{
	ClassID cid;
	ObjRef* pObjRef;
	GESTATUS error  = ERROR_OK;

	/* Allocate the image object */
	cid = find_class(g_mchai_gp, (UBYTE*)IMAGE_CLASS_NAME_STRING, IMAGE_CLASS_NAME_LENGTH);
	*pObj = allocate_object(g_mchai_gp, cid, 0);
	if(!*pObj)
	{
		DEBUG_ERROR(("Failed to allocate java object"));
		error = ERROR_NOMEM;
	}
	else
	{
		pObjRef = (ObjRef*)GET_OBJPTR(g_mchai_gp,*pObj);
		*pObjRef = (jint)pImage;
		uChaiSetFinalizeCallback( env, *pObj, ImageFinalizer);
	}
	return error;
}

NATEXPORT jobject NATCALL Java_com_nds_core_gamesengine_Image_rotate(NatEnv *env, jobject jthis, jint angle, jint jID)
{
	Image *pImage, *pDstImage = NULL;
	jobject obj;
	GESTATUS error = ERROR_OK;

	pImage = GET_NATIVE_OBJECT(env, jthis);
	if(APIGamesEngine_Image_Rotate(&pDstImage, pImage, (LONG)angle, (ULONG) jID) == ERROR_OK)
	{
		/* Allocate the image object */
		error = ImageCreateJObj(env, pDstImage, &obj);
	}
	else
	{
		DEBUG_ERROR(("Error allocating canvas for rotated image"));
		error = ERROR_OPERATION_FAILED;
	}

	if(error != ERROR_OK)
	{
		RaiseGamesEngineException(error);
	}

	return (jobject) obj;
}

NATEXPORT jobject NATCALL Java_com_nds_core_gamesengine_Image_scale(NatEnv *env, jobject jthis, jint jScaleX, jint jScaleY, jint jID)
{
	Image *pImage, *pDstImage = NULL;
	jobject obj;
	GESTATUS error = ERROR_OK;

	pImage = GET_NATIVE_OBJECT(env, jthis);
	if(APIGamesEngine_Image_Scale(&pDstImage, pImage, (LONG)jScaleX, (LONG)jScaleY, (ULONG) jID) == ERROR_OK)
	{
		/* Allocate the image object */
		error = ImageCreateJObj(env, pDstImage, &obj);
	}
	else
	{
		DEBUG_ERROR(("Error allocating canvas for rotated image"));
		error = ERROR_OPERATION_FAILED;
	}

	if(error != ERROR_OK)
	{
		RaiseGamesEngineException(error);
	}

	return (jobject) obj;
}

NATEXPORT jobject NATCALL Java_com_nds_core_gamesengine_Image_wrap(NatEnv *env, jobject jthis, jint jWrapX, jint jWrapY, jint jID)
{
	Image *pImage, *pDstImage = NULL;
	jobject obj;
	GESTATUS error = ERROR_OK;

	pImage = GET_NATIVE_OBJECT(env, jthis);
	if(APIGamesEngine_Image_Wrap(&pDstImage, pImage, (LONG)jWrapX, (LONG)jWrapY, (ULONG) jID) == ERROR_OK)
	{
		/* Allocate the image object */
		error = ImageCreateJObj(env, pDstImage, &obj);
	}
	else
	{
		DEBUG_ERROR(("Error allocating canvas for rotated image"));
		error = ERROR_OPERATION_FAILED;
	}

	if(error != ERROR_OK)
	{
		RaiseGamesEngineException(error);
	}

	return (jobject) obj;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Image_setCollisionArea(NatEnv *env, jobject jThis, jobject jArea)
{
	Image* img = GET_NATIVE_OBJECT(env,jThis);
	CollisionArea* cArea = GET_NATIVE_OBJECT(env,jArea);
	RaiseGamesEngineException(SetCollisionArea(img,cArea));
}

/* TODO: Decide if you want a transform for the image as well. */
#if 0
NATEXPORT jobject NATCALL Java_com_nds_core_gamesengine_Image_transform(NatEnv *env, jobject jthis, jint jWrapX, jint jWrapY, jint angle, jint jScaleX, jint jScaleY, jint jID)
{
}
#endif

#endif  /* FEATURE_GAMESENGINE */
