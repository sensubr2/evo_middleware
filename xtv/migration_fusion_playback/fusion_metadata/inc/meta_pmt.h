/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef META_PDL_PMT_H_
#define META_PDL_PMT_H_

#include "xtvtypes.h"
#include "meta_def.h"

/******************** TYPE DEFINITIONS ****************************************/

#define PMT_PARSER_MAX_DESCRIPTORS (1) /* we only store the CA descriptor */
#define PMT_PARSER_MAX_COMPONENTS (16)

/*	According to MPEG spec: ISO_IEC_13818-1;2000(E).pdf	the CA descriptor length
	is 8 bits specifying the number of bytes of the descriptor. */
#define PMT_PARSER_MAX_DESCRIPTOR_DATA (255)

#define PMT_PARSER_POST_COMPONENTS_NUM_BYTES (4)

typedef enum _PMT_PARSER_DESCRIPTOR_TAGS {
	E_PMT_PARSER_DESCRIPTOR_TAGS_CA = 0x09,
	
	E_PMT_PARSER_DESCRIPTOR_TAGS_LAST
} PMT_PARSER_DESCRIPTOR_TAGS;

typedef struct _PMT_PARSER_CA_DESCRIPTOR {
	XUSHORT caSystemId;
	XUSHORT caPid;
} PMT_PARSER_CA_DESCRIPTOR;

typedef union _PMT_PARSER_DESCRIPTOR_PAYLOAD {
	PMT_PARSER_CA_DESCRIPTOR ca;
} PMT_PARSER_DESCRIPTOR_PAYLOAD;

typedef struct _PMT_PARSER_DESCRIPTOR {
	XUCHAR descriptorTag;
	XUCHAR descriptorLength;
	PMT_PARSER_DESCRIPTOR_PAYLOAD payload;
} PMT_PARSER_DESCRIPTOR;

typedef struct _PMT_PARSER_COMPONENT {
	XUCHAR streamType;
	XUSHORT elementryPid;
	XUSHORT esInfoLength;
	int descriptorCount;
	PMT_PARSER_DESCRIPTOR descriptors[PMT_PARSER_MAX_DESCRIPTORS];
} PMT_PARSER_COMPONENT;

typedef struct _PMT_PARSED_PMT {
    XUCHAR tableId;
	XBOOL sectionSyntaxIndicator;
	XUSHORT sectionLength;
	XUSHORT programNumber;
	XUCHAR versionNumber;
	XBOOL currentNextIndicator;
	XUCHAR sectionNumber;
	XUCHAR lastSectionNumber;
	XUSHORT pcrPid;
	XUSHORT programInfoLength;
	int descriptorCount;
	PMT_PARSER_DESCRIPTOR descriptors[PMT_PARSER_MAX_DESCRIPTORS];
	int ComponentCount;
	PMT_PARSER_COMPONENT components[PMT_PARSER_MAX_COMPONENTS];
	XULONG crc32;
} PMT_PARSED_PMT;



/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/**
 * @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief  Module initialization
 *
 *   This function initializes the module.
 *  
 */
/*===========================================================================*/
void MetaPmtInit	(void);

/*===========================================================================*/
/**   @brief Parse PMT information for PDL processing
  *
  *   @param[in] pmtBuff buffer to the raw PMT 
  *   @param[in] buffSize size of the raw PMT
  *
  *   @param[out] parsedPmt The parsed PMT
  *
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *
  */
/*===========================================================================*/
META_STATUS MetaPdlPmtParsePmt (char* pmtBuff, XULONG buffSize, PMT_PARSED_PMT *parsedPmt);


#endif
