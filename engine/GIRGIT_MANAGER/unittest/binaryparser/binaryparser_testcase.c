/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Girgit Manager                                      *
*  Task/Module Name    :                                       *
*  File Name           :  binaryparser_testcase.c                                 *
*  Author              :  Prithvi R                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#include "gimtypes.h"
#include "gimutil.h"
#include "girgitconfig.h"
#include "girgitcontrol.h"
#include "loaderfactory.h"
#include "gimAdapter.h"
#include "girgitparser.h"
#include "persistencecontroller.h"
#include "girgitmanager.h"
#include "updatemanager.h"
#include "memcfg.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"
#include "girgitresource.h"
#include "skinloader.h"
#include "triggerhandler.h"

#include "binaryparser_testcase.h"

/* extern functions */
extern STATUS BinaryParser_TestCase1(void);
extern STATUS BinaryParser_TestCase2(void);
extern STATUS BinaryParser_TestCase3(void);
extern STATUS BinaryParser_TestCase4(void);
extern STATUS BinaryParser_TestCase5(void);
extern STATUS BinaryParser_TestCase6(void);
extern STATUS BinaryParser_TestCase7(void);
extern STATUS BinaryParser_TestCase8(void);

#if 0
/* Static functions */
static GiM_STATUS binaryParser_themePortFolio_analyser(THEME_PORTFOLIO_CONTROL theme_portfolio_control);
static GiM_STATUS binaryParser_skin_analyser(SKIN_CONTROL skin_control);
static GiM_STATUS binaryParser_ad_analyser(AD_PORTFOLIO_CONTROL ad_control);
static GiM_STATUS binaryParser_girgitLocator_analyser(GIRGIT_LOCATOR girgit_locator);
static GiM_STATUS binaryParser_projectInfo_analyser(PROJECT_INFO project_info);
static GiM_STATUS binaryParser_themeDescriptor_analyser(THEME_DESCRIPTOR theme_descriptor);
static GiM_STATUS binaryParser_themeInfo_analyser(_in_ THEME_INFO *theme_info, _out_ USHORT *themeSize);
#endif

static BOOLEAN f_suite_init = FALSE;
static ULONG f_current_testcase_id = 0;

static GirgitResourcePoolStatusHandler_TestCase(_in_ int resPoolStatus)
{
    f_suite_init = TRUE;

	if(GIRGIT_RP_READY == resPoolStatus)
	{
        GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(NULL);
		BinaryParser_ExecuteTestCase(f_current_testcase_id);
	}
}

STATUS
	BinaryParser_ExecuteTestCase(_in_ ULONG testcase_id)
	{
	    STATUS  status  = GiM_ERROR;

        f_current_testcase_id = testcase_id;
        
        if(f_suite_init == FALSE)
        {
            GIRGITMANAGER_UnInit();
			status = GIRGITMANAGER_Init();
			if(status == GiM_ASYNCHRONOUS)
			{				
				GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(GirgitResourcePoolStatusHandler_TestCase);
				status = 60000;
			}
        }
        else
        {
		    switch(testcase_id)
            {
                case GiM_BINARY_PARSER_TEST_CASE_ID_1:
                    status = BinaryParser_TestCase1();
                    break;

                case GiM_BINARY_PARSER_TEST_CASE_ID_2:
                    status = BinaryParser_TestCase2();
                    break;

                case GiM_BINARY_PARSER_TEST_CASE_ID_3:
                    status = BinaryParser_TestCase3();
                    break;

                case GiM_BINARY_PARSER_TEST_CASE_ID_4:
                    status = BinaryParser_TestCase4();
                    break;

                case GiM_BINARY_PARSER_TEST_CASE_ID_5:
                    status = BinaryParser_TestCase5();
                    break;

                default:
            	    break;
		    }
         }
		return status;
	}

GiM_STATUS GiM_TestCase_getThemeControlForActionType(_in_ UBYTE action, _in_ UBYTE project_type,
												_out_ GIRGIT_CONTROL* girgit_control)
{	
    GiM_STATUS       status = GiM_ERROR;	
    static ULONG     offset_action = 6;
    static ULONG     offset_type = 9;
	ULONG			 control_file_size = 0;
	UBYTE			 *control_file_data = NULL;

	GiMUT_getControlFileData(&control_file_data, &control_file_size);

	if ( (control_file_size >= offset_action) &&
		 (control_file_size >= offset_type) &&
		 (NULL != control_file_data))
	{
		/* Modify ctrl data */
		control_file_data[offset_action] = action;
		control_file_data[offset_type] = project_type;
		control_file_data[35] = action + '0';
		control_file_data[36] = project_type + '0';  

        if (GiM_OK != (status = GIRGITPARSER_ParseControlContent(control_file_data,
								control_file_size,
								girgit_control)))
        {
            status = GiM_ERROR;
        }
        else
        {        
            status = GiM_OK;        
        }
    }
   
    return status;
}


GiM_STATUS BinaryParser_TestCase_LoadFile(UBYTE *file_name, UBYTE **data, ULONG *size)
{
	GiM_STATUS  status      = GiM_ERROR;
	GiM_STATUS  ret_status  = GiM_ERROR;
	GiM_FAT*    file_system = NULL;
	UBYTE       file_count  = 0; 
	BOOLEAN     same        = FALSE;

	status = GiM_GetFlashFileSystem(&file_system);

	GiM_DBG(("loadFile : GiM_GetFlashFileSystem file_system =%s \t status =0x%x",file_system,status));

	if(status == GiM_OK)
	{
		/* Loop until to file system EOF */
		while((file_system != NULL)
		&& (file_system->filename != NULL)
		&& (file_name != NULL))
		{
			status = GiM_StrCmp((UBYTE*)&(file_system->filename[file_count]),(const UBYTE*)file_name,&same);

			if((status == GiM_OK) && (same == TRUE))
			{
				*data = (UBYTE*)(file_system->file_start);

				*size = file_system->file_length;
				ret_status = GiM_OK;                
				break;
			}            
			file_system++;
		}
	}
	GiM_DBG(("BinaryParser_TestCase_LoadFile %s status =0x%x",file_name,ret_status));
	return ret_status;
}


