/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IKONIC APPLICATION
*  Task/Module Name    :
*  File Name           :  FTA_nit.c
*  Author              :  Ravi S
*  Originated          :  2/08/04
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Sep 03 2004 22:35:54  $
*
******************************************************************************/

#include "type.h"

#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
#include "device.h"
#include "apitype.h"


#include <string.h>
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#define MAX_NUMBER_OF_CABLE_REGIONS     (16)
#define NIT_O_TABLE_ID					(0x41) /* 8 uimsbf */
#define SECTION_SYNTAX_INDICATOR		(0x01) /* 1 bslbf */
#define RESERVED_FUTURE_USE_1			(0x00) /* 1 bslbf */
#define RESERVED_1						(0x00) /* 2 bslbf */
/*section length will be filled in dynamically.*/ /* 12 uimsbf */
#define NETWORK_ID						(0xFF00) /* 16 uimsbf */
#define RESERVED_2						(0x00) /* 2 bslbf */
#define VERSION_NUMBER					(0x00) /* 5 uimsbf */
#define CURRENT_NEXT_INDICATOR			(0x00) /* 1 bslbf */
#define SECTION_NUMBER					(0x00) /* 8 uimsbf */
#define LAST_SECTION_NUMBER				(0x00) /* 8 uimsbf */
#define RESERVED_FUTURE_USE_2			(0x00) /* 4 bslbf */
#define NETWORK_DESCRIPTORS_LENGTH		(0x00) /* 12 uimsbf */
#define RESERVED_FUTURE_USE_3			(0x00) /* 4 bslbf */

#define RESERVED_FUTURE_USE_4			(0x00) /* 4 bslbf */
/*transport_stream_loop_length to be filled based on number
of transponders found in scan .*/ /* 12 uimsbf */
/* some more major fields. */
#define CRC_32							(0x00) /* 32 rpchof --> I don't know what this is ?? */

#define CABLE_DELIVERY_SYSTEM_DESCRIPTOR_LENGTH		(11)
#define PVT_CABLE_DELIVERY_SYSTEM_DESCRIPTOR_LENGTH		(13)

#define CABLE_DELIVERY_SYSTEM_DESCRIPTOR_TAG		(0x44)
#define IP_DELIVERY_SYSTEM_DESCRIPTOR_TAG		(0xE9)
#define IP_DELIVERY_SYSTEM_DESCRIPTOR_LENGTH 	(12)
#define DT_PRIVATE_CABLE_DELIVERY_SYSTEM    		(0xE7)

#define SERVICE_LIST_DESCRIPTOR_TAG						(0x41)

#define DVB_MAX_SECTION_SIZE							(1024)

#define IPV4_LENGTH	  (4)


extern ULONG binarytobcd(ULONG val);
extern STATUS Value_To_Buffer_MSB_First(UBYTE *buffer,UBYTE length,ULONG value);


/* Using macro to make it readable. */

ULONG binarytobcd(ULONG val)
{

    ULONG res=0;UBYTE temp=0;

    while(val!=0)
    {
        res=res|(((((val%100)/10)*16)+((val%100)%10))<<temp);
        val/=100;
        temp+=8;
    }

    return res;
}


/***********************************************************************************
 Function Name		:	Value_To_Buffer_MSB_First
 Description	    :	This function is used to fill the buffer some value with MSB first.



 Author			    :	Ravi Shankar
 Parameters			:	INPUT : buffer pointer
						USHORT: length of the Value that need to be filled into the buffer.
						ULONG : The Value whose size can be a ULONG or smaller.
 Return value		:	STATUS

************************************************************************************/

STATUS Value_To_Buffer_MSB_First(UBYTE *buffer,UBYTE length,ULONG value)
{
      BYTE i;

      for (i = --length; i >= 0; i--, value >>= 8)
      {
        buffer[i] = (UBYTE)(value & 0xFF);

      }

      return (OK);
}

/* ULive00954742: This piece of code is not used now as Core has exposed a new
API for vod create session */
#if 0
/***********************************************************************************
 Function Name		:	FTA_BuildNITDescriptors
 Description	    :	This function build the NIT Descriptors.
						SATELLITE DELIVERY SYSTEM DESCRIPTOR
						SERVICE LIST DESCRIPTOR

 Author			    :	Ravi Shankar
 Parameters			:	Pointer to the section buffer.

 Return value		:	STATUS

************************************************************************************/

