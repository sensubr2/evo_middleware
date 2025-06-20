#include "type.h"

#ifdef FEATURE_GAMESENGINE

#include "vm_defs.h"

#include "mchai.h"
#include "load.h"

#include "platform.h"
#include "nat.h"

#include "apitype.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "apigui.h"
#include "api_dvci.h"

#include "layermanager.h"
#include "applog.h"
#include "tiledlayer.h"
#include "sprite.h"
#include "gamecontroller.h"


/* TODO: Test this finalizer */
static void LayerManagerFinalizer(void* env, jobject thisObj)
{
	GESTATUS errorVal = ERROR_OK;
	errorVal = APIGamesEngine_LayerManager_Destroy();
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Layer manager not getting cleared up. (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}
	errorVal = APIGamesEngine_GameController_Destroy();
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Game controller destroy error. (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}
}


NATEXPORT void NATCALL Java_com_nds_core_gamesengine_LayerManager_create(NatEnv *env, jobject THIS){
	GESTATUS errorVal = ERROR_OK;
	errorVal = APIGamesEngine_LayerManager_Create();
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Can not create layer manager. (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}
	else
	{
	    	uChaiSetFinalizeCallback( env, THIS, LayerManagerFinalizer);
	}
}


NATEXPORT void NATCALL Java_com_nds_core_gamesengine_LayerManager_add__Lcom_nds_core_gamesengine_background_TiledLayer_2(NatEnv *env, jobject THIS, jobject jTiledLyer)
{
	GESTATUS errorVal = ERROR_OK;
	RenderObject *tiledLayer =  GET_NATIVE_OBJECT(env, jTiledLyer);

	errorVal = APIGamesEngine_LayerManager_Add(tiledLayer);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Can not add tiled layer to layer manager. (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_LayerManager_add__Lcom_nds_core_gamesengine_sprite_Sprite_2(NatEnv *env, jobject THIS, jobject jSprite)
{
	GESTATUS errorVal = ERROR_OK;
	RenderObject *sprite = GET_NATIVE_OBJECT(env, jSprite);

	errorVal = APIGamesEngine_LayerManager_Add(sprite);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Can not add sprite to layer manager. (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT jboolean NATCALL Java_com_nds_core_gamesengine_LayerManager_contains__Lcom_nds_core_gamesengine_background_TiledLayer_2(NatEnv *env, jobject THIS, jobject jTiledLayer)
{
	GESTATUS errorVal = ERROR_OK;
	RenderObject *pRenderObject = GET_NATIVE_OBJECT(env, jTiledLayer);
	BOOLEAN foundObj = FALSE;

	errorVal = APIGamesEngine_LayerManager_Contains(pRenderObject, &foundObj);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR((" Some problem with determining containment of layer in layer manager. (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}
	return (jboolean)foundObj;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_gamesengine_LayerManager_contains__Lcom_nds_core_gamesengine_sprite_Sprite_2(NatEnv *env, jobject THIS, jobject arg0)
{
	GESTATUS errorVal = ERROR_OK;
	RenderObject *pRenderObject = GET_NATIVE_OBJECT(env, arg0);
	BOOLEAN foundObj = FALSE;

	errorVal = APIGamesEngine_LayerManager_Contains(pRenderObject, &foundObj);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Some problem with determining containment of sprite in layer manager. (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}
	return (jboolean)foundObj;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_LayerManager_invalidate(NatEnv *env, jobject THIS, jint x1, jint y1, jint x2, jint y2)
{
	GESTATUS errorVal = ERROR_OK;
	Rectangle invalidatedRect;
	invalidatedRect.x1 = (USHORT)x1;
	invalidatedRect.y1 = (USHORT)y1;
	invalidatedRect.x2 = (USHORT)x2;
	invalidatedRect.y2 = (USHORT)y2;

	errorVal = APIGamesEngine_LayerManager_InvalidateRect(&invalidatedRect);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Issues with invalidating rect. (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_LayerManager_removeAll(NatEnv *env, jobject THIS)
{
	GESTATUS errorVal = ERROR_OK;

	errorVal = APIGamesEngine_LayerManager_RemoveAll();
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Can not remove all objects from layer manager. (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}

}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_LayerManager_removeAllLayers(NatEnv *env, jobject THIS)
{
	GESTATUS errorVal = ERROR_OK;

	errorVal = APIGamesEngine_LayerManager_RemoveAllLayers();
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Can not remove all tiled layers from layer manager."));
		RaiseGamesEngineException(errorVal);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_LayerManager_removeAllSprites(NatEnv *env, jobject THIS)
{
	GESTATUS errorVal = ERROR_OK;

	errorVal = APIGamesEngine_LayerManager_RemoveAllSprites();
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Can not remove all sprites from layer manager. (%d).", errorVal));
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_LayerManager_remove__Lcom_nds_core_gamesengine_background_TiledLayer_2(NatEnv *env, jobject THIS, jobject jTiledLayer)
{
	GESTATUS errorVal = ERROR_OK;
	RenderObject *pTiledLayer =  GET_NATIVE_OBJECT(env, jTiledLayer);

	errorVal = APIGamesEngine_LayerManager_Remove(pTiledLayer);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Can not remove tiled layer from layer manager."));
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_LayerManager_remove__Lcom_nds_core_gamesengine_sprite_Sprite_2(NatEnv *env, jobject THIS, jobject jSprite)
{
	GESTATUS errorVal = ERROR_OK;
	RenderObject *pSprite = GET_NATIVE_OBJECT(env, jSprite);

	errorVal = APIGamesEngine_LayerManager_Remove(pSprite);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Can not remove sprite from layer manager."));
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_LayerManager_update(NatEnv *  env, jobject THIS)
{
	GESTATUS errorVal = ERROR_OK;

	errorVal = APIGamesEngine_LayerManager_Paint();
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Issues with paint in layer manager."));
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}
}

#endif  /* FEATURE_GAMESENGINE */
