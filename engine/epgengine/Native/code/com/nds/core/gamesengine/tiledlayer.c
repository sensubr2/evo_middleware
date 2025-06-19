#include "type.h"

#ifdef FEATURE_GAMESENGINE

#include "gamesengine.h"
#include "tiledlayer.h"
#include "nds_comm.h"
#include "applog.h"
#include "nat.h"
#include "natdavinci.h"


extern Globals* g_mchai_gp;

static
void TiledLayerFinalizer( void *env, jobject jthis )
{
	GESTATUS error = ERROR_OK;
	TiledLayer* tiledLayer = (TiledLayer*)GET_NATIVE_OBJECT(env, jthis);
	error = TiledLayerModifyCount( tiledLayer, FALSE);
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_constructor__IIILcom_nds_core_gamesengine_Image_2Lcom_nds_core_CoreFile_2Z(
											NatEnv *env , jobject jthis,
											jint tileWidth, jint tileHeight, jint tiletype,
											jobject tileSetData, jobject tileMapData, jboolean jCacheEnabled)
{
	TiledLayer* tiledLayer = NULL;
	void *arrayData = NULL;
	Image* pTileSet = NULL;
	ULONG arrayLen = 0;
	LONG* tileMap = NULL;
	LONG tileMapRows, tileMapColumns;
	GESTATUS error = ERROR_OK;

	if (tileSetData == (jobject)0 || tileMapData == (jobject)0)
	{
		DEBUG_ERROR(("NULL tileset or Tilemap data"));
		RaiseGamesEngineException(ERROR_NULLPTR);
	}
	else
	{
		coreFileGetData(tileMapData, (UBYTE**)&arrayData, &arrayLen);
		if((arrayData == NULL) || (arrayLen == 0))
		{
			error = ERROR_NULLPTR;
			DEBUG_ERROR(("File is empty."));
			RaiseGamesEngineException(error);
		}
		else
		{
			GetTileMapData(arrayData,arrayLen, &tileMap, &tileMapRows,&tileMapColumns);
			if(arrayData == NULL ||  arrayLen == 0)
			{
				DEBUG_ERROR(("Failed to get tilemap data"));
				error = ERROR_OPERATION_FAILED;
			}
			else
			{
				pTileSet = GET_NATIVE_OBJECT(env, tileSetData);
				if(pTileSet != NULL)
				{
					error = APIGamesEngine_TiledLayer_Create( (LONG)tileMapRows, (LONG)tileMapColumns,
																(LONG)tileWidth, (LONG)tileHeight,
																tileMap, pTileSet,
																tiletype, (BOOLEAN)jCacheEnabled, &tiledLayer);
					if(error == ERROR_OK)
					{
						SET_NATIVE_OBJECT( env, jthis, tiledLayer );
					    	uChaiSetFinalizeCallback( env, jthis, TiledLayerFinalizer );

						tiledLayer->jRenderObj = jthis;
					}
					else
					{
						DEBUG_ERROR(("Tiled Layer creation failed"));
						RaiseGamesEngineException(error);
					}

				}
				else
				{
					error = ERROR_OPERATION_FAILED;
					DEBUG_ERROR(("Failed to get tileset data"));
				}
			}
		}
	}
	/* TODO: Handle all errors and throw exceptions */
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_constructor__IIIIILcom_nds_core_gamesengine_Image_2_3IZ(
																	NatEnv * env , jobject jthis, jint rows, jint columns,
																	jint tileWidth, jint tileHeight, jint tileType,
																	jobject tileSetData, jintArray tileMapData, jboolean jCacheEnabled)
{
	TiledLayer* tiledLayer;
	Image *pTileSet = NULL;
	LONG arrayLen = 0,i;
	LONG *tileMap = NULL, *tileMapNative = NULL;
	GESTATUS error = ERROR_OK;

	if (tileSetData == (jobject)0 || tileMapData == (jobject)0)
	{
		DEBUG_ERROR(("NULL tileset or Tilemap data"));
		RaiseGamesEngineException(ERROR_NULLPTR);
	}
	else
	{
		tileMap = JARRAY_INT_DATA(env,tileMapData);
		arrayLen = JARRAY_LEN(env,tileMapData);
		GEMALLOC_AND_CHECK( tileMapNative, LONG*, (arrayLen*sizeof(LONG)) );
		if(!tileMapNative)
		{
			RaiseGamesEngineException(ERROR_NOMEM);
			return;
		}

		for(i=0; i< arrayLen; i++)
		{
			tileMapNative[i] = tileMap[i];
		}


		if(arrayLen != rows*columns)
		{
			DEBUG_ERROR(("Invalid tileMap"));
			return;
		}

		pTileSet = GET_NATIVE_OBJECT(env, tileSetData);

		if(pTileSet != NULL)
		{
			error = APIGamesEngine_TiledLayer_Create( (LONG)rows, (LONG)columns,
														(LONG)tileWidth, (LONG)tileHeight,
														tileMapNative, pTileSet,
														tileType, (BOOLEAN)jCacheEnabled, &tiledLayer);
			if(error == ERROR_OK)
			{
				SET_NATIVE_OBJECT(env, jthis, tiledLayer);
			    	uChaiSetFinalizeCallback(env, jthis, TiledLayerFinalizer);

				tiledLayer->jRenderObj = jthis;
			}
			else
			{
				DEBUG_ERROR(("Tiled Layer creation failed"));
				RaiseGamesEngineException(error);
			}

		}
		else
		{
			error = ERROR_OPERATION_FAILED;
			DEBUG_ERROR(("Failed to get tileset data"));
		}
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_move(NatEnv * env, jobject jthis, jint offsetX, jint offsetY)
{
	TiledLayer* tiledLayer;
	ULONG wrapComplete = 0;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
		RaiseGamesEngineException(APIGamesEngine_TiledLayer_Move(tiledLayer, offsetX, offsetY, &wrapComplete));
	return (jint)wrapComplete;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_getBlitModeN(NatEnv * pEnv, jobject jThis, jobject jBlitArray)
{
	TiledLayer *pTiledLayer;
	ULONG* pBlitMode, *pBlitParam;
	GESTATUS error;
	i32 *int_ptr = NULL;
	pTiledLayer = GET_NATIVE_OBJECT(pEnv, jThis);
	int_ptr  =   (i32 *)JARRAY_INT_DATA(pEnv, jBlitArray);
	pBlitParam = (ULONG*)(&(int_ptr[0]));
	pBlitMode = (ULONG*)(&(int_ptr[1]));
	error = APIGamesEngine_TiledLayer_GetBlitMode(pTiledLayer, pBlitParam, pBlitMode);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error getting blit mode."));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_getDepth(NatEnv * env, jobject jthis)
{
	TiledLayer* tiledLayer;
	USHORT depth;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_GetDepth(tiledLayer,(USHORT*)&depth));
	return (jint) depth;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setDepth(NatEnv * env, jobject jthis, jint depth)
{
	TiledLayer* tiledLayer;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_SetDepth(tiledLayer,(USHORT)depth));
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_getID(NatEnv * env, jobject jThis)
{
	TiledLayer *pTiledLayer;
	ULONG id;
	GESTATUS error;

	pTiledLayer = GET_NATIVE_OBJECT(env, jThis);

	error = APIGamesEngine_TiledLayer_GetId(pTiledLayer, &id);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error getting tiled layer ID"));
		RaiseGamesEngineException(error);
		return (jint)0;
	}
	return (jint)id;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_getOffsetX(NatEnv * env, jobject jthis)
{
	TiledLayer* tiledLayer;
	Point offset;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_GetOffset(tiledLayer,&offset));
	return (jint) offset.x;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_getOffsetY(NatEnv * env, jobject jthis)
{
	TiledLayer* tiledLayer;
	Point offset;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_GetOffset(tiledLayer,&offset));
	return (jint) offset.y;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_isVisible(NatEnv *  env, jobject THIS)
{
	BOOLEAN filled = FALSE;
	GESTATUS error;
	TiledLayer* pTiledLayer = GET_NATIVE_OBJECT(env,THIS);

	error = APIGamesEngine_TiledLayer_IsVisible(pTiledLayer, &filled);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Tiled Layer: error creating sprite"));
		RaiseGamesEngineException(error);
		return (jboolean)0;
	}
	return (jboolean)filled;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setOffsetX(NatEnv * env, jobject jthis, jint offsetX)
{
	GESTATUS errorVal = ERROR_OK;
	TiledLayer* tiledLayer;
	Point offset;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);

	errorVal = APIGamesEngine_TiledLayer_GetOffset(tiledLayer,&offset);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Issue while getting offset. %d.", errorVal));
		RaiseGamesEngineException(errorVal);
		return (jint)0;
	}
	offset.x = offsetX;
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_SetOffset(tiledLayer,offset));
	/* TODO: Return the WRAP value */
	return (jint)0;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setOffsetY(NatEnv * env, jobject jthis, jint offsetY)
{
	GESTATUS errorVal = ERROR_OK;
	TiledLayer* tiledLayer;
	Point offset;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);

	errorVal = APIGamesEngine_TiledLayer_GetOffset(tiledLayer,&offset);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Issue while getting offset. %d.", errorVal));
		RaiseGamesEngineException(errorVal);
		return (jint)0;
	}
	offset.y = offsetY;
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_SetOffset(tiledLayer,offset));
	return (jint)0;
}



static GESTATUS getCanvasObject(NatEnv *env , ObjRef obj,DavinciCanvas* canvas)
{
	GESTATUS error = ERROR_OK;
	ObjRef* objRef;
	GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);
	*jniCanvasRef = APIMalloc(sizeof(JNICanvas));
	if (*jniCanvasRef != NULL)
	{
		(*jniCanvasRef)->davinciCanvasRef = canvas;
		(*jniCanvasRef)->jfontArray = (jobjectArray)NULL;
		(*jniCanvasRef)->jniFont = NULL;
		objRef = (ObjRef*)GET_OBJPTR(g_mchai_gp,obj);
		objRef[0] = (jint)(*jniCanvasRef);
	}
	else
	{
		error = ERROR_NOMEM;
	}

	return error;
}



