/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog collapse module
							support collapse on Catalog filters.

  ===========================================================================
  VSS file:    $Workfile: plugin_collapse.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 31/05/07 15:41 $    $Modtime: 31/05/07 15:41 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "plugin_collapse.h"
#include "view.h"
#include "appfunc.h"

#ifndef XTVSER_FEATURE_COLLAPSE  
#error "This file should not be compiled in projects without collapse feature"
#endif /* XCATALOG_FEATURE_COLLAPSE  */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)
XDEBUG_DEFINE_FUNC(UNKNOWN)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* Mapping of collapse properties per filter */
typedef struct _COLLAPSE_PROPS
{
   XCATALOG_PROP collapse_prop_num;					/* collapse-property associated with filter (H, M or S) */
   XCATALOG_PROP is_member_recording_prop_num;		/* whether a header has a member which is RECORDING */
   XFILTER_FUNC_TYPE filter_type;			/* filter type */
} COLLAPSE_PROPS;


/* List of filters & associated collapse-properties.
   Filters which support collapse will always have an associated collapse-property, 
   other properties aren't neccasarily relevant for all filters
   XCATALOG_PROP_ILLEGAL indicates that a property is irrelevant on this filter */

COLLAPSE_PROPS collapse_props[] =
{
   {E_XCATALOG_PROP_COLLAPSE_HIDDEN,
	E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_HIDDEN,
	E_XFILTER_HIDDEN},
   
   {E_XCATALOG_PROP_COLLAPSE_VIEWED,
	E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_VIEWED,
	E_XFILTER_VIEWED}, 
	
   {E_XCATALOG_PROP_COLLAPSE_RECORDED, 
    E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_RECORDED,
	E_XFILTER_RECORDED},

   {E_XCATALOG_PROP_COLLAPSE_ON_DEMAND,
	XCATALOG_PROP_ILLEGAL,
	E_XFILTER_ON_DEMAND},

   {E_XCATALOG_PROP_COLLAPSE_ON_DEMAND_BOX_OFFICE,
	XCATALOG_PROP_ILLEGAL,	
	E_XFILTER_ON_DEMAND_BOX_OFFICE},

   {E_XCATALOG_PROP_SEARCH_BY_PARAMS,
    E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_SEARCH_BY_PARAMS,
	E_XFILTER_SEARCH_BY_PARAMS},
   
   {XCATALOG_PROP_ILLEGAL, 
    XCATALOG_PROP_ILLEGAL, 
	E_XFILTER_NONE}
};

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* The Collapse Catalog handle, used for handling Collapse activities */
static XCATHANDLE Collapse_handle = XCATHANDLE_ILLEGAL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS GetCollapseFilterByCollapseProp(_in_ XCATALOG_PROP prop_num,
									            _out_ XFILTER_FUNC_TYPE* filter_type);

PRVFUNC XSTATUS GetCollapsePropByView(_in_ XCATHANDLE cat_handle,
                                      _in_ XCATALOG_PROP virtual_prop,
									  _out_ XCATALOG_PROP* real_prop);

PRVFUNC XSTATUS UpdateCollapseViewInfo(_in_ XCATHANDLE cat_handle, 
									   _in_ XCATALOG_PROP collapse_prop_num);

PRVFUNC XSTATUS CalcCollapseCategory(_in_ XCATHANDLE cat_handle,	
											          _in_ XPROGHANDLE prog_handle,
											          _out_ XUCHAR *val);

PRVFUNC XSTATUS UpdateCollapseByProps(_in_ XCATALOG_PROP collapse_prop_num,
									  _in_ XCATALOG_PROP is_member_recording_prop_num);

PRVFUNC XBOOL IsEventRecording(_in_ XCATHANDLE cat_handle, 
                               _in_ XPROGHANDLE prog_handle);

PRVFUNC XSTATUS CalcIsMemberRecording(_in_ XCATHANDLE cat_handle,	
									 _in_ XPROGHANDLE prog_handle,
									 _out_ XBOOL *val);
/*===========================================================================*/



/*===========================================================================*/

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
PRVFUNC XSTATUS DisplayCollapse(_in_ XCATALOG_PROP collapse_prop_num,
								_in_ XCATALOG_PROP is_member_recording_prop_num);

