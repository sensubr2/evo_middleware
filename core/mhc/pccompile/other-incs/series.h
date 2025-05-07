/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: define the series API

  ===========================================================================
  VSS file:    $Workfile: SERIES.h $    $Revision: 1 $
  VSS last change:    $Author: Mfriedma $    $Date: 27/16/07 4:08p $    $Modtime: 27/16/07 4:08p $

\*****************************************************************************/


#include "xvod.h"

/*was pers*/

#ifndef SERIES_H
#define SERIES_H
/*series debug module number*/
#define _XSERIES_MODULE		51


typedef XULONG	 XSERIES_NUM;

/*defualt series*/
#define SER_DEF_ID CRID_DEF_ID
/*defult illegal seires id*/
#define SER_DEF_ID_NUMBER 0


#define MAX_PAST_DURATION_RANGE (MILI_PER_DAY*7*(-1))
#define MAX_PAST_DURATION_MULTIPLY 4



#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
#define SERIES_CONFIG_BOOK_FROM_PAST_EVENT
#endif /*XTVSER_CONFIG_PROJECT_SKY_PLUS*/

#ifdef XTVSER_CONFIG_PROJECT_SKY_NZ
#define SERIES_CONFIG_CHECK_IF_BOOKABLE
#endif /*XTVSER_CONFIG_PROJECT_SKY_NZ*/

#ifdef XTVSER_CONFIG_PROJECT_HOT
#define SERIES_CONFIG_CHECK_NEXT_EVENT
#endif /*XTVSER_CONFIG_PROJECT_HOT*/

/*===========================================================================*/
XSTATUS SERIES_Add (
					_in_ XSERIES_NUM ser_id ,/*series id */
					_in_ XPROGRAM_ID prog_id /*program id*/
					);
/*!<
  \Description: Adds a regular series to series DB to be reolved later. client:EPG
  \Parameters: 
      \- ser_id : series identifier
      \- prog_id : program identifeir in psc of program with which series is added
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS TRACK_Add (
					_in_ XULONG ser_id ,/*track id */
					_in_ XPROGRAM_ID prog_id /*program id*/
					);
/*!<
  \Description: Adds a tracking seriesto series DB to be reolved later. client:EPG
  \Parameters: 
      \- ser_id : series identifier
      \- prog_id : program identifeir in psc of program with which series is added
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SERIES_Delete (
					_in_ XSERIES_NUM ser_id ,/*series id */
					_in_ XPROGRAM_ID prog_id /*program id*/
					   );
/*!<
  \Description: Deletes a regular series from series DB so it won't be reolved later.Client:EPG
  \Parameters: 
      \- ser_id : series identifier
      \- prog_id : program identifeir in psc of program with which series is added
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
XSTATUS TRACK_Delete (
					_in_ XULONG ser_id ,/*track id */
					_in_ XPROGRAM_ID prog_id /*program id*/
					);
/*!<
  \Description: Deletes a tracking series from series DB so it won't be reolved later.Client:EPG
  \Parameters: 
      \- ser_id : series identifier
      \- prog_id : program identifeir in psc of program with which series is added
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SERIES_Change (
					_in_ XSERIES_NUM ser_id ,/*series id */
					_in_ XPROGRAM_ID prog_id /*program id*/
					   );
/*!<
  \Description: Changes a regular series properties.Client:EPG
  \Parameters: 
      \- ser_id : series identifier
      \- prog_id : program identifeir in psc of program with which series is added
  \Returns: 
\*===========================================================================*/



/*===========================================================================*/
XSTATUS TRACK_Change (
					_in_ XULONG ser_id ,/*track id */
					_in_ XPROGRAM_ID prog_id /*program id*/
					);
/*!<
  \Description: Changes a tracking series properties.Client:EPG
  \Parameters: 
      \- ser_id : series identifier
      \- prog_id : program identifeir in psc of program with which series is added
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SERIES_Display (void);
/*!<
  \Description: For Debug: display series properties
  \Returns: 
\*===========================================================================*/

#ifdef SERIES_CONFIG_CHECK_NEXT_EVENT
/*===========================================================================*/
XSTATUS SERIES_IsThisNextEvent (XSERIES_NUM ser_id,/*series id of program*/
				XPROGRAM_ID prog_id,/*program id of the program we check*/
				XBOOL *pIs_next);
/*!<
  \Description: 
  \Parameters: 
      \- ser_id : series identifier
      \- prog_id : program identifeir in psc of program with which series is added
      \- pIs_next : is this event , is the series activation event
  \Returns: 
\*===========================================================================*/
#endif /*SERIES_CONFIG_CHECK_NEXT_EVENT*/

#endif

