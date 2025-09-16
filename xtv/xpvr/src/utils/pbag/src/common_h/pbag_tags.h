/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Parameter Bag Tags/Handle include file
			Used by the Pbag Library and Pbag Library Extensions modules (see, for
			example, play_pbag.c.) It is also used internally in the Pbag
			Library.

  ===========================================================================
  \File       : pbag_tags.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _PBAG_TAGS_H_
#define _PBAG_TAGS_H_

/*****************************************************************************\
  Definitions
\*****************************************************************************/
#undef PBAG_REGISTY_NEED_INCLUDES
#define PBAG_REGISTRY_HEADER \
	typedef enum PBAG_TAG_ { \
		PBAG_TAG_UNDEF = 0, \
		PBAG_TAG_FIRST,

#define PBAG_REGISTRY_ITEM(tag,data,size,count,constructor,copyconstructor,destructor) \
		tag,

#define PBAG_REGISTRY_FOOTER \
		PBAG_TAG_LAST, \
		PBAG_TAG_ALL \
	} PBAG_TAG;

#include "pbag_registry.h"

#undef PBAG_REGISTRY_NEED_INCLUDES
#undef PBAG_REGISTRY_HEADER
#undef PBAG_REGISTRY_ITEM
#undef PBAG_REGISTRY_FOOTER
#endif
