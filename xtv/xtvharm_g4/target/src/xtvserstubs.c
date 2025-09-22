#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xhdebug.h"

#include "xtvfsapi.h"
#include "xdebugxcore.h"
#include "tv_core.h"
#include "xinit.h"
#include "ms.h" 

XDEBUG_DEFINE_FILE(__FILE__,LLT);

/* NDS Core arcitecture specific definisions */
typedef XULONG HDI_STATUS;
typedef XULONG DEVICE_NO;


#define	_GROUP_ID_			XDEBUG_G_HARM
#define	_FILE_NAME_			"xtvserstubs.c"

XSTATUS XPVR_SetPosition(
            _in_ XCONNECTION      play_handle,
            _in_ XPOSITION_OFFSET origin,
            _in_ XLONG            position_in_ms );
			
void XMW_Printf (_in_ XUCHAR*	string);

XSTATUS ALARM_Init(void);

XSTATUS ALARM_SetREL(void *pTimer);

XSTATUS ALARM_ClearREL(void *pTimer);

/* XT-T037 Stubs */
XSTATUS XPVR_SetPosition(
            _in_ XCONNECTION      play_handle,
            _in_ XPOSITION_OFFSET origin,
            _in_ XLONG            position_in_ms )
{
XDEBUG_DEFINE_FUNC(XPVR_SetPosition);
#ifdef WIN32
    DUMMY_USE(((void*)play_handle,
                       origin,
                       position_in_ms));
#endif

     XDEBUG_HIGH_REPORT_0(0u,"Entered XPVR_SetPosition stub");
	return X_OK;
}

/* XT-T048 Stubs */
void XMW_Printf (_in_ XUCHAR*	string)
{
    XDEBUG_DEFINE_FUNC(XMW_Printf); 
	XDEBUG_HIGH_REPORT_1(0u,"%s",string);
#ifdef USE_XDEBUG_LOG 
    XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"%s",string);
#endif
	/* OBT 23/5/05 - This line cause EXCEPTION in TMM*/
/*    XH_Print(NOLOG, DBG_MOD_FS_MDI, DBG_NORM, string);*/
}




void XMW_set_callback(Xdebug_callback callback)
{
}
#ifndef PDL
// int METACA_ExtendedControlFunction(unsigned long				context_handle, 
								   // unsigned long				request_type,
								   // void							*request_params,
								   // unsigned long					request_params_length,
								   // unsigned char				*additional_descriptors,
								   // unsigned long				additional_descriptors_length)
// {
    // return 0;
// }

XSTATUS ALARM_Init(void)
{
	return X_OK ;
}

XSTATUS ALARM_SetREL(void *pTimer)
{
	return X_OK;
}

XSTATUS ALARM_ClearREL(void *pTimer)
{
	return X_OK;
}
#endif

//xinit stub
XSTATUS XINIT_MWXTVServicesEnterRunStage(	_in_		XINIT_RUN_STAGE	run_stage,
										_in_		void			*reserved		/* \XRPC IN */ )
		{   
		    if (MS_Init()==MS_STATUS_OK)
				return XSTATUS_OK;
			else 
				return XSTATUS_ERROR;
			
		}
#if defined LLT_OTT
typedef unsigned short XWCHAR_T;
#define X_DVB_UNICODE_CONTROL_CHAR 0x11

/* DVB 8859 Extension control character */
#define X_DVB_8859_EXT_CONTROL_CHAR 	0x10
PUBFUNC XUCHAR* XWCHAR_DVB8859EXT_scpy (_out_ XUCHAR *target, _in_ XUCHAR *source);
XUCHAR* XSTRING_strcpy (_out_       XUCHAR *target,
                        _in_  const XUCHAR *source);
PUBFUNC XUCHAR* XWCHAR_wcscpy (_out_ XWCHAR_T *target, _in_ XWCHAR_T *source);						
/*===========================================================================*/
PUBFUNC XUCHAR* XWCHAR_DVB8859EXT_scpy (_out_ XUCHAR *target, _in_ XUCHAR *source)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_DVB8859EXT_scpy); 
	XUCHAR *pTarget = target;
	XUCHAR *pSource = source;
	char *charstr1 = (char*)source;
	char *charstr2 = (char*)target;
	
	if ((*charstr1 == X_DVB_8859_EXT_CONTROL_CHAR))
	{
		charstr2 [0] = charstr1[0];
		charstr2 [1] = charstr1[1];
		charstr2 [2] = charstr1[2];
		charstr1 = &charstr1 [3];
		charstr2 = &charstr2 [3];
	}	
	pTarget = (XUCHAR*)charstr1;
	pSource = (XUCHAR*)charstr2;

	for (; (*target = *pSource); ++pSource, ++target);
	
	if ((*charstr1 == X_DVB_8859_EXT_CONTROL_CHAR))
	{
		XDEBUG_HIGH_REPORT_1(0u,"Printing the sourcecharacter %s", (char *)pSource);
		XDEBUG_HIGH_REPORT_1(0u,"Printing the targetcharacter %s", (char *)pTarget);
	}
	return (XUCHAR *)pTarget;
}


/*===========================================================================*/
PUBFUNC XUCHAR* XWCHAR_wcscpy (_out_ XWCHAR_T *target, _in_ XWCHAR_T *source)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_wcscpy);
	XWCHAR_T *pTarget = target;
	XWCHAR_T *pSource = source;
	char *charstr1 = (char*)source;
	char *charstr2 = (char*)target;

	if (*charstr1 == X_DVB_UNICODE_CONTROL_CHAR)
		*charstr2 ++ = *charstr1++;
	pTarget = (XWCHAR_T*)charstr1;
	pSource = (XWCHAR_T*)charstr2;


	
	for (; (*target == *pSource); ++pSource, ++target);
	
	if (*charstr1 == X_DVB_UNICODE_CONTROL_CHAR)
	{
	XDEBUG_HIGH_REPORT_1(0u,"Printing the sourcecharacter %s", (char *)pSource);
	XDEBUG_HIGH_REPORT_1(0u,"Printing the targetcharacter %s", (char *)pTarget);
	}
	return (XUCHAR *)pTarget;
}

/*===========================================================================*/

XUCHAR* XSTRING_strcpy (_out_       XUCHAR *target,
                        _in_  const XUCHAR *source)
{
	

/*Unicode*/
	if ((source != 0) && (source[0] == X_DVB_UNICODE_CONTROL_CHAR))
	{
		/* copy wild-characters (not bytes!!), till wild-char null */
		target = (XUCHAR *) XWCHAR_wcscpy ((XWCHAR_T *)(target), (XWCHAR_T *)(source)); 
	}
	
	else if ((source != 0) && (source[0]  == X_DVB_8859_EXT_CONTROL_CHAR))
		{
			target = (XUCHAR *) XWCHAR_DVB8859EXT_scpy ((XUCHAR *)(target), (XUCHAR *)(source)); 
		}
	else
	{

	target = (XUCHAR *) strcpy ((char *)target, (char *)source);
	}
    return target;
}
/*===========================================================================*/


#endif 
