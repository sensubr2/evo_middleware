/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: 


\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


/* project include files */
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "xdebug.h"
#include "xcatalog_stubs.h"
#include "jobs_api.h"
#include "job.h"
#include "recording_job.h"



/*****************************************************************************\
  \Constants
\*****************************************************************************/



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO (5000, "xcatalog_stubs");


typedef enum _E_JOB_TOKEN_MEANING
{
	E_JOB_TOKEN_MEANING_NONE = 0,
	E_JOB_TOKEN_MEANING_NAME,
	E_JOB_TOKEN_MEANING_START,
	E_JOB_TOKEN_MEANING_END,
	E_JOB_TOKEN_MEANING_KEEP,
	E_JOB_TOKEN_MEANING_PPV,
	E_JOB_TOKEN_MEANING_EXPECTED_LEVEL,
	E_JOB_TOKEN_MEANING_LAST
} E_JOB_TOKEN_MEANING;



/*****************************************************************************\
  \Variables
\*****************************************************************************/
CATALOG_ENTRY catalogDB[50];
int	maxProgId = 0;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/* set properties of a program */
void CATALOG_STUB_ReadProgProperties(char *line,  char *seps, 
									int prog_id, XRCM_JOB_HANDLE jobHandle)
{
	char *token;
	E_JOB_TOKEN_MEANING token_meaning;
	JOB_PROP_INFO		propInfo;
	JOB_PROPERTY_VALUE  propValue;
	JOB_PRIORITY_CHANGE	priorityEffect;
	XULONG				endTime;
	RCM_JOB				*p_job;


	JOBS_GetJobByHandle (jobHandle, &p_job);

	propInfo.propType = E_JOB_PROP_TYPE_INTERNAL;

	/* set default valuse */
	catalogDB[prog_id].isRB = XFALSE; 
	catalogDB[prog_id].isForeground = XFALSE; 
	catalogDB[prog_id].isPlaying = XFALSE; 
	catalogDB[prog_id].eventStatus = E_XEVENT_STAT_RECORD; 

	/* read rest of values from file */
    token = strtok(line, seps);
    token_meaning = E_JOB_TOKEN_MEANING_NONE;
    while (token)
    {
        token_meaning++;
        token = strtok(0, seps);
        switch(token_meaning)
        {
        case E_JOB_TOKEN_MEANING_NAME:
            printf("name = %s\n", token);
            break;

        case E_JOB_TOKEN_MEANING_START:
            printf("start = %s\n", token);
			catalogDB[prog_id].startTime = atoi(token);
			
			/* set start prop */
			propInfo.prop = E_REC_PROP_START_TIME;
			propValue.dataType = E_PROP_DATA_TYPE_ULONG;
			propValue.value.ulongVal = catalogDB[prog_id].startTime;
			JOB_SetProperty(p_job, &propInfo, &propValue, &priorityEffect);
            break;

        case E_JOB_TOKEN_MEANING_END:
            printf("end = %s\n", token);
			endTime = atoi(token);
			catalogDB[prog_id].duration = endTime - catalogDB[prog_id].startTime; 

			propInfo.prop = E_REC_PROP_DURATION;
			propValue.dataType = E_PROP_DATA_TYPE_ULONG;
			propValue.value.ulongVal = catalogDB[prog_id].duration;
			JOB_SetProperty(p_job, &propInfo, &propValue, &priorityEffect);
            break;

        case E_JOB_TOKEN_MEANING_KEEP:
            printf("keep = %s\n", token);
			catalogDB[prog_id].isKeep = atoi(token);
			propInfo.prop = E_REC_PROP_IS_KEEP;
			propValue.dataType = E_PROP_DATA_TYPE_BOOL;
			propValue.value.boolVal = catalogDB[prog_id].isKeep;
			JOB_SetProperty(p_job, &propInfo, &propValue, &priorityEffect);
            break;

        case E_JOB_TOKEN_MEANING_PPV:
            printf("ppv = %s\n", token);
			catalogDB[prog_id].isPPV = atoi(token);
			propInfo.prop = E_REC_PROP_IS_IPPV;
			propValue.dataType = E_PROP_DATA_TYPE_BOOL;
			propValue.value.boolVal = catalogDB[prog_id].isPPV;
			JOB_SetProperty(p_job, &propInfo, &propValue, &priorityEffect);
            break;	

        case E_JOB_TOKEN_MEANING_EXPECTED_LEVEL:
            printf("expected_level = %s\n", token);
			catalogDB[prog_id].expectedLevel = atoi(token);
            break;
        }
    }
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropertyInfo (
                                _in_  XCATHANDLE   cat_handle,
                                _in_ XCATALOG_PROP prop_num,
                                _out_ XUSHORT *pNum_items,
                                _out_ XPROP_TYPE *pProp_type)
{
	switch (prop_num) {
		case E_XCATALOG_PROP_TEMP:
		case E_XCATALOG_PROP_IPPV:
		case E_XCATALOG_PROP_KEEP:
		case E_XCATALOG_PROP_STRATEGY_FOREGROUND:
		case E_XCATALOG_PROP_PLAYING:
		case E_XCATALOG_PROP_REVIEW_BUFFER:
			*pProp_type = E_PROP_DATA_TYPE_BOOL;
			*pNum_items = 1;
			break;

		case E_XCATALOG_PROP_START_TIME:
		case E_XCATALOG_PROP_EVENT_STATUS:
			*pProp_type = E_PROP_DATA_TYPE_ULONG;
			*pNum_items = 1;
			break;

		case E_XCATALOG_PROP_DURATION:
			*pProp_type = E_PROP_DATA_TYPE_LONG;
			*pNum_items = 1;
			break;

		default:
			/* TBD stub */
			break;
	}
	return X_OK;
}


/*===========================================================================*/
XSTATUS XCATALOG_GetPropBool (
        _in_  XCATHANDLE     cat_handle,
        _in_  XPROGHANDLE prog_handle,
        _in_  XCATALOG_PROP prop_num,
        _out_ XBOOL          *pVal)
{

	/* catalog stub - handle equals prog id */

	switch (prop_num) {
		case E_XCATALOG_PROP_TEMP:
			*pVal = catalogDB[prog_handle].isTemp;
			break;

		case E_XCATALOG_PROP_IPPV:
			*pVal = catalogDB[prog_handle].isPPV;
			break;

		case E_XCATALOG_PROP_KEEP:
			*pVal = catalogDB[prog_handle].isKeep;
			break;

		case E_XCATALOG_PROP_REVIEW_BUFFER:
			*pVal = catalogDB[prog_handle].isRB;
			break;

		case E_XCATALOG_PROP_STRATEGY_FOREGROUND:
			*pVal = catalogDB[prog_handle].isForeground;
			break;

		case E_XCATALOG_PROP_PLAYING:
			*pVal = catalogDB[prog_handle].isPlaying;
			break;

		default:
			/* TBD stub */
			break;			
	}

	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropData(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XDATA          *pData)
{
	return X_ERROR;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropNumber(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal)
{
	return X_ERROR;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Lock (XCATHANDLE cat_handle _in_)
{
	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Unlock (XCATHANDLE cat_handle _in_)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Open ( _in_out_ XCATHANDLE *pCat_handle, _in_ XUCHAR *cat_name)
{
	*pCat_handle = 2;
	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_ConvertDestIdToDestLocator(
    _in_ XULONG fgDestId,
    _out_ XLOCATOR *pFgDestLocator)
{
	return X_ERROR;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindById(XCATHANDLE cat_handle,
                                  XPROGHANDLE *prog_handle,
                                  XPROGRAM_ID id)
{
	/* catalog stub - handle equals prog id */
	*prog_handle = id;
	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetEventRef (XCATHANDLE cat_handle _in_,
                                     XPROGHANDLE prog_handle _in_,
                                     XLOCATOR_EVENT *event_ref _out_)
{
	return X_ERROR;
}