NATEXPORT jobject NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_getTile(NatEnv * env, jobject jthis, jint index)
{
	TiledLayer* tiledLayer;
	ClassID cid;
	ObjRef obj;
	DavinciCanvas* canvas;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_GetTile(tiledLayer, index, &canvas));

	cid = find_class(g_mchai_gp, (UBYTE*)CANVAS_CLASS_NAME_STRING, CANVAS_CLASS_NAME_LENGTH);
	obj = allocate_object(g_mchai_gp, cid, 0);
	RaiseGamesEngineException(getCanvasObject(env,obj,canvas));
	return (jobject) obj;
}

NATEXPORT jobject NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_getViewport(NatEnv * env, jobject jthis)
{
	TiledLayer* tiledLayer;
	ClassID cid;
	ObjRef obj;
	ObjRef* objRef;
	Rectangle viewPort;

	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_GetViewport(tiledLayer,&viewPort));

	cid = find_class(g_mchai_gp, (UBYTE*)RECTANGLE_CLASS_NAME_STRING, RECTANGLE_CLASS_NAME_LENGTH);
	obj = allocate_object(g_mchai_gp, cid, 0);
	objRef = (ObjRef*)GET_OBJPTR(g_mchai_gp,obj);

	objRef[0] = (jint) viewPort.x1;
	objRef[1] = (jint) viewPort.y1;
	objRef[2] = (jint) viewPort.x2 - viewPort.x1;
	objRef[3] = (jint) viewPort.y2 - viewPort.y1;

	return (jobject) obj;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_getWrap(NatEnv * env, jobject jthis)
{
	TiledLayer* tiledLayer;
	BOOLEAN wrapX, wrapY;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_GetWrap(tiledLayer,&wrapX, &wrapY));
	return (jint) ((jint)wrapX | (jint)wrapY);
}