static USHORT FTA_BuildNITDescriptors(UBYTE *ptr,APPMGR_PLAYER_PARAMETER_DELIVERY_INFO delivery,APPMGR_MW_EVENT_REF mw_event)
{
    USHORT  size =0;
    USHORT  fta_services_num = 0;
    UBYTE   *transport_descriptors_length_ptr = NULL;
    UBYTE   *temp_ptr = NULL;
    USHORT  transport_descriptors_length = 0;
    UBYTE   *service_list_descriptor_length_ptr = NULL;
    USHORT  prev_desc_index = 0xFFFF;
    USHORT  curr_desc_index = 0;
    USHORT  loop_index = 1;
    /*
    UBYTE   modulation = 5;
    ULONG   symbol_rate = 0x69000;
    USHORT  FEC_inner = 0;

    UBYTE   FEC_outer=0;
    ULONG   frequency = 0x2720000;
    USHORT  transport_stream_id = 11;
    USHORT  original_network_id = 42499;
    UBYTE service_type=1;
    USHORT service_id=105;
*/
    UBYTE service_type=1;
    temp_ptr = ptr;

    for (fta_services_num=0;fta_services_num<1;fta_services_num++)
    {

        if (curr_desc_index != prev_desc_index)
        {
            /* Add Transponder info. */
            /* transport_stream_id */

            Value_To_Buffer_MSB_First(ptr,sizeof(USHORT),mw_event.transport_stream_id);
            ptr+=sizeof(USHORT);
            size+=sizeof(USHORT);

            /* original_network_id */

            Value_To_Buffer_MSB_First(ptr,sizeof(USHORT),mw_event.original_network_id);
            ptr+=sizeof(USHORT);
            size+=sizeof(USHORT);

            /* Transport descriptor length 2 bytes*/
            if(transport_descriptors_length_ptr != NULL)
            {
                transport_descriptors_length = (ptr - transport_descriptors_length_ptr) - 6;
                Value_To_Buffer_MSB_First(transport_descriptors_length_ptr,sizeof(USHORT),transport_descriptors_length);
            }
            transport_descriptors_length_ptr = ptr;
            ptr+=sizeof(USHORT);
            size+=sizeof(USHORT);

            if (delivery.tag == APPMGR_IP_DELIVERY_TAG)
            {
                ULONG bitrate = 0;
                ULONG des_ipv4_address = 0;
                /* UBYTE *inet4  =NULL;*/

                /* Add IP Delivery Descriptor */
                Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),IP_DELIVERY_SYSTEM_DESCRIPTOR_TAG);
                ptr++;
                size++;
                Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),IP_DELIVERY_SYSTEM_DESCRIPTOR_LENGTH);
                ptr++;
                size++;

                        /* region id */
                        Value_To_Buffer_MSB_First(ptr,sizeof(USHORT),0);
                ptr+=sizeof(USHORT);
                size+=sizeof(USHORT);

                        /*  reserved , ip_stream_type , ip_address_type*/
                        Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE), 0);
                ptr++;
                size++;

                 /*ex # dest_ipaddr=  0x0ac9e59f; //10.201.229.159*/
                /*if(APPBASE_IPV4AddrTextToNumericFormat(&(delivery.network.ip.ip_desc_type.ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address[0]),
                                                            &inet4) == OK)
                {
                    des_ipv4_address |= ((inet4[0] & 0xFF)<<24);
                    des_ipv4_address |= ((inet4[1] & 0xFF)<<16);
                    des_ipv4_address |= ((inet4[2]&0xFF)<< 8);
                    des_ipv4_address |= ((inet4[3]&0xFF));
                }*/
                des_ipv4_address = delivery.network.ip.ip_desc_type.ip_address.address.IPv4_Address;

                Value_To_Buffer_MSB_First(ptr,sizeof(ULONG),des_ipv4_address);
                ptr+=sizeof(ULONG);
                size+=sizeof(ULONG);

                /* port_number ----16bits */
                Value_To_Buffer_MSB_First(ptr,sizeof(USHORT), delivery.network.ip.port_no);
                ptr+=sizeof(USHORT);
                size+=sizeof(USHORT);

                /* service_bitrate--- 24bits */
                /*bitrate = delivery.network.ip.stream_bitrate;*/
                Value_To_Buffer_MSB_First(ptr,3, bitrate);
                ptr+=3;
                size+=3;

                /* Add Service List Descriptor */
                /* Descriptor TAG */
                Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),SERVICE_LIST_DESCRIPTOR_TAG);
                ptr++;
                size++;

                service_list_descriptor_length_ptr = ptr; /* Not required.. just for avoiding crash */

                /* Descriptor length - 1 byte */
                      Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),3);  /* 3 bytes = (service(2 bytes) + service_type(1 byte)) */
                ptr++;
                size++;

                /*Add service id.= 2 bytes*/
                Value_To_Buffer_MSB_First(ptr,sizeof(USHORT),   mw_event.service_id);
                ptr+=2;
                size+=2;

                /* Add service type = 1 byte */
                Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),service_type);
                ptr++;
                size+=1;
            }

            else
            {
            /* Add Cable Delivery Descriptor */
            Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),CABLE_DELIVERY_SYSTEM_DESCRIPTOR_TAG);
            ptr++;
            size++;
            Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),CABLE_DELIVERY_SYSTEM_DESCRIPTOR_LENGTH);
            ptr++;
            size++;

            /*Frequency */
            Value_To_Buffer_MSB_First(ptr,sizeof(ULONG),binarytobcd(delivery.network.cable.frequency));
            ptr+=sizeof(ULONG);
            size+=sizeof(ULONG);

            /* Res for future & FEC outer */
            Value_To_Buffer_MSB_First(ptr,sizeof(USHORT),delivery.network.cable.FEC_outer);
            ptr+=sizeof(USHORT);
            size+=sizeof(USHORT);

            /* modulation*/
            Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),delivery.network.cable.modulation);
            ptr+=sizeof(UBYTE);
            size+=sizeof(UBYTE);

            /* symbol_rate */
            Value_To_Buffer_MSB_First(ptr,sizeof(ULONG),((binarytobcd(delivery.network.cable.symbol_rate)<<4) | (delivery.network.cable.FEC_inner& 0x0F)));
            ptr+=sizeof(ULONG);
            size+=sizeof(ULONG);

            for (; loop_index <= (MAX_NUMBER_OF_CABLE_REGIONS - 1); loop_index++)
            {
                /* Add Cable Delivery Descriptor */
                Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),DT_PRIVATE_CABLE_DELIVERY_SYSTEM);
                ptr++;
                size++;
                Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),PVT_CABLE_DELIVERY_SYSTEM_DESCRIPTOR_LENGTH);
                ptr++;
                size++;

                /*Frequency */
                Value_To_Buffer_MSB_First(ptr,sizeof(ULONG),binarytobcd(delivery.network.cable.frequency));
                ptr+=sizeof(ULONG);
                size+=sizeof(ULONG);

                /* Res for future & FEC outer */
                Value_To_Buffer_MSB_First(ptr,sizeof(USHORT),delivery.network.cable.FEC_outer);
                ptr+=sizeof(USHORT);
                size+=sizeof(USHORT);

                /* modulation*/
                Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),delivery.network.cable.modulation);
                ptr+=sizeof(UBYTE);
                size+=sizeof(UBYTE);

                /* symbol_rate */
                Value_To_Buffer_MSB_First(ptr,sizeof(ULONG),((binarytobcd(delivery.network.cable.symbol_rate)<<4) | (delivery.network.cable.FEC_inner& 0x0F)));
                ptr+=sizeof(ULONG);
                size+=sizeof(ULONG);

                /* Descriptor SubTag - for regionsns */
                Value_To_Buffer_MSB_First(ptr, sizeof(USHORT), (1 << loop_index));
                ptr+=sizeof(USHORT);
                size+=sizeof(USHORT);
            }

            /* Add Service List Descriptor */
            /* Descriptor TAG */
            Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),SERVICE_LIST_DESCRIPTOR_TAG);
            ptr++;
            size++;

            /* Descriptor length */
            if (service_list_descriptor_length_ptr!=NULL)
            {
                service_list_descriptor_length_ptr[0] = (ptr - service_list_descriptor_length_ptr) - 21;
            }
            service_list_descriptor_length_ptr = ptr;
            ptr++;
            size++;

            }/*END else cable delivery */
        }
        prev_desc_index = curr_desc_index;
        /*Add service id.*/
        Value_To_Buffer_MSB_First(ptr,sizeof(USHORT),   mw_event.service_id);
        ptr+=2;
        size+=2;

        /* Add service type */
        Value_To_Buffer_MSB_First(ptr,sizeof(UBYTE),service_type);
        ptr++;
        size+=1;
    }

    service_list_descriptor_length_ptr[0] = (ptr - service_list_descriptor_length_ptr);

    transport_descriptors_length = (ptr - transport_descriptors_length_ptr);
    Value_To_Buffer_MSB_First(transport_descriptors_length_ptr,sizeof(USHORT),
        transport_descriptors_length);

    return (ptr - temp_ptr);
}