PRVFUNC XUCHAR CollapseToChar(_in_ XUCHAR collapse_category);
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_Init(void)
{	
    return CATALOG_OpenInternalCatalog(&Collapse_handle,XNULL,(sortFUNC)APPFUNC_sortCollapseRuleTime,"Update Collapse");	
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_Term(void)
{	
	return XCATALOG_Close(Collapse_handle);
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_SetFlags(void)
{
    XDEBUG_DEFINE_FUNC(CTLG_CLPS_SetFlags)
	
	XSTATUS stat = X_OK;
	
	/* Collapse-type properties */
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_CATEGORY,E_PROP_VIRTUAL);
	}		

	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_HIDDEN,E_PROP_COMMIT_FILTER);
	}		

	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_VIEWED,E_PROP_COMMIT_FILTER);
	}		

	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_RECORDED,E_PROP_COMMIT_FILTER);
	}		

	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_ON_DEMAND,E_PROP_COMMIT_FILTER);
	}		
	
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_ON_DEMAND_BOX_OFFICE,E_PROP_COMMIT_FILTER);
	}		

	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_SEARCH_BY_PARAMS,E_PROP_COMMIT_FILTER);
	}
	
	/*Is member RECORDING properties */
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER, E_PROP_VIRTUAL);
	}		
	
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_HIDDEN,E_PROP_COMMIT_FILTER);
	}
	
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_RECORDED,E_PROP_COMMIT_FILTER);
	}

    if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_VIEWED,E_PROP_COMMIT_FILTER);
	}

	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_SEARCH_BY_PARAMS,E_PROP_COMMIT_FILTER);
	}

	return CATALOG_DEBUG_RETURN(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_SetDefaultValues(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(CTLG_CLPS_SetDefaultValues)

	XSTATUS stat = X_OK;

	/* Collapse-type properties */
	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_COLLAPSE_HIDDEN,
												E_COLLAPSE_CATEGORY_NONE,XFALSE); 
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_COLLAPSE_VIEWED,
												E_COLLAPSE_CATEGORY_NONE,XFALSE); 
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_COLLAPSE_RECORDED,
												E_COLLAPSE_CATEGORY_NONE,XFALSE); 
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_COLLAPSE_ON_DEMAND,
												E_COLLAPSE_CATEGORY_NONE,XFALSE); 
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_COLLAPSE_ON_DEMAND_BOX_OFFICE,
												E_COLLAPSE_CATEGORY_NONE,XFALSE); 
	}
	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_SEARCH_BY_PARAMS,
												E_COLLAPSE_CATEGORY_NONE,XFALSE); 
	}

    if(stat == X_OK){
        stat = CTLG_PLUGIN_CLPS_SetIsMemberRecordingDefaultValues(cat_handle, prog_handle);
    }


	return CATALOG_DEBUG_RETURN (stat);

}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_CalcVirtualProp(_in_  XCATHANDLE			cat_handle,	
													  _in_  XPROGHANDLE			prog_handle,
													  _in_  XCATALOG_PROP		prop_num,
													  _in_  PROPUTILS_PROP_TYPE	prop_type,
													  _out_ XBOOL				*is_set,
													  _out_ void				*val)
{
	XDEBUG_DEFINE_FUNC(CTLG_CLPS_CalcVirtualProp)
	XSTATUS	status = XSTATUS_OK; 
	
	*is_set = XTRUE;
	switch (prop_num) 
	{
		case E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER:
			XDEBUG_ASSERT(prop_type == E_PROPUTILS_PROP_TYPE_BOOLEAN);
			status = CalcIsMemberRecording(cat_handle, prog_handle, (XBOOL*)val);
			break;  

		case E_XCATALOG_PROP_COLLAPSE_CATEGORY:    
			XDEBUG_ASSERT(prop_type == E_PROPUTILS_PROP_TYPE_NUMBER);
			status = CalcCollapseCategory(cat_handle, prog_handle, (XUCHAR*)val);
			break;

		default:
			*is_set = XFALSE;
			break;
	}

	return (status);
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_UpdateCollapseByView(_in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(CTLG_UpdateCollapseByView)

	XSTATUS stat = X_OK;
	XCATALOG_PROP collapse_prop_num = XCATALOG_PROP_ILLEGAL;
	XCATALOG_PROP is_member_recording_prop_num = XCATALOG_PROP_ILLEGAL;
	
		
	/* Get Collapse property for this view */
	if(stat == X_OK){
		stat = GetCollapsePropByView(cat_handle, E_XCATALOG_PROP_COLLAPSE_CATEGORY, &collapse_prop_num);
	}

	/* All views which support collapse - should have a collapse property, 
	so assert if trying to invoke collapse on a filter which does not support collapse */
	if (stat == XCATALOG_ERR_INVALID_PARAMS){
		CATALOG_PrintCatalogInfo(cat_handle,XTRUE);
		XDEBUG_ASSERT_ZERO("No Collapse property attached to filter");
	}

	/* Get is_member_recording property for this view */
	if(stat == X_OK){
		stat = GetCollapsePropByView(cat_handle, E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER, &is_member_recording_prop_num);
	}

	/* Not all filters have this property, if we get this stat - is_member_recording_prop_num will be illegal,
	and we will check in UpdateCollapseByProps legality of property */
	if (stat == XCATALOG_ERR_INVALID_PARAMS){
		is_member_recording_prop_num = XCATALOG_PROP_ILLEGAL;
		stat = X_OK;
	}

	/* Update collapse-view info & filter to be identical to the parallel view */
	if((stat == X_OK) && (cat_handle != XCATHANDLE_ILLEGAL)){
		stat = UpdateCollapseViewInfo(cat_handle, collapse_prop_num);
	}

	/* Update collapse-related properties */
	if(stat == X_OK){
		stat = UpdateCollapseByProps(collapse_prop_num, is_member_recording_prop_num);
	}

	/* debug */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	CATALOG_PrintCatalogInfo(cat_handle,XTRUE);
	DisplayCollapse(collapse_prop_num,is_member_recording_prop_num);
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

	return CATALOG_DEBUG_RETURN(stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_SetIsMemberRecordingDefaultValues(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(CTLG_CLPS_SetIMR_DefaultValues)

	XSTATUS stat = X_OK;

	/*Is member RECORDING properties */
	if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, 
												E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_HIDDEN,
												XFALSE,XFALSE);
	}
	
	if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, 
												E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_RECORDED,
												XFALSE,XFALSE); 
	}

    if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, 
												E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_VIEWED,
												XFALSE,XFALSE); 
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, 
												E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_SEARCH_BY_PARAMS,
												XFALSE,XFALSE); 
	}

	return CATALOG_DEBUG_RETURN (stat);

}
/*===========================================================================*/
PUBFUNC XBOOL CTLG_PLUGIN_CLPS_IsCollapseMember(XCATHANDLE cat_handle,     
                                       XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CTLG_CLPS_IsCollapseMember)	

	XBOOL isCollapseActive;  /* is Collapse active on this view */
	XUCHAR collapse_category;/*  Collapse category of the event */
	XBOOL IsCollapseMember = XFALSE;
	XSTATUS stat = X_OK;

	/* check if filter Collapse is active */
	if(stat == X_OK){
		stat = XCATALOG_VIEW_GetFilterParamBool(cat_handle,
												XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE,
												&isCollapseActive);		
	}

	/* get the Collapse category of event */ 
	if((stat == X_OK) && (isCollapseActive == XTRUE)){
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_COLLAPSE_CATEGORY,
			(XULONG *)&collapse_category);
	}
	
	/* Warn if Collapse property is not initialized, only for debug purpose */
	if((stat == X_OK) && (isCollapseActive == XTRUE) && (collapse_category == E_COLLAPSE_CATEGORY_NONE))
	{
		XDEBUG_WARNING_2(0u,
                        "Collapse property is not initialized although Collapse is active!cat_handle=0x%x, prog=%d", 
                         cat_handle,prog_handle);
	}

	/* filter out Collapse members */
	if((stat == X_OK) && (isCollapseActive == XTRUE) && (collapse_category == E_COLLAPSE_CATEGORY_MEMBER)){
		IsCollapseMember = XTRUE;
	}

	return IsCollapseMember;

}
/*===========================================================================*/
PUBFUNC XBOOL CTLG_PLUGIN_CLPS_IsFutureByStatus(_in_ XCATHANDLE cat_handle ,_in_ XPROGHANDLE prog_handle)
{
	XEVENT_STATUS event_status;		/*event status*/
    XSTATUS stat = X_OK;			/*function status*/
    XBOOL ret = XFALSE;				/*return value*/

    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) & event_status);

	if ((stat == X_OK) && ((event_status == E_XEVENT_STAT_RECORD) || (event_status == E_XEVENT_STAT_REMIND)))
            ret = XTRUE;
           
    return ret;
}

