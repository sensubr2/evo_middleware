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

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "bdlmgr_common.h"
#include "offer_mod_parse.h"
#include "xdebug_ng.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, BDLM)

/*xecm types*/
#define OFFER_MOD_PARSE_OECM_BUNDLE 0x02

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* in bd_asset_set_list_sc, 2 bytes for number of asset sets */
#define OFFER_MOD_PARSE_NUM_SETS_SIZE 2U
/* in bd_asset_set_list_sc, each asset list is 10 bytes */
#define OFFER_MOD_PARSE_ASSET_LIST_SIZE 10U


#define OFFER_MOD_PARSE_PTS_DESCRIPTOR_TAG	 0x0003U
#define OFFER_MOD_PARSE_PTS_INDEX_EVENT_TYPE 0x09U
#define OFFER_MOD_PARSE_PTS_VALUE_LEN		 6U			/*Bytes*/
#define OFFER_MOD_PARSE_PTS_CONVERSION		 300U		/*Convert pts values from 27MHz to 90KHz*/
#define OFFER_MOD_PARSE_PTS_IE_LEN			 ((uint16_t) 23U)	/* Pts index event length; always 16 bits */

/* definitions taken from STBD-T-3138, NDS File Format Specification */
#define OFFER_MOD_PARSE_CATALOG_OBJECT_TYPE    0x05U

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
PRVFUNC XULONG OFFER_MOD_PARSE_4BytesToLong (unsigned char * src);
PRVFUNC XULONG OFFER_MOD_PARSE_3BytesToLong (unsigned char * src);
PRVFUNC char OFFER_MOD_PARSE_4bitsToChar (unsigned char * src);
PRVFUNC XULONG OFFER_MOD_PARSE_GetRidFirstMSbits (XULONG src,char bits_num);
PRVFUNC XUSHORT OFFER_MOD_PARSE_2BytesToShort(const char  *src);
PRVFUNC XSTATUS OFFER_MOD_PARSE_GetO_XECM(OFFER_MOD_PARSE_XECM_TYPE this_o_xecm_type,
                                            const XUCHAR *offer_mod_buff,
                                            XULONG  offer_mod_buff_length,
                                            XULONG *this_o_xecm_offset,
                                            XULONG *this_o_xecm_length,
                                            XBOOL filter_by_casid,
                                            XUSHORT casid);
#ifdef XTVSER_FEATURE_LINEAR_DAI
static uint32_t OfferModParse4BytesToLong(const uint8_t *src);
static uint32_t OfferModParse2BytesToLong (const uint8_t *src);
static uint16_t OfferModParse2BytesToShort(const uint8_t *src);
static XSTATUS OfferModParseGetPtsFromPayload(const uint8_t *pts_ie_buffer, 
                                                uint16_t pts_ie_buffer_length, 
                                                XI64 *pts);
#endif
#ifdef BDLM_CONFIG_OECM_DUMP
PRVFUNC void HexToString(unsigned char *hex_buff,int length,/*out*/char str_buff[]);
#endif/*BDLM_CONFIG_OECM_DUMP*/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*Constructor*/
PKGFUNC XSTATUS OFFER_MOD_PARSE_Construct(_in_out_ OFFER_MOD_PARSE *this, 
                                        _in_ XUCHAR* offer_mod_buff,
                                        _in_ XULONG length)
{
    XDEBUG_DEFINE_FUNC(OFFER_MOD_PARSE_Construct)
    XSTATUS status = XSTATUS_OK;
    
    this->offer_mod_buff = offer_mod_buff;
    this->offer_mod_buff_length = length;
                                          
    XDEBUG_LOW_REPORT_2(0u ,"OECM module address:0x%x, length:%d",offer_mod_buff,length);
                                          
    XDEBUG_LOW_REPORT_0(0u ,"Created :-)");
    
/*XDEBUG_EXIT_POINT;*/

    return status;
}


