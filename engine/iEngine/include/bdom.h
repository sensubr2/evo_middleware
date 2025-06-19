/* ***************************************************************************
*  Copyright (c) 2001-2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  BDOM Engine 
*  Task/Module Name    :  STB Implementation
*  File Name           :  bdom.h
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
*  Description         :  Internal data definitions etc for the BDOM iEngine
*					   :  extension.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   Couls  $$Date:   25 Mar 2002 15:43:28  $
*
**************************************************************************** */

#ifndef __BDOM_H__
#define __BDOM_H__

/* ************************************************************************ */

extern OS_EVENT *IENGINE_EV_QUEUE;

typedef USHORT		DOM_ID;

#define bDOMNULL	(0x0FFFF)

/* ************************************************************************ */

#define	SIZEOF_ELEMENT_TYPE_TABLE_ENTRY		( 3 * sizeof(USHORT) )
#define	SIZEOF_TYPE_INDEX_TABLE_ENTRY		( 2 * sizeof(USHORT) )
#define SIZEOF_MODULES_TREE_TABLE_ENTRY		( 5 * sizeof(USHORT) )
#define SIZEOF_ELEMENT_TABLE_ENTRY			( 5 * sizeof(USHORT) )
#define SIZEOF_ID_INDEX_TABLE_ENTRY			( 3 * sizeof(USHORT) )
#define SIZEOF_ATTRIBUTE_TYPE_TABLE_ENTRY	( 1 * sizeof(USHORT) )
#define SIZEOF_ATTRIBUTE_TABLE_ENTRY		( 2 * sizeof(USHORT) )
#define SIZEOF_BINARY_TABLE_ENTRY			( 2 * sizeof(USHORT) )

/* ************************************************************************ */

#define	CDATA_ELEMENT_TYPE		( 0x0FF00 )
#define	BOUNDARY_ELEMENT_TYPE	( 0x0FF01 )

/* ************************************************************************ */

typedef enum
{ 
	BDOM_SECTION_ID_ELEM_TYPES,
	BDOM_SECTION_ID_ELEM_ATTRIBUTES,
	BDOM_SECTION_ID_TYPE_INDEX,
	BDOM_SECTION_ID_ID_INDEX,
	BDOM_SECTION_ID_MODULES_TREE,
    BDOM_SECTION_IDREFS,
	BDOM_SECTION_ID_ELEMENT,
	BDOM_SECTION_ID_ATTRIBUTES,
	BDOM_SECTION_ID_STRINGS,
	BDOM_SECTION_ID_PROPERTY,
	BDOM_SECTION_ID_EVENTS,
	BDOM_SECTION_ID_TRANSACTIONS = 21,
	BDOM_SECTION_ID_ATTRIBUTES_EXTENDED = 0x080,
	BDOM_SECTION_ID_BINARY_DATA = 0x081,
	BDOM_SECTION_ID_BINARY_FRAGMENT = 0x082,
	BDOM_SECTION_ID_MODULE_UPDATES
} BDOM_SECTION_ID;

/* ************************************************************************ */

struct tagDOM_NAMEDNODEMAP
{
	ULONG						startmagicnodemaplist;/*Number to validate the structure pointers */
	struct tagDOM_NAMEDNODEMAP	*previous;			/* Previous named node map attached to the same context */
	struct tagDOM_NAMEDNODEMAP	*next;				/* Next named node map attached to the same context */
	USHORT						length;				/* Number of items in this list */
	DOM_ID						moduleId;			/* Id of module which owns this list */
	DOM_ID						elementId;			/* Id of element which owns this list */
	DOM_ID						attributesPtr;		/* Pointer to attribute table in owner module */
	ULONG						endmagicnodemaplist;/*Number to validate the structure pointers */
};

/* ************************************************************************ */

struct tagDOM_NODELIST
{
	ULONG						startmagicnodelist;/*Number to validate the structure pointers */
	struct tagDOM_NODELIST		*previous;			/* Previous nodelist attached to the same context */
	struct tagDOM_NODELIST		*next;				/* Next nodelist structure attached to the same context */
	ULONG						length;				/* Number of items in this nodelist */
	DOM_ID						*modules;			/* Array of modules ID's for each entry */
	DOM_ID						*elements;			/* Array of element ID's for each entry */
	ULONG						endmagicnodelist;   /*Number to validate the structure pointers */
};

/* ************************************************************************ */

struct tagDOM_NODE
{
	ULONG						startmagicnode;     /*Number to validate the structure pointers */
	struct tagDOM_NODE			*previous;			/* Previous node attached to the same module */
	struct tagDOM_NODE			*next;				/* Next node attached to the same module */
	int							type;				/* Type identifier for this node */
	DOM_ID						moduleId;			/* these are for the owner element on ATTRIBUTE, copied from the named node map */
	DOM_ID						elementId;
	struct tagDOM_NAMEDNODEMAP	*namedNodeMap;		/* For ATTRIBUTE types from a nodemap this is valid, other attribute may not have this */
	ULONG						namedNodeMapOffset;	/* For all ATTRIBUTE types this is valid */
	ULONG						endmagicnode;       /*Number to validate the structure pointers */
};

/* ************************************************************************ */

