/*
 *					NOTICE
 *
 * This source code is protected by copyright laws,
 * international copyright, patents, trade secrets and other
 * intellectual property rights.
 *
 * Except otherwise specified in the relevant written license
 * agreement duly executed between you and EXPWAY S.A., EXPWAY
 * S.A. shall retain all right, title, interest, ownership and
 * intellectual property rights in and to this source code.
 *
 * Whatever the rights granted to you in the license agreement,
 * you shall not, in any case, modify or create derivative
 * works of this source code in whole or part.
 *
 * You shall be responsible to take any appropriate security
 * measures to avoid such unauthorized actions.
 *
 * The present notice shall not be removed from the present
 * file nor altered.
 *
 * (c) EXPWAY S.A. - 2005
 */



/** Brief description of EwDecoder.h
 * @file   EwDecoder.h
 *******************************************************************************/
#ifndef EWDECODER_H
#define EWDECODER_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwBitstream.h"
#include "EwDecoderInterface.h"
#include "EwConfig.h"
#include "EwDecoderInit.h"
#include "EwCodecFactory.h"
#include "EwForwardCompatibility.h"
#include <setjmp.h>

#define NO_SKIP_DEPTH -1

/*******************************************************************************
 * Defines
 *******************************************************************************/
typedef enum _EwOpcode{/* the ordre is important !!!*/
	OP_DEFAULT,
	OP_EVENT,
	OP_LAST,
	OP_STOP,
	OP_SKIP_FU
}EwOpcode;


/**
	*/
typedef struct _EwNS{
	EwChar*			szNS;
	struct _EwNS*	next;
}EwNS;
/** 
 * This structure contains the parameters that are defined by client
 */
typedef struct _EwInitParameters{
	EwDecoderInit*				pInit;				/* initialization info */
	EwByte*						pCompiledSchema;
	EwByte						iSchemaIDEncodingSize;		/* number of bits schemaID is encoded with. */
	EwDecoderPayloadListener	*pPayloadListener;	/* Payload Listener */
}EwInitParameters;

/**Temporary data. 
 * The temporary data buffers used during the parsing.
 */
typedef struct _EwTempData{
	EwU8*			pbyStack;				/* stack */
	EwU32			iStackDepth;			/* stack depth */
	EwU32			iStackSize;				/* stack limit size*/
	EwU16			byFirstPass;				

	union {
		EwInt		m_iData;
		EwFloat		m_fData;
		EwDouble	m_dData;
	}				uData;

	EwU32			parameter1;
	EwU32			parameter2;
	EwU32			parameter3;

	EwS32			base_type_id;
	EwU32			element_type_id;
	EwU32			prev_content;
	EwBool			bInDelta;

	EwU32			i;
	EwInt			temp;
	EwChar*			str;

	#if CONFIG_FEATURE_MIXED
	EwU8			mixed;
	#endif

	#if CONFIG_FEATURE_SKIP == 1
	/*	depth of the stack when it was skipped. NO_SKIP_DEPTH, if it is not skipped.
		'depth' is saved before push_contest , and checked after pop_context.
	*/
	EwS32			iSkipDepth;				
	
	EwS32			iCurrentElementDepth;/*before push_context of the startElement				*/
	#endif

}EwBuffers;

/** String Pool
 */
typedef struct _EwPool{
	EwChar		prefix[MAX_NAMESPACES][1 + 3 + 1];/* see size of PREFIX */
}EwPool;

typedef struct _EwPoolDynamic{
    EwByte		bDeclared[MAX_NAMESPACES];
	EwChar*		szPrefix[MAX_NAMESPACES]/*[1 + 3 + 1 + 25]*/;/* see size of PREFIX */
}EwPoolDynamic;
/** PBD parameters. 
 * The main parameters from the PBD, load in a memory buffer
 */