/*===========================================================================*/
/*Destructor*/
PKGFUNC XSTATUS OFFER_MOD_PARSE_Destruct(OFFER_MOD_PARSE *this)
{
    XDEBUG_DEFINE_FUNC(OFFER_MOD_PARSE_Destruct)
    XSTATUS status = XSTATUS_OK;
    
    XDEBUG_LOW_REPORT_0(0u ,"Destroyed...");
    
    return status;
}


/*===========================================================================*/
/**/


PKGFUNC XSTATUS OFFER_MOD_PARSE_GetOECM(_in_out_ OFFER_MOD_PARSE *this,
                                _out_ XULONG *bdl_oecm_offset,
                                _out_ XULONG *bdl_oecm_length, XBOOL isfilterbycasid, XSHORT casid )
{

    XDEBUG_DEFINE_FUNC(OFFER_MOD_PARSE_GetFECM)
 	XSTATUS status = XSTATUS_ERROR;

	  /* for WP355.13, guaranteed that FECM will be in o_xecm loop. */
	    status = OFFER_MOD_PARSE_GetO_XECM(OFFER_MOD_PARSE_OECM,
                                   (XUCHAR *) this->offer_mod_buff,this->offer_mod_buff_length,
                                    bdl_oecm_offset,
                                    bdl_oecm_length,
                                   isfilterbycasid,
                                    casid);
	  /*Check if FECM is availble in c_xecm loop*/
	  if(status != XSTATUS_OK)
	  {

		 XDEBUG_LOW_REPORT_2(0u ,"No OECM for isfilterbycasid = %d  system id :%d",isfilterbycasid,casid);
		 	
	  }
	  else
	  {
	 	XDEBUG_LOW_REPORT_2(0u ,"OECM found offset = %d  length :%d",*bdl_oecm_offset,*bdl_oecm_length);

	  
	  }
	  return status;
 

}

/*===========================================================================*/
/**/


PKGFUNC XSTATUS OFFER_MOD_PARSE_GetFECM(_in_out_ OFFER_MOD_PARSE *this,
                                _out_ XULONG *bdl_fecm_offset,
                                _out_ XULONG *bdl_fecm_length, XBOOL isfilterbycasid, XSHORT casid )
{

    XDEBUG_DEFINE_FUNC(OFFER_MOD_PARSE_GetFECM)
 	XSTATUS status = XSTATUS_ERROR;

	  /* for WP355.13, guaranteed that FECM will be in o_xecm loop. */
	    status = OFFER_MOD_PARSE_GetO_XECM(OFFER_MOD_PARSE_FECM,
                                   (XUCHAR *) this->offer_mod_buff,this->offer_mod_buff_length,
                                    bdl_fecm_offset,
                                    bdl_fecm_length,
                                   isfilterbycasid,
                                    casid);
	  /*Check if FECM is availble in c_xecm loop*/
	  if(status != XSTATUS_OK)
	  {

		 XDEBUG_LOW_REPORT_2(0u ,"No FECM for isfilterbycasid = %d  system id :%d",isfilterbycasid,casid);
		 	
	  }
	  else
	  {
	 	XDEBUG_LOW_REPORT_2(0u ,"FECM found offset = %d  length :%d",*bdl_fecm_offset,*bdl_fecm_length);

	  
	  }
	  return status;
 

}


