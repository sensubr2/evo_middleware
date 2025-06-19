#include "type.h"

#ifdef FEATURE_GAMESENGINE

#include <string.h>
#include <stdio.h>
#include <stdarg.h>

#include "gamesengine.h"
#include "sprite.h"
#include "collision.h"
#include "applog.h"
#include "nat.h"


#define MIN_POLY_POINTS	3

static void CollisionManagerFinalizer(void *env, jobject jthis )
{
	APIGamesEngine_CollisionManager_Destroy();
}

static
void RectangleCollisionAreaFinalizer( void *env, jobject jthis )
{
	CollisionAreaRectangle* rectArea = (CollisionAreaRectangle*)GET_NATIVE_OBJECT(env, jthis);

	APIGamesEngine_RectangleCollisionArea_Destroy(rectArea);
	
}

static
void CircleCollisionAreaFinalizer( void *env, jobject jthis )
{
	CollisionAreaCircle* circleArea = (CollisionAreaCircle*)GET_NATIVE_OBJECT(env, jthis);

	APIGamesEngine_CircleCollisionArea_Destroy(circleArea);
	
}

static
void PolygonCollisionAreaFinalizer( void *env, jobject jthis )
{
	CollisionAreaPolygon* polyArea = (CollisionAreaPolygon*)GET_NATIVE_OBJECT(env, jthis);

	APIGamesEngine_PolygonCollisionArea_Destroy(polyArea);
	
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_collision_CircleCollisionArea_getOffsetX(NatEnv *  env, jobject jThis)
{
	CollisionAreaCircle* circleArea = GET_NATIVE_OBJECT(env,jThis);
	if(circleArea)
	{
		return (jint)(circleArea->center.x);
	}
	else
	{
		DEBUG_ERROR(("Null Pointer"));
		RaiseGamesEngineException(ERROR_NULLPTR);
		return (jint)0;
	}
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_collision_CircleCollisionArea_getOffsetY(NatEnv *  env, jobject jThis)
{
	CollisionAreaCircle* circleArea = GET_NATIVE_OBJECT(env,jThis);
	if(circleArea)
	{
		return (jint)(circleArea->center.y);
	}
	else
	{
		DEBUG_ERROR(("Null Pointer"));
		RaiseGamesEngineException(ERROR_NULLPTR);
		return (jint)0;
	}
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_collision_CircleCollisionArea_getRadius(NatEnv *  env, jobject jThis)
{
	CollisionAreaCircle* circleArea = GET_NATIVE_OBJECT(env,jThis);
	if(circleArea)
	{
		return (jint)(circleArea->radius);
	}
	else
	{
		DEBUG_ERROR(("Null Pointer"));
		RaiseGamesEngineException(ERROR_NULLPTR);
		return (jint)0;
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_CircleCollisionArea_setOffset(NatEnv *  env, jobject jThis, jint arg0, jint arg1)
{
	GESTATUS errorVal = ERROR_OK;
	CollisionAreaCircle* circleArea = GET_NATIVE_OBJECT(env,jThis);

	errorVal = APIGamesEngine_CircleCollisionArea_SetOffset(circleArea,(LONG)arg0,(LONG)arg1);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to set radius to circle collision area (%d)", errorVal));
		RaiseGamesEngineException(errorVal);
	}
	
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_CircleCollisionArea_setRadius(NatEnv *  env, jobject jThis, jint arg0)
{
	GESTATUS errorVal = ERROR_OK;
	CollisionAreaCircle* pCircleCollisionArea = GET_NATIVE_OBJECT(env,jThis);
	
	errorVal = APIGamesEngine_CircleCollisionArea_SetRadius(pCircleCollisionArea, (LONG) arg0);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to set radius to circle collision area (%d)", errorVal));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_CollisionManager_create(NatEnv * env, jobject jthis)
{
	if(APIGamesEngine_CollisionManager_Create() != ERROR_OK)
	{
		RaiseGamesEngineException(ERROR_OPERATION_FAILED);
	}
	else
	{
	    uChaiSetFinalizeCallback(env, jthis, CollisionManagerFinalizer);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_CollisionManager_addCollisionInterest(NatEnv * env, jobject jThis, jobject arg0, jobject arg1, jboolean arg2)
{
	Sprite *sprite1,*sprite2; 
	BOOLEAN mutualLink;
	GESTATUS error = ERROR_OK;
	
	sprite1 = (Sprite*) GET_NATIVE_OBJECT(env,arg0);
	sprite2 = (Sprite*) GET_NATIVE_OBJECT(env,arg1);

	if(arg2)
	{
		mutualLink = TRUE;
	}
	else
	{
		mutualLink = FALSE;
	}
	error = APIGamesEngine_CollisionManager_AddCollisionInterest_I(sprite1,sprite2,mutualLink);
}

NATEXPORT jboolean NATCALL Java_com_nds_core_gamesengine_collision_CollisionManager_checkCollision__Lcom_nds_core_gamesengine_sprite_Sprite_2Lcom_nds_core_gamesengine_sprite_Sprite_2(NatEnv *  env, jclass jClass, jobject spr1, jobject spr2)
{
	Sprite *sprite1, *sprite2;
	BOOLEAN result = FALSE;

	sprite1 = GET_NATIVE_OBJECT(env,spr1);
	sprite2 = GET_NATIVE_OBJECT(env,spr2);

	if(sprite1 && sprite2)
	{
		APIGamesEngine_CollisionManager_CheckCollision(sprite1,sprite2,&result);
	}
	return (jboolean) result;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_gamesengine_collision_CollisionManager_checkCollision__Lcom_nds_core_gamesengine_sprite_Sprite_2Ljava_awt_Point_2(NatEnv *  env, jclass jClass, jobject THIS, jobject arg0)
{
	Sprite *sprite1;
	Point  *point1;

	BOOLEAN result = FALSE;

	sprite1 = GET_NATIVE_OBJECT(env,THIS);

	point1 = (Point *)(GET_OBJPTR( env, arg0));
	GEMALLOC_AND_CHECK(point1, Point*, sizeof(CollisionAreaCircle));


	if(sprite1 && point1)
	{
		APIGamesEngine_CollisionManager_CheckCollision_withpoint(sprite1,point1,&result);
	}
	return (jboolean) result;
	
}

NATEXPORT jobjectArray NATCALL Java_com_nds_core_gamesengine_collision_CollisionManager_getCollisionResult(NatEnv * env , jobject jThis)
{
	return (APIGamesEngine_CollisionManager_GetCollisionResult());
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_CollisionManager_removeCollisionInterest(NatEnv * env, jobject jThis , jobject arg0, jobject arg1, jboolean flag)
{
	Sprite *sprite1,*sprite2;
	sprite1 = GET_NATIVE_OBJECT(env,arg0);
	sprite2 = GET_NATIVE_OBJECT(env,arg1);
	APIGamesEngine_CollisionManager_RemoveCollisionInterest_I(sprite1,sprite2);
}

#if 0
NATEXPORT jobjectArray NATCALL Java_com_nds_core_gamesengine_collision_PolygonCollisionArea_getPoints(NatEnv *  env, jobject jThis)
{
	CollisionAreaPolygon* polyArea;
	polyArea = GET_NATIVE_OBJECT(env,jThis);
	return (jobjectArray)0;
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_PolygonCollisionArea_setPoints(NatEnv *  env, jobject jThis, jobjectArray pts)
{
	SHORT numOfPoints;
	jobject* objectArray;
	Point *point, *p;
	GESTATUS error ;
	LONG i;
	CollisionAreaPolygon* polyArea;

	numOfPoints = JARRAY_LEN(env, pts);
	objectArray = JARRAY_OBJREF_DATA(env,pts);

	polyArea = GET_NATIVE_OBJECT(env,jThis);

	GEMALLOC_AND_CHECK(p, Point*, numOfPoints * sizeof(Point));

	if(!p)
	{
		error = ERROR_NOMEM;
		RaiseGamesEngineException(error);
		return;
	}
	
	for(i=0; i<numOfPoints; i++)
	{
		point = (Point*) GET_OBJPTR(env,objectArray[i]);
		p[i].x = point->x;
		p[i].y = point->y;
	}

	if(polyArea)
	{
		if(polyArea->polygonPoints)
		{
			GEFREE(polyArea->polygonPoints);
		}

		polyArea->polygonPoints = p;
		polyArea->numPoints = numOfPoints;
	}
	else
	{
		DEBUG_ERROR(("Null Pointer while getting native object"));
		RaiseGamesEngineException(ERROR_NULLPTR);
	}

}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_collision_RectangleCollisionArea_getHeight(NatEnv *  env, jobject jThis)
{
	CollisionAreaRectangle* rectArea = GET_NATIVE_OBJECT(env,jThis);
	if(rectArea)
	{
		return (jint)(rectArea->rectangle.y2 - rectArea->rectangle.y1);
	}
	else
	{
		DEBUG_ERROR(("Null Pointer"));
		RaiseGamesEngineException(ERROR_NULLPTR);
		return (jint)0;
	}
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_collision_RectangleCollisionArea_getOffsetX(NatEnv *  env, jobject jThis)
{
	CollisionAreaRectangle* rectArea = GET_NATIVE_OBJECT(env,jThis);
	if(rectArea)
	{
		return (jint)(rectArea->rectangle.x1);
	}
	else
	{
		DEBUG_ERROR(("Null Pointer"));
		RaiseGamesEngineException(ERROR_NULLPTR);
		return (jint)0;
	}
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_collision_RectangleCollisionArea_getOffsetY(NatEnv *  env, jobject jThis)
{
	CollisionAreaRectangle* rectArea = GET_NATIVE_OBJECT(env,jThis);
	if(rectArea)
	{
		return (jint)(rectArea->rectangle.y1);
	}
	else
	{
		DEBUG_ERROR(("Null Pointer"));
		RaiseGamesEngineException(ERROR_NULLPTR);
		return (jint)0;
	}
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_collision_RectangleCollisionArea_getWidth(NatEnv *  env, jobject jThis)
{
	CollisionAreaRectangle* rectArea = GET_NATIVE_OBJECT(env,jThis);
	if(rectArea)
	{
		return (jint)(rectArea->rectangle.x2 - rectArea->rectangle.x1);
	}
	else
	{
		DEBUG_ERROR(("Null Pointer"));
		RaiseGamesEngineException(ERROR_NULLPTR);
		return (jint)0;
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_RectangleCollisionArea_setHeight(NatEnv *  env, jobject jThis, jint arg0)
{
	GESTATUS errorVal = ERROR_OK;
	CollisionAreaRectangle* rectArea = GET_NATIVE_OBJECT(env,jThis);

	errorVal = APIGamesEngine_RectangleCollisionArea_SetHeight(rectArea, (LONG)arg0);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Issue while setting height to rectangle collision area (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_RectangleCollisionArea_setOffsetX(NatEnv *  env, jobject jThis, jint arg0)
{
	CollisionAreaRectangle* rectArea = GET_NATIVE_OBJECT(env,jThis);
	if(rectArea)
	{
		rectArea->rectangle.x2  = rectArea->rectangle.x2 - rectArea->rectangle.x1;
		rectArea->rectangle.x1 = (LONG)arg0;
		rectArea->rectangle.x2 = rectArea->rectangle.x2 + rectArea->rectangle.x1;
	}
	else
	{
		DEBUG_ERROR(("Null Pointer"));
		RaiseGamesEngineException(ERROR_NULLPTR);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_RectangleCollisionArea_setOffsetY(NatEnv *  env, jobject jThis, jint arg0)
{
	CollisionAreaRectangle* rectArea = GET_NATIVE_OBJECT(env,jThis);
	if(rectArea)
	{
		rectArea->rectangle.y2  = rectArea->rectangle.y2 - rectArea->rectangle.y1;
		rectArea->rectangle.y1 = (LONG)arg0;
		rectArea->rectangle.y2 = rectArea->rectangle.y2 + rectArea->rectangle.y1;
	}
	else
	{
		DEBUG_ERROR(("Null Pointer"));
		RaiseGamesEngineException(ERROR_NULLPTR);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_RectangleCollisionArea_setWidth(NatEnv *  env, jobject jThis, jint arg0)
{
	GESTATUS errorVal = ERROR_OK;
	CollisionAreaRectangle* rectArea = GET_NATIVE_OBJECT(env,jThis);

	errorVal = APIGamesEngine_RectangleCollisionArea_SetWidth(rectArea, (LONG)arg0);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Issue while setting the width to a rectangle collision area (%d).", errorVal));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT jobjectArray NATCALL Java_com_nds_core_gamesengine_collision_CollisionResult_getCollisionResult(NatEnv * env, jobject jthis, jobject jSprite)
{
	Sprite* sprite;
	jobjectArray obj;


	if(jSprite != (jobject)0)
	{
		sprite = GET_NATIVE_OBJECT(env,jSprite);
		obj = APIGamesEngine_CollisionResult_GetSprites(sprite);
	}
	else
	{
		RaiseGamesEngineException(ERROR_NULLPTR);
		obj = 0;
	}
	return obj;
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_CollisionResult_unlink(NatEnv * env, jobject jSprite1, jobject jSprite2)
{
	Sprite *sprite1, *sprite2;

	sprite1 = GET_NATIVE_OBJECT(env,jSprite1);
	sprite2 = GET_NATIVE_OBJECT(env,jSprite2);

	APIGamesEngine_CollisionResult_Unlink(sprite1,sprite2);
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_CollisionManager_natSetCollisonCB(NatEnv * env, jobject jthis, jobject jListener)
{
	Class *clsp;
	FDMethod* method;
	
	if (jListener == 0)
	{
	    APIGamesEngine_CollisionManager_SetListener(NULL,0);
	}
	else
	{
		/* Need to figure out where the persistent flag needs to be cleared */
		set_persistent_flag(g_mchai_gp,jListener);
		clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(jListener));
		if (clsp != NULL)
		{
		    method = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
		    APIGamesEngine_CollisionManager_SetListener(method,jListener);
		}
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_RectangleCollisionArea_constructor(NatEnv * env, jobject jThis, jint offsetX, jint offsetY, jint width, jint height)
{
	CollisionAreaRectangle* rectArea;
	Rectangle rect;
	GESTATUS error = ERROR_OK;
	
	rect.x1 = offsetX;
	rect.y1 = offsetY;
	rect.x2 = offsetX + width;
	rect.y2 = offsetY + height;
	
	error = APIGamesEngine_RectangleCollisionArea_Create(&rectArea,rect);
	if(error == ERROR_OK)
	{
		SET_NATIVE_OBJECT(env,jThis,rectArea);
		uChaiSetFinalizeCallback(env,jThis,RectangleCollisionAreaFinalizer);
	}
	else
	{
		DEBUG_ERROR(("Failed to create rectangle collision area"));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_CircleCollisionArea_constructor(NatEnv * env, jobject jThis, jint x, jint y , jint radius)
{
	CollisionAreaCircle* circleArea;
	GESTATUS error = ERROR_OK;
	
	error = APIGamesEngine_CircleCollisionArea_Create(&circleArea,x,y,radius);
	if(error == ERROR_OK)
	{
		SET_NATIVE_OBJECT(env,jThis,circleArea);
		uChaiSetFinalizeCallback(env,jThis,CircleCollisionAreaFinalizer);
	}
	else
	{
		DEBUG_ERROR(("Failed to create circle collision area"));
		RaiseGamesEngineException(error);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_PolygonCollisionArea_constructor__(NatEnv * env, jobject jThis)
{

	GESTATUS error ;
	CollisionAreaPolygon* polyArea;
	Point *p;

	GECALLOC_AND_CHECK(p, Point*, MIN_POLY_POINTS * sizeof(Point));

	if(!p)
	{
		error = ERROR_NOMEM;
		RaiseGamesEngineException(error);
		return;
	}
	
	error = APIGamesEngine_PolygonCollisionArea_Create(&polyArea, p, MIN_POLY_POINTS);
	if(error != ERROR_OK )
	{

		DEBUG_ERROR(("Failed to create polygon collision area"));
		RaiseGamesEngineException(error);
	}
	else
	{
		SET_NATIVE_OBJECT(env, jThis, polyArea);
		uChaiSetFinalizeCallback(env, jThis, PolygonCollisionAreaFinalizer);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_PolygonCollisionArea_constructor___3Ljava_awt_Point_2(NatEnv * env, jobject jThis, jobjectArray pts)
{
	SHORT numOfPoints;
	jobject* objectArray;
	Point *point, *p;
	GESTATUS error ;
	LONG i;
	CollisionAreaPolygon* polyArea;

	numOfPoints = JARRAY_LEN(env, pts);
	objectArray = JARRAY_OBJREF_DATA(env,pts);

	GEMALLOC_AND_CHECK(p, Point*, numOfPoints * sizeof(Point));

	if(!p)
	{
		error = ERROR_NOMEM;
		RaiseGamesEngineException(error);
		return;
	}
	
	for(i=0; i<numOfPoints; i++)
	{
		point = (Point*) GET_OBJPTR(env,objectArray[i]);
		p[i].x = point->x;
		p[i].y = point->y;
	}


	error = APIGamesEngine_PolygonCollisionArea_Create(&polyArea,p,numOfPoints);

	if(error != ERROR_OK )
	{
		DEBUG_ERROR(("Failed to create polygon collision area"));
		GEFREE(p);
		RaiseGamesEngineException(error);
	}
	else
	{
		SET_NATIVE_OBJECT(env, jThis, polyArea);
		uChaiSetFinalizeCallback(env, jThis, PolygonCollisionAreaFinalizer);
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_collision_PolygonCollisionArea_getNumPoints(NatEnv *  env, jobject jThis)
{
	CollisionAreaPolygon* pArea = GET_NATIVE_OBJECT(env, jThis);
	return ((jint)(pArea->numPoints));
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_collision_PolygonCollisionArea_getPolyPoints(NatEnv *  env, jobject jThis, jobjectArray pts)
{
	ObjRef* p_lst;
	ObjRef *pRef, obj;
	LONG i;
	ClassID cid;

	CollisionAreaPolygon* pArea = GET_NATIVE_OBJECT(env,jThis);
	cid = find_class(env,(u8 *)"java/awt/Point",14u);
	p_lst = (ObjRef *)JARRAY_OBJREF_DATA( g_mchai_gp, pts);
	
	for(i=0; i<pArea->numPoints; i++)
	{
		obj = allocate_object(env,cid,0);
		pRef = (ObjRef*)GET_OBJPTR(g_mchai_gp,obj);
		pRef[0] = pArea->polygonPoints[i].x;
		pRef[1] = pArea->polygonPoints[i].y;
		p_lst[i] = obj;
	}
}

#endif /* FEATURE_GAMESENGINE */

