
/*****************************************************************************
*  Copyright (c) 1997  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    DSMCC (NAB-98 Version) -R41 
*  Task/Module Name    :    
*  File Name           :    apidsmcc.h
*  Author              :    K.Cheung
*  Originated          :
*
*  Description         :	API function declarations
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   TAYLORST  $$Date:   May 19 2000 09:10:32  $
*
******************************************************************************/
#ifndef DSMCC_API_HEADER_INC
#define DSMCC_API_HEADER_INC

/*! \file apidsmcc.h
 *  
 *   \brief API for Dsmcc Carousel.
 */

/**************
 *  Defines   *
 **************/

/*! \ingroup apidsmcc_defines 
 * @{
 */

#define TRIGGER_NAVIGATE    3/*!< values passed in the PL_ORB_TRIGGER payload */
#define START_PAGE			4 /*!< Beggining page */

#define PID_DEFAULT 		0  /*!< Default index value of PID(Packet Identifier) */
#define PID_ALTERNATE		1  /*!< alternate index value of PID(Packet Identifier) */

#define EV_DSMCC_CAROUSEL_UPDATED          (0x000D0000UL)
							  /*!< temporary defined value for Dsmcc carousel */
/*! @} */

/**************
 *  Functions    *
 **************/

/*! \ingroup apidsmcc_functions 
 * @{
 */

/****************************************************************************
 *
 *  Function Name : APIDsmccSetEsPid
 *
 ******************************************************************************/
/*!
 *  \brief           This function is not yet implemented.
 *
 *  \param[in]      pid_index     The name of the object and it's path (URI)
 *  \return         STATUS          
 *  
 ******************************************************************************/
extern STATUS APIDsmccSetEsPid(UBYTE pid_index);

/****************************************************************************
 *
 *  Function Name : APIDsmccDiscardCarousel
 *
 ******************************************************************************/
/*!
 *  \brief            This function is not yet implemented.
 *
 *  \return         STATUS          
 *  
 ******************************************************************************/
 extern STATUS APIDsmccDiscardCarousel(void);

/* extern void APIInvokeStream(UBYTE *obj_name)	*/
/*! @} */

#endif /* DSMCC_API_HEADER_INC */