/*===========================================================================================
                  PRIVATE FUNCTIONS
===========================================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS GetCollapseFilterByCollapseProp(_in_ XCATALOG_PROP prop_num,
									  _out_ XFILTER_FUNC_TYPE* filter_type)

/*!<
  \Description Return the XFILTER_FUNC_TYPE which is associated with the given ‘Collapse property’.					
  \Parameters
      \in prop_num       The Collapse property 
	  \out filter_type   The associated XFILTER_FUNC_TYPE    
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
\*===========================================================================*/
{
    XDEBUG_DEFINE_FUNC(GetCollapseFilterByCollapseProp)

    XSTATUS stat = X_OK;
	int index = 0;
	*filter_type = (XFILTER_FUNC_TYPE)XNULL;

	if (prop_num == XCATALOG_PROP_ILLEGAL)
	{
		XDEBUG_ASSERT_ZERO("invalid prop_num");
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}

	while(collapse_props[index].filter_type != E_XFILTER_NONE){

		if(collapse_props[index].collapse_prop_num == prop_num){
			*filter_type = collapse_props[index].filter_type;
			break;
		}
		index++;
	}

	/* if filter was not found */
	if(*filter_type == E_XFILTER_NONE){

		 XDEBUG_HIGH_REPORT_1(0u,
		                      "No filter attached to Collapse property %d",
                              prop_num);		
		XDEBUG_ASSERT_ZERO("No filter attached to Collapse property.");
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}

	return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS GetCollapsePropByView(_in_  XCATHANDLE cat_handle,
											  _in_  XCATALOG_PROP virtual_prop,
											  _out_ XCATALOG_PROP* real_prop)
/*!<
  \Description Get real property for virtual collpase-related property for this view
  \Parameters
	  \in cat_handle    The handle of the input view 
	  \in virtual_prop  The virtual prop
      \out prop_num     The real property 
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XSTATUS stat = X_OK;
	XFILTER_FUNC_TYPE	view_filter_type = (XFILTER_FUNC_TYPE)XNULL;
	filterFUNC			view_filter_func;
	sortFUNC			view_sort_func; /* we need this parameter only for sending to function, value not needed */
	int					index = 0;

	*real_prop = XCATALOG_PROP_ILLEGAL;

	/* get the view filter function*/
	if(stat == X_OK){
		stat = CATALOG_GetFilterSort(cat_handle,&view_filter_func,&view_sort_func);
	}

	/* get the filter function enum */
	if(stat == X_OK){
		stat = APPFUNC_GetTypeByFilter(view_filter_func,&view_filter_type);
	}
	
	/* find the real property of the virtual property which is associated with the XFILTER_FUNC_TYPE */
	index = 0;
	while((collapse_props[index].filter_type != E_XFILTER_NONE) && (stat == X_OK)) 
	{
		if(collapse_props[index].filter_type == view_filter_type)
		{
			if(virtual_prop == E_XCATALOG_PROP_COLLAPSE_CATEGORY)
			{
				*real_prop = collapse_props[index].collapse_prop_num;
				break;
			}
			else if (virtual_prop == E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER)
			{
				*real_prop =  collapse_props[index].is_member_recording_prop_num;
				break;
			}
			else 
			{
				stat = XCATALOG_ERR_INVALID_PARAMS;
			}
		}
		index++;
	} /* end while */

	if((stat == X_OK) && (*real_prop == XCATALOG_PROP_ILLEGAL)){
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}
	
	return CATALOG_DEBUG_RETURN(stat);
}

