/*
	loom_dom712_constructor_resolve.c
	Copyright(c) 2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom712bind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_DOM712InterfaceObject_Bitmap[24] =
{
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1
};

slim_bool
TDOMModuleEntry_HasDOM712InterfaceObject(slim_int in_iftype)
{
	slim_int id;

	id = in_iftype & 0xFF;
	SLIM_ASSERT(id < 24);
	return (slim_bool)cSlim_DOM712InterfaceObject_Bitmap[id];
}

#endif
#endif
