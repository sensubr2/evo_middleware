/*****************************************************************************\
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Purpose: Serial print header file
  \*****************************************************************************/

#ifndef _SERIALPRINT_H_
#define _SERIALPRINT_H_

/*****************************************************************************\
  \Include files
  \*****************************************************************************/

/*****************************************************************************\
  \Definitions
  \*****************************************************************************/

/* Serial buffers don't have double buffering; located at XDEBUG_BUFFER_0_ADDR */
#define XDEBUG_SERIAL_BUFFER_SIZE	(XDEBUG_BUFFER_SIZE * 2u)

/*****************************************************************************\
  \Globals
  \*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
  \*****************************************************************************/

/*===========================================================================*/
/** @brief Initialize the module.
  @return void
  */
PUBFUNC void    SERIALPRINT_Local_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Main thread
  @return void [never returns]
  */
PUBFUNC void    SERIALPRINT_FlushMemMain(void *v);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Dump the post mortem buffer
  @return void
  */
PUBFUNC void    SERIALPRINT_Abnormal_Dump(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks that the data stored in the PM area is consistant
  @return void
  */
PUBFUNC void    SERIALPRINT_check_sanity(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Write the current buffer
  @return void
  */
PUBFUNC void    SERIALPRINT_Write_Current_Buffer(XBOOL minimal, XULONG overlap);
/*===========================================================================*/

#endif											 /* _SERIALPRINT_H_ */
