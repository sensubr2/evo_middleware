/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/************************************************************************/
/* File Name: scripts_pdb.h                                           */
/*                                                                      */
/* Description: Scripts for testing the PDB component													*/
/*                                                                      */
/* Author: Rachel Ktorza                                             */
/*                                                                      */
/* Date: 27/Februar/2007                                                  */
/*                                                                      */
/************************************************************************/
#ifndef H_SCRIPTS_PDB_H
#define H_SCRIPTS_PDB_H

/**
 *
 * PDB_test Functions
 *
 *
 * @author Rachel Ktorza    
 * @version 0.0.1 Draft A
 * @date 27/02/2007   
 *
 * This file defines the functions which represent the tests for the PDB component in Orchid
 *
 */

/** @addtogroup TESTS 
  * 
  *  @{
  */


/*****************************************************************************\
  Include files
\*****************************************************************************/

#include "xapp_pdb.h"

#define MAX_TESTS 90

/*****************************************************************************\
  Definitions
\*****************************************************************************/


typedef struct _PDB_SCRIPTS_RESULT 
{
	XSTATUS		status_pdb;		
	int			reason_pdb;
	int			performance_res;				
	char		error_mess[100]; 
	XSTATUS		script_status;	
} PDB_SCRIPTS_RESULT;





/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/


/*===========================================================================
	DESCRIPTION:																 
	This function perform a search without any filter, according to the	 
	prefix and the page size get										
===========================================================================*/
/*XSTATUS PdbTest_SearchByRandPrefix_WoFilter(struct_param3 * params,
										_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/


XSTATUS Do_PDB_Script(_in_ int script_number, 
					  _out_ PDB_SCRIPTS_RESULT *results		/* \XRPC OUT */);
/*===========================================================================
	DESCRIPTION:															
	This function go through all the pages and expand all the collapsed events.				

===========================================================================*/
//XSTATUS SCRIPT_PDB_SrchByPrefix_Sanity();
/*===========================================================================*/
 

/*===========================================================================
	DESCRIPTION:															
	This function go through all the pages and expand all the collapsed events.				

===========================================================================*/
/*XSTATUS PdbTest_All_Charact_Searches(	_in_ struct_param5 * pass_over,
											_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================
	DESCRIPTION:															
	This function go through all the pages and expand all the collapsed events.				

===========================================================================*/
/*XSTATUS PdbTest_Special_Searches(	struct_param5 * pass_over,
										_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================
	DESCRIPTION:															
	This function go through all the pages and expand all the collapsed events.				

===========================================================================*/
/*XSTATUS PrintMemoryDetails(		struct_param5 * pass_over,
								_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================
	DESCRIPTION:																 
	This function perform a search with all the different filters.							 
/*===========================================================================*/
/*XSTATUS PdbTest_Search_WithAllFilter(struct_param1 * param,
										_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/


/*===========================================================================
	DESCRIPTION:																 
	This function perform a jump to letter without any filters.							 
/*===========================================================================*/
/*XSTATUS PdbTest_Jump_To_Each_Charactere(	struct_param5 * pass_over,
										_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/


/*===========================================================================
	DESCRIPTION:																 
	This function perform a jump to letter without any filters.							 
/*===========================================================================*/
/*XSTATUS PdbTest_Check_Paralel_MEI_AEI_Line(struct_param5 * pass_over,
								_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================
	DESCRIPTION:																 
	This function go through all the pages.									
===========================================================================*/

/*===========================================================================*/


/*===========================================================================
	DESCRIPTION:															
	This function go through all the pages and expand all the collapsed events.				

===========================================================================*/
/*XSTATUS PdbTest_ExpandAllPages(	struct_param2 * params,
										_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================
	DESCRIPTION:															
	This function go through all the pages and expand all the collapsed events.				

===========================================================================*/
/*XSTATUS PdbTest_SearchByPrefix_WithAllGenres(	struct_param1 * param,
												_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/


/*===========================================================================
	DESCRIPTION:															
	This function go through all the pages from the Last page to the First page.
	===========================================================================*/
/*XSTATUS PdbTest_FromLastToFirst(	struct_param4 *params,
									_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/


/*===========================================================================
	DESCRIPTION:																 
	This function goes to the first page and tries to request the previous page
===========================================================================*/
/*XSTATUS PdbTest_FromFirstToPrevious(	struct_param1 *params,
											_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/


/*===========================================================================
	DESCRIPTION:																 
	This function goes to the first page and tries to request the previous page
===========================================================================*/
/*XSTATUS PdbTest_FromLastToNext(struct_param1 *params,
									_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/


/*===========================================================================
	DESCRIPTION:																 
	This function request control\no control on the disk 
===========================================================================*/
/*XSTATUS DiskRegister(	struct_param5				*params,
						_out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================
	DESCRIPTION:																 
	This function turns on\off the disk 
===========================================================================*/
/*XSTATUS IsPowerNeeded(	struct_param5			*params, 
					  _out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================
	DESCRIPTION:																 
	This function turns on\off the disk 
===========================================================================*/
/*XSTATUS PrintAuxilaryDataTemp(struct_param5			*params, 
					  _out_ STATUS_REASON_TYPE	*reason);

/*===========================================================================*/


#endif /*H_SCRIPTS_PDB_H*/


	