/*===========================================================================*/
PRVFUNC XSTATUS UpdateCollapseViewInfo(_in_ XCATHANDLE cat_handle, 
												_in_ XCATALOG_PROP collapse_prop_num)
/*!<
  \Description Update Collapse-view filter & filter-param info to be identical to the parallel view
			   Each ‘Collapse property’ is associated to a XFILTER_FUNC_TYPE. 
  \Parameters
	  \in cat_handle					The handle of the parallel view    
      \in collapse_prop_num				The Collapse property 
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(UpdateCollapseViewInfo)

    XSTATUS stat = X_OK;
	XFILTER_FUNC_TYPE filter_type = (XFILTER_FUNC_TYPE)XNULL;
	
	/* Get the relevant filter function for the Collapse property*/
	if (stat == X_OK)
	{
		stat = GetCollapseFilterByCollapseProp(collapse_prop_num,&filter_type);
	}
	
	/* Filter - according to the collapse property
	   Sort - according the collapse-rule, set when initializing the Collapse view */
	if (stat == X_OK){
		stat = XCATALOG_FilterSortType(Collapse_handle,filter_type,E_XSORT_NONE);
	}
	
	/* Copy filter-param info into collapse-view */
	if (stat == X_OK){
		stat = XCATALOG_CopyFilterParamInfo(cat_handle, Collapse_handle);
	}
		
	/* Reset collapse field in filter-param info of the collapse-view, because we do not want to invoke collapse on the collapse-view itself */
	if (stat == X_OK){
		stat = 	XCATALOG_VIEW_RemoveFilterParam(Collapse_handle, XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE,XTRUE);
	}
	
	return CATALOG_DEBUG_RETURN(stat);
}
/*===========================================================================*/
PRVFUNC XSTATUS UpdateCollapseByProps(_in_ XCATALOG_PROP collapse_prop_num,
											  _in_ XCATALOG_PROP is_member_recording_prop_num)