/*

1. Number of Trasnponders found during scan.
2. Delivery Descriptor for every transponder found during scan.
3. Service list in each transponder.(service ref & service type)

*/
/***********************************************************************************
 Function Name		:	FTA_BuildNIT_Other
 Description	    :	This function build the basic NIT header & calls the function
						FTA_BuildNITDescriptors() which will build the descriptors.
 Author			    :	Ravi Shankar
 Parameters			:	pointer to the section buffer.

 Return value		:	STATUS

************************************************************************************/
 STATUS FTA_BuildNIT_O(UBYTE *section,APPMGR_PLAYER_PARAMETER_DELIVERY_INFO delivery,APPMGR_MW_EVENT_REF mw_event)
{
    USHORT section_length = 0;

    /*This is a 12-bit field specifying the total length in bytes of the TS loops that follow,
    ending immediately before the first CRC-32 byte.*/
    USHORT transport_stream_loop_length = 0;
    UBYTE   *field = NULL;
    UBYTE   *section_length_ptr = NULL;
    UBYTE   *transport_stream_loop_length_ptr = NULL;
    USHORT nwId = 0;

    field = &(section[0]);
    field[0] = NIT_O_TABLE_ID;
    field++;
    section_length_ptr =field;
    /*section[1] & section[2] is used for section length with MSB first.*/
    field +=2;

        nwId = mw_event.original_network_id ;


    Value_To_Buffer_MSB_First(field,sizeof(USHORT),nwId);
    field +=2;

    Value_To_Buffer_MSB_First(field,sizeof(UBYTE),
        ((RESERVED_2 << 6) | (VERSION_NUMBER << 1) | CURRENT_NEXT_INDICATOR));
    field++;

    Value_To_Buffer_MSB_First(field,sizeof(UBYTE),SECTION_NUMBER);
    field++;

    Value_To_Buffer_MSB_First(field,sizeof(UBYTE),LAST_SECTION_NUMBER);
    field++;

    Value_To_Buffer_MSB_First(field,sizeof(USHORT),
        ((RESERVED_FUTURE_USE_2 << 12) | (NETWORK_DESCRIPTORS_LENGTH & 0x0FFF)));
    field +=2;

    /* skip the network descriptor.Usually it will be the network name.*/
    field += NETWORK_DESCRIPTORS_LENGTH;

    transport_stream_loop_length_ptr = field;
    /* Need to build from here.All the stuff with number of transponders & descriptors.*/
    field +=2;
    transport_stream_loop_length = FTA_BuildNITDescriptors(field,delivery,mw_event);

    Value_To_Buffer_MSB_First(transport_stream_loop_length_ptr,sizeof(USHORT),
        ((RESERVED_FUTURE_USE_3 << 12) | (transport_stream_loop_length & 0x0FFF)));

    section_length = 9 + NETWORK_DESCRIPTORS_LENGTH + transport_stream_loop_length + 4;/*CRC*/

    Value_To_Buffer_MSB_First(section_length_ptr,sizeof(USHORT),
    ( (SECTION_SYNTAX_INDICATOR<<15) | (RESERVED_FUTURE_USE_1<<14)
        | (RESERVED_1<<12) | (section_length&0x0FFF) )
    );

    return OK;
}
#endif

#endif /* #if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD)) */

/*END OF FILE*/

