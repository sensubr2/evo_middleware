#include "type.h"

#ifdef FEATURE_GAMESENGINE

#include "vm_defs.h"

#include "mchai.h"
#include "load.h"
#include "nat.h"

#include "platform.h"

#include "apitype.h"
#include "nds_comm.h"
#include "sprite.h"
#include "gamesengine.h"

/* Image sprite related stuff */
#include "natutil.h"
#include "imagesprite.h"

/* Text sprite related stuff */
#include "textsprite.h"

/* Layer manager related stuff */
#include "layermanager.h"

#include "polygon.h"
#include "arcsprite.h"
#include "collisionsprite.h"
#include "animation.h"
#include "collision.h"

#include "com_nds.h"
#include "natdavinci.h"
#include "applog.h"



/* TODO: Any better way of converting strings? */
static int JavaStringToCoreString( void *env, jstring javaString, UBYTE encoding,ULONG fontEngineType )
{
    u16     len     = JSTRING_LEN(env, javaString);
    jchar   *chars  = JSTRING_CHARS(env, javaString);
    return RawJavaStringToCoreString( env, javaString, chars, len, encoding,fontEngineType, FALSE );
}

static void SpriteFinalizer(NatEnv *env, jobject THIS)
{
	GESTATUS error = ERROR_OK;
	Sprite* pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = SpriteModifyCount(pSprite, FALSE);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Issue while finalizing sprite. %d", error));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ArcSprite_constructor(NatEnv * env, jobject jTHIS, jint jx, jint jy, jint jWidth, jint jHeight, jint jStartAngle, jint jEndAngle, jboolean jfill)
{
	Sprite *pSprite;
	GESTATUS error ;

	DEBUG_PLAIN(("ArcSprite Constructor"));

	DEBUG_INFO(("jni create Arc sprite"));

	error = APIGamesEngine_Arc_Create((ArcSprite**)&pSprite, (LONG)jx, (LONG) jy, (LONG)jWidth, (LONG)jHeight,(LONG)jStartAngle, (LONG) jEndAngle,(BOOLEAN) jfill);
	if(error != ERROR_OK ){

		DEBUG_ERROR(("Sprite: error creating Arc sprite"));
		RaiseGamesEngineException(error);
	}else{
		SET_NATIVE_OBJECT(env, jTHIS, pSprite);
		uChaiSetFinalizeCallback(env, jTHIS, SpriteFinalizer);

		pSprite->jRenderObj = jTHIS;
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_ArcSprite_getArcAngle(NatEnv *  env, jobject jTHIS)
{
	ArcSprite *pSprite = (ArcSprite*)GET_NATIVE_OBJECT(env, jTHIS);
	LONG angle;
	GESTATUS error = ERROR_OK;
	error = APIGamesEngine_ArcSprite_GetArcAngle(pSprite, &angle);
	if(error != ERROR_OK){
		DEBUG_ERROR(("Error reading end angle."));
		RaiseGamesEngineException(error);
	}

	return (jint)angle;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_ArcSprite_getStartAngle(NatEnv *  env, jobject jTHIS)
{
	ArcSprite *pSprite = (ArcSprite*)GET_NATIVE_OBJECT(env, jTHIS);
	LONG angle;
	GESTATUS error = ERROR_OK;
	error = APIGamesEngine_ArcSprite_GetStartAngle(pSprite, &angle);
	if(error != ERROR_OK){
		DEBUG_ERROR(("Error reading start angle."));
		RaiseGamesEngineException(error);
	}

	return (jint)angle;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ArcSprite_setArcAngle(NatEnv *  env, jobject jTHIS, jint jAngle)
{
	ArcSprite *pSprite = (ArcSprite*)GET_NATIVE_OBJECT(env, jTHIS);
	GESTATUS error = ERROR_OK;
	error = APIGamesEngine_ArcSprite_SetArcAngle(pSprite, jAngle);
	if(error != ERROR_OK){
		DEBUG_ERROR(("Error setting end angle."));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ArcSprite_setStartAngle(NatEnv *  env, jobject jTHIS, jint jAngle)
{
	ArcSprite *pSprite = (ArcSprite*)GET_NATIVE_OBJECT(env, jTHIS);
	GESTATUS error = ERROR_OK;
	error = APIGamesEngine_ArcSprite_SetStartAngle(pSprite, jAngle);
	if(error != ERROR_OK){
		DEBUG_ERROR(("Error setting start angle."));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ArcSprite_paint(NatEnv * env, jobject THIS)
{

}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ArcSprite_transform(NatEnv * env, jobject THIS, jint jWrapX, jint jWrapY, jint jRotAngle, jint jScaleX, jint jScaleY)
{
	/* TODO: Handle all the transformations here. */
	ArcSprite* pArcSprite = (ArcSprite*)GET_NATIVE_OBJECT(env, THIS);

#if 0


	if(APIGamesEngine_ImageSprite_wrapImage(pImageSprite, (LONG)jWrapX, (LONG)jWrapY) != ERROR_OK)
	{
		DEBUG_ERROR("Facing issue with wrapping of image sprite");
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}
#endif

	if(APIGamesEngine_ArcSprite_rotateArc(pArcSprite, (LONG)jRotAngle) != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with rotating of arc sprite"));
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}

	if(APIGamesEngine_ArcSprite_ScaleArc(pArcSprite, (LONG)jScaleX, (LONG)jScaleY) != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with scaling of Arc sprite"));
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}

}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_CollisionSprite_constructor(NatEnv * env, jobject jThis, jobject arg0)
{
	GESTATUS error ;
	CollisionSprite* pCollSprite = GET_NATIVE_OBJECT(env,jThis);
	CollisionArea* pCollArea = GET_NATIVE_OBJECT(env,arg0);

	error = APIGamesEngine_CollisionSprite_Create(&pCollSprite, pCollArea);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Sprite: error creating Arc sprite"));
		RaiseGamesEngineException(error);
	}
	else
	{
		SET_NATIVE_OBJECT(env, jThis, pCollSprite);
		uChaiSetFinalizeCallback(env, jThis, SpriteFinalizer);

		pCollSprite->jRenderObj = jThis;
	}

}


NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_CollisionSprite_transform(NatEnv * env, jobject THIS, jint jWrapX, jint jWrapY, jint jRotAngle, jint jScaleX, jint jScaleY)
{
	/* TODO: Handle all the transformations here. */
	DEBUG_INFO(("Phase 1: Unimplemented as of now."));
#if 0
	ImageSprite* pImageSprite = GET_NATIVE_OBJECT(env, THIS);

	if(APIGamesEngine_ImageSprite_wrapImage(pImageSprite, (LONG)jWrapX, (LONG)jWrapY) != ERROR_OK)
	{
		DEBUG_ERROR("Facing issue with wrapping of image sprite");
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}

	if(APIGamesEngine_ImageSprite_rotate(pImageSprite, (LONG)jRotAngle) != ERROR_OK)
	{
		DEBUG_ERROR("Facing issue with rotating of image sprite");
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}

	if(APIGamesEngine_ImageSprite_scaleImage(pImageSprite, (LONG)jScaleX, (LONG)jScaleY) != ERROR_OK)
	{
		DEBUG_ERROR("Facing issue with scaling of image sprite");
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}
#endif
}


/*void Java_com_nds_core_gamesengine_sprite_ImageSprite_constructor__Lcom_nds_core_gamesengine_Image_2Lcom_nds_core_gamesengine_collision_CollisionArea_2(void * env, jobject THIS, jint jImageID, jobject arg1)*/
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_constructor__Lcom_nds_core_gamesengine_Image_2Lcom_nds_core_gamesengine_collision_CollisionArea_2(NatEnv * env, jobject THIS, jobject jImage, jobject arg1)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pSprite = NULL;
	/* LONG imageID = (LONG) jImageID; */
	Image* pImage = GET_NATIVE_OBJECT(env, jImage);

	/* TODO: Handle collision init also */

	/* TODO: Need to provide a constructor that only accepts the ID of the image, so you dont need to keep track of the image itself. */
	/* TODO: Or provide a static function in Image that can keep track of the image given the ID. It seems possible that people will pass image as argument instead of ID. */
	errorVal = APIGamesEngine_ImageSprite_createNewFromImage(&pSprite, pImage);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Cant create new image sprite from image. %d.", errorVal));
		errorVal = APIGamesEngine_ImageSprite_destroy(&pSprite);
		if(errorVal)
		{
			DEBUG_ERROR(("Problem when trying to destroy image sprite that just failed creation. %d.", errorVal));
		}

		RaiseGamesEngineException(errorVal);
	}
	else
	{
		SET_NATIVE_OBJECT( env, THIS, pSprite);
	    	uChaiSetFinalizeCallback( env, THIS, SpriteFinalizer);

		pSprite->jRenderObj = THIS;
	}
}

/*void Java_com_nds_core_gamesengine_sprite_ImageSprite_constructor___3Lcom_nds_core_gamesengine_Image_2_3Lcom_nds_core_gamesengine_collision_CollisionArea_2(void * env, jobject THIS, jintArray jImageIDs, jobjectArray arg1)*/
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_constructor___3Lcom_nds_core_gamesengine_Image_2Lcom_nds_core_gamesengine_collision_CollisionArea_2(NatEnv * env, jobject THIS, jobjectArray jImages, jobject arg1)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pSprite = GET_NATIVE_OBJECT(env, THIS);
	ObjRef * pJImages = JARRAY_OBJREF_DATA(env, jImages);
	USHORT nofImages = JARRAY_LEN(env, jImages);
	Image** ppImages = NULL;
	int i;

	GEMALLOC_AND_CHECK(ppImages, Image**, sizeof(Image*) * nofImages);
	if(ppImages)
	{
		/* ppImages allocated above will be free-ed at end of function. */

		for(i = 0; i < nofImages; i++)
		{
			ppImages[i] = GET_NATIVE_OBJECT(env, pJImages[i]);
		}

		/* TODO: Handle collision init also */
		errorVal = APIGamesEngine_ImageSprite_createNewFromImages(&pSprite, ppImages, nofImages);
		if(errorVal != ERROR_OK)
		{
			DEBUG_ERROR(("Cant create new image sprite from images. %d.", errorVal));
			errorVal = APIGamesEngine_ImageSprite_destroy(&pSprite);
			if(errorVal != ERROR_OK)
			{
				DEBUG_ERROR(("Problem when trying to destroy image sprite that just failed creation. %d.", errorVal));
			}

			RaiseGamesEngineException(errorVal);
		}
		else
		{
			SET_NATIVE_OBJECT( env, THIS, pSprite);
		    	uChaiSetFinalizeCallback( env, THIS, SpriteFinalizer);

			pSprite->jRenderObj = THIS;
	}

		/* Freeing the memory allocated above to create temp array. */
		GEFREE(ppImages);
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_getFrame(NatEnv *  env, jobject THIS)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pImageSprite = GET_NATIVE_OBJECT(env, THIS);
	SHORT frameNum = 0;

	errorVal = APIGamesEngine_ImageSprite_getFrame(pImageSprite, &frameNum);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with getting frame of image sprite"));
		RaiseGamesEngineException(errorVal);
	}
	return (jint)frameNum;
}

NATEXPORT jintArray NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_getSequence(NatEnv *  env, jobject THIS)
{
	ImageSprite* pImageSprite = GET_NATIVE_OBJECT(env, THIS);

	if(!pImageSprite || !pImageSprite->pSequence || !pImageSprite->seqLength)
	{
		DEBUG_ERROR(("Inappropriate parameters passed to get sequence"));
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}

	return JavaIntArrayFromCShortArray(env, pImageSprite->pSequence, pImageSprite->seqLength);
}

NATEXPORT jboolean NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_nextFrame(NatEnv *  env, jobject THIS)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pSprite = GET_NATIVE_OBJECT(env, THIS);
	USHORT isWrapped;

	errorVal = APIGamesEngine_ImageSprite_nextFrame(pSprite, &isWrapped);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with moving to next frame of image sprite"));
		RaiseGamesEngineException(errorVal);
	}
	return (jboolean)isWrapped;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_paint(NatEnv *  env, jobject THIS)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pImageSprite= GET_NATIVE_OBJECT(env, THIS);
	DavinciCanvas* pOffScreen = GetOffScreenCanvasRef();
	if(!pOffScreen)
	{
		DEBUG_ERROR(("Unable to prepare draw canvas"));
		errorVal = ERROR_OPERATION_FAILED;
		RaiseGamesEngineException(errorVal);
	}

	/* Image paint works by considering it's current bounds completely. */
	errorVal = APIGamesEngine_ImageSprite_Paint((RenderObject*)pImageSprite, pOffScreen, &(pImageSprite->currCanvasBounds));
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with painting of image sprite"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT jboolean NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_previousFrame(NatEnv *  env, jobject THIS)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pSprite = GET_NATIVE_OBJECT(env, THIS);
	USHORT isWrapped;

	errorVal = APIGamesEngine_ImageSprite_prevFrame(pSprite, &isWrapped);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with moving to previous frame of image sprite"));
		RaiseGamesEngineException(errorVal);
	}
	return (jboolean)isWrapped;
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_setFrame(NatEnv *  env, jobject THIS, jint arg0)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pImageSprite = GET_NATIVE_OBJECT(env, THIS);
	SHORT frameNum = (SHORT)arg0;

	errorVal = APIGamesEngine_ImageSprite_setFrame(pImageSprite, frameNum);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with setting frame of image sprite"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_setImage__Lcom_nds_core_gamesengine_Image_2(NatEnv *  env, jobject THIS, jobject jImage)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pImageSprite = GET_NATIVE_OBJECT(env, THIS);
	Image* pImage = GET_NATIVE_OBJECT(env, jImage);

	errorVal = APIGamesEngine_ImageSprite_setImage(pImageSprite, pImage);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to set image to image sprite"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_setImage__Lcom_nds_core_gamesengine_Image_2Lcom_nds_core_gamesengine_collision_CollisionArea_2(NatEnv *  env, jobject THIS, jobject jImage, jobject arg0)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pImageSprite = GET_NATIVE_OBJECT(env, THIS);
	Image* pImage = GET_NATIVE_OBJECT(env, jImage);
	CollisionArea* area = GET_NATIVE_OBJECT(env,arg0);

	errorVal = APIGamesEngine_ImageSprite_setImage_collisionArea(pImageSprite,pImage,area);

	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to set image to image sprite"));
		RaiseGamesEngineException(errorVal);
	}

}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_setImages(NatEnv * env, jobject THIS, jobjectArray jImages)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pSprite = GET_NATIVE_OBJECT(env, THIS);
	ObjRef * pJImages = JARRAY_OBJREF_DATA(env, jImages);
	USHORT nofImages = JARRAY_LEN(env, jImages);
	Image** ppImages;
	int i;

	GEMALLOC_AND_CHECK(ppImages, Image**, sizeof(Image*) * nofImages);
	/* ppImages allocated above will be free-ed at end of function. */

	if(ppImages)
	{
		for(i = 0; i < nofImages; i++)
		{
			if(pJImages[i])
			{
				ppImages[i] = GET_NATIVE_OBJECT(env, pJImages[i]);
			}
			else
			{
				DEBUG_WARNING(("Image %d is empty. Returning without setting images.", i));
				GEFREE(ppImages);
				return;
			}
		}

		errorVal = APIGamesEngine_ImageSprite_setImages(pSprite, ppImages, nofImages);
		if(errorVal != ERROR_OK)
		{
			DEBUG_ERROR(("Unable to set images to image sprite"));
			RaiseGamesEngineException(errorVal);
		}
		GEFREE(ppImages);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_setSequence(NatEnv *  env, jobject THIS, jintArray arg0)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pImageSprite = GET_NATIVE_OBJECT(env, THIS);

	LONG* pSequence = JARRAY_INT_DATA(env, arg0);
	USHORT seqLength = JARRAY_LEN(env, arg0);

	errorVal = APIGamesEngine_ImageSprite_SetSequence(pImageSprite, pSequence, seqLength);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with setting sequence for image sprite"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_resetSequence(NatEnv *  env, jobject THIS)
{
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pImageSprite = GET_NATIVE_OBJECT(env, THIS);

	errorVal = APIGamesEngine_ImageSprite_SetSequence(pImageSprite, NULL, 0);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with setting sequence for image sprite"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_ImageSprite_transform(NatEnv * env, jobject THIS, jint jWrapX, jint jWrapY, jint jRotAngle, jint jScaleX, jint jScaleY)
{
	/* TODO: Handle all the transformations here. */
	GESTATUS errorVal = ERROR_OK;
	ImageSprite* pImageSprite = GET_NATIVE_OBJECT(env, THIS);

	errorVal = APIGamesEngine_ImageSprite_wrapImage(pImageSprite, (LONG)jWrapX, (LONG)jWrapY);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with wrapping of image sprite"));
		RaiseGamesEngineException(errorVal);
	}

	errorVal = APIGamesEngine_ImageSprite_rotate(pImageSprite, (LONG)jRotAngle);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with rotating of image sprite"));
		RaiseGamesEngineException(errorVal);
	}

	errorVal = APIGamesEngine_ImageSprite_scaleImage(pImageSprite, (LONG)jScaleX, (LONG)jScaleY);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with scaling of image sprite"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Polygon_constructor(NatEnv *env, jobject jTHIS, jintArray jXCoords, jintArray jYCoords, jboolean jfill)
{


	u16 numOfPoints = JARRAY_LEN(env, jYCoords);

	u32 *pXCoord = (u32 *)JARRAY_INT_DATA(env, jXCoords);
	u32 *pYCoord = (u32 *)JARRAY_INT_DATA(env, jYCoords);

	Sprite *pSprite = NULL;
	GESTATUS error = ERROR_OK;

	DEBUG_INFO(("jni create poly sprite"));
	error = APIGamesEngine_Polygon_Create((Polygon**)&pSprite, (LONG*)pXCoord,(LONG*) pYCoord, (SHORT)numOfPoints,(BOOLEAN) jfill);
	if(error != ERROR_OK )
	{
		DEBUG_ERROR(("Sprite: error creating sprite"));
		if(pSprite)
		{
			APIGamesEngine_Polygon_Destroy(pSprite);
			GEFREE(pSprite);
		}

		RaiseGamesEngineException(error);
	}
	else
	{
		SET_NATIVE_OBJECT(env, jTHIS, pSprite);
		uChaiSetFinalizeCallback(env, jTHIS, SpriteFinalizer);

		pSprite->jRenderObj = jTHIS;
	}
}

#if 0
NATEXPORT jintArray NATCALL Java_com_nds_core_gamesengine_sprite_Polygon_getXCoodinates(NatEnv * env, jobject THIS)
{
	/* TODO: Write logic to get x co-ords */
	USHORT nullVar = 0;
	return JavaIntArrayFromCShortArray(env, &nullVar, 1);
}

NATEXPORT jintArray NATCALL Java_com_nds_core_gamesengine_sprite_Polygon_getYCoordinates(NatEnv * env, jobject THIS)
{
	/* TODO: Write logic to get y co-ords */
	USHORT nullVar = 0;
	return JavaIntArrayFromCShortArray(env, &nullVar, 1);
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Polygon_getPolyPoints(NatEnv * env, jobject jThis, jobjectArray points)
{
	ObjRef* p_lst;
	ObjRef *pRef, obj;
	ULONG i;
	ClassID cid;

	Polygon* pSprite = GET_NATIVE_OBJECT(env,jThis);
	cid = find_class(env,(u8 *)"java/awt/Point",14u);
	p_lst = (ObjRef *)JARRAY_OBJREF_DATA( g_mchai_gp, points);

	for(i=0; i<pSprite->numPoints; i++)
	{
		obj = allocate_object(env,cid,0);
		pRef = (ObjRef*)GET_OBJPTR(g_mchai_gp,obj);
		pRef[0] = pSprite->currPolyPointsX[i] + pSprite->currX;
		pRef[1] = pSprite->currPolyPointsY[i] + pSprite->currY;
		p_lst[i] = obj;
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Polygon_getNumPoints(NatEnv * env, jobject jthis)
{
	Sprite *pSprite = GET_NATIVE_OBJECT(env, jthis);
	return ((jint)((Polygon*)(pSprite))->numPoints);
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Polygon_setPoints(NatEnv * env, jobject THIS, jintArray jXCoords, jintArray jYCoords){

	u16 numOfPoints = JARRAY_LEN(env, jYCoords);
	u32 *pXCoord = (u32 *)JARRAY_INT_DATA(env, jXCoords);
	u32 *pYCoord = (u32 *)JARRAY_INT_DATA(env, jYCoords);


	Sprite *pSprite = GET_NATIVE_OBJECT(env, THIS);
	GESTATUS error ;

	error = APIGamesEngine_Polygon_SetPoints((Polygon*)pSprite, (LONG*)pXCoord,(LONG*) pYCoord, (SHORT)numOfPoints);

	if(error != ERROR_OK ){
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Polygon_paint(NatEnv *  env, jobject THIS)
{

}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Polygon_transform(NatEnv * env, jobject THIS, jint jWrapX, jint jWrapY, jint jRotAngle, jint jScaleX, jint jScaleY)
{
	/* TODO: Handle all the transformations here. Delete the other polygon manips. */
	Polygon* pPolygon = (Polygon*)GET_NATIVE_OBJECT(env, THIS);
	GESTATUS error;

#if 0
	if(APIGamesEngine_ImageSprite_wrapImage(pImageSprite, (LONG)jWrapX, (LONG)jWrapY) != ERROR_OK)
	{
		DEBUG_ERROR("Facing issue with wrapping of image sprite");
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}
#endif

	error = APIGamesEngine_Polygon_rotate(pPolygon, (LONG)jRotAngle);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
	}

	error = APIGamesEngine_Polygon_Scale(pPolygon,(USHORT)jScaleX, (USHORT)jScaleY);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
	}
}


NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_constructor(NatEnv * env, jobject THIS, jint jx, jint jy, jint jwidth, jint jheight){
/**	Sprite **ppSprite = NULL;
	GESTATUS error = APIGamesEngine_Sprite_Create((USHORT) jx,(USHORT) jy,(USHORT) jwidth, (USHORT) jheight, ppSprite);
	if(error != ERROR_OK ){

		DEBUG_ERROR("[GE]:Sprite: error creating sprite");
		RaiseGamesEngineException(error);
	}else{
		(*ppSprite)->javaSprite = THIS;
		SET_NATIVE_OBJECT(env, THIS, *ppSprite);
		uChaiSetFinalizeCallback(env, THIS, SpriteFinalizer);
	}**/
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_natAddAnimation(NatEnv *  env, jobject THIS, jobject jAnimation)
{
	Sprite *pSprite;
	GESTATUS error;
	AnimConfig *pAnimConfig;

	pSprite = GET_NATIVE_OBJECT(env, THIS);
	pAnimConfig = GET_NATIVE_OBJECT(env, jAnimation);

	if(pAnimConfig == NULL)
	{
		DEBUG_ERROR(("Sprite.addAnimation: anmation is null"));
		RaiseGamesEngineException(ERROR_NULLPTR);
	}
	else
	{
		error = APIGamesEngine_Sprite_addAnimation(pSprite, pAnimConfig);
		if(error != ERROR_OK)
		{
			DEBUG_ERROR(("Sprite: error while adding animation"));
			RaiseGamesEngineException(error);
			}
			else
			{
			set_persistent_flag(g_mchai_gp, jAnimation);
		}
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_clearClipBounds(NatEnv *  pEnv, jobject jThis)
{
	GESTATUS errorVal;
	Sprite* pSprite = GET_NATIVE_OBJECT(pEnv,jThis);

	errorVal = APIGamesEngine_Sprite_SetClipBounds(pSprite, 0, 0, 0xffffffff, 0xffffffff);

	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Could not reset the clip Bounds. %d.", errorVal));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_draw2CanvasN(NatEnv * env, jobject jThis, jobject jCanvas)
{
	GESTATUS errorVal = ERROR_OK;
	RenderObject*pRenderObj;
	DavinciCanvas **DavCanvas;

	GET_JNI_CANVAS_OBJPTR(jCanvas, pCanvas);
	pRenderObj= GET_NATIVE_OBJECT(env, jThis);
	DavCanvas = &GET_DAVINCI_CANVAS_REF(pCanvas);

	if(DavCanvas)
	{
		errorVal = APIGamesEngine_Sprite_Draw2Canvas(pRenderObj, *DavCanvas);
	}
	else
	{
		DEBUG_ERROR(("Invalid Canvas object"));
		RaiseGamesEngineException(ERROR_NULLPTR);
	}
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Error while drawing to canvas"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getAlignment(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	USHORT alignment;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_GetAlignmant(pSprite, &alignment);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
		/* TODO: return TOP LEFT by default */
		return (jint)ALIGNMENT_TOP_LEFT;
	}
	else
	{
		return (jint)alignment;
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getBlitModeN(NatEnv * pEnv, jobject jThis, jintArray jBlitArray)
{
	Sprite *pSprite;
	ULONG* pBlitMode, *pBlitParam;
	GESTATUS error;
	i32 *int_ptr = NULL;
	pSprite = GET_NATIVE_OBJECT(pEnv, jThis);
	int_ptr  =   (i32 *)JARRAY_INT_DATA(pEnv, jBlitArray);
	pBlitParam = (ULONG*)(&(int_ptr[0]));
	pBlitMode = (ULONG*)(&(int_ptr[1]));

	error = APIGamesEngine_Sprite_GetBlitMode(pSprite, pBlitParam, pBlitMode);
	if(error != ERROR_OK)
	{

		DEBUG_ERROR(("Error getting blit mode."));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getCollisionAreaType(NatEnv *  env, jobject THIS)
{
	Sprite* sprite = GET_NATIVE_OBJECT(env,THIS);
	int area_type = 0;
	if(sprite->collisionArea != NULL)
	{
		area_type = (sprite->collisionArea)->type;
	}
	else
	{
		area_type = 4; /* make it to COLLISION_AREA_UNKNOWN after GE baseline made */
	}

	return area_type;

}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getRectangleCollisionArea(NatEnv *  env, jobject THIS,jobject obj)
{
	Sprite* sprite = GET_NATIVE_OBJECT(env,THIS);
	CollisionAreaRectangle* area = GET_NATIVE_OBJECT(env,obj);
	memcpy(area, sprite->collisionArea,sizeof(CollisionAreaRectangle));
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getCircleCollisionArea(NatEnv *  env, jobject THIS,jobject obj)
{
	Sprite* sprite = GET_NATIVE_OBJECT(env,THIS);
	CollisionAreaCircle* area = GET_NATIVE_OBJECT(env,obj);
	memcpy(area, sprite->collisionArea,sizeof(CollisionAreaCircle));

}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getPolygonCollisionArea(NatEnv *  env, jobject THIS,jobject obj)
{
	jint numPoints = 0;
	Sprite* sprite = GET_NATIVE_OBJECT(env,THIS);
	CollisionAreaPolygon* area = GET_NATIVE_OBJECT(env,obj);

		if(area->polygonPoints)
		{
			GEFREE(area->polygonPoints);
		}

	numPoints = ((CollisionAreaPolygon*)(sprite->collisionArea))->numPoints;
	GEMALLOC_AND_CHECK(area->polygonPoints, Point*, numPoints*sizeof(Point));

	memcpy(area, sprite->collisionArea,sizeof(CollisionAreaPolygon));

}

#if 0
NATEXPORT jobject NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getCollisionResult(NatEnv *  env, jobject THIS)
{
	return (jobject)0;
}
#endif

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getDepth(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	USHORT depth;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_GetDepth(pSprite, &depth);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
		return (jint)0;
	}
	return (jint)depth;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getFillColorRGB(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	ULONG fillColor;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_GetFillColor(pSprite, &fillColor);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
		return (jint)0;
	}
	return (jint)fillColor;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getAlignmentPointN(NatEnv *  env, jobject jThis, jobject jPoint)
{
	Sprite *pSprite;
	GESTATUS error;
	LONG *pCentreX = NULL, *pCentreY = NULL;

	pSprite = GET_NATIVE_OBJECT(env, jThis);
	pCentreX = &(((jint *)( GET_OBJPTR( env, jPoint) ))[0]);
	pCentreY = &(((jint *)( GET_OBJPTR( env, jPoint) ))[1]);

	error = APIGamesEngine_Sprite_GetCustomAlignment(pSprite, pCentreX, pCentreY);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to get alignment point. (%d).", error));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getHeight(NatEnv *  env, jobject THIS)
{

	Sprite *pSprite;
	LONG height;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_GetHeight(pSprite, &height);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Sprite: error getting height"));
		RaiseGamesEngineException(error);
		return (jint)0;
	}
	return (jint)height;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getID(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	ULONG id;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_GetId(pSprite, &id);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error getting sprite ID"));
		RaiseGamesEngineException(error);
		return (jint)0;
	}
	return (jint)id;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getPenColorRGB(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	ULONG penColor;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_GetPenColor(pSprite, &penColor);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
		return (jint)0;
	}
	return (jint)penColor;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getPenHeight(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	ULONG penHeight;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_GetPenHeight(pSprite, &penHeight);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
		return (jint)0;
	}
	return (jint)penHeight;

}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getPenWidth(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	ULONG penWidth;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_GetPenWidth(pSprite, &penWidth);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
		return (jint)0;
	}
	return (jint)penWidth;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getSpriteBounds(NatEnv * pEnv, jobject jThis, jobject jRectangle)
{
	GESTATUS errorVal = ERROR_OK;
	Rectangle *pObjRect = NULL;
	Sprite *pSprite = GET_NATIVE_OBJECT(pEnv, jThis);
	LONG 	*pX = &(((jint *)( GET_OBJPTR( pEnv, jRectangle) ))[0]),
			*pY = &(((jint *)( GET_OBJPTR( pEnv, jRectangle) ))[1]),
			*pWidth = &(((jint *)( GET_OBJPTR( pEnv, jRectangle) ))[2]),
			*pHeight = &(((jint *)( GET_OBJPTR( pEnv, jRectangle) ))[3]);

	errorVal = APIGamesEngine_Sprite_GetCurrentBounds(pSprite, &pObjRect);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Error while getting sprite bounds."));
		RaiseGamesEngineException(errorVal);
	}
	else
	{
	*pX = pObjRect->x1;
	*pY = pObjRect->y1;
	*pWidth = pObjRect->x2 - pObjRect->x1;
	*pHeight = pObjRect->y2 - pObjRect->y1;
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getWidth(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	LONG width;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_GetWidth(pSprite, &width);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error getting width"));
		RaiseGamesEngineException(error);
		return (jint)0;
	}
	return (jint)width;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getX(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	LONG x;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_GetX(pSprite, &x);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
		return (jint)0;
	}
	return (jint)x;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_getY(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	LONG y;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_GetY(pSprite, &y);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
		return (jint)0;
	}
	return (jint)y;

}
NATEXPORT jboolean NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_isFilled(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	BOOLEAN filled;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_IsFilled(pSprite, &filled);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
		return (jboolean)0;
	}
	return (jboolean)filled;

}
NATEXPORT jboolean NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_isVisible(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	BOOLEAN filled;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_IsVisible(pSprite, &filled);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error creating sprite"));
		RaiseGamesEngineException(error);
		return (jboolean)0;
	}
	return (jboolean)filled;
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_markDirty(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_MarkDirty(pSprite, TRUE);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error while marking dirty"));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_removeAllAnimations(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_DeleteAnimationLists(pSprite);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Sprite: error while removing animations"));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_removeAnimation(NatEnv *  env, jobject THIS, jobject jAnimation)
{
	Sprite *pSprite;
	GESTATUS error;
	AnimConfig *pAnimConfig;
	BOOLEAN pAnimRemoveJavaReference = FALSE;

	pAnimConfig = GET_NATIVE_OBJECT(env, jAnimation);
	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_RemoveAnimation(pSprite, pAnimConfig, &pAnimRemoveJavaReference);
	if(error != ERROR_OK)
	{
			DEBUG_ERROR((":Sprite: error while removing animations"));
			RaiseGamesEngineException(error);
	}
	if(pAnimRemoveJavaReference == TRUE)
	{
		clear_persistent_flag(g_mchai_gp,(ObjRef) jAnimation);
/*		RemoveReference(env, jAnimation); */
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setAlignment(NatEnv *  env, jobject THIS, jint jAlignment)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_SetAlignment(pSprite, (USHORT)jAlignment);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Sprite: error while setting anignment"));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_natSetAnimationCallbackListener(NatEnv *  env, jobject jthis, jobject jListener)
{
	Class *clsp;
	FDMethod* method;
	Sprite* pSprite;

	pSprite= GET_NATIVE_OBJECT(env,jthis);

	if(pSprite)
	{
		if (jListener == 0)
		{
		    pSprite->animationCBMethod = NULL;
		    pSprite->animationCBObject = 0;
		}
		else
		{
		    clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(jListener));
		    if (clsp != NULL)
		    {
				method = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
				pSprite->animationCBMethod = method;
				pSprite->animationCBObject = jListener;
				set_persistent_flag(g_mchai_gp,jListener);
		    }
		}
	}
}


NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setBlitMode(NatEnv * env, jobject jThis, jint jBlitParam, jint jBlitMode)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, jThis);

	error = APIGamesEngine_Sprite_SetBlitMode(pSprite, (ULONG)jBlitParam, (ULONG)jBlitMode);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error setting blit mode."));
		RaiseGamesEngineException(error);
	}
}


NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setClipBounds(NatEnv *  pEnv, jobject jThis, jobject jClipRectangle)
{
	GESTATUS errorVal;
	Sprite* pSprite = GET_NATIVE_OBJECT(pEnv,jThis);
	ULONG 	*pX = (ULONG *)&(((jint *)( GET_OBJPTR( pEnv, jClipRectangle) ))[0]),
			*pY = (ULONG *)&(((jint *)( GET_OBJPTR( pEnv, jClipRectangle) ))[1]),
			*pWidth = (ULONG *)&(((jint *)( GET_OBJPTR( pEnv, jClipRectangle) ))[2]),
			*pHeight = (ULONG *)&(((jint *)( GET_OBJPTR( pEnv, jClipRectangle) ))[3]);

	errorVal = APIGamesEngine_Sprite_SetClipBounds(pSprite, *pX, *pY, *pWidth, *pHeight);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Could not set the clip Bounds. %d.", errorVal));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setCollisionArea(NatEnv *  env, jobject jThis, jobject arg0)
{
    Sprite* sprite = GET_NATIVE_OBJECT(env,jThis);
    CollisionArea* area = GET_NATIVE_OBJECT(env,arg0);
    if(sprite->collisionArea)
    {
        switch(sprite->collisionArea->type)
        {
            case COLLISION_AREA_RECTANGLE:
                APIGamesEngine_RectangleCollisionArea_Destroy((CollisionAreaRectangle*)(sprite->collisionArea));
                break;

            case COLLISION_AREA_CIRCLE:
                APIGamesEngine_CircleCollisionArea_Destroy((CollisionAreaCircle*)(sprite->collisionArea));
                break;

            case COLLISION_AREA_POLYGON:
                APIGamesEngine_PolygonCollisionArea_Destroy((CollisionAreaPolygon*)(sprite->collisionArea));
                break;

             case COLLISION_AREA_UNKNOWN:
             default:
                break;
        }
    }
    sprite->collisionArea = area;
    area->numRefs++;
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setDepth(NatEnv *  env, jobject THIS, jint jDepth)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_SetDepth(pSprite, (USHORT)jDepth);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error while setting depth"));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setFill(NatEnv *  env, jobject THIS, jboolean arg0)
{
	Sprite *pSprite;
	pSprite = GET_NATIVE_OBJECT(env, THIS);
	pSprite->isFill = (BOOLEAN)arg0;

}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setFillColorRGB(NatEnv *  env, jobject THIS, jint jFillColor)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_SetFillColor(pSprite, (ULONG)jFillColor);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error while setting fill color"));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setAlignmentPoint(NatEnv *  env, jobject jThis, jint jCentreX, jint jCentreY)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, jThis);

	error = APIGamesEngine_Sprite_SetCustomAlignment(pSprite, (LONG)jCentreX, (LONG)jCentreY);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error while setting custom alignment. (%d).", error));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setPenColorRGB(NatEnv *  env, jobject THIS, jint jPenColor)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_SetPenColor(pSprite, (ULONG)jPenColor);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Sprite: error while setting Pen Color"));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setPenHeight(NatEnv *  env, jobject THIS, jint jPenHeight)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_SetPenHeight(pSprite, (USHORT)jPenHeight);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error while setting Pen Height"));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setPenWidth(NatEnv *  env, jobject THIS, jint jPenWidth)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_SetPenWidth(pSprite, (USHORT)jPenWidth);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error while setting Pen width"));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setVisible(NatEnv *  env, jobject THIS, jboolean jVisiblity)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_SetVisible(pSprite, (BOOLEAN)jVisiblity);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error while setting Visiblity"));
		RaiseGamesEngineException(error);
	}
}


NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setX(NatEnv *  env, jobject THIS, jint jx)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_SetX(pSprite, jx);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error while setting Visiblity"));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_setY(NatEnv *  env, jobject THIS, jint jY)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_SetY(pSprite, jY);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error while setting Visiblity"));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_startAnimations(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_startAnimations(pSprite);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error while setting start animation flag"));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_stopAnimations(NatEnv *  env, jobject THIS)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, THIS);

	error = APIGamesEngine_Sprite_stopAimations(pSprite);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Sprite: error while setting stopping animation flag"));
		RaiseGamesEngineException(error);
	}

}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_constructor(NatEnv * env, jobject jThis, jobject jFont, jstring jString)
{
	TextSprite* pTextSprite = NULL;
    	DavinciFont* pFont = NULL;
	UBYTE fontEncoding;
    	DavinciCanvas *pCanvas = GetOffScreenCanvasRef();
	GESTATUS errorVal;
	ULONG fontEngineType = 0;
	pFont = GET_NATIVE_FONT(env, jFont);

	pTextSprite = GET_NATIVE_OBJECT(env, jThis);

	errorVal = GEGFX_SetFont(pCanvas, pFont);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to set font to the off screen canvas.%d.", errorVal));
		RaiseGamesEngineException(errorVal);
	}

	errorVal = GEGFX_GetCurrentFontCharacterEncoding( pCanvas, &fontEncoding);
    if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to get the current character encoding.%d.", errorVal));
		RaiseGamesEngineException(errorVal);
	}
	errorVal = GEGFX_GetFontEngineType( pFont, &fontEngineType);
    if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to get the current character encoding.%d.", errorVal));
		RaiseGamesEngineException(errorVal);
	}

	if (jString)
	{
    	if (JavaStringToCoreString( env, jString, fontEncoding,fontEngineType ) < 0 )
    	{
    		DEBUG_ERROR(("Some wierd issue while converting java to core string."));

     		/* failed conversion, just treat as null, should never happen */
      	RaiseGamesEngineException(ERROR_OPERATION_FAILED);
    	}
		else
		{
			errorVal = APIGamesEngine_TextSprite_Create(&pTextSprite, pFont, tempStringBuffer);
			if(errorVal != ERROR_OK)
        	{
              	DEBUG_ERROR(("Unable to create the text sprite. %d.", errorVal));
			RaiseGamesEngineException(errorVal);
        	}
			else
			{
				SET_NATIVE_OBJECT( env, jThis, pTextSprite);
			    	uChaiSetFinalizeCallback( env, jThis, SpriteFinalizer);

				pTextSprite->jRenderObj = jThis;
			}
		}
	}
	else
       {
       	DEBUG_ERROR(("String passed is null."));
       	/* null object reference, throw exception as required by Java API */
       	signal_exception( env, FD_errNULL_PTR, (MCError)0 );
       }
}

