/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: EPG API for XDebug Milestones

  ===========================================================================

  Written by Mike Miller / Sergio Guetta

\*****************************************************************************/

#ifndef _MIL_EPG_API_
#define _MIL_EPG_API_

/*****************************************************************************\
  \ General definitions used also by the project dependant definitions
\*****************************************************************************/

#if !defined(XUCHAR) && !defined(_INC_XTVTYPES)
#define XUCHAR unsigned char
#endif
#if !defined(XSTATUS) && !defined(_INC_XTVTYPES)
#define XSTATUS unsigned short
#endif
#if !defined(XULONG) && !defined(_INC_XTVTYPES)
#define XULONG unsigned long
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/**
  @brief Sends a milestone message

  @param[in] sub_comp_id	Subcomponent sending the milestone (the component is known from the API)
  @param[in] mil_id		Unique ID for the milestone
	@param[in] mil_id_str The string equal to the milestone ID
  @param[in] task_id	Task Id of the milestone user
  @param[in] stat		Status (limited to 1 byte)
  @param[in] p1			Pointer to the 1st parameter (long or string). A NULL ptr
							indicates this parameter is not present (and there are no
							further parameters)
  @param[in] p2			Pointer to the 2nd parameter (long or string). A NULL ptr
							indicates this parameter is not present (and there are no
							further parameters)
  @param[in] p3			Pointer to the 3rd parameter (long or string). A NULL ptr
							indicates this parameter is not present (and there are no
							further parameters)
  @param[in] p4			Pointer to the 4th parameter (long or string). A NULL ptr
							indicates this parameter is not present (and there are no
							further parameters)
  @param[in] p5			Pointer to the 5th parameter (long or string). A NULL ptr
							indicates this parameter is not present (and there are no
							further parameters)
  @param[in] p6			Pointer to the 6th parameter (long or string). A NULL ptr
							indicates this parameter is not present (and there are no
							further parameters)
  @param[in] p7			Pointer to the 7th parameter (long or string). A NULL ptr
							indicates this parameter is not present (and there are no
							further parameters)
	@param[in] p8			Pointer to the 8th parameter (long or string). A NULL ptr
							indicates this parameter is not present (and there are no
							further parameters)

  @return
      - void			Always
*/

void MIL_epg_log(XUCHAR sub_comp_id, XUCHAR mil_id, XULONG task_id, XULONG stat, const void *p1, const void *p2,
                 const void *p3, const void *p4, const void *p5, const void *p6, const void *p7, const void *p8);


void MIL_epg_log2(XUCHAR sub_comp_id, XUCHAR mil_id, char * mil_id_str, XULONG task_id, XULONG stat, const void *p1, const void *p2,
                 const void *p3, const void *p4, const void *p5, const void *p6, const void *p7, const void *p8);


/*===========================================================================*/
XSTATUS MIL_Register (XULONG comp, unsigned long private_data) ;
/*!<
  \Description: register a "CRC" to be sent in the control message"
  \Parameters: comp - Component
	             private_data - the "CRC"
  \Returns: XSTATUS_OK
\*===========================================================================*/

#endif /* _MIL_EPG_API */
