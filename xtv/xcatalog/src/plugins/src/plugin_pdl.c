/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	
							
  ===========================================================================
  VSS file:    $Workfile: collapse.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 31/05/07 15:41 $    $Modtime: 31/05/07 15:41 $

\*****************************************************************************/

#ifndef XTVSER_FEATURE_PDL
#error "This file should not be compiled in projects without PDL feature"
#endif /* XTVSER_FEATURE_PDL*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "plugin_pdl.h"
#include "x37_ctlg.h"
#include "impexp.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)
XDEBUG_DEFINE_FUNC(UNKNOWN)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_Init(void)
{	
	XSTATUS status = XSTATUS_OK;

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_Term(void)
{	
	XSTATUS status = XSTATUS_OK;

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_SetFlags(void)
{
	XSTATUS status = XSTATUS_OK;

	/* the sort bit flag is set for these properties for the Foxtel PDL enhanced time sort */
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_STRATEGY_CIMP,E_PROP_COMMIT_FILTER | E_PROP_COMMIT_SORT);
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_setPropFlags(E_XCATALOG_PROP_END_TIME, E_PROP_COMMIT_SORT);
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_setPropFlags(E_XCATALOG_PROP_IMPEXP_STATE_CONT, E_PROP_COMMIT_SORT);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
													 	      _in_ XPROGHANDLE prog_handle)
{
	XSTATUS status;
	XI64	xi64_val;
	

	
	status = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_STRATEGY_CIMP,XFALSE,XFALSE); 
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_IMPEXP_STATE_MD,E_IMPEXP_MD_STATE_INIT,XFALSE); 
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_IMPEXP_STATE_CONT,E_IMPEXP_CONT_STATE_INIT,XTRUE); 
	XERR_GO(status == XSTATUS_OK);
	
	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,0,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
	
	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_STATE,0,XFALSE); 
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_LIST_POSITION,0,XFALSE); 
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_TYPE,0,XFALSE); 
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_RESUMED,XFALSE,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
	
	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_XTV_S_ASSET_ID_LENGTH,0,XFALSE); 
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER ,0 ,XFALSE);           
	XERR_GO(status == XSTATUS_OK);                                                           

	status = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,       
			E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ,XFALSE ,XFALSE);  
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,        
			E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR ,0 ,XFALSE);             
	XERR_GO(status == XSTATUS_OK);
	
	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON,0,XFALSE); 
	XERR_GO(status == XSTATUS_OK);

#ifdef E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT
	status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, 
			E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT, 0,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
