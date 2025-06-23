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
#include "gamesengine.h"
#include "math.h"
#include "applog.h"

#if 0
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_aLogFix(NatEnv *  env, jint arg0, jint arg1)
{
    return (jint)0;
}
#endif

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_cosine(NatEnv *  env,  jclass jClass, jint arg0)
{
	LONG  cosineVal = 0;
	GESTATUS error = ERROR_OK;

	error = APIGamesEngine_Math_GetCosVal((LONG)arg0, &cosineVal);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting an cosine value."));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)cosineVal;
	}
	return (jint)0;	
}


NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_degToRad(NatEnv *  env,  jclass jClass, jint arg0)
{
	LONG  radians = 0;
	GESTATUS error = ERROR_OK;

	error = APIGamesEngine_Math_GetDegToRad((LONG)arg0, &radians);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in converting degrees to radians."));
		RaiseGamesEngineException(error);
	}
	else
	{
	 	return (jint)radians;
	}
	return (jint)0;	
	
}


NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_fixDiv(NatEnv *  env,  jclass jClass, jint arg0, jint arg1)
{
	LONG  fixedDivVal = 0;
	GESTATUS error = ERROR_OK;

	error = APIGamesEngine_Math_GetFixedDiv((LONG)arg0, (LONG)arg1, &fixedDivVal);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting Fixed Multiplication value."));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)fixedDivVal;
	}
	return (jint)0;	
}


NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_fixMul(NatEnv *  env,  jclass jClass, jint arg0, jint arg1)
{
	LONG  fixedMulVal = 0;
	GESTATUS error = ERROR_OK;

	error = APIGamesEngine_Math_GetFixedMul((LONG)arg0, (LONG)arg1, &fixedMulVal);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting Fixed Multiplication value."));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)fixedMulVal;
	}
	return (jint)0;	
}


NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_fixPow(NatEnv *  env,  jclass jClass, jint arg0, jint arg1)
{
	LONG  fixedPower = 0;
	GESTATUS error = ERROR_OK;
	error = APIGamesEngine_Math_GetFixPower((LONG)arg0, (LONG)arg1, &fixedPower);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting exponential of fixedmath value."));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)fixedPower;
	}
	return (jint)0;	
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_fixSquareRoot(NatEnv *  env,  jclass jClass, jint arg0)
{
	LONG  fixedSquareRootVal = 0;
	GESTATUS error = ERROR_OK;
	error = APIGamesEngine_Math_GetFixSquareRoot((LONG)arg0, &fixedSquareRootVal);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting the fixed square root value."));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)fixedSquareRootVal;
	}
	return (jint)0;	
}


NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_fixToInt(NatEnv *  env,  jclass jClass, jint arg0)
{
	LONG  intVal = 0;
	GESTATUS error = ERROR_OK;
	error = APIGamesEngine_Math_GetFixToInt((LONG)arg0, &intVal);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in converting Fixed to integer value."));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)intVal;
	}
	return (jint)0;	
}


NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_getAngle(NatEnv *  env,  jclass jClass, jobject jPoint1, jobject jPoint2)
{
	GESTATUS error = ERROR_OK;
	Point *pPoint1, *pPoint2;
	LONG retAngle;

	pPoint1 = (Point*)( GET_OBJPTR( env, jPoint1) );
	pPoint2 = (Point*)( GET_OBJPTR( env, jPoint2) );

	error = APIGamesEngine_Math_GetAngle(pPoint1, pPoint2, &retAngle);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting the angle between the two points (%d).", error));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)retAngle;
	}

	return (jint)0;
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_iCosine(NatEnv *  env,  jclass jClass, jint arg0)
{
	GESTATUS error = ERROR_OK;
	LONG retVal = 0;
	error = APIGamesEngine_Math_GetiCosineVal(arg0, &retVal);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting the inverse cosine value (%d).", error));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)retVal;
	}
    return (jint)0;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_iSine(NatEnv *  env,  jclass jClass, jint arg0)
{
	GESTATUS error = ERROR_OK;
	LONG retVal = 0;
	error = APIGamesEngine_Math_GetiSineVal(arg0, &retVal);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting the inverse sine value (%d).", error));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)retVal;
	}
	return (jint)0;
}
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_iTangent(NatEnv *  env,  jclass jClass, jint arg0)
{
	GESTATUS error = ERROR_OK;
	LONG retVal = 0;
	error = APIGamesEngine_Math_GetiTangentVal(arg0, &retVal);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting the inverse tangent value (%d).", error));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)retVal;
	}
    return (jint)0;
}


NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_intToFix(NatEnv *  env,  jclass jClass, jint arg0)
{
	LONG  fixedVal = 0;
	GESTATUS error = ERROR_OK;
	error = APIGamesEngine_Math_GetIntToFix((LONG)arg0, &fixedVal);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in converting integer to Fixed value."));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)fixedVal;
	}
	return (jint)0;	
}

#if 0
NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_logFix(NatEnv *  env,  jclass jClass, jint arg0, jint arg1)
{
	return (jint)0;
}
#endif

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_pow(NatEnv *  env,  jclass jClass, jint arg0, jint arg1)
{
	LONG  power = 0;
	GESTATUS error = ERROR_OK;
	error = APIGamesEngine_Math_GetPower((LONG)arg0, (LONG)arg1, &power);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting exponent of integer value."));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)power;
	}
	return (jint)0;	
}


NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_radTodeg(NatEnv *  env,  jclass jClass, jint arg0)
{
	LONG  degree = 0;
	GESTATUS error = ERROR_OK;
	error = APIGamesEngine_Math_GetRadToDeg((LONG)arg0, &degree);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in converting radians to degrees."));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)degree;
	}
	return (jint)0;	
}


NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_sine(NatEnv *  env,  jclass jClass, jint arg0)
{
	LONG  sineVal = 0;
	GESTATUS error = ERROR_OK;

	error = APIGamesEngine_Math_GetSineVal((LONG)arg0, &sineVal);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting sine value."));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)sineVal;
	}
	return (jint)0;	
}


NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_math_Math_tangent(NatEnv *  env,  jclass jClass, jint arg0)
{
	LONG  tanVal = 0;
	GESTATUS error = ERROR_OK;
	error = APIGamesEngine_Math_GetTanVal((LONG)arg0, &tanVal);
	if(error != ERROR_OK)
	{
		DEBUG_ERROR(("Error in getting Tangent value."));
		RaiseGamesEngineException(error);
	}
	else
	{
		return (jint)tanVal;
	}
	return (jint)0;	
}


#endif /* FEATURE_GAMESENGINE */