/*===========================================================================*/
/**/
PKGFUNC XSTATUS OFFER_MOD_PARSE_GetOECMBundle(_in_out_ OFFER_MOD_PARSE *this,
                                _out_ XULONG *bdl_bundle_offset,
                                _out_ XULONG *bdl_bundle_length)
{
    XDEBUG_DEFINE_FUNC(OFFER_MOD_PARSE_GetOECMBundle)
    XSTATUS status = XSTATUS_ERROR;
	XULONG offset = 0;
	/*fields we extract*/
	XULONG offer_loop_length = 0;
	XULONG c_xecms_loop_length = 0;
	XULONG c_xecm_length = 0;
	XUCHAR c_xecm_type = 0;
	
#ifdef BDLM_CONFIG_OECM_DUMP
	char buffer_string[4096];
	XUCHAR temp_char = 0; 
	memset(buffer_string,0,sizeof(buffer_string));
	HexToString((unsigned char *)this->offer_mod_buff,this->offer_mod_buff_length,buffer_string);
	XDEBUG_ERROR_1(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "\nOECM contained START:%s:END\n", buffer_string);
#endif/*BDLM_CONFIG_OECM_DUMP*/

	*bdl_bundle_offset = 0;
	*bdl_bundle_length = 0;
	
	/*Extricate the content_id*/
	/*We don't need it so we just jump above*/
	offset +=4;
	
	/*Extricate the offer_loop_length*/
	offer_loop_length = OFFER_MOD_PARSE_4BytesToLong((unsigned char*)(this->offer_mod_buff+offset));
	offset+=4;
	
	/*We don't care a bout this loop so currently we are jumping above it*/
	offset+=offer_loop_length;
	
	/*Ignor the reserved field (next 4 bits) we will drop it out in the next field*/
	
	/*Extricate the c_xecms_loop_length (and drop the reserved field)*/
	c_xecms_loop_length = OFFER_MOD_PARSE_GetRidFirstMSbits( OFFER_MOD_PARSE_3BytesToLong((unsigned char*)(this->offer_mod_buff+offset)),12 );
	offset+=3;
	
	/*Retrieve the c_xecm_type*/
	c_xecm_type = OFFER_MOD_PARSE_4bitsToChar((unsigned char*)(this->offer_mod_buff+offset));
	XERR_GO(c_xecm_type == OFFER_MOD_PARSE_OECM_BUNDLE);
	
	/*Extricate the c_xecm_length (and drop the reserved field)*/
	c_xecm_length = OFFER_MOD_PARSE_GetRidFirstMSbits( OFFER_MOD_PARSE_3BytesToLong((unsigned char*)(this->offer_mod_buff+offset)),12 );
	offset+=3;
	
	/*We got to the OECM Bundle, I expect that no need to parse from here */
	
    XDEBUG_LOW_REPORT_2(0u ,"Metadata files are been processed now... offset:%d, length:%d",offset,c_xecm_length);
     
#ifdef BDLM_CONFIG_OECM_DUMP
    temp_char = this->offer_mod_buff[this->offer_mod_buff_length-1];/*keep the last charecter*/
    this->offer_mod_buff[this->offer_mod_buff_length-1]=0; /*we don't want overflow here when printing the bundle*/
    XDEBUG_ERROR_1(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "\nOECM Bundle START:%s:END\n", this->offer_mod_buff+offset);
    this->offer_mod_buff[this->offer_mod_buff_length-1]=temp_char;/*change the buffer back*/
#endif/*BDLM_CONFIG_OECM_DUMP*/

    *bdl_bundle_offset = offset;
    *bdl_bundle_length = c_xecm_length;
    status = XSTATUS_OK;
    
XDEBUG_EXIT_POINT; 
    
    return status;
}

/*===========================================================================*/
/**/

