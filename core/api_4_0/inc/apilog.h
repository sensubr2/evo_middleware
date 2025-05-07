/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Logger support
*  File Name           :  apilog.h
*  Author              :  R Barnes
*  Originated          :  02/09/03
*
*  Description         :  File which defines logger API
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   BARNESR  $$Date:   Sep 04 2003 15:14:22  $
*
******************************************************************************/
#ifndef APILOG_INCLUDED
#define APILOG_INCLUDED

/*! \file apilog.h
 * 
 * \brief API for   File which defines logger API.
 */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup apilog_functions  
 * @{
 */

/****************************************************************************
 *
 *  Function Name : APILogInteractiveEvent
 *
 ******************************************************************************/
/*!
 *  \brief       	   This is called by the interactive components to log an interactive
*			   event.  This functionality is AMS_Phase 2.   
 *
 *  \param[in]      app_id		 	Interactive application ID. 2 byte hexadecimal value
 *  \param[in]      flags		 	Flags. Numeric value in the range 0 - 255 (1 byte hexadecimal value)
 *  \param[in]      *data		 	Data to log. Array of bytes (up to 8 bytes in length)
 *  \param[in]      data_length 	       Length of data to log
 *  \param[in]      extended_info     Extra information if req'd
 *
 *  \return         STATUS
 *			   OK 			 Operation OK
 *		          ERROR 	        Operation failed
 *    
 ******************************************************************************/
STATUS APILogInteractiveEvent(USHORT app_id, UBYTE flags, UBYTE *data, UBYTE data_length, TAG extended_info);
/*! @} */

/* Other log classes may be added later */

#endif /* APILOG_INCLUDED */

