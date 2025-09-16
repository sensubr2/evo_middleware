/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: component common definitions

 
\*****************************************************************************/

#ifndef _OFFER_MOD_PARSE_H_
#define _OFFER_MOD_PARSE_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
/* project include files */
#include "bdlmgr_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


typedef struct _OFFER_MOD_PARSE
{
    XUCHAR* offer_mod_buff;
    XULONG offer_mod_buff_length;
}OFFER_MOD_PARSE;


/* xecm types; need to be cast to uint8_t */
typedef enum OFFER_MOD_PARSE_XECM_TYPE_ {
    OFFER_MOD_PARSE_FECM = 0x00U,
    OFFER_MOD_PARSE_OECM = 0x01U,
    OFFER_MOD_PARSE_OECM_BUNDLE = 0x02U,
    OFFER_MOD_PARSE_ILLEGAL = 0xFFU
} OFFER_MOD_PARSE_XECM_TYPE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PKGFUNC XSTATUS OFFER_MOD_PARSE_Construct(_in_out_ OFFER_MOD_PARSE *this, 
                            _in_ XUCHAR* offer_mod_buff,
                            _in_ XULONG length);
                            
PKGFUNC XSTATUS OFFER_MOD_PARSE_Destruct(_in_out_ OFFER_MOD_PARSE *this);

PKGFUNC XSTATUS OFFER_MOD_PARSE_GetOECMBundle(_in_out_ OFFER_MOD_PARSE *this,
                                _out_ XULONG *bdl_bundle_offset,
                                _out_ XULONG *bdl_bundle_length);

PKGFUNC XSTATUS OFFER_MOD_PARSE_GetOECM(_in_out_ OFFER_MOD_PARSE *this,
                                _out_ XULONG *bdl_oecm_offset,
                                _out_ XULONG *bdl_oecm_length, XBOOL isfilterbycasid, XSHORT casid );

PKGFUNC XSTATUS OFFER_MOD_PARSE_GetFECM(_in_out_ OFFER_MOD_PARSE *this,
                                _out_ XULONG *bdl_fecm_offset,
                                _out_ XULONG *bdl_fecm_length, XBOOL isfilterbycasid, XSHORT casid );

#ifdef XTVSER_FEATURE_LINEAR_DAI
XSTATUS OFFER_MOD_GetInpointOutpointPTS(const uint8_t *catalog_buffer,
                                                                uint32_t catalog_buffer_length,
                                                                XI64 *in_pts,
                                                                XI64 *out_pts);
#endif

#endif /* _OFFER_MOD_PARSE_H_ */
