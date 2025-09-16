/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: The file contains common XDEBUG definitions that are required by 
  CTM_FT modules for using XDEBUG. 

  Each file in the CTM_FT component (which includes the CTM, FT, FLM, FTF sub-
  modules) should include this file in order to use XDEBUG. In addition each 
  file needs to add a _FILE_NAME_ define with a descriptive name for the file.

  The definition _FILE_NAME_ which is used by XDEBUG might already be defined 
  in an included header file, with that header file's name (XDEBUG appears also 
  in .hpp header files because they define templates, and templates require 
  declaration and implementation to be in the same file). 
  
  Following is the convention for defining _FILE_NAME_:

	<Beginning of file, include statments>
	#include "ctm_ft_xdebug.h"

	#ifdef _FILE_NAME_
	#undef _FILE_NAME_
	#endif 
	#define _FILE_NAME_ "<file name>"

	<Source code>

*/


#ifndef _CTM_FT_XDEBUG_H_
#define _CTM_FT_XDEBUG_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

#ifdef __cplusplus
extern "C" { 
#endif 
#include "xdebug_ng.h"
#include "xdebug_api.h" /* XDEBUG definitions */
#ifdef __cplusplus
}
#endif 


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*
#ifdef XDEBUG_G_CTM_FT
#define	_GROUP_ID_      XDEBUG_G_CTM_FT 
#else
#define	_GROUP_ID_      XDEBUG_G_RCM // TBD: temp for old XDEBUG versions that don't have the CTM-FT group defined
#endif */ /* XDEBUG_G_CTM_FT */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif /* _CTM_FT_XDEBUG_H_ */

