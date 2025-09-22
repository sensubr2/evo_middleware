#include "xtvtypes.h"

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief ALARM_Init_4_PDL.Init the alarm that the MS going to use for PDL

  @return
  MS_STATUS_OK 		-- The operation succeeded.
  MS_STATUS_ERROR 	-- A general error occurred.

  Temporal Properties: Synchronous, Long
*/
XSTATUS ALARM_Init_4_PDL();
void InitPdlParam(char *dirDestinationPath,
				  char *download_src_url,
				  char *dest_file,									 
				  char *data_file,
				  char *append_to_file,
				  long download_source_offset,
				  long download_source_length);
XSTATUS PDL_API_Start_Complete_DL();
XSTATUS HARM_TASK_Pdl_Test(unsigned long message);
void TEST_TASK();