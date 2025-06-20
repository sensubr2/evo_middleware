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
#include "com_nds.h"
#include "nds_comm.h"
#include "animation.h"
#include "gamesengine.h"
#include "applog.h"



static void AnimationFinalizer(void *env, jobject jThis)
{
	AnimConfig* pAnimConfig = (AnimConfig*)GET_NATIVE_OBJECT(env, jThis);

	APIGamesEngine_Animation_DestroyAnimation(pAnimConfig);
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_Animation_getState(NatEnv *  env, jobject jTHIS)
{
	AnimConfig* pAnimConfig = (AnimConfig*)GET_NATIVE_OBJECT(env, jTHIS);
	LONG state;
	RaiseGamesEngineException(APIGamesEngine_Animation_getState(pAnimConfig, &state));

	return (jint)state;

}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_Animation_getSteps(NatEnv *  env, jobject jTHIS)
{
	AnimConfig* pAnimConfig = (AnimConfig*)GET_NATIVE_OBJECT(env, jTHIS);
	LONG steps;
	RaiseGamesEngineException(APIGamesEngine_Animation_getSteps(pAnimConfig, &steps));

	return (jint)steps;
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_Animation_setSteps(NatEnv *  env, jobject jTHIS, jint jSteps)
{
	AnimConfig* pAnimConfig = (AnimConfig*)GET_NATIVE_OBJECT(env, jTHIS);
	GESTATUS error;

	error = APIGamesEngine_Animation_setSteps(pAnimConfig, (LONG)jSteps);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Animation.setSteps: error setting steps."));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_Animation_setCallbackType(NatEnv *  env, jobject jTHIS, jint jCallbackType)
{
	AnimConfig* pAnimConfig = (AnimConfig*)GET_NATIVE_OBJECT(env, jTHIS);
	RaiseGamesEngineException(APIGamesEngine_Animation_SetCallbackType(pAnimConfig, jCallbackType));
}

#if 0
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_Animation_start(NatEnv *  env, jobject jTHIS)
{
	AnimConfig* pAnimConfig = (AnimConfig*)GET_NATIVE_OBJECT(env, jTHIS);
	RaiseGamesEngineException(APIGamesEngine_Animation_Start(pAnimConfig));
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_Animation_stop(NatEnv *  env, jobject jTHIS)
{
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_Animation_setStartDelay(NatEnv *  env, jobject jTHIS, jint jDelay)
{
	AnimConfig* pAnimConfig = (AnimConfig*)GET_NATIVE_OBJECT(env, jTHIS);
	RaiseGamesEngineException(APIGamesEngine_Animation_setStartDelay(pAnimConfig, jDelay));
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_Animation_getStartDelay(NatEnv *  env, jobject jTHIS)
{
	LONG startDealy;
	AnimConfig* pAnimConfig = (AnimConfig*)GET_NATIVE_OBJECT(env, jTHIS);
	RaiseGamesEngineException(APIGamesEngine_Animation_getStartDelay(pAnimConfig, &startDealy));
	return (jint)startDealy;
}


#if 0
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MaskAnimation_update(NatEnv *  env, jobject THIS, jobject arg0)
{
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_MultiFrameAnimation_getID(NatEnv *  env, jobject THIS)
{
	return (jint)0;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_MaskAnimation_getID(NatEnv *  env, jobject THIS)
{
	return (jint)0;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MultiFrameAnimation_reset(NatEnv *  env, jobject jTHIS)
{
	AnimConfigMultiframe* pAnimConfigMultiframe = (AnimConfigMultiframe*)GET_NATIVE_OBJECT(env, jTHIS);
	RaiseGamesEngineException(APIGamesEngine_MutiFrameAnimation_Reset(pAnimConfigMultiframe));
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MultiFrameAnimation_update(NatEnv *  env, jobject THIS, jobject arg0)
{
}

#if 0
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_RotationAnimation_getID(NatEnv *  env, jobject THIS)
{
	return (jint)0;
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_RotationAnimation_update(NatEnv *  env, jobject THIS, jobject arg0)
{
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_ScaleAnimation_update(NatEnv *  env, jobject THIS, jobject arg0)
{
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_motionAnimationConstructor(NatEnv * env, jobject jTHIS, jint jsteps)
{
	AnimConfigMotion* pAnimConfigMotion= NULL;
	GESTATUS error;

	error = APIGamesEngine_MotionAnimation_Create(&pAnimConfigMotion, (LONG)jsteps) ;

	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("MotionAnimation.constructor: error creating animation."));
		RaiseGamesEngineException(error);
	}
	else
	{
		pAnimConfigMotion->javaReference = jTHIS;
		SET_NATIVE_OBJECT(env, jTHIS, pAnimConfigMotion);
		uChaiSetFinalizeCallback(env, jTHIS, AnimationFinalizer);
	}
}

#if 0
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_alignSpriteWithDirection(NatEnv *  env, jobject THIS, jboolean arg0)
{
	return (jint)0;
}
#endif

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_getAcceleration(NatEnv *  env, jobject jTHIS)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	LONG accleration;
	RaiseGamesEngineException(APIGamesEngine_MotionAnimation_getAccleration(pAnimConfigMotion, &accleration));

	return (jint)accleration;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_getAngle(NatEnv *  env, jobject jTHIS)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	LONG angle;
	RaiseGamesEngineException(APIGamesEngine_MotionAnimation_getAngle(pAnimConfigMotion, &angle));

	return (jint)angle;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_getDx(NatEnv *  env, jobject jTHIS)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	LONG dx;
	RaiseGamesEngineException(APIGamesEngine_MotionAnimation_getDx(pAnimConfigMotion, &dx));

	return (jint)dx;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_getDy(NatEnv *  env, jobject jTHIS)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	LONG dy;
	RaiseGamesEngineException(APIGamesEngine_MotionAnimation_getDy(pAnimConfigMotion, &dy));

	return (jint)dy;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_getFriction(NatEnv *  env, jobject jTHIS)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	LONG friction;
	RaiseGamesEngineException(APIGamesEngine_MotionAnimation_getFriction(pAnimConfigMotion, &friction));

	return (jint)friction;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_getGravity(NatEnv *  env, jobject jTHIS)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	LONG gravity;
	RaiseGamesEngineException(APIGamesEngine_MotionAnimation_getGravity(pAnimConfigMotion, &gravity));

	return (jint)gravity;
}
#if 0
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_getID(NatEnv *  env, jobject THIS)
{
	return (jint)0;
}
#endif
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_getSpeed(NatEnv *  env, jobject jTHIS)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	LONG speed ;
	RaiseGamesEngineException(APIGamesEngine_MotionAnimation_getSpeed(pAnimConfigMotion, &speed));
	return (jint) speed;
}

#if 0
NATEXPORT jboolean NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_isAlignSpriteWithDirection(NatEnv *  env, jobject THIS)
{
	return (jboolean)0;
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_setAcceleration(NatEnv *  env, jobject jTHIS, jint jAccleration)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	GESTATUS error;

	error = APIGamesEngine_MotionAnimation_setAccleration(pAnimConfigMotion, (LONG)jAccleration);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("MotionAnimation.setAccleration: error setting accleration."));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_setAngle(NatEnv *  env, jobject jTHIS, jint jAngle)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	GESTATUS error;

	error = APIGamesEngine_MotionAnimation_setAngle(pAnimConfigMotion, (LONG)jAngle);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("MotionAnimation.setAngle: error setting angle."));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_setDx(NatEnv *  env, jobject jTHIS, jint jDx)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	GESTATUS error;

	error = APIGamesEngine_MotionAnimation_setDx(pAnimConfigMotion, (LONG)jDx);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("MotionAnimation.setDx: error setting Dx."));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_setDy(NatEnv *  env, jobject jTHIS, jint jDy)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	GESTATUS error;

	error = APIGamesEngine_MotionAnimation_setDy(pAnimConfigMotion, (LONG)jDy);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("MotionAnimation.setDy: error setting Dy."));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_setFriction(NatEnv *  env, jobject jTHIS, jint jFriction)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	GESTATUS error;

	error = APIGamesEngine_MotionAnimation_setFriction(pAnimConfigMotion, (LONG)jFriction);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error setting friction."));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_setGravity(NatEnv *  env, jobject jTHIS, jint jGravity)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	GESTATUS error;

	error = APIGamesEngine_MotionAnimation_setGravity(pAnimConfigMotion, (LONG)jGravity);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("MotionAnimation.setGravity: error setting gravity."));
		RaiseGamesEngineException(error);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_setSpeed(NatEnv *  env, jobject jTHIS, jint jSpeed)
{
	AnimConfigMotion* pAnimConfigMotion = (AnimConfigMotion*)GET_NATIVE_OBJECT(env, jTHIS);
	GESTATUS error;

	error = APIGamesEngine_MotionAnimation_setSpeed(pAnimConfigMotion, (LONG)jSpeed);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error setting Speed."));
		RaiseGamesEngineException(error);
	}

}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_update(NatEnv *  env, jobject THIS, jobject arg0)
{
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MotionAnimation_setPoints(NatEnv *  env, jobject jThis, jobjectArray jPoints)
{
	ObjRef* p_lst;
	ObjRef *pRef;
	ULONG i;
	ClassID cid;
	GESTATUS error = ERROR_OK;
	LONG length = JARRAY_LEN(env, jPoints);
	Point *pPoints = NULL;

	AnimConfig* pAnimConfig = GET_NATIVE_OBJECT(env,jThis);

	cid = find_class(env,(u8 *)"java/awt/Point",14u);
	p_lst = (ObjRef *)JARRAY_OBJREF_DATA( g_mchai_gp, jPoints);

	GEMALLOC_AND_CHECK( pPoints, Point*, (sizeof(Point) * length) );

	for(i = 0; i < JARRAY_LEN(env, jPoints); i++)
	{
		pRef = (ObjRef*)GET_OBJPTR(g_mchai_gp,p_lst[i]);;
		pPoints[i].x = pRef[0];
		pPoints[i].y = pRef[1];
	}
	error = APIGamesengine_MotionAnimation_setPoints((AnimConfigMotion*)pAnimConfig, pPoints, length);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error setting points."));
		RaiseGamesEngineException(error);
	}
}
#if 0
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_WrapAnimation_getID(NatEnv *  env, jobject THIS)
{
	return (jint)0;
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_WrapAnimation_update(NatEnv *  env, jobject THIS, jobject arg0)
{
}

#if 0
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MaskAnimation_maskAnimationConstructor(NatEnv * env , jobject THIS,jobject jimage,jint steps)
{
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_MultiFrameAnimation_multiFrameAnimationConstructor(NatEnv *env, jobject jTHIS, jboolean jretainLastFrame, jint jsteps)
{
	AnimConfigMultiframe* pAnimConfigMultiFrame = NULL;
	GESTATUS error;

	error = APIGamesEngine_MultiFrameAnimation_Create(&pAnimConfigMultiFrame,  (BOOLEAN)jretainLastFrame, (LONG)jsteps) ;

		if(error != ERROR_OK)
	{
		DEBUG_ERROR(("MultiframeAnimation.constructor: error creating animation."));
		RaiseGamesEngineException(error);
 	}else
	{
		pAnimConfigMultiFrame->javaReference = jTHIS;
		SET_NATIVE_OBJECT(env, jTHIS, pAnimConfigMultiFrame);
		uChaiSetFinalizeCallback(env, jTHIS, AnimationFinalizer);
	}
}
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_RotationAnimation_rotationAnimationConstructor(NatEnv * env, jobject jTHIS, jint jangle, jint jsteps)
{
	AnimConfigRotation* pAnimConfigRotation = NULL;
	GESTATUS error;

	error = APIGamesEngine_RotationAnimation_Create(&pAnimConfigRotation, (LONG)jangle, (LONG)jsteps) ;

		if(error != ERROR_OK)
	{
		DEBUG_ERROR(("RotationAnimation.constructor: error creating animation."));
		RaiseGamesEngineException(error);
	}else
	{
		pAnimConfigRotation->javaReference = jTHIS;
		SET_NATIVE_OBJECT(env, jTHIS, pAnimConfigRotation);
		uChaiSetFinalizeCallback(env, jTHIS, AnimationFinalizer);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_RotationAnimation_setAngle(NatEnv * env, jobject jTHIS, jint jangle)
{
	AnimConfigRotation *pAnimCongifRotataion;
	GESTATUS error;

	pAnimCongifRotataion = (AnimConfigRotation *) GET_NATIVE_OBJECT(env, jTHIS);

	error = APIGamesEngine_RotationAnimation_setAngle(pAnimCongifRotataion, jangle);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("RotationAnimation.setAngle: error setting angle."));
		RaiseGamesEngineException(error);
	}
}


NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_ScaleAnimation_scaleAnimationConstructor(NatEnv * env, jobject jTHIS, jint jScaleX, jint jScaleY, jint jSteps)
{
	AnimConfigScale* pAnimConfigScale = NULL;
	GESTATUS error;

	error = APIGamesEngine_ScaleAnimation_Create(&pAnimConfigScale, (LONG)jSteps, (LONG)jScaleX, (LONG)jScaleY) ;

	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("ScaleAnimation.constructor: error creating animation."));
		RaiseGamesEngineException(error);

	}
	else
	{
		pAnimConfigScale->javaReference = jTHIS;
		SET_NATIVE_OBJECT(env, jTHIS, pAnimConfigScale);
		uChaiSetFinalizeCallback(env, jTHIS, AnimationFinalizer);
	}
}
#if 0
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_animation_ScaleAnimation_getID(NatEnv * env, jobject jTHIS)
{
	return 0;
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_animation_WrapAnimation_wrapAnimationConstructor(NatEnv * env, jobject jTHIS, jint jOffsetX, jint joffsetY, jint jsteps)
{
	AnimConfigWrap* pAnimConfigWrap = NULL;
	GESTATUS error;

	error = APIGamesEngine_WrapAnimation_Create(&pAnimConfigWrap, (LONG)jsteps, (LONG)jOffsetX, (LONG)joffsetY) ;

	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("WrapAnimation.constructor: error creating animation."));
		RaiseGamesEngineException(error);
	}
	else
	{
		pAnimConfigWrap->javaReference = jTHIS;
		SET_NATIVE_OBJECT(env, jTHIS, pAnimConfigWrap);
		uChaiSetFinalizeCallback(env, jTHIS, AnimationFinalizer);
	}
}

#endif /*FEATURE_GAMESENGINE*/