typedef struct tagDOM_MODULE
{
	ULONG						startmagicmodule;   /*Number to validate the structure pointers */
	struct tagDOM_MODULE		*previous;			/* Previous module in list */
	struct tagDOM_MODULE		*next;				/* Next module in list */
	struct tagDOM_CONTEXT		*context;			/* Back pointer to owning context */
	DOM_ID						id;					/* Id of module */
	OBJ_TAG						dataObject;			/* Data object valid during async loading */
													/* IE, if non-NULL then loading is pending */
	TAG							updateTag;			/* TAG Registered for update notifications */
	UBYTE						*data;				/* Raw data pointer on successful load */
													/* IE, it non-NULL data is loaded. */
	ULONG						dataLen;			/* Size of data block at 'data' */
	BOOLEAN						updatePending;		/* Set when 'dataObject' is newer than 'data/dataLen' */
	USHORT						sectionCount;		/* Number of sections in module */
	USHORT						*sectionId;			/*  id of each section */
	ULONG						*sectionPtr;		/*  rel. offset to start of section */
	ULONG						*sectionLength;		/*  length of section */
	UBYTE						*stringTable;		/* Absolute start of string table in module */
	UBYTE						*typeIndexTable;	/* Absolute start of type table in module */
	UBYTE						*elementTable;		/* Absolute start of element table in module */
	UBYTE						*modulesTreeTable;	/* Absolute start of module tree table in module */
	UBYTE						*elementTypesTable;	/* Absolute start of element type table in module */
	UBYTE						*idIndexTable;		/* Absolute start of module tree table in module */
	UBYTE						*attributeTypeTable;/* Absolute start of module tree table in module */
	UBYTE						*attributeTable;	/* Absolute start of module tree table in module */
	ULONG						stringTableCount;	/* #entries in string table in module */
	ULONG						typeIndexTableCount;/* #entries in type table in module */
	ULONG						elementTableCount;	/* #entries in element table in module */
	ULONG						modulesTreeTableCount;/* #entries in module tree table in module */
	ULONG						elementTypesTableCount;/* #entries in element type table in module */
	ULONG						idIndexTableCount;	/* #entries in element type table in module */
	ULONG						attributeTypeTableCount;/* #entries in element type table in module */
	ULONG						attributeTableCount;/* #entries in element type table in module */
	BOOLEAN						attributeTableIsExtended;	/* Set when using extended encodings for attributes table */
	UBYTE						*binaryDataTable;
	ULONG						binaryDataTableCount;
	UBYTE						*binaryFragmentTable;
	ULONG						binaryFragmentTableSize;
	struct tagDOM_NODE			*nodeList;			/* All nodes attached to this module */
	ULONG						refCount;			/* How many nodes are linked against this module */
	ULONG						endmagicmodule;     /*Number to validate the structure pointers */
} DOM_MODULE;

/* ************************************************************************ */

#define	DOM_MAGIC	(0x0CAFEBABE)					
#define	START_MAGIC_NODE	    (0x0AAAABABE)
#define	END_MAGIC_NODE	        (0x0EEEEBABE)

#define	START_MAGIC_NODELIST	(0x0BBBBBABE)
#define	END_MAGIC_NODELIST	    (0x0CCCCBABE)

#define	START_MAGIC_NODEMAPLIST	(0x0DDDDBABE)
#define	END_MAGIC_NODEMAPLIST	(0x0ACACBABE)

#define	START_MAGIC_MODULELIST	(0x0BDBDBABE)
#define	END_MAGIC_MODULELIST	(0x0EAEABABE)

struct tagDOM_CONTEXT
{
	ULONG						magic;				/* Silly number to check structure pointers */
	struct tagDOM_CONTEXT		*previous;			/* Previous context in global list */
	struct tagDOM_CONTEXT		*next;				/* Next context in global list */
	BOOLEAN						bLocked;			/* Set during application 'lock' to stop incoming data changes */
	BOOLEAN						bStalled;			/* Set when DOM engine has run out of memory. When set any operations other than RELEASEs are blocked */
	ULONG						loadingCount;		/* Count of async load operations pending */
	UBYTE						*moduleRootName;	/* String of original module name */
	DOM_MODULE					*moduleList;		/* List of loaded modules for this context */
	DOM_MODULE					*rootModule;		/* Direct pointer to module root */
	struct tagDOM_NODELIST		*nodelistList;		/* List of created nodelists within this context */
	struct tagDOM_NAMEDNODEMAP	*namednodemapList;	/* List of created nodemaps within this context */
	ULONG						countDOM_MODULE;	/* Number of attatched DOM_MODULE structures */
	ULONG						countDOM_NODE;			/* Number of attatched DOM_MODULE structures */
	ULONG						countDOM_NODELIST;		/* Number of attatched DOM_MODULE structures */
	ULONG						countDOM_NAMEDNODEMAP;	/* Number of attatched DOM_MODULE structures */
};

/* ************************************************************************ */

/* These routines are invoked by the iEngine for incoming files/update messages */

extern STATUS bdomDataReceived( PL_OFS_OBJECT_ACQUIRED *payload );

extern STATUS bdomDataFail( PL_OFS_OBJECT_NOT_ACQUIRED *payload );

extern STATUS bdomDataUpdate( PL_OFS_MONITORED_OBJECT_UPDATED *payload );

/* ************************************************************************ */

#endif /* __BDOM_H__ */

/* ****************************************************************************

  E N D   O F   S O U R C E 

**************************************************************************** */
