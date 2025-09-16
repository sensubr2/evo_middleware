/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Supply data for creating specific views over RCM jobs.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

#ifndef _OBC_VIEWS_H_
#define _OBC_VIEWS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "rcm_common.h"
#include "observed_container.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

typedef struct _OBC_DESCRIPTION {

	int		max_items;
	XBOOL	is_default;
}OBC_DESCRIPTION;


typedef struct _VIEW_DESCRIPTION {

	/* id of the view */
	RCM_VIEW_ID			id;
	/********************/
	/* OBC view details */
	/********************/
	/* Maximum number of iterators that can be opened concurrently over view */
	int                 max_items;
	/* The number of iterators needed over this view */
	int                 max_iterators;      
	/* Views' filter function (optional) */
	OBC_FILTER			filter_func;		
	/* View's comparator (optional) */
	OBC_COMPARE			compare_func;
	/* View type (snapshot / dynamic) */
	OBC_VIEW_TYPE		obc_view_type;
	/* View profile (standard / top N / single item) */
	OBC_VIEW_PROFILE	obc_view_profile;
	/* Size of data used by view's functions */
	int					data_size;
	/******************************/
	/* Metadata for views manager */
	/******************************/
	/* how many instances of this view should be created */
	int                 view_instances_num;
	/* whether this is a shared view */
	XBOOL				is_shared;
	/* Default data supplied to the view (Mandatory if view is shared, 
	meaningless otherwise) */
	void*				default_data;
	/* parent id for shared views */
	RCM_VIEW_ID			parent_id;
}VIEW_DESCRIPTION;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_Init(void);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_SetSpecificOBCs(_in_ OBC_DESCRIPTION *p_obcsDesc,
										  _in_ int				proj_obcs_size);
/*!<
	\Description: Set project specific OBCs after BOOT.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_SetSpecificViews(_in_ VIEW_DESCRIPTION *p_viewsDesc,
										   _in_ int				proj_views_size);
/*!<
	\Description: Set project specific views after BOOT.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_GetNumberOfOBCs(_out_	int	*p_obcNumber);
/*!<
	\Description: Returns the number of OBCs in the system.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_GetOBCDescription(
	_in_	int					obcIndex,
	_out_	OBC_DESCRIPTION		**p_obc_description);
/*!<
  \Description: returns pointer to an OBC description refering to the given
				obcs index.
  \Parameters: 
      \- view_id
	  \- p_obc_description : pointer to the description or XNULL on error.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_GetViewDescription(
	_in_	RCM_VIEW_ID			view_id,
	_out_	VIEW_DESCRIPTION	**p_view_description_addr);
/*!<
  \Description: returns pointer to a view's description refering to the given
  view id.
  \Parameters: 
      \- view_id
	  \- p_view_description_addr : XNULL on error.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

#endif /* _OBC_VIEWS_H_ */

