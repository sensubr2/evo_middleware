/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  AppEngine 										  *
*  Task/Module Name    :  Application NVRAM 								  *
*  File Name		   :  jepgnvmapper.c 									  *
*  Author			   :  Gokul									  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with Application NVRAM			  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*
*																			  *
******************************************************************************/
#include "type.h"

#ifdef FEATURE_EPGE_NVRAM_MAPPER
/* System includes */
#include <string.h>
#include <stdio.h>

/* Core includes */
#include "device.h"

#include "xtv1_037.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apigui.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "apisienq.h"
#include "apinvram.h"
#include "api_cmm.h"
#include "apievent.h"
#include "apiofs.h"
#include "memcfg.h"
#include "locator.h"

/*Nvram Includes*/
#include "nvcfg.h"
#include "storage_debug.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvrammapper.h"
#include "nvmap_jepg.h"
#include "nvmap_8.h"


/****************************************************************************************************************************
 *																			 											       *
 *  Function Name	: JEPGNVMAP_MapStructure																						*
 *																															*
 *  Description		: Function used to map the change in structure																		*
 *  Parameters	: 1>  NVRAM_MAPPER_INFO : NVRAM mapper information																*
 *  Returns		: Status OK or ERROR.										  													*
 *																			  												*
 ****************************************************************************************************************************/
STATUS JEPGNVMAP_MapStructure(_in_out_ NVRAM_MAPPER_INFO	*mapper_info)
{
		STATUS				status				= ERROR;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JEPGNVMAP_MapStructure()","Entry"));

		switch(mapper_info->mapper->nvram_from_format_version)
		{
			/*Include cases according to format version for any change in structure*/
			case MAP_STRUCTURE_8TO9:
			{

			}
			break;

			default:
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JEPGNVMAP_MapStructure "," invalid nvram format verion found"));
			}
			break;
		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JEPGNVMAP_MapStructure() "," After mapping old_offset[%d] new_offset[%d]\n",
					mapper_info->old_offset,
					mapper_info->new_offset));

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"Ending JEPGNVMAP_MapStructure()" ,"Exit"));

		return status;
	}

#endif /*FEATURE_EPGE_NVRAM_MAPPER*/
