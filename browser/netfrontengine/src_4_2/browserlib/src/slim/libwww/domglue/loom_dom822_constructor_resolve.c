/*
	loom_dom822_constructor_resolve.c
	Copyright(c) 2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom822bind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_DOM822InterfaceObject_Bitmap[29] =
{
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};

slim_bool
TDOMModuleEntry_HasDOM822InterfaceObject(slim_int in_iftype)
{
	slim_int id;

	id = in_iftype & 0xFF;
	SLIM_ASSERT(id < 29);
	return (slim_bool)cSlim_DOM822InterfaceObject_Bitmap[id];
}

#endif
#endif