PRVFUNC XSTATUS OFFER_MOD_PARSE_GetO_XECM(OFFER_MOD_PARSE_XECM_TYPE this_o_xecm_type,
                                            const XUCHAR *offer_mod_buff,
                                            XULONG  offer_mod_buff_length,
                                            XULONG *this_o_xecm_offset,
                                            XULONG *this_o_xecm_length,
                                            XBOOL filter_by_casid,
                                            XUSHORT casid)
{
XDEBUG_DEFINE_FUNC(OFFER_MOD_PARSE_GetO_XECM)
    
    XSTATUS status = XSTATUS_ERROR;
    XULONG offset = 0U;      
    XBOOL o_xecm_found = XFALSE; /*Indicates if o_xecm was found yet or not*/

    /*end offsets of the loops*/
    XULONG offer_loop_end_offset = 0U;
    XULONG ca_loop_end_offset = 0U;
    XULONG o_xecms_loop_end_offset = 0U;

    /*fields we extract*/
    XULONG offer_loop_length = 0U;
    XULONG ca_loop_length = 0U;   
    XULONG o_xecms_loop_length = 0U;  
    XULONG o_xecm_length = 0U;
    XUSHORT local_casid = 0U;
    XUCHAR o_xecm_type = (XUCHAR ) OFFER_MOD_PARSE_ILLEGAL;
    XUCHAR  this_o_xecm_type_8b = (XUCHAR ) this_o_xecm_type;
    



    *this_o_xecm_offset = 0U;
    *this_o_xecm_length = 0U;
    
    /* Check that the buffer is long enough to contain content_id and offer_loop_length*/
    XERR_GO((offset+8U) <=  offer_mod_buff_length);

    /*Extricate the content_id*/
    /*We don't need it so we just jump above*/  
    offset += 4U;
    
    /*Extricate the offer_loop_length*/
    offer_loop_length = OFFER_MOD_PARSE_4BytesToLong((unsigned char *)(offer_mod_buff+offset));
    offset += 4U;

    /*Calculating the end offset of the offer loop*/
    offer_loop_end_offset = offset + offer_loop_length;

    /*Checking that the offer loop doesn't overflow the buffer*/
    XERR_GO(offer_loop_end_offset <= offer_mod_buff_length);

    while ((offset < offer_loop_end_offset) && (!o_xecm_found)){
        /*Check that the buffer is long enough to contain offer_id and ca_loop_length*/
        XERR_GO((offset+7U) <=  offer_loop_end_offset);

        /*We don't need offer_id so we just jump above it*/
        offset += 4U;

        /*Extricate the ca_loop_length*/
        ca_loop_length = OFFER_MOD_PARSE_3BytesToLong((unsigned char *)(offer_mod_buff+offset)); 
        offset += 3U;

        /*Calculating the end offset of the ca loop*/       
        ca_loop_end_offset = offset + ca_loop_length;

        /*Checking that the ca loop doesn't overflow the buffer*/
        XERR_GO(ca_loop_end_offset <= offer_loop_end_offset);

        while ((offset < ca_loop_end_offset) && (!o_xecm_found)){

            /* Check that the buffer is long enough to contain ca_system_id and ca_sub_system_id 
             * and reseved bytes and o_xecm_loop_length */
            XERR_GO((offset+7U)<= ca_loop_end_offset);

            /* ca_system_id and ca_sub_system_id: filter on CASID if necessary */
            local_casid = OFFER_MOD_PARSE_2BytesToShort((unsigned char *)offer_mod_buff+offset);
            offset += 2U; /* CA system ID */
            offset += 2U; /* CA sub-system ID, ignored for now */

            /*Ignore the reserved field (next 4 bits) we will drop it out in the next field*/
            /*Extricate the o_xecms_loop_length (and drop the reserved field)*/
            o_xecms_loop_length = OFFER_MOD_PARSE_GetRidFirstMSbits(OFFER_MOD_PARSE_3BytesToLong((unsigned char *)(offer_mod_buff+offset)),12 );
            offset += 3U;

            /*Calculate the end offset of o_xecms loop*/
            o_xecms_loop_end_offset = o_xecms_loop_length + offset;
            XERR_GO(o_xecms_loop_end_offset <= ca_loop_end_offset);

            /* if we need to filter for CASID, but there is no match, skip this o_xecms loop;
             * if we don't need to filter, or we have a match, proceed with the parsing.
             */
            if (filter_by_casid && (casid != local_casid)) {
                offset += o_xecms_loop_length;
                XDEBUG_LOW_REPORT_2(0u, "Skipping O_XECM with CASID 0x%X; looking for CASID 0x%X",
                        local_casid, casid);
            } else {
                XDEBUG_LOW_REPORT_2(0u,
                        "Filter by CASID? %d. This CASID: 0x%X",
                        filter_by_casid, local_casid);

                while ((offset < o_xecms_loop_end_offset) && (!o_xecm_found)) {
                    /* Check that the buffer is long enough to contain o_xecm_type o_xecm_length */
                    XERR_GO((offset+3U)<= o_xecms_loop_end_offset);

                    /*Retrieve the o_xecm_type*/
                    o_xecm_type = OFFER_MOD_PARSE_4bitsToChar((XUCHAR  *)(offer_mod_buff+offset)); 
                    /*Extricate the o_xecm_length (and drop the reserved field)*/
                    o_xecm_length =OFFER_MOD_PARSE_GetRidFirstMSbits(OFFER_MOD_PARSE_3BytesToLong((unsigned char *)(offer_mod_buff+offset)),12 );
                    offset += 3U;

                    /*Checking that the o_xecm doesn't overflow the buffer */
                    XERR_GO((offset+o_xecm_length) <= o_xecms_loop_end_offset);

                    /* If o_xecm found*/
                    if (o_xecm_type == this_o_xecm_type_8b) {
                        o_xecm_found = XTRUE;
                        *this_o_xecm_offset = offset;
                        *this_o_xecm_length = o_xecm_length;
                        status = XSTATUS_OK;
                        XDEBUG_LOW_REPORT_2(0u, "O_XECM found... offset:%d, length:%d",offset,o_xecm_length);
                    }   
                    else { /*If o_xecm not found skip this o_xecm */
                        offset+=o_xecm_length;
                    }
                }/* o_xecm loop */

            }/* need to parse o_xecms loop */
        } /* ca loop */
    } /* offer_mod loop*/


    if (!o_xecm_found){
        XDEBUG_LOW_REPORT_0(0u, ("O_XECM not found!"));
    }
XDEBUG_EXIT_POINT; 
  
    return status;
}