#endif 
	
	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,0,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
	
	status = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_IS_QUOTA_RESERVED,XFALSE,XFALSE); 
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_IS_PROGRESSIVE_VIEW_ALLOWED,XFALSE,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
	
        XI64SetLong(&xi64_val, 0xFFFFFFFFL, 0xFFFFFFFFL);
	status = CATALOG_SetPropXI64Internal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES,&xi64_val,XFALSE); 
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,        
	            E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS  ,0 ,XFALSE);        
	XERR_GO(status == XSTATUS_OK);
	
	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,        
	            E_XCATALOG_PROP_END_TIME  ,0 ,XFALSE);                          
	XERR_GO(status == XSTATUS_OK);
	
	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,        
	            E_XCATALOG_PROP_CIMP_DURATION   ,0 ,XFALSE);                    
	XERR_GO(status == XSTATUS_OK);
	
	status = CATALOG_SetPropStringInternal(cat_handle,prog_handle,
		E_XCATALOG_PROP_CONTENT_SRC_URL, (XUCHAR *)"", XFALSE);

	XERR_GO(status == XSTATUS_OK);

		

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_PrintDebug(_in_ XCATHANDLE cat_handle, 
											   		  _in_ XPROGHANDLE prog_handle)
{
	XSTATUS	stat = X_OK;
	XBOOL	is_strateg_cimp;
	XUCHAR	impexp_md_state;
	XUCHAR	impexp_cont_state;
	XULONG  msp_session_config_option;
	XUCHAR  msp_session_state;
	XULONG	msp_list_position;
	XUCHAR  msp_session_type;
	XBOOL   msp_is_session_to_be_resumed;
    	XBOOL   msp_is_session_to_be_started;                                               

//TBD- print source URL on long display debug
//E_XCATALOG_PROP_CONTENT_SRC_URL 

	stat = XCATALOG_GetPropBool(cat_handle,prog_handle, 
			E_XCATALOG_PROP_STRATEGY_CIMP,&is_strateg_cimp); 
	XERR_GO(stat == XSTATUS_OK);
	
	stat = XCATALOG_GetPropU8(cat_handle,prog_handle,
			E_XCATALOG_PROP_IMPEXP_STATE_MD, &impexp_md_state); 
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropU8(cat_handle,prog_handle,
			E_XCATALOG_PROP_IMPEXP_STATE_CONT, &impexp_cont_state); 
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,(XULONG*)&msp_session_config_option); 
	XERR_GO(stat == XSTATUS_OK);
	
	stat = XCATALOG_GetPropU8(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_STATE, &msp_session_state); 
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_LIST_POSITION,(XULONG*)&msp_list_position); 
	XERR_GO(stat == XSTATUS_OK);
	
	stat = XCATALOG_GetPropU8(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_TYPE, &msp_session_type); 
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropBool(cat_handle,prog_handle, 
			E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_RESUMED,&msp_is_session_to_be_resumed); 
	XERR_GO(stat == XSTATUS_OK); 

	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,                                       
            E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED,&msp_is_session_to_be_started);          
	XERR_GO(stat == XSTATUS_OK);

    XDEBUG_LOW_REPORT_9(XDEBUG_LABU_MSG_FLAG ,                            
        "QC:is_strateg_cimp:%d,impexp_md_state:%d,impexp_cont_state:%d,msp_session_config_option:%d,msp_session_state:%d,msp_list_position:%d,msp_session_type:%d,msp_is_session_to_be_resumed:%d,msp_is_session_to_be_started%d",
        is_strateg_cimp,
        impexp_md_state,
        impexp_cont_state,
        msp_session_config_option,
        msp_session_state,
        msp_list_position,
        msp_session_type,
        msp_is_session_to_be_resumed,
        msp_is_session_to_be_started);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPdlBookingParams(_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle)
{
	XSTATUS stat = X_OK;

	if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, 
				XTRUE,XFALSE);	
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, 
				E_XDOWNLOAD_BOOKING_STATUS_TO_DOWNLOAD,XFALSE);	
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, 
			E_XCONTENT_STATUS_NO_CONTENT,XFALSE);	
	}
 
	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetCIMPStrategy(XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_,
										   XBOOL val _in_,
										   XBOOL do_commit _in_)
{
	return CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_CIMP,val,do_commit);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetCIMPProgramSize (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XULONG *size)
{
	XSTATUS         stat;
	XULONG          download_stat;
	XCATALOG_PROP   prop_num;
	XI64			xi64_val;
	XLONG           xi64_high;
	XULONG          xi64_low;
	XI64            xi64_val_kb;

	/* get Download Status */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
	XERR_GO(stat == XSTATUS_OK);
  
	/* Get the download size property acording to state */
	switch(download_stat)
	{   
		case E_XDOWNLOAD_BOOKING_STATUS_TO_DOWNLOAD:		/* Event is to be downloaded */ 
		case E_XDOWNLOAD_BOOKING_STATUS_STARTING_DOWNLOAD:
			prop_num = E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB;
			break;

		case E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING:         /* Event is downloading */
		case E_XDOWNLOAD_BOOKING_STATUS_ENDING_DOWNLOAD:
		case E_XDOWNLOAD_BOOKING_STATUS_SUSPENDED:
			prop_num = E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES;
			break;

		case E_XDOWNLOAD_BOOKING_STATUS_ENDED:               /* Event is downloaded */
			prop_num = E_XCATALOG_PROP_PROGRAM_SIZE_KB;
			break;

		default:
			prop_num = XCATALOG_PROP_ILLEGAL;
			XERR_GO(prop_num != XCATALOG_PROP_ILLEGAL);
			break;
	} /* switch */

	if (prop_num == E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES)
	{
		/* Get the size (in bytes) */
        stat = XCATALOG_GetPropXI64(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES, &xi64_val);
		XERR_GO(stat == XSTATUS_OK);
		XI64GetLong(&xi64_val, &xi64_high, &xi64_low);
		XDEBUG_HIGH_REPORT_2(0u,
						"E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES returned(H,L) (%d,%d)", xi64_high, xi64_low);

		if ( ((XULONG)xi64_high != 0xFFFFFFFFL) || (xi64_low != 0xFFFFFFFFL) ) 
		{	/* E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES value is valid. Convert bytes to KB */
			XI64ShiftR(&xi64_val_kb, &xi64_val, 10);	/* Div by 1024 using shift right */
			if ((xi64_low & 0x000003FFL) != 0) 
			{	/* round up if needed */
				XI64SetLong(&xi64_val, 0x0L, 0x1L);
				XI64Add(&xi64_val_kb, &xi64_val_kb, &xi64_val);
			}

			XI64GetLong(&xi64_val_kb, &xi64_high, &xi64_low);
			XDEBUG_ASSERT(xi64_high == 0L); /* CAUTION: size in KB > max(ULONG) return size will be trancated */
			*size = xi64_low;
		} /* if */
		else
		{	/* E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES has initialization value. Use expected size */
			prop_num = E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB; 
		}
	}

	if ( (prop_num == E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB) || 
		 (prop_num == E_XCATALOG_PROP_PROGRAM_SIZE_KB) )
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num, size);
		XERR_GO(stat == XSTATUS_OK);
	}

	XDEBUG_HIGH_REPORT_4(0u, 
					 "CATALOG_GetCIMPProgramSize: [%d] download_stat = %d, prop_num = %d, size = %d", 
					 prog_handle, download_stat, prop_num, *size);

	XDEBUG_EXIT_POINT;
	return (stat);
}

