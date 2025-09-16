/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose:
  ===========================================================================
  To allow using the functions defined here for Root dir backup mechanism's tests.

  *** Important ***
  This H file must be included in C file after the macro STATIC is defined 
  inside the C file. It can be defined static, extern or blank.

\*****************************************************************************/
#ifndef _ROOT_DIR_CPY_INIT_PRIVATE_H
#define _ROOT_DIR_CPY_INIT_PRIVATE_H

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

XSTATUS root_dir_devio_lock_write(int diskno, XSECTOR blockno, byte *buf, word n_to_write);
XSTATUS root_dir_devio_lock_read(int diskno, XSECTOR blockno, byte *buf, word n_to_read);

#endif /* _ROOT_DIR_CPY_INIT_PRIVATE_H */