#if 0
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setAnimatedTile(NatEnv * env, jobject jthis, jint index, jintArray tileSeq, jint repeatCount, jboolean retainLastTile)
{
	TiledLayer* tiledLayer;
	LONG* seqData;
	LONG seqLen;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);

	seqData = (LONG*)JARRAY_BYTE_DATA(env,tileSeq);
	seqLen  = JARRAY_LEN(env,tileSeq);
	APIGamesEngine_TiledLayer_SetAnimatedTile(tiledLayer,index,seqData,seqLen,repeatCount,retainLastTile);
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setTile(NatEnv * env, jobject jthis, jint rowNum, jint colNum, jint tileSetIndex)
{
	TiledLayer* tiledLayer;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_SetTile(tiledLayer,(LONG)rowNum,(LONG)colNum,(LONG)tileSetIndex));
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setTilemap__Lcom_nds_core_CoreFile_2(NatEnv * env, jobject jthis, jobject tileMapData)
{
	void *arrayData = NULL;
	ULONG arrayLen = 0;
	LONG* tileMap = NULL;
	LONG tileMapRows, tileMapColumns;
	TiledLayer* tiledLayer;
	GESTATUS error = ERROR_OK;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);

	if (  tileMapData == (jobject)0)
	{
		DEBUG_ERROR(("NULL Tilemap data"));
		RaiseGamesEngineException(ERROR_NULLPTR);
	}
	else
	{
		  coreFileGetData(tileMapData, (UBYTE**)&arrayData, &arrayLen);
		  if((arrayData == NULL) || (arrayLen == 0))
		{
			error = ERROR_NULLPTR;
			DEBUG_ERROR(("File is empty."));
			RaiseGamesEngineException(error);
		}
		else
		{
			GetTileMapData(arrayData,arrayLen, &tileMap, &tileMapRows,&tileMapColumns);
			  if(arrayData == NULL ||  arrayLen == 0)
			{
				DEBUG_ERROR(("Failed to get tilemap data"));
				error = ERROR_OPERATION_FAILED;
			}
			else
			{
				RaiseGamesEngineException(APIGamesEngine_TiledLayer_SetTileMap(tiledLayer,tileMap, 0, (LONG)tileMapRows,(LONG)tileMapColumns));				
			}
		}
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setTilemap___3III(NatEnv * env, jobject jthis, jintArray tileMapData, jint rows, jint columns)
{
	LONG* tileMapArrayData;
	LONG tileMapArrayLen;
	TiledLayer* tiledLayer;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);

	set_persistent_flag(g_mchai_gp,tileMapData);
	tileMapArrayData = (LONG*)JARRAY_BYTE_DATA(env,tileMapData);
	tileMapArrayLen	= JARRAY_LEN(env,tileMapData);
	if(tileMapArrayLen != rows * columns)
	{
		RaiseGamesEngineException(ERROR_BADPARAM);
	}
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_SetTileMap(tiledLayer,tileMapArrayData, tileMapData, (LONG)rows,(LONG)columns));
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setTileset(NatEnv * env, jobject jthis, jobject tileSetData,jint tileWidth, jint tileHeight)
{
	Image* pTileSet = NULL;
	TiledLayer* tiledLayer;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);

	pTileSet = GET_NATIVE_OBJECT(env,tileSetData);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_SetTileSet(tiledLayer, pTileSet,(LONG) tileWidth,(LONG) tileHeight));
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_addTileset(NatEnv * env, jobject jthis, jobject tileSetData,jint tileWidth, jint tileHeight)
{
	Image* pTileSet = NULL;
	TiledLayer* tiledLayer;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	pTileSet = GET_NATIVE_OBJECT(env,tileSetData);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_AddTileSet(tiledLayer, pTileSet,(LONG) tileWidth,(LONG) tileHeight));
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setBlitMode(NatEnv * env, jobject jThis, jint jBlitParam, jint jBlitMode)
{
	TiledLayer *pTiledLayer;
	GESTATUS error;

	pTiledLayer = GET_NATIVE_OBJECT(env, jThis);

	error = APIGamesEngine_TiledLayer_SetBlitMode(pTiledLayer, (ULONG)jBlitParam, (ULONG)jBlitMode);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error setting blit mode."));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setViewport(NatEnv * env, jobject jthis, jint x, jint y, jint w, jint h)
{
	Rectangle rectangle;
	TiledLayer* tiledLayer;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);

	rectangle.x1 = x;
	rectangle.x2 = x + w;
	rectangle.y1 = y;
	rectangle.y2 = y + h;
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_SetViewport(tiledLayer,rectangle));
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setVisible(NatEnv *  env, jobject THIS, jboolean jVisiblity)
{
	GESTATUS errorVal;
	TiledLayer* pTiledLayer = GET_NATIVE_OBJECT(env,THIS);

	errorVal = APIGamesEngine_TiledLayer_SetVisibility(pTiledLayer, (BOOLEAN)jVisiblity);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("[GE]:Tiled Layer: error while setting Visiblity"));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_setWrap(NatEnv * env, jobject jthis, jint wrap)
{
	BOOLEAN wrapX, wrapY;
	TiledLayer* tiledLayer;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	wrapX = wrap  & 1;
	wrapY = wrap & 2;
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_SetWrap(tiledLayer,wrapX,wrapY));
}