/*===========================================================================*/
/**/
PRVFUNC XULONG OFFER_MOD_PARSE_4BytesToLong (unsigned char * src)
{
	unsigned long value = 0;
	
	/*first byte=src[0] *8 + second byte src [1]*/
	value=(((unsigned long)(src [0]) * 0x1000000) + ((unsigned long)(src [1]) * 0x10000) + ((unsigned long)(src [2]) * 0x100) + (unsigned long)(src[3]));
	
	return value;
}

/*===========================================================================*/
/**/
PRVFUNC XULONG OFFER_MOD_PARSE_3BytesToLong (unsigned char * src)
{
	unsigned long value = 0;
	
	/*first byte=src[0] *8 + second byte src [1]*/
	value=( ((unsigned long)(src [0]) * 0x10000) + ((unsigned long)(src [1]) * 0x100) + (unsigned long)(src[2]) );
	
	return value;
}


/*===========================================================================*/
/**/
PRVFUNC char OFFER_MOD_PARSE_4bitsToChar (unsigned char * src)
{
	char value = 0;
	
	value = (char)(src[0] >>4);
	
	return value;
}

/*===========================================================================*/
/**/
PRVFUNC XULONG OFFER_MOD_PARSE_GetRidFirstMSbits (XULONG src,char bits_num)
{
	XULONG value = 0;
	
	value = src <<bits_num;
	value = value >>bits_num;
	
	return value;
}


/*===========================================================================*/

/**/

PRVFUNC XUSHORT OFFER_MOD_PARSE_2BytesToShort(const char  *src) {
    XUSHORT value = 0U;

    value=( ((XUSHORT)(src [0]) * 0x100U) + (XUSHORT)(src[1]) );

    return value;
}
/*===========================================================================*/

#ifdef BDLM_CONFIG_OECM_DUMP
PRVFUNC void HexToString(unsigned char *hex_buff,int length,/*out*/char str_buff[])
{
  char ch[3];
  int index;
 
  memset(str_buff,0,sizeof(length));
  for(index=0;index<length;index++)
  {
      memset(ch,0,sizeof(ch));
      sprintf(ch,"%02X",*(hex_buff+index));
      str_buff[index*2]=ch[0];
      str_buff[index*2+1]=ch[1];
  }
  str_buff[length*2]=0;
}
#endif/*BDLM_CONFIG_OECM_DUMP*/