/*!<
  \Description  Algorithm which updates the ‘Collapse property’ for all of the events in the view.
				The ‘Collapse property’ of an event can be Single (S), Collapse header (H) or Collapse member (M).
				See the E_COLLAPSE_EVENT_STATUS values. 
				"is_member_recording" will be set to TRUE on the (H) event if one of the members are RECORDING.
				Orchid 1.55: remove future events from collapse, therefore future events will be Standalone
  \Parameters
      \in collapse_prop_num				Collapse property to update
	  \in is_member_recording_prop_num  Whether header has a member which is RECORDING
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================*/
{
	XDEBUG_DEFINE_FUNC(UpdateCollapseByProps)

    XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XPROGHANDLE current_prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGHANDLE next_prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGHANDLE header_prog_handle = XPROGHANDLE_ILLEGAL; /* header prog for setting is_member_recording */
	XUCHAR previous_category = E_COLLAPSE_CATEGORY_NONE;
	XUCHAR current_category = E_COLLAPSE_CATEGORY_NONE;
	XBOOL end_of_group = XTRUE;  /* indicates that a group of the same category has been sealed */
	XULONG numItems = 0;		 /* number of items in view */
	XBOOL current_prog_is_future_event = XFALSE; /* indicates whether an event is future */
	XBOOL is_member_recording = XFALSE; /* will be set to TRUE if one of the members is in RECORDING state */
	int index = 0;

    /*lock catalog*/
    if (stat == X_OK) 
	{
        cat_lock_stat = XCATALOG_Lock (Collapse_handle);
        stat = cat_lock_stat;
    }

	/** The algorthim which calculates whether an event is single, header or a member **/
	
	/* Get number of items in Catalog view */
	if (stat == X_OK)
	{
		stat = XCATALOG_GetNumItems(Collapse_handle, &numItems);
	}

	if (numItems > 0)
		{
		/* get first item in Catalog view */
		if (stat == X_OK) 
		{
			stat = XCATALOG_GetItem(Collapse_handle,&current_prog_handle,0);
		}
		
		while((index < numItems-1) && (stat == X_OK))
		{
			if (stat == X_OK) 
			{
				stat = XCATALOG_GetItem(Collapse_handle,&next_prog_handle,index+1);
			}
			
			/* Reset is_member_recording to FALSE */
			if ((stat == X_OK) && (is_member_recording_prop_num != XCATALOG_PROP_ILLEGAL))
			{
				stat = CATALOG_SetPropBooleanInternal(Collapse_handle, current_prog_handle, is_member_recording_prop_num, XFALSE, XTRUE);
			}

			/* Future events are marked as S, and we do not need to compare with next event */
			if (CTLG_PLUGIN_CLPS_IsFutureByStatus(Collapse_handle, current_prog_handle) == XTRUE)
			{
				current_category = E_COLLAPSE_CATEGORY_STANDALONE;
				current_prog_is_future_event = XTRUE;
			}

			if (current_prog_is_future_event == XFALSE)
			{
				/* Compare two consecutive events*/
				if (APPFUNC_sortCollapseRule(Collapse_handle,current_prog_handle,next_prog_handle) == 0)
				{
					/* If previous is standalone or none(for first event in view) or member & end-of-group -> header */
					if ((previous_category == E_COLLAPSE_CATEGORY_STANDALONE) || 
						(previous_category == E_COLLAPSE_CATEGORY_NONE) ||
						((previous_category == E_COLLAPSE_CATEGORY_MEMBER) && (end_of_group == XTRUE)))
					{
						current_category = E_COLLAPSE_CATEGORY_HEADER;
						header_prog_handle = current_prog_handle;
						end_of_group = XFALSE;
							
						/* check if the header is RECORDING */
						if (is_member_recording == XFALSE)
						{
							is_member_recording = IsEventRecording(Collapse_handle,current_prog_handle);
						}
					} 
					else /* If previous is member but not end-of-group or header -> member. */
					{ 
						current_category = E_COLLAPSE_CATEGORY_MEMBER;
						
						/* check if the one of the members are RECORDING */
						if (is_member_recording == XFALSE)
						{
							is_member_recording = IsEventRecording(Collapse_handle,current_prog_handle);
						}
					}
				}
				else /*If the two events are not equal */
				{ 
					/* If previous is standalone or none(for first event in view) or member & end-of-group -> standalone */
					if ((previous_category == E_COLLAPSE_CATEGORY_STANDALONE) || 
						(previous_category == E_COLLAPSE_CATEGORY_NONE) ||
						((previous_category == E_COLLAPSE_CATEGORY_MEMBER) && (end_of_group == XTRUE)))
					{
						current_category = E_COLLAPSE_CATEGORY_STANDALONE;
					}
					else /* if previous event is either header / member but not end-of-group -> member and seal off the group */
					{
						current_category = E_COLLAPSE_CATEGORY_MEMBER;
						end_of_group = XTRUE;

						/* check if the one of the members are RECORDING */
						if (is_member_recording == XFALSE)
						{
							is_member_recording = IsEventRecording(Collapse_handle,current_prog_handle);
						}
						
						/* At end-of-group, set is_member_recording of header, only if not illegal (will be illegal if not relevant for this filter) */
						if ((is_member_recording_prop_num != XCATALOG_PROP_ILLEGAL) && (is_member_recording == XTRUE))
						{
							stat = CATALOG_SetPropBooleanInternal(Collapse_handle, header_prog_handle, is_member_recording_prop_num, XTRUE, XTRUE);
						}
						
						/* reset variables */
						header_prog_handle = XPROGHANDLE_ILLEGAL;
						is_member_recording = XFALSE;
					}
				} /* end else = if 2 events are not equal */
			} /* end current_prog_is_future_event == XFALSE */
			

			/* Set property */
			if (stat == X_OK) 
			{
				stat = CATALOG_SetPropNumberInternal(Collapse_handle, current_prog_handle, collapse_prop_num, (XULONG)current_category, XTRUE);
			}
			
			/* Current handle gets next prog handle for comparing next two events  */
			current_prog_handle = next_prog_handle;
			previous_category = current_category;
			current_prog_is_future_event = XFALSE;
			index++;
		}/* end while loop */

		/* handle last item 
		Last item can either be member or standlone but not header. 
		Will be standalone if we reached end-of-group or previous was standalone, otherwise, will be member */
		if ((previous_category == E_COLLAPSE_CATEGORY_STANDALONE) || (end_of_group == XTRUE))
		{
			current_category = E_COLLAPSE_CATEGORY_STANDALONE;
		}
		else
		{
			current_category = E_COLLAPSE_CATEGORY_MEMBER;

			/* check if the one of the members are RECORDING */
			if (is_member_recording == XFALSE)
			{
				is_member_recording = IsEventRecording(Collapse_handle,current_prog_handle);
			}
			
			/* At end-of-group, set is_member_recording of header, only if not illegal */
			if ((is_member_recording_prop_num != XCATALOG_PROP_ILLEGAL) && (is_member_recording == XTRUE))
			{
				stat = CATALOG_SetPropBooleanInternal(Collapse_handle, header_prog_handle, is_member_recording_prop_num, XTRUE, XTRUE);
			}						
		}

		/* Set property for last item */
		if (stat == X_OK)
		{
			stat = CATALOG_SetPropNumberInternal(Collapse_handle,current_prog_handle, collapse_prop_num, (XULONG)current_category, XTRUE);
		}
	} /* if (numItems > 0) */
	
	/*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (Collapse_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN(stat);
}

/*===========================================================================*/
PRVFUNC XSTATUS CalcCollapseCategory(_in_ XCATHANDLE cat_handle,	
									 _in_ XPROGHANDLE prog_handle,
									 _out_ XUCHAR *val)
{
    XDEBUG_DEFINE_FUNC(CalcCollapseCategory)

	XSTATUS stat = X_OK;
	XCATALOG_PROP collapse_prop_num = XCATALOG_PROP_ILLEGAL;
	
	if(stat == X_OK){
		stat = GetCollapsePropByView(cat_handle, E_XCATALOG_PROP_COLLAPSE_CATEGORY, &collapse_prop_num);
	}
	
	/* when requesting collapse value of an event which is on a filter that does not support collapse - return E_COLLAPSE_CATEGORY_NONE */
	if(stat == XCATALOG_ERR_INVALID_PARAMS){
		*val = E_COLLAPSE_CATEGORY_NONE;
		stat = X_OK;
	}

	/* else - retrieve the value from the DB */
	else if(stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, collapse_prop_num, (XULONG*) val);
	}
	
	return CATALOG_DEBUG_RETURN(stat);
}
/*===========================================================================*/
PRVFUNC XSTATUS CalcIsMemberRecording(_in_ XCATHANDLE cat_handle,	
									  _in_ XPROGHANDLE prog_handle,
									  _out_ XBOOL *val)
{
    XDEBUG_DEFINE_FUNC(CalcIsMemberRecording)

	XSTATUS stat = X_OK;
	XCATALOG_PROP is_member_recording_prop_num = XCATALOG_PROP_ILLEGAL;
	
	if(stat == X_OK){
		stat = GetCollapsePropByView(cat_handle, E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER, &is_member_recording_prop_num);
	}
	
	/* when requesting is_member_RECORDING value of an event which is on a filter that does not support collapse - return XFALSE */
	if(stat == XCATALOG_ERR_INVALID_PARAMS){
		*val = XFALSE;
		stat = X_OK;
	}
	
	/* else - retrieve the value from the DB */
	else if(stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, is_member_recording_prop_num, val);
	}

	return CATALOG_DEBUG_RETURN(stat);
}

