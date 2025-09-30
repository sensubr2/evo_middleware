/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup sd_parser_dvb_sad sd_parser_dvb_sad
 * @{
 */
/**
 * 
 * @file   sd_parser_port.h
 * @author Keren Tal
 * @date   Sun Jan  4 13:26:30 2009
 * 
 * @brief  Porting layer for Parser: support different streams' structures.
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    
#include "stdint.h"
#include "nds/xstd.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_parser.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/


/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
SYSTEM_STATUS SD_PARSER_PORT_Init(void);
SYSTEM_STATUS SD_PARSER_PORT_Term(void);

SYSTEM_STATUS SD_PARSER_PORT_ParseHeader(
     SD_PARSER *p_parser,
    ASM_SESSION_EVENT_TYPE *p_real_data_type);

SYSTEM_STATUS SD_PARSER_PORT_ParseRulesHeader(SD_PARSER *p_parser);

SYSTEM_STATUS SD_PARSER_PORT_ParseSpliceEvent(SD_PARSER *p_parser);
SYSTEM_STATUS SD_PARSER_PORT_ParseRulesEvent (const SD_PARSER  *p_parser,
    ASMLIB_SD_RULES_EVENT *p_rules_event);

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup sd_parser_dvb_sad
 */