typedef struct _EwPBDParameters{
	EwU8 byAllowsPartialInstantiation;
	EwU8 byAllowsSubtyping;
	EwU8 byMandatorySkip;
	EwU8 byAllowsSkip;

	EwU8 *pbyBytecodeFunctionTable;
	EwU8 *pbyElementNameTable;
	EwU8 *pbyAttributeNameTable;
	EwU8 *pbyTypeNameTable;
	EwU8 *pbyConstantDataTable;
	EwU8 *pbyTypeFunctionMap;
	EwU8 *pbyTypeNbSubtypeMap;
	EwU8 *pbyTypeTypeNameOffsetMap;
	EwU8 *pbyNamespaceNameTable;
	EwU8 *pbyNamespaceNamespaceNameOffsetMap;
	EwU8 *pbySchemaNameTable;
	EwU8 *pbyGlobalElementsTable;
	EwU8 *pbyAnonymousTypesTable;

	EwU8 byElementNameOffsetSize;
	EwU8 byAttributeNameOffsetSize;
	EwU8 byTypeNameOffsetSize;
	EwU8 byTypeIdSize;
	EwU8 byFunctionIdSize;
	EwU8 byConstantDataOffsetSize;
	EwU8 byNumberOfNamespace;
    EwU8 byNamespaceNameOffsetSize;
	EwU8 byNumberOfSchemas;
	EwU16 byNumberOfGlobalElements;

	EwU8 bySubtypeInfoSize;
}EwPBDParameters;

/* Path structire.
 */
typedef struct _EwFUInfo{
	EwU32				iNextFUPosition;	/* absolute adress of the next FU after the current one. */
	EwInt				command;
	EwBool				bSkip;
	/* temp */
	void*				path;				/* current FU path */
}EwFUInfo;

/**DECODER
 * private definition.
 */
/*typedef struct EwDecoder;*/
typedef struct _EwDecoder{
	EwU8*				pbyContext;		/* a current position in a memory block pbd*/
	EwU8				byMode;			/* mode */
	EwU32				iCounter;
	EwU8				status;			/* status */
	jmp_buf				mark;			/* current stack environment */
	EwInitParameters	init;			/* parameters defined by client */
	EwPBDParameters		pbd;			/* parametrs defined by PBD */ 
	EwBuffers			buffers;		/* temporary data buffer */
	EwBitstream			bitstream;		/* bitstream */
	EwPool				pool;			/* Data, prepared from PBD */	
	EwOpcode			op;				/**/

    EwPoolDynamic       poolDynamic;    /* Prefixes, from BIX */
    EwBool              bDynamicPrefixes;   /* Dynamic prefixes are present */
	EwChar**			bixNSList;		/* Namespaces, declared in BIX */
	EwInt				iNSCount;		/* Number of namespaces of BIX */
	EwInt*				aNewNamespaceIndex; /* new namespace indexes */
	void*				pOwner;			/* owner of the decoder. Used by SAX&DOM wrappers*/
    EwU32				iNbFU;			/* number of FUs in the current Container. */
	EwFUInfo			currentFU;
	EwInt				(*parseSome)(struct _EwDecoder *handler);
	EwInt				(*parseFU)(struct _EwDecoder *handler);
	EwBool				bPublishing;
	EwBool				bFrozen;
	EwBool				bMono;
	EwU32				iJumpToPos;

	/* NEW F/B Compatibility. */
	EwU32				iNbMaps;
	EwSchemaMapping*	aSchemaMaps;

    EwBool				bIsMultiSchema;
    EwByte				iSchemaIDEncodingSize;
	EwByte				iNbUnknwonPBDSchemaIDs;

    EwByte				iNbKnownBIXSchemaIDs;

	EwByte				iNbSkippables;
    EwByte*				aSkippable;

    /* stack of schemas for casting
     {0,1,2,0,1,1,2,3,0,1,....}*/
    EwU32 iDepth;
	EwU32 iStackSize;
    EwByte* stack;

	/* double pass decoding */
	EwBool				bBlackPass;
	EwBool				bDoubleMode;
	EwBool				bSkipContent;
	EwU32				iStartMultiBlockPos;
	EwU8*				pbyStartMultiBlockContext;		
	EwU8*				pbyAttrContent;

	/**/
    EwU32	iSPDepth;
	EwU32	iSPStackSize;
    EwU32*	stackSP;

    EwU32	iSSDepth;
	EwU32	iSSStackSize;
    EwU8*	stackSS;

	EwU8	iTmpSchemaID;
	EwBool	bBCSkip;
	EwBool	bBCSkipPrev;

	EwCastInfo			cast;
	EwCastInfo			ecast;
	/* F/BC End.*/

	EwCodecFactory		codecFactory;
	EwDecInstance*		elCodecInstance;
	void*				data;
	EwInt nativeID;


	/*PBD prefix mappings */
	EwU8				nbPrefixMappings;
	void*				aPrefixMapping;

} EwDecoder;

#endif