/*===========================================================================*/
PRVFUNC XBOOL IsEventRecording(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description  Whether an event is recording (as the EPG defines a RECORDING event, i.e. if it is an RB event, but
  not booked by the user - it will not be RECORDING)
  \Parameters
      \in cat_handle				catalog handle
	  \in prog_handle               program handle  
  \Returns
      - #XTRUE             If event is RECORDING
      - #XFALSE            If event is not RECORDING
*//*=========================================================================*/
{
    XSTATUS stat = X_OK;
    XRECORD_BOOKING_STATUS recordBookingStatus = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    XCONTENT_STATUS contentPartialStatus = E_XCONTENT_STATUS_ILLEGAL;
    XBOOL isRecording = XFALSE;

    /*content status*/
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, (XULONG *)&contentPartialStatus);
 

    /*record status*/
    if (stat == X_OK)
    {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, (XULONG *)&recordBookingStatus);
    }
 
    if ((stat == X_OK) && 
        (((recordBookingStatus == E_XRECORD_BOOKING_STATUS_ENDING_RECORD) || (recordBookingStatus == E_XRECORD_BOOKING_STATUS_RECORDING))) &&
        ((contentPartialStatus == E_XCONTENT_STATUS_ALL) || (contentPartialStatus == E_XCONTENT_STATUS_PARTIAL)))
    {
        isRecording = XTRUE;
    }
    return isRecording;
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*=========================================================================*/
PRVFUNC XSTATUS DisplayCollapse(_in_ XCATALOG_PROP collapse_prop_num,
										 _in_ XCATALOG_PROP is_member_recording_prop_num)
{
	XDEBUG_DEFINE_FUNC(DisplayCollapse)

	XSTATUS stat = X_OK;
	XULONG numItems = 0;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	int i = 0;
	XBOOL is_init = XFALSE;
	XBOOL is_manual_rec = XFALSE;
	XUCHAR channel_name [MW_MAX_EVENT_NAME];
	XUCHAR event_name [MW_MAX_EVENT_NAME];	
	XTIME start_time = XTIME_NULL;							/* start time for man-recs name */
	XUCHAR collapse_category = E_COLLAPSE_CATEGORY_NONE;
	XBOOL is_member_recording = XFALSE;
	XBOOL is_future_event = XFALSE;
	XBOOL is_event_recording = XFALSE;
	XUCHAR collapse_props[5];
	
	
	XDEBUG_HIGH_REPORT_0(0u, "------------ Collapse Display : Begin -----------------");
	
	stat = XCATALOG_GetNumItems(Collapse_handle, &numItems);
	
	XDEBUG_HIGH_REPORT_0(0u, "Prog Event\tChannel\t[CFRM]");
	XDEBUG_HIGH_REPORT_0(0u, "[C=collapse,F=future,R=recording,M=isMemRec]");

	for (i=0; (i<numItems) && (stat == X_OK); i++)
	{
		/* prog handle */
		stat = XCATALOG_GetItem(Collapse_handle, &prog_handle, i);
	

		/* event name */
		if (stat == X_OK) 
		{
			stat = XCATALOG_IsPropInitialized (Collapse_handle,prog_handle,E_XCATALOG_PROP_EVENT_NAME, &is_init);
		}

		
		if (stat == X_OK)
		{
			if (is_init == XTRUE)
			{
				stat = XCATALOG_GetPropString (Collapse_handle,prog_handle, E_XCATALOG_PROP_EVENT_NAME, event_name);
			}
			else
			{
				strcpy ((char*)event_name, "no name");
			}
		}

		/* manual-recordings: event name = start time */
		if (stat == X_OK) 
		{
			stat = CATALOG_IsManualRecordingItem (Collapse_handle, prog_handle, &is_manual_rec);
		}

        if ((stat == X_OK) && (is_manual_rec == XTRUE)) 
		{
			start_time.milli = 0;
			
			stat = XCATALOG_GetPropNumber (Collapse_handle, prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG *) & (start_time.time));

			if (stat == X_OK)
				stat = TYPE2STR_Xtime (start_time, event_name);
		} 
      

		/* channel name */
		if (stat == X_OK) 
		{
			stat = XCATALOG_IsPropInitialized (Collapse_handle,
			prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, &is_init);
		}

        if (stat == X_OK) 
		{
			if (is_init == XTRUE)
			{
				stat = XCATALOG_GetPropString (Collapse_handle,
					prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, channel_name);
			}
			else
			{
				strcpy ((char*)channel_name, "no name");
			}
		}

		/* collapse */
		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber(Collapse_handle, prog_handle, collapse_prop_num, (XULONG*) &collapse_category);
		}
		
		collapse_props[0] = CollapseToChar(collapse_category);

		/* is_future */
		if (stat == X_OK)
		{
			is_future_event = CTLG_PLUGIN_CLPS_IsFutureByStatus(Collapse_handle, prog_handle);
		}
		if (is_future_event == XTRUE)
			collapse_props[1] = 'F';
		else
			collapse_props[1] = 'x';


		/* is RECORDING */
		if (stat == X_OK)
		{
			is_event_recording = IsEventRecording(Collapse_handle, prog_handle);
		}
		if (is_event_recording == XTRUE)
			collapse_props[2] = 'R';
		else 
			collapse_props[2] = 'x';
			
		/* is_member_recording */
		if ((stat == X_OK) && (is_member_recording_prop_num != XCATALOG_PROP_ILLEGAL))
		{
			stat = XCATALOG_GetPropBool(Collapse_handle, prog_handle, is_member_recording_prop_num, &is_member_recording);
		}
		if (is_member_recording == XTRUE)
			collapse_props[3] = 'Y';
		else
			collapse_props[3] = 'x';

		/* last place */
		collapse_props[4] = '\0';

		XDEBUG_HIGH_REPORT_4(0u, "%d\t%s\t%s[%s]",
			prog_handle, event_name, channel_name, collapse_props);
	}

	XDEBUG_HIGH_REPORT_0(0u, "------------ Collapse Display : End -----------------");
	
	return stat;
}
/*=========================================================================*/
PRVFUNC XUCHAR CollapseToChar(_in_ XUCHAR collapse_category)
{
	XUCHAR c_collapse_category;
	switch(collapse_category)
	{
		case E_COLLAPSE_CATEGORY_NONE:
			c_collapse_category = '0';
			break;
		case E_COLLAPSE_CATEGORY_STANDALONE:
			c_collapse_category = 'S';
			break;
		case E_COLLAPSE_CATEGORY_HEADER:  
			c_collapse_category = 'H';
			break;
		case E_COLLAPSE_CATEGORY_MEMBER:
			c_collapse_category = 'M';
			break;
		default:
			c_collapse_category = '0';
	}
	return c_collapse_category;
}
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > 0) */