NATEXPORT jstring NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_getText(NatEnv *  env, jobject THIS)
{
	TextSprite *pTextSprite;
	jstring retString;

	pTextSprite = GET_NATIVE_OBJECT(env, THIS);

	if(pTextSprite->pText2Draw == NULL)
	{
		DEBUG_WARNING(("Null string present."));
		retString = allocateJavaStringFromDVBString(env, (u8 *)"");
	}
	else
	{
		retString = allocateJavaStringFromDVBString(env, pTextSprite->pText2Draw);
	}

	return retString;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_getLineGap(NatEnv *  env, jobject THIS)
{
	TextSprite *pTextSprite;
	ULONG lineGap;
	GESTATUS errorVal;

	pTextSprite = GET_NATIVE_OBJECT(env, THIS);

	errorVal = APIGamesEngine_TextSprite_GetLineGap(pTextSprite, &lineGap);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("error getting the line gap"));
		RaiseGamesEngineException(errorVal);
		return (jint)0;
	}
	return (jint)lineGap;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_getTextAlignment(NatEnv *  env, jobject THIS)
{
	TextSprite *pTextSprite;
	LONG textAlignment;
	GESTATUS errorVal;

	pTextSprite = GET_NATIVE_OBJECT(env, THIS);

	errorVal = APIGamesEngine_TextSprite_GetTextAlignment(pTextSprite, &textAlignment);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("error getting the text colour"));
		RaiseGamesEngineException(errorVal);
		return (jint)0;
	}
	return (jint)textAlignment;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_getTextMode(NatEnv *  env, jobject THIS)
{
	TextSprite *pTextSprite;
	ULONG textMode;
	GESTATUS errorVal;

	pTextSprite = GET_NATIVE_OBJECT(env, THIS);

	errorVal = APIGamesEngine_TextSprite_GetTextMode(pTextSprite, &textMode);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("error getting the text colour"));
		RaiseGamesEngineException(errorVal);
		return (jint)0;
	}
	return (jint)textMode;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_getTextShadowColorRGB(NatEnv *  env, jobject THIS)
{
	TextSprite *pTextSprite;
	ULONG textColor;
	GESTATUS errorVal;

	pTextSprite = GET_NATIVE_OBJECT(env, THIS);

	errorVal = APIGamesEngine_TextSprite_GetTextShadowColor(pTextSprite, &textColor);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("error getting the text colour"));
		RaiseGamesEngineException(errorVal);
		return (jint)0;
	}
	return (jint)textColor;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_paint(NatEnv *  env, jobject jThis)
{
	GESTATUS errorVal = ERROR_OK;
	TextSprite *pTextSprite = GET_NATIVE_OBJECT(env, jThis);
	DavinciCanvas* pOffScreen = GetOffScreenCanvasRef();

	if(!pOffScreen)
	{
		DEBUG_ERROR(("Unable to prepare draw canvas"));
		errorVal = ERROR_OPERATION_FAILED;
		RaiseGamesEngineException(errorVal);
	}

	/* Text paint works by considering it's current bounds completely. */
	errorVal = APIGamesEngine_TextSprite_Paint((RenderObject *)pTextSprite, pOffScreen, &(pTextSprite->currCanvasBounds));
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with painting of text sprite"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_setFontN(NatEnv *  env, jobject jThis, jobject jFont)
{
	TextSprite *pTextSprite;
	DavinciFont *pFont;
	GESTATUS errorVal;

	pFont = GET_NATIVE_FONT(env, jFont);

	pTextSprite = GET_NATIVE_OBJECT(env, jThis);

	errorVal = APIGamesEngine_TextSprite_SetFont(pTextSprite, pFont);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Error while setting font. (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_setText(NatEnv *  env, jobject jThis, jstring jString)
{
	TextSprite *pTextSprite;
	UBYTE fontEncoding;
    	DavinciCanvas *pCanvas = GetOffScreenCanvasRef();
	GESTATUS errorVal;
	ULONG fontEngineType = 0;
	pTextSprite = GET_NATIVE_OBJECT(env, jThis);

	errorVal = GEGFX_SetFont(pCanvas, pTextSprite->pFont);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to set font to the off screen canvas.%d.", errorVal));
		RaiseGamesEngineException(errorVal);
	}

	errorVal = GEGFX_GetCurrentFontCharacterEncoding( pCanvas, &fontEncoding);
    if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to get the current character encoding.%d.", errorVal));
		RaiseGamesEngineException(errorVal);
	}

	errorVal = GEGFX_GetFontEngineType( pTextSprite->pFont, &fontEngineType);
    if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to get the current character encoding.%d.", errorVal));
		RaiseGamesEngineException(errorVal);
	}

	if (jString)
	{
            	if (JavaStringToCoreString( env, jString, fontEncoding,fontEngineType ) < 0 )
            	{
            		DEBUG_ERROR(("Some wierd issue while converting java to core string."));

             		/* failed conversion, just treat as null, should never happen */
              	RaiseGamesEngineException(ERROR_OPERATION_FAILED);
            	}
		else
		{
			errorVal = APIGamesEngine_TextSprite_SetTextString(pTextSprite, tempStringBuffer);
			if(errorVal != ERROR_OK)
			{
	            		DEBUG_ERROR(("Unable to set a new text string to sprite."));

		             	RaiseGamesEngineException(errorVal);
			}
		}
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_setLineGap(NatEnv *  env, jobject THIS, jint jLineGap)
{
	TextSprite *pTextSprite;
	GESTATUS errorVal;

	pTextSprite = GET_NATIVE_OBJECT(env, THIS);

	errorVal = APIGamesEngine_TextSprite_SetLineGap(pTextSprite, (ULONG)jLineGap);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("error while setting line gap"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_setTextAlignment(NatEnv *  env, jobject THIS, jint jTextAlign)
{
	TextSprite *pTextSprite;
	GESTATUS errorVal;

	pTextSprite = GET_NATIVE_OBJECT(env, THIS);

	errorVal = APIGamesEngine_TextSprite_SetTextAlignment(pTextSprite, (ULONG)jTextAlign);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("error while setting Text Alignment"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_setTextMode(NatEnv *  env, jobject THIS, jint jMode)
{
	TextSprite *pTextSprite;
	GESTATUS errorVal;

	pTextSprite = GET_NATIVE_OBJECT(env, THIS);

	errorVal = APIGamesEngine_TextSprite_SetTextMode(pTextSprite, (ULONG)jMode);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("error while setting Text mode"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_setTextShadowColorRGB(NatEnv *  env, jobject THIS, jint jTextColor)
{
	TextSprite *pTextSprite;
	GESTATUS errorVal;

	pTextSprite = GET_NATIVE_OBJECT(env, THIS);

	errorVal = APIGamesEngine_TextSprite_SetTextShadowColor(pTextSprite, (ULONG)jTextColor);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("error while setting Text shadow color"));
		RaiseGamesEngineException(errorVal);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_startAnimation(NatEnv *env , jobject jThis, jobject jAnimation)
{
	Sprite *pSprite;
	AnimConfig *pAnimConfig;
	GESTATUS errorVal;

	pSprite = GET_NATIVE_OBJECT(env, jThis);
	pAnimConfig = GET_NATIVE_OBJECT(env, jAnimation);

	errorVal = APIGamesEngine_Sprite_StartAnimation(pSprite, pAnimConfig);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("error while startig animation"));
		RaiseGamesEngineException(errorVal);
	}


}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_stopAnimation(NatEnv * env, jobject jThis, jobject jAnimation)
{
	Sprite *pSprite;
	AnimConfig *pAnimConfig;
	GESTATUS errorVal;

	pSprite = GET_NATIVE_OBJECT(env, jThis);
	pAnimConfig = GET_NATIVE_OBJECT(env, jAnimation);

	errorVal = APIGamesEngine_Sprite_StopAnimation(pSprite, pAnimConfig);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("error while stopping animation"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_resetAllAnimations(NatEnv * env, jobject jThis)
{
	Sprite *pSprite;
	GESTATUS error;

	pSprite = GET_NATIVE_OBJECT(env, jThis);

	error = APIGamesEngine_Sprite_ResetAnimations(pSprite);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Sprite: error while resetting animations"));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_Sprite_resetAnimation(NatEnv * env, jobject jThis, jobject jAnimation)
{
	Sprite *pSprite;
	AnimConfig *pAnimConfig;
	GESTATUS errorVal;

	pSprite = GET_NATIVE_OBJECT(env, jThis);
	pAnimConfig = GET_NATIVE_OBJECT(env, jAnimation);

	errorVal = APIGamesEngine_Sprite_ResetAnimation(pSprite, pAnimConfig);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("error while stopping animation"));
		RaiseGamesEngineException(errorVal);
	}
}



NATEXPORT void NATCALL Java_com_nds_core_gamesengine_sprite_TextSprite_transform(NatEnv * env, jobject THIS, jint jWrapX, jint jWrapY, jint jRotAngle, jint jScaleX, jint jScaleY)
{
	/* TODO: Handle all the transformations here. */
#if 0
	ImageSprite* pImageSprite = GET_NATIVE_OBJECT(env, THIS);

	if(APIGamesEngine_ImageSprite_wrapImage(pImageSprite, (LONG)jWrapX, (LONG)jWrapY) != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with wrapping of image sprite"));
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}

	if(APIGamesEngine_ImageSprite_rotate(pImageSprite, (LONG)jRotAngle) != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with rotating of image sprite"));
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}

	if(APIGamesEngine_ImageSprite_scaleImage(pImageSprite, (LONG)jScaleX, (LONG)jScaleY) != ERROR_OK)
	{
		DEBUG_ERROR(("Facing issue with scaling of image sprite"));
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}
#endif
}

#endif /* FEATURE_GAMESENGINE */


