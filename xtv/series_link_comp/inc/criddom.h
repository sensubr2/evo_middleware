/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  criddom
*  Author              :
*  Originated          :  21/08/01  09:00:00
*
*  Description         : CRID DOM API
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 8 $$Author: Mkraus $$Date: 3/27/03 3:30p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/MODULES/XTVSer/Series_Phase3/inc/criddom.h $						
*$Author: Mkraus $ 	mkrause											
*$Date: 3/27/03 3:30p $ 						
*$Modtime: 3/26/03 5:23p $ 	
*$Revision: 8 $ 	VSS version number							
*$Workfile: criddom.h $ 	File name										
*$History: criddom.h $ 	File history, VSS format						
 * 
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 3/27/03    Time: 3:30p
 * Updated in $/Tree/MODULES/XTVSer/Series_Phase3/inc
 * pvr2 and new bdom merge
 * 
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 2/19/03    Time: 7:03p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_NewbDOM/XTVSer/Series/inc
 * changes for new bdom&mlc
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 10/09/02   Time: 10:49a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/inc
 * remove bdom_on flag
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 9/04/02    Time: 6:47p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/inc
 * count modules
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 8/11/02    Time: 1:53p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 7/28/02    Time: 10:41a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * 29.0.0-changes in crdres:
 * removed un-needed flags from context:waiting_for_modules and
 * bdom_loaded
 * new warning used for state machine:WATING_FOR_MODULES and finish
 * process
 * StateHandler function has changed:set/clear in_procee,add/remove
 * watches (except root)
 * functions get this,without context, or in_process flag
 * watch is set only when waiting for modules
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 7/15/02    Time: 5:41p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * store root and don't release it
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 7/07/02    Time: 12:21p
 * Created in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 7/07/02    Time: 11:02a
 * Created in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/inc
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 7/01/02    Time: 6:49p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * removed un needed stuff from context
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 6:14p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * 
 * *****************  Version 1  *****************
 * User: Admin        Date: 5/20/02    Time: 5:58p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Admin        Date: 5/20/02    Time: 5:56p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 5:41p
 * Created in $/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 5:28p
 * Created in $/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:58p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/INC
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:41p
 * Created in $/XVOD/inc
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:33p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * new enviroment:
 * seq and evbook replace cmanager
 * only xpcl digi
 * no event info
 * one client to crid resolver
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/19/02    Time: 1:16p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * xvod-series engine
 * 
 * *****************  Version 19  *****************
 * User: Mkraus       Date: 5/05/02    Time: 5:48p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * added CRIDDOM_DocLock to lock entire document
 * crid status return ok if bdom status return more then DOM_STATUS_OK
 * 
 * *****************  Version 18  *****************
 * User: Mkraus       Date: 4/28/02    Time: 9:48a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * criddom:added more to context-the state machine
 * criddom:functions:first last child,next prev
 * sibling,watch,minimize,clone
 * 
 * *****************  Version 17  *****************
 * User: Mkraus       Date: 3/19/02    Time: 8:32p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * added CRIDDOM_nodeChildren
 * 
 * *****************  Version 16  *****************
 * User: Mkraus       Date: 3/14/02    Time: 10:24a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * support series info from crid table
 * changes to event info state machine,
 * changes to series,
 * changes in traverse of crid resolver
 * changes to cmanager handlenode
 * 
 * *****************  Version 15  *****************
 * User: Mkraus       Date: 3/05/02    Time: 4:32p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * added CRIDDOM_NodeRelease stub
 * 
 * *****************  Version 14  *****************
 * User: Mkraus       Date: 2/14/02    Time: 12:26p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * half way for using bdom stub-note : still bugy in box env
 * 
 * *****************  Version 13  *****************
 * User: Mkraus       Date: 1/31/02    Time: 6:27p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * 13.0.0
 * support bdom from disk on stb (yair's bdom)
 * open works with callback function
 * cridres run is after cmanager init task
 * preperation to crid handeling from air
 * 
 * *****************  Version 12  *****************
 * User: Mkraus       Date: 1/24/02    Time: 7:19p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * 12.4.1BAD
 * test more thatn one client
 * without catalog writing to disk after each property
 * print activated crids
 * set num of series to 8 
 * test many events at once
 * set value for dvb service in event info
 * set more values incase not using otv handles in event info
 * Dom elemtn attirbute returns legth of element value
 * increased tag size
 * evinfo use catalog lock
 * 
 * *****************  Version 11  *****************
 * User: Mkraus       Date: 1/07/02    Time: 10:55a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * 10.0.0-check crid expiration
 * write to disk every commit
 * change booker api
 * book few crids one after the other
 * added set_filter_sort to to XPCL_Open,DB_Open and CRID_Open
 * pfilter calls history and profiler
 * 
 * *****************  Version 10  *****************
 * User: Mkraus       Date: 1/02/02    Time: 6:48p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * criddom contains listener functions 
 * 
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 1/02/02    Time: 12:39p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * resolve process work by checking if item exist and has locators
 * 
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 1/02/02    Time: 10:40a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * change functions names:
 * EVINFO_Request and Retrieve
 * CRIDRES_FindLocators to TraverseLocators
 * Traverse work with node functions
 * fixed bug in HISTORY_addNewItem
 * 
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 10/16/01   Time: 2:47p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * fixed booker code
 * fixed crid tags
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 10/16/01   Time: 2:18p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * include correct attribute names
 * 
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 10/10/01   Time: 6:46p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * preparations to new bdom thinking
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 9/30/01    Time: 3:48p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * crid string is in an appropriate size
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 9/30/01    Time: 11:29a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * bdom strings are copied in criddom
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 9/25/01    Time: 5:02p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * prepare criddom
 * cmanager calls crid res
 * add crid res search func:find locators
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 9/25/01    Time: 10:10a
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 */

#ifndef CRIDDOM_H
#define CRIDDOM_H



#define E_CRIDDOM_BDOM_ERR				121		/*any DOM Error*/
#define E_CRIDDOM_DATA_UNAVAILABLE		122		/*if data isn't avialable yet*/
#define E_CRIDDOM_ACCESS_ERR			123		/*if dom data can't be accessed*/
#define E_CRIDDOM_WRONG_DTD				124		/*if result of parsing is diffrent then expected based on DTD*/

#define MAX_TAG_SIZE 20

#define XCRID_TABLE_TAG		"CRID_table"

typedef bDOMid			XCRID_BDOM_ID;
typedef EventHandler*	XCRID_LISTNER_FUNC;

typedef DOMNode		XCRID_NODE;		/*in future to be replaced by db_handle,record handle*/
typedef DOMNodeList XCRID_NODES;	/*in future should be list of db_handle,record handles*/


typedef struct {
	DOMContext	*bdom;				/*bdom doc*/	
	XCRID_NODE	crid_node;			/*current crid node*/
	XCRID_NODE	module_node;		/*current module*/
	XCRID_NODE	root_node;			/*current root*/
	XULONG		num_of_modules;		/*number of modules in doc*/
	XBOOL		in_process;			/*is context in resolving porocess*/
} XCRID_CONTEXT;


/*===========================================================================*/
XSTATUS CRIDDOM_Init (_in_ XCRID_CONTEXT  *context);
/*!<
  \Description: Init criddom
  \Parameters: 
      \- context : current DOM context handle 
  \Returns: 
\*===========================================================================*/
					  
/*===========================================================================*/
XSTATUS CRIDDOM_Term (_in_ XCRID_CONTEXT  *context);
/*!<
  \Description: term criddom
  \Parameters: 
      \- context : current DOM context handle 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CRIDDOM_IsErr (_in_ XSTATUS stat);
/*!<
  \Description: return true if status is a crid dom error
  \Parameters: 
      \- stat : status
  \Returns: 
\*===========================================================================*/

/*open criddom doc*/
/*===========================================================================*/
XSTATUS CRIDDOM_Open (_out_ XCRID_CONTEXT  *pContext,
					  _in_ XCHAR *carousel_string,
					  _in_ XCHAR *mem_allocation,
					  _in_ XCHAR *name, 
					  _in_ int updateable,
					  _in_ int fulldoc,
					  _in_ bDOM_callback app_callback, 
					  _in_ void *user_info);
/*!<
  \Description: open criddom doc
  \Parameters: 
      \- pContext : current DOM context handlebdom context 
      \- carousel_string : name of carousel
      \- mem_allocation : pointer to memory allocation to be used by this criddom client
      \- name : name of document
      \- updateable : update mode 
      \- fulldoc : full document update or partial
      \- app_callback : client callback application when document is updated
      \- user_info : user information
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_Close (_in_ XCRID_CONTEXT  *context);
/*!<
  \Description: close document
  \Parameters: 
      \- context : current DOM context handle 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_addListener(_in_ XCRID_CONTEXT  *context,
							_in_ XCRID_NODE *el,
							_in_ XCRID_BDOM_ID type,
							_in_ XCRID_LISTNER_FUNC func ,
							_in_ int capture );
/*!<
  \Description: add listener
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node to add listener too
      \- type : 
      \- func : 
      \- capture : 
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDOM_addListener(_in_ XCRID_CONTEXT  *context,
							_in_ XCRID_NODE *el,
							_in_ XCRID_BDOM_ID type,
							_in_ XCRID_LISTNER_FUNC func ,
							_in_ int capture );
/*!<
  \Description: remove listener
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node to add listener too
      \- type : 
      \- func : 
      \- capture : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/

XSTATUS CRIDDOM_addWatch (_in_ XCRID_CONTEXT  *context,
						  _in_ XCRID_NODE *el);
/*!<
  \Description: add watch
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_removeWatch (_in_ XCRID_CONTEXT  *context,
						  _in_ XCRID_NODE *el);
/*!<
  \Description: remove watch
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDOM_Lock (_in_ XCRID_CONTEXT  *context);
/*!<
  \Description: lock module
  \Parameters: 
      \- context : current DOM context handle 
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDOM_Unlock (_in_ XCRID_CONTEXT  *context);
/*!<
  \Description: unlock module
  \Parameters: 
      \- context : current DOM context handle 
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDOM_DocLock (_in_ XCRID_CONTEXT  *context);
/*!<
  \Description: lock document
  \Parameters: 
      \- context : current DOM context handle 
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDOM_DocUnlock (_in_ XCRID_CONTEXT  *context);
/*!<
  \Description: unlock document
  \Parameters: 
      \- context : current DOM context handle 
  \Returns: 
\*===========================================================================*/
/*--------------------------------------------
clone nodes
---------------------------------------------*/
/*===========================================================================*/
XSTATUS CRIDDOM_Clone (_in_ XCRID_CONTEXT  *context,
								 _out_ XCRID_NODE *target,
								 _in_ XCRID_NODE *source );
/*!<
  \Description: clone nodes
  \Parameters: 
      \- context : current DOM context handle 
      \- target : new node
      \- source : original node
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_documentElement (_in_ XCRID_CONTEXT  *context,
								 _out_ XCRID_NODE *root );
/*!<
  \Description: get crid table root
NOTE:assume this function return synchroniclly as it assume dom already exist-
in bdom or in db
  \Parameters: 
      \- context : current DOM context handle 
      \- root : root node
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_getElementById (_in_ XCRID_CONTEXT  *context,
								_in_ XCHAR *idnum ,
								_out_ XCRID_NODE *el );
/*!<
  \Description: 
  \Parameters: get an element by its id
      \- context : current DOM context handle 
      \- idnum : id of element
      \- el : node
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_getElementsByTagName (_in_ XCRID_CONTEXT  *context,
								  _in_ XCRID_NODE *el,
								  _in_ XCHAR* name ,
								  _out_ XCRID_NODES *nl );
/*!<
  \Description: find all elements with a specific tag name
  \Parameters: 
      \- context : current DOM context handle 
      \- el : 
      \- name : tag name
      \- nl : list of elements
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_nodeListLength (_in_ XCRID_CONTEXT  *context,
								  _in_ XCRID_NODES *nl ,
								  _out_ XULONG *pLen );
/*!<
  \Description: get length of list
  \Parameters: 
      \- context : current DOM context handle 
      \- nl : node list
      \- pLen : length of list
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_nodeListItem (_in_ XCRID_CONTEXT  *context,
								  _in_ XCRID_NODES *nl ,
								  _in_ XULONG index ,
								  _out_ XCRID_NODE *el );
/*!<
  \Description: get the i'th value in list
  \Parameters: 
      \- context : current DOM context handle 
      \- nl : list of nodes
      \- index : index of item
      \- el : node
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_elementTagName(_in_ XCRID_CONTEXT  *context,
							   _in_ XCRID_NODE *el,
							   _out_ XCHAR* name );
/*!<
  \Description: returns element tag name
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node
      \- name : node name
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_elementAttribute (_in_ XCRID_CONTEXT  *context,
							   _in_ XCRID_NODE *el,
							   _in_ XCHAR* name ,
							   _out_ XCHAR* val );
/*!<
  \Description: returns elements attribute value
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node
      \- name :attribute name 
      \- val : attribute value
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_nodeParent (_in_ XCRID_CONTEXT  *context,
							   _in_ XCRID_NODE *el,
								_out_ XCRID_NODE *parent );

/*!<
  \Description: returns node parent
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node
      \- parent :parent of node 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_nodeChildren (_in_ XCRID_CONTEXT  *context,
							  _in_ XCRID_NODE *el,
							_out_  XCRID_NODES *nl );
/*!<
  \Description: returns node children
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node
      \- nl : list of node children
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_nodeFirstChild(_in_ XCRID_CONTEXT  *context,
							   _in_ XCRID_NODE *el,
							   _out_ XCRID_NODE *child );

/*!<
  \Description: returns node first child
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node
      \- child : first child of node
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_nodeLastChild(_in_ XCRID_CONTEXT  *context,
							   _in_ XCRID_NODE *el,
							   _out_ XCRID_NODE *child );
/*!<
  \Description: returns node last child
  \Parameters: 
      \- context : current DOM context handle 
      \- el : 
      \- child : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_nodeNextSibling(_in_ XCRID_CONTEXT  *context,
								_in_ XCRID_NODE *el,
								_out_ XCRID_NODE *sibling );
/*!<
  \Description: returns node next sibling
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node
      \- sibling : next sibling
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
XSTATUS CRIDDOM_nodePrevSibling(_in_ XCRID_CONTEXT  *context,
								_in_ XCRID_NODE *el,
								_out_ XCRID_NODE *sibling );
/*!<
  \Description: returns node prev sibling
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node
      \- sibling : prev sibling
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
XSTATUS CRIDDOM_minimize (_in_ XCRID_CONTEXT  *context);
/*!<
  \Description: minimize memory needed
  \Parameters: 
      \- context : current DOM context handle 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDOM_nodeRelease (_in_ XCRID_CONTEXT  *context,
							 _in_ XCRID_NODE *el);
/*!<
  \Description: release this specific node
  \Parameters: 
      \- context : current DOM context handle 
      \- el : node
  \Returns: 
\*===========================================================================*/


#endif

	
