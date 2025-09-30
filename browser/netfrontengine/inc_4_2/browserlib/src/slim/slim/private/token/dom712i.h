/*
	dom712i.h
	Copyright(c) 2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#ifndef SLIM_TOKEN_DOM712I_H
#define SLIM_TOKEN_DOM712I_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_DOM

#ifdef SLIM_CONFIG_LOOM
#include <slim/www/loom_dom.h>
#else /* start !SLIM_CONFIG_LOOM */
#include <slim/www/dom.h>
#endif /* end !SLIM_CONFIG_LOOM */

slim_bool TDOMModuleEntry_HasDOM712InterfaceObject(slim_int in_iftype);

#endif /* SLIM_CONFIG_DOM */
SLIM_END_C_LINKAGE
#endif
