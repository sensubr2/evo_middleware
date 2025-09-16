/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: CATALOG DEBUG definitions

  ===========================================================================
  VSS file:    $Workfile: ctlg_debug.h $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 6/09/07 17:20 $    $Modtime: 6/09/07 17:20 $

\*****************************************************************************/


#ifndef _CTLG_DEBUG_H_
#define _CTLG_DEBUG_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	/* if some debug code needs to be generated */
	/* for debug output */
#define CATALOG_DEBUG_RETURN(stat) 	 ((stat == X_OK) ? \
	 (stat) :  (CATALOG_return (stat, __LINE__)) )
	#define CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,is_warn)	 CATALOG_PrintCatalogInfo(cat_handle,is_warn)
#define CATALOG_DEBUG_PRINT_EVENT_STRATEGY_STRING(cat_handle,prog_handle)  CATALOG_PrintEventStrategyString(cat_handle,prog_handle) 
#else 
	#define CATALOG_DEBUG_RETURN(stat) 	 stat
	#define CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,is_warn)
	#define CATALOG_DEBUG_PRINT_EVENT_STRATEGY_STRING(cat_handle,prog_handle) 
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/* Actions on events for jounaling */
typedef enum _XCATALOG_JOURNAL_ACTION
{
	E_XCATALOG_JOURNAL_ACTION_NONE,

	E_XCATALOG_JOURNAL_ACTION_BOOK,
	E_XCATALOG_JOURNAL_ACTION_DELETE,
	E_XCATALOG_JOURNAL_ACTION_MODIFY,

	E_XCATALOG_JOURNAL_ACTION_LAST
}XCATALOG_JOURNAL_ACTION;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief The function initializes catalog debug monitoring
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC void CATALOG_DEBUG_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief The function runs catalog debug monitoring
		Starting from this point all bookings, deletions or modifications 
		will be stored in the journal 

     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC void CATALOG_DEBUG_Run(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief The function stops catalog debug monitoring
		Starting from this point no information will be stored in the journal 

     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC void CATALOG_DEBUG_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief The function stores a catalog action in the journal
		The function overrides the last the same action performaed for 
		the same program id 

     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC void CATALOG_DEBUG_SaveAction(XPROGRAM_ID nProgramId, 
									  XCATHANDLE hCatalog,
									  XCATALOG_JOURNAL_ACTION eAction,
									  XULONG nData);
/*===========================================================================*/

/*===========================================================================*/
/** @brief The function receives messages and dispatches them in 
		the catalog debug module 

     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_DEBUG_ReceiveMessage(XMSG *msg, XBOOL *b_used);
/*===========================================================================*/

PUBFUNC XSTATUS CATALOG_return (_in_ XSTATUS stat, _in_ int lineNum);
/*!<
  \Description:	Displays the return value for each function
  \Parameters:
		In:
			stat:		The return value
			lineNum:	Line number of the call to this function
		Out:
			stat:	status of the calling function
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/** @brief Print information of Catalog handle.
    @param[in] cat_handle		The handle for the catalog   {HANDLE}
    @param[in] is_warn			Should information be printed as warning debug
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_PrintCatalogInfo(XCATHANDLE cat_handle, XBOOL is_warn);
/*===========================================================================*/

PUBFUNC XSTATUS CATALOG_PrintEventStrategyString(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle);


/*#endif */ /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	*/

#endif /* _CTLG_DEBUG_H_ */
