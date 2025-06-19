#include "type.h"

#ifdef FEATURE_GAMESENGINE

#include "gamesengine.h"
#include "gamecontroller.h"
#include "api_ieng.h"
#include "apiinit.h"
#include "ucos.h"
#include "apirtc.h"
#include "layermanager.h"

#include "tiledlayer.h"
#include "collision.h"
#include "applog.h"
#include "nat.h"
#include "nds_comm.h"

/* A power of 2 for easy multiplication */
#define TIMER_COUNT_MAX 32

/* TODO: Some problem with update. Some times, the game loop just stops updating. Need to figure out when this happens! */
static void GameControllerGameUpdate()
{
	static LONG count = 0;
	static ULONG initialTime = 0;
	static ULONG startTimerTick, nextTimerTick, remnantTick;
	ULONG currTime, passedTime;
	BYTE dummy;

	if(count == 0)
	{
		APIGetOSTime(&initialTime);
	}

	/*DEBUG_PLAIN(("Entered."));*/
	switch(gGameController.state)
	{
		case GC_STARTED:
			/* Initialize the loop speed variables; */
			APIGetOSTime(&startTimerTick);
			nextTimerTick = startTimerTick + (gGameController.fpsTimerTicks >> GE_TIMER_TICK_PRECISION);
			/* Below it becomes a kind of mask. Eg. precision of 4 bits means:
			* 1 << 4 = 10000
			* -1       = 01111
			* & value = 0****.
			* Therefore precision of 4 bits */
			remnantTick = ((1 << GE_TIMER_TICK_PRECISION) - 1) & gGameController.fpsTimerTicks;
			gGameController.state = GC_WAIT;
			APISendSelfEvent(EV_GAME_LOOP, &dummy, sizeof(dummy));
			/*DEBUG_PLAIN(("Repeat.")); */
			break;

		case GC_WAIT:
			APIGetOSTime(&currTime);
			/*DEBUG_PLAIN(("%d --> %d\n", currTime, nextTimerTick));*/
			if(currTime >= nextTimerTick)
			{
				gGameController.state = GC_UPDATE;
				nextTimerTick += (gGameController.fpsTimerTicks >> GE_TIMER_TICK_PRECISION);
				remnantTick += (((1 << GE_TIMER_TICK_PRECISION) - 1) & gGameController.fpsTimerTicks);
				if(remnantTick > (1 << GE_TIMER_TICK_PRECISION))
				{
					nextTimerTick++;
					remnantTick &= ((1 << GE_TIMER_TICK_PRECISION) - 1);
				}
			}
			else
			{
				APISendSelfEvent(EV_GAME_LOOP, &dummy, sizeof(dummy));
				/*DEBUG_PLAIN(("Repeat."));*/
				break;
			}
			/* Deliberate fallthrough when the currTime >= nextTimerTick!!! */

		case GC_UPDATE:
		case GC_UPDATE_ONCE:
			/* DEBUG_PLAIN(("%d", nextTimerTick)); */
	 		APIGamesEngine_GameController_Update();
			APIGamesEngine_Collision_Update();
			APIGamesEngine_LayerManager_Paint();
			if(gGameController.state == GC_UPDATE_ONCE)
			{
				gGameController.state = GC_STOPPED;
			}
			else if(gGameController.state == GC_UPDATE)
			{
				gGameController.state = GC_WAIT;
				APISendSelfEvent(EV_GAME_LOOP, &dummy, sizeof(dummy));
				/*DEBUG_PLAIN(("Repeat."));*/
			}
			count++;
			break;

		case GC_STOPPED:
			DEBUG_INFO(("Game controller has been stopped."));
			break;

		default:
			DEBUG_ERROR(("Case not handled. %d.", gGameController.state));
			break;
	}

	if(count >= TIMER_COUNT_MAX)
	{
		APIGetOSTime(&currTime);
		passedTime = currTime - initialTime;
		if(passedTime)
		{
			DEBUG_INFO(("Current FPS = %d, Timer tick = %d\n",(TIMER_COUNT_MAX * 100)/passedTime, gGameController.fpsTimerTicks));
		}
		count = 1;
		initialTime = currTime;
	}
	/*DEBUG_PLAIN(("Exited."));*/
}

STATUS GameControllerEventHandler(ULONG event, void *payload)
{
    /* As of right now, only one is there. More may come later.*/
    switch(event)
    {
        case EV_GAME_LOOP:
            GameControllerGameUpdate();
            break;
         default:
            DEBUG_ERROR(("Unhandled event. %d.", event));
            break;
    }
    return OK;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Game_constructor(NatEnv *env , jobject jthis)
{
	APIGamesEngine_GameController_Init();
}

NATEXPORT jint NATCALL Java_com_nds_core_gamesengine_Game_getFPS(NatEnv *env , jobject jthis)
{
	LONG FPS;
	GESTATUS errorVal;

	errorVal = APIGamesEngine_GameController_GetFPS(&FPS);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to get current FPS. %d.", errorVal));
		RaiseGamesEngineException(errorVal);
	}
	return (jint) FPS;
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Game_natSetListener(NatEnv *env , jobject jthis, jobject jListener)
{
	Class *clsp;
	FDMethod* method;

	if (jListener == 0)
	{
	    APIGamesEngine_GameController_SetListener(NULL,0);
	}
	else
	{
		/* Need to figure out where the persistent flag needs to be cleared */
		set_persistent_flag(g_mchai_gp,jListener);
		clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(jListener));
		if (clsp != NULL)
		{
		    method = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
		    APIGamesEngine_GameController_SetListener(method,jListener);
		}
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Game_setFPS(NatEnv *env, jobject jthis, jint jFPS)
{
	GESTATUS errorVal;
	errorVal = APIGamesEngine_GameController_SetFPS((LONG)jFPS);
	if(errorVal != ERROR_OK)
	{
		DEBUG_ERROR(("Unable to set current FPS. %d.", errorVal));
		RaiseGamesEngineException(errorVal);
	}
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Game_start(NatEnv *env , jobject jthis)
{
	APIGamesEngine_GameController_Start();
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Game_stop(NatEnv *env , jobject jthis)
{
	APIGamesEngine_GameController_Stop();
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Game_update(NatEnv *env, jobject jthis)
{
	BYTE dummy;
	gGameController.state = GC_UPDATE_ONCE;
	APISendSelfEvent(EV_GAME_LOOP, &dummy, sizeof(dummy));
}

#if 0
NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Game_enableLog(NatEnv* env, jobject jthis)
{
	enableLog();
}

NATEXPORT void NATCALL Java_com_nds_core_gamesengine_Game_disableLog(NatEnv* env, jobject jthis)
{
	disableLog();
}
#endif

#endif /*  FEATURE_GAMESENGINE*/