#if 0
GiM_STATUS
   girgit_control_analyser(GIRGIT_CONTROL *girgit_control)
{
	UBYTE      type   = 0;
	GiM_STATUS status = GiM_ERROR;
	type = girgit_control->type;
	switch(type)
	{
	case GIRGIT_CONTROL_SKIN:
		status = binaryParser_skin_analyser(girgit_control->control.skin_control);
		break;
	case GIRGIT_CONTROL_THEME_PORTFOLIO:
		status = binaryParser_themePortFolio_analyser(girgit_control->control.themes_portfolio_control);
		break;
	case GIRGIT_CONTROL_AD_PORTFOLIO:
		status = binaryParser_ad_analyser(girgit_control->control.ads_portfolio_control);
		break;
	default:
		status = GiM_ERROR;
	}
	return status;
}


static GiM_STATUS
    binaryParser_girgitLocator_analyser(GIRGIT_LOCATOR girgit_locator)
{
	GiM_STATUS status = GiM_ERROR;

	switch(girgit_locator.mode)
	{
	case GIRGIT_LOCATE_MODE_BAT:
	case GIRGIT_LOCATE_MODE_NIT:
	case GIRGIT_LOCATE_MODE_SERVICE_REF:
	case GIRGIT_LOCATE_MODE_URI_REF:
		status = GiM_OK;
		break;
	}
	return status;
}

static GiM_STATUS
    binaryParser_projectInfo_analyser(PROJECT_INFO project_info)
{
	GiM_STATUS status = GiM_ERROR;
	/* check only projectType and resolution modified */
	switch(project_info.project_type)
	{
	case GIRGIT_PROJECT_BASE:
	case GIRGIT_PROJECT_DU:
	case GIRGIT_PROJECT_THEME:
	case GIRGIT_PROJECT_ODU:
		status = GiM_OK;
		break;
	}

	switch(project_info.resolution_modified)
	{
	case RESOLUTON_NONE:
	case RESOLUTON_640X480P:
	case RESOLUTON_720X480I:
	case RESOLUTON_720X480P:
	case RESOLUTON_720X576I:
	case RESOLUTON_720X576P:
	case RESOLUTON_1280X720P:
	case RESOLUTON_1920X1080I:
	case MAX_RESOLUTIONS:
		status = GiM_OK;
		break;
	}
	return status;
}

static GiM_STATUS
	binaryParser_themeDescriptor_analyser(THEME_DESCRIPTOR theme_descriptor)
{
	GiM_STATUS status = GiM_ERROR;
	status = binaryParser_girgitLocator_analyser(theme_descriptor.girgit_locator);
	return status;
}

static GiM_STATUS
	binaryParser_themeInfo_analyser(_in_ THEME_INFO *theme_info, _out_ USHORT *themeSize)
{
	GiM_STATUS status = GiM_ERROR;
	status = binaryParser_projectInfo_analyser(theme_info->project_info);
	if(GiM_OK == status)
	{
		status = binaryParser_themeDescriptor_analyser(theme_info->theme_descriptor);
	}
	return status;
}
static GiM_STATUS
   binaryParser_themePortFolio_analyser(THEME_PORTFOLIO_CONTROL theme_portfolio_control)
{
	GiM_STATUS status        = GiM_ERROR;
	UBYTE      themeCount    = 0;
	USHORT     themeInfoSize = 0;
	for(themeCount = 0; themeCount < theme_portfolio_control.num_themes; themeCount++)
	{
		status = binaryParser_themeInfo_analyser(&theme_portfolio_control.theme_info[themeCount], &themeInfoSize);
	}
	return status;
}

static GiM_STATUS
   binaryParser_skin_analyser(SKIN_CONTROL skin_control)
{
	GiM_STATUS status = GiM_ERROR;
	switch(skin_control.girgit_action)
	{
		case GIRGIT_ACTION_LOAD_DU:
		case GIRGIT_ACTION_REMOVE_DU:
		case GIRGIT_ACTION_LOAD_THEME:
		case GIRGIT_ACTION_REMOVE_THEME:
		case GIRGIT_ACTION_REFRESH_RESOURCEPOOL:
		case GIRGIT_ACTION_CHANGE_THEMEIDX_SERVICE:
			status = GiM_OK;
			break;
		case GIRGIT_ACTION_INVALID:
			status = GiM_ERROR;
			break;
	}

	switch(skin_control.update_mode)
	{
		case GIRGIT_UPDATE_MODE_FORCE:
		case GIRGIT_UPDATE_MODE_SNOOZE:
		case GIRGIT_UPDATE_MODE_STANDBY:
			status = GiM_OK;
			break;
	}
	status |= binaryParser_projectInfo_analyser(skin_control.project_info);
	status |= binaryParser_girgitLocator_analyser(skin_control.girgit_locator);
	return status;
}

static GiM_STATUS
   binaryParser_ad_analyser(AD_PORTFOLIO_CONTROL ad_control)
{
	GiM_STATUS status = GiM_ERROR;
    //TBD
	return status;
}
#endif