#ifdef XTVSER_FEATURE_LINEAR_DAI
XSTATUS OFFER_MOD_GetInpointOutpointPTS(const uint8_t *catalog_buffer,
                                                                uint32_t catalog_buffer_length,
                                                                XI64 *in_pts,
                                                                XI64 *out_pts)
/*!<
  \Description: Gets inpoint and outpoint pts from catalog object
  \Parameters:

  \Returns: OFFER_MOD_PARSE_STATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(OFFER_MOD_PARSE_CatalogObjectGetInpointOtpontPTS)
    XSTATUS stat = XSTATUS_OK;
    uint32_t offset = 0u;
    uint32_t hi_obj_length = 0U;
    uint32_t lo_obj_length = 0U;
    uint16_t descriptor_count = 0u;
    uint16_t i = 0u;
    uint16_t descriptor_tag = 0u;
    uint16_t descriptor_length = 0u;


    /* DIAG_LOG_HEXDUMP(VRM_diag_segment_id, DIAG_CMN_TRACE_INFO, catalog_buffer, catalog_buffer_length); */

    XERR_CHECK_RAISE(catalog_buffer != NULL, stat, XSTATUS_ERROR);

    /* We need 14 bytes at minimum:
       object type:        1
       object ID:          2
       obj format version: 1
       object length:      8
       descriptor count:   2
       */
    XERR_CHECK_RAISE(catalog_buffer_length > 14U, stat, XSTATUS_ERROR);

    /* object type must be catalog object */
    XERR_CHECK_RAISE((*(catalog_buffer + offset) == OFFER_MOD_PARSE_CATALOG_OBJECT_TYPE),
            stat, XSTATUS_ERROR);
    offset++;

    /* skip over object ID and format version (someday, we can print them out) */
    offset += 3U;

    /* extract object length (8 bytes).
     * the high word MUST be 0, because here our buffer length fits into 4 bytes.
     * the low word must indicate sufficient size.
     */
    hi_obj_length = OfferModParse4BytesToLong(catalog_buffer + offset);
    offset += 4U;
    XERR_CHECK_RAISE((hi_obj_length == 0U), stat, XSTATUS_ERROR);
    lo_obj_length = OfferModParse4BytesToLong(catalog_buffer + offset);
    offset += 4U;
    XERR_CHECK_RAISE(((offset + lo_obj_length) <= catalog_buffer_length),
            stat, XSTATUS_ERROR);

    /* Extract descriptor count */
    descriptor_count = OfferModParse2BytesToShort(catalog_buffer + offset);
    offset += 2U;
    XERR_CHECK_RAISE(descriptor_count > 0u, stat, XSTATUS_ERROR);

    /* loop on all descriptors in catalog object */
    for (i=0u; i< descriptor_count; i++) {

        /* Extract descriptor tag and length */
        XERR_CHECK_RAISE(catalog_buffer_length > (offset + 4U), stat, XSTATUS_ERROR);
        descriptor_tag = OfferModParse2BytesToShort(catalog_buffer + offset);
        offset += 2U;
        descriptor_length = OfferModParse2BytesToShort(catalog_buffer + offset);
        offset += 2U;

        XERR_CHECK_RAISE((offset + descriptor_length) <= catalog_buffer_length, stat, XSTATUS_ERROR);

        if (descriptor_tag == OFFER_MOD_PARSE_PTS_DESCRIPTOR_TAG) {
            /*extract in_pts and out_pts*/

            stat = OfferModParseGetPtsFromPayload(catalog_buffer + offset,
                    descriptor_length,
                    in_pts);
            offset += OFFER_MOD_PARSE_PTS_IE_LEN;
            XERR_OK_GO(stat);
            stat = OfferModParseGetPtsFromPayload(catalog_buffer + offset,
                    descriptor_length - OFFER_MOD_PARSE_PTS_IE_LEN,
                    out_pts);
            offset += OFFER_MOD_PARSE_PTS_IE_LEN;
            XERR_OK_GO(stat);
            break;
        }
        else {/*if descriptor is not of type OFFER_MOD_PARSE_PTS_DESCRIPTOR_TAG move on to next descriptor*/
            XERR_CHECK_RAISE(catalog_buffer_length >= (offset + descriptor_length), stat, XSTATUS_ERROR);
            offset += descriptor_length;
        }
    }


XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(0, "End. stat %d", stat);
    return stat;
}
/*===========================================================================*/
static XSTATUS OfferModParseGetPtsFromPayload(const uint8_t *pts_ie_buffer, uint16_t pts_ie_buffer_length, XI64 * pts)
/*!<
  \Description: Gets PTS from index event PTS payload
  \Parameters:

  \Returns: OFFER_MOD_PARSE_STATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(OfferModParseGetPtsFromPayload)
    XSTATUS status 		   = XSTATUS_OK;
    XI64 pts_conversion;
    int32_t  hi_pts = 0;
    uint32_t lo_pts = 0U;
    uint32_t ie_len = 0U;
    /* PTS is an index_event():	
       ie_type				1 Byte
       ie_transport_ref    8 Bytes
       ie_time             4 Bytes 
       ie_pid              2 Bytes  
       ie_length			2 Bytes 
       ie_payload(ie_length) 6 Bytes */	


    XERR_CHECK_RAISE( OFFER_MOD_PARSE_PTS_IE_LEN <= pts_ie_buffer_length, status, XSTATUS_ERROR);

    /* check that first byte = index event type PTS */

    XDEBUG_LOW_REPORT_1 (0u, "pts_ie_buffer[0] = 0x%x ",pts_ie_buffer[0]);
    XERR_CHECK_RAISE(pts_ie_buffer[0] == OFFER_MOD_PARSE_PTS_INDEX_EVENT_TYPE, status, XSTATUS_ERROR);

    /*ie_type (1 Byte) + ie_transport_ref (8 Bytes) + ie_time (4 Bytes) + ie_pid (2 Bytes) = 15 Bytes */
    pts_ie_buffer+=15U;

    /* Extract ie_length */
    ie_len = OfferModParse2BytesToLong(pts_ie_buffer);
    pts_ie_buffer+=2U;
    XERR_CHECK_RAISE(ie_len == OFFER_MOD_PARSE_PTS_VALUE_LEN, status, XSTATUS_ERROR);

    /* Extract hi_pts, hi_pts is unsigned but since pcat expects XI64 we cast it to signed */
    hi_pts = (int32_t)OfferModParse2BytesToLong(pts_ie_buffer);
    pts_ie_buffer+=2U;

    /* Extract lo_pts */
    lo_pts = OfferModParse4BytesToLong(pts_ie_buffer);
    pts_ie_buffer+=4U;

    XI64SetLong(pts, hi_pts, lo_pts);
    XI64SetLong(&pts_conversion, 0, OFFER_MOD_PARSE_PTS_CONVERSION);

    XI64Div(pts,pts,&pts_conversion);

    XDEBUG_EXIT_POINT;
    /* XDEBUG_LOW_REPORT_3(0u, "End.  PTS [INT64(%d,%u)] stat %d",(pts), XI64_low(pts), status); */
    return status;
}

static uint16_t OfferModParse2BytesToShort(const uint8_t *src) {
    uint16_t value = 0U;
    value=( ((uint16_t)(src [0]) * 0x100U) + (uint16_t)(src[1]) );

    return value;
}

/**/
static uint32_t OfferModParse4BytesToLong (const uint8_t *src)
{
    uint32_t value = 0U;

    /*first byte=src[0] *8 + second byte src [1]*/
    value=(((uint32_t)(src [0]) * 0x1000000U) + ((uint32_t)(src [1]) * 0x10000U) + ((uint32_t)(src [2]) * 0x100U) + (uint32_t)(src[3]));

    return value;
}
static uint32_t OfferModParse2BytesToLong (const uint8_t *src)
{
    uint32_t value = 0U;

    /*first byte=src[0] *8 + second byte src [1]*/
    value =( ((uint32_t)(src [0]) * 0x100U) + ((uint32_t)(src [1])));

    return value;
}

#endif
