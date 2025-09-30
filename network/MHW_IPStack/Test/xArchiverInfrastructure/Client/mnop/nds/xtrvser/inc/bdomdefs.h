/*	bdomdefs.h							*/
/*									*/
#ifndef BDOMDEFS_HEADER_INCLUDED
#define BDOMDEFS_HEADER_INCLUDED

#ifndef BDOM_SHARED_INCLUDED
typedef unsigned short bDOMid;
typedef unsigned short bDOMptr;
typedef unsigned long bDOMversion;
#define bDOMEVENT_SUBTREEMODIFIED 0
#define bDOMEVENT_NODEINSERTED 1
#define bDOMEVENT_NODEREMOVED 2
#define bDOMEVENT_ATTRMODIFIED 3
#define bDOMEVENT_CDATAMODIFIED 4
#define bDOMEVENT_SUBTREEINSERTED 5
#define bDOMEVENT_SUBTREEREMOVED 6
#endif

/*
#ifdef OPENTV
#include <opentv.h>
#endif
*/
#include "bdommwport.h"

#ifndef PDLCOMMON_INCLUDED
#ifndef PDL_TYPEDEFS
#define PDL_TYPEDEFS
typedef unsigned short USHORT;
typedef unsigned long ULONG;
typedef unsigned char UBYTE;
#endif
#endif

typedef struct bDOMref {
	bDOMid modid;
	bDOMptr ptr;
	UBYTE type;
	bDOMversion version;
} bDOMref;

typedef struct bDOMNodeList {
	bDOMid nodetype;
	bDOMid nodesize;
	struct bDOMref first;
	bDOMid len;
} bDOMNodeList;

#endif