#if 0
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_startAnimations(NatEnv * env, jobject jthis)
{
	TiledLayer* tiledLayer;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	APIGamesEngine_TiledLayer_StartAnimations(tiledLayer);
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_stopAnimations(NatEnv * env, jobject jthis)
{
	TiledLayer* tiledLayer;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	APIGamesEngine_TiledLayer_StopAnimations(tiledLayer);
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_natSetTLEventHandler(NatEnv* env, jobject jthis, jobject jListener)
{
	Class *clsp;
	FDMethod* method;
	TiledLayer* tiledLayer;

	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	if(tiledLayer)
	{
		if (jListener == 0)
		{
		    tiledLayer->wrapCBMethod = NULL;
		    tiledLayer->wrapCBObject = 0;
		}
		else
		{
		    clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(jListener));
		    if (clsp != NULL)
		    {
				method = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
				tiledLayer->wrapCBMethod = method;
				tiledLayer->wrapCBObject = jListener;
				set_persistent_flag(g_mchai_gp,jListener);
		    }
		}
	}
}

#endif

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_lockToViewPort(NatEnv * env, jobject jthis)
{
	TiledLayer* tiledLayer;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_LockToViewPort(tiledLayer));
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_background_TiledLayer_unlockFromViewPort(NatEnv * env, jobject jthis)
{
	TiledLayer* tiledLayer;
	tiledLayer = GET_NATIVE_OBJECT(env,jthis);
	RaiseGamesEngineException(APIGamesEngine_TiledLayer_UnlockFromViewPort(tiledLayer));
}

#endif /* FEATURE_GAMESENGINE */

