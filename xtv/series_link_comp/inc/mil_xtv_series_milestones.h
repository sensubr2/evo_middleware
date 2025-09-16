/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: define the series milestones

  ===========================================================================
  VSS file:    $Workfile: SERIES_MS_.h $    $Revision: 1 $
  VSS last change:    $Author: Mfriedma $    $Date: 14/11/06 4:08p $    $Modtime: 14/11/06 4:08p $

\*****************************************************************************/


#ifndef _MIL_XTV_SERIES_MILESTONES_H_
#define _MIL_XTV_SERIES_MILESTONES_H_



/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "XTVSER_COMMON.h"
#include "xdebug_ng.h"

#include "mil_xtv_sub_components.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MS_COMPONENTS_ID	    MS_COMP_XTV  
#define MS_SUB_COMPONENTS_ID	_MIL_G_SERS

typedef enum
{/*add a series-the programs involved*/
 SERIES_ADD__SER_ID_d_TYPE_d_PROG_ID_d_ACT_PROG_ID_d = 1,
 /*add a series-properties*/
 SERIES_ADD_PROPS__SER_ID_d_IS_ACTIVE_d_IS_KEEP_d_IS_RECORD_d_IS_REMINDER_d_IS_PLOCK_d_IS_PARENT_d_PARENT_CH_KEY_d,
 /*delete a series */
 SERIES_DELETE__SER_ID_d_TYPE_d_PROG_ID_d_WAS_DELETED_d_IS_ACTIVE_d ,
/*change series -the programs involved*/
 SERIES_CHANGE__SER_ID_d_TYPE_d_PROG_ID_d_ACT_PROG_ID_d,
/*change series-properties*/
 SERIES_CHANGE_PROPS__SER_ID_d_IS_KEEP_d_IS_RECORD_d_IS_REMINDER_d_IS_PLOCK_d_IS_PARENT_d_PARENT_CH_KEY_d,
 /*new event arrives for resolution*/
 SERIES_RESOLVE_EVENT__SER_ID_d_TYPE_d_LOCATOR_s_TIME_d,
 /*new event belongs to an active series*/
 SERIES_RESOLVE_SERIES_IS_ACTIVE__SER_ID_d_TYPE_d ,
 /*new event belongs to a non active series*/
 SERIES_RESOLVE_SERIES_ISNT_ACTIVE__SER_ID_d_TYPE_d ,
 /*new event is booked*/
 SERIES_NEW_EVENT_BOOKED__SER_ID_d_TYPE_d_PROG_ID_d,
/*merge series event and series*/
 SERIES_MERGE_SERIES__SER_ID_d_PROG_ID_d_IS_KEEP_d_IS_RECORD_d_IS_REMINDER_d_IS_PLOCK_d,
 /*merge tracking event and tracking*/
 SERIES_MERGE_TRACK__SER_ID_d_PROG_ID_d_IS_KEEP_d_IS_RECORD_d_IS_REMINDER_d_IS_PLOCK_d_IS_PARENT_d_PARENT_CH_KEY_d,
 /*activate series by old event*/
 SERIES_ACTIVATE_BY_OLD_EVENT__SER_ID_d_PROG_ID_d,
 /*delete a failed event which doesn't have event information, i.e 'searching...' */
 SERIES_DELETE_FAILED_SEARCHING_EVENT__SER_ID_d_PROG_ID_d,
 /*delete a series which wasn't activated for a long time*/
 SERIES_DELETE_OLD_INACTIVE_SERIES__SER_ID_d_BOOKING_TIME_d_CURRENT_TIME_d,
 /*series has expired*/
 SERIES_HAS_EXPIRED__SER_ID_d_EXP_TIME_d_CURRENT_TIME_d,
 /*new doc arrives*/
 SERIES_TABLE_ARRIVED__CURRENT_TIME_d,
/*new module arrived*/
 SERIES_MODULE_ARRIVED__MODULE_d,
 /*doc parsing ended*/
 SERIES_TABLE_ENDED__,
/*module paring ended*/
 SERIES_MODULE_ENDED__MODULE_d
} XTV_SERIES_MILESTONES;

#ifdef MILESTONES_MORE_FEATURES

#define P_NAME_LEN        128
#define P_HELP_LEN        256
#define P_MATCH_STR_LEN   128


typedef struct Pair
{
   signed       MileStone_Start;
   signed       MileStone_End;
   char         Pair_Name          [P_NAME_LEN];
   char         Pair_Help          [P_HELP_LEN];
   char         Match_By_Params_Ids[P-MATCH_STR_LEN];
};

struct Pair PairList[] =
{
  {SERIES_TABLE_ARRIVED__CURRENT_TIME_d,
   SERIES_TABLE_ENDED__,
   "doc was parsed", "series doc was parsed", NULL},
 

  {SERIES_MODULE_ARRIVED__MODULE_d,
   SERIES_MODULE_ENDED__MODULE_d,
   "module was parsed","series module is parsed", "MODULE"},

};



//#define E-DESCRIPTION_LEN 256


typedef struct Milestones_Error
{
   signed        MileStone_Name;
   unsigned int  Error_Code;
   char          Error_Help[E-DESCRIPTION_LEN];
};




#define W_SERCRIDRES_BREAK_RECURSION		150		/*traverse action is stooped*/
#define W_SERCRIDRES_WAITING_FOR_MODULE	151		/*waiting for next module to arrive*/
#define W_SERCRIDRES_FINISHED_DOC			152		/*document parsing is finished , waiting for next doc to arrive*/
#define W_SERCRIDRES_FAILURE_MSG			153		/*dom document failure message arrived*/

#define W_SERCRIDRES_CRID_EXIST			155		/*crid already stored*/

struct Milestones_Error MS_Errors[] =
{
  {SERIES_MODULE_ENDED__MODULE_d, W_SERCRIDRES_BREAK_RECURSION, "parsing is stopped"},
  {SERIES_MODULE_ENDED__MODULE_d, W_SERCRIDRES_WAITING_FOR_MODULE, "wait for next module"},
  {TUNE_TO_EPG_TRANSPONDER_OPERATION, 2, "Tune to data service success"},
  {TUNE_TO_EPG_TRANSPONDER_OPERATION, 3, "Tuner conflice while tuning to data service"},
  {PVR_START_PLAY__STATE_s_PROG_ID_d_ORIGIN_d_POSITION_d_STATUS_d, 0, "PVR start play success"},
  {PVR_START_PLAY__STATE_s_PROG_ID_d_ORIGIN_d_POSITION_d_STATUS_d, 1, "PVR start play error"},
};

#endif /*MILESTONES_MORE_FEATURES*/

#endif  /* MIL_XTV_SERIES_MILESTONES_H_ */




