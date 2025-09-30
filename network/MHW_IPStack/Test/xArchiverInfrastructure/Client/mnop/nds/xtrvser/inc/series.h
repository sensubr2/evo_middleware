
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


#endif

