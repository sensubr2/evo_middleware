/*
  Copyright (c) CISCO VIDEO TECHNOLOGY LTD.
  P R O P R I E T A R Y  & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/** @addtogroup abr_src abr_src
 * @{
 */
/**
 *
 * @file   ms_ts_util.c
 * @author ashok jain
 * @date   Monday 4th July,2016 
 *
 * @brief
 *
 *
/* #undef XDEBUG_CONFIG_COMPILE_LEVEL
#define XDEBUG_CONFIG_COMPILE_LEVEL 7  */
   
/* system include files */
#include <string.h>    /* for using the 'memset' function */

/* project include files */
#include "ms_xdebug.h"
#include "ms_ts_utils.h"
#include "ABR.h"
#include "dvb.h"


/***************************************************************************** \
\Definitions								    
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PES_UTILS_FILE_ID, "TS_UTILS");

/*----------------------------------------------------------------------------------------*/
PUBFUNC int MSTSUTILS_Packetizer( char *buffIn, int length,  char *buffOut,bool isFirstPac,uint16_t pid_used)
{
    /*The TS packet we are generating will be very simple. If a PES is starting here,
      there will an adaptation field there, with RAI=1. So rest 182 bytes will have
      data. The next packet(s), will have 4 bytes TS headers and then data. Now, if the
      data available is not sufficient to fill the packet, we will increase adaptation field length
      and then stuff it is with 0xFF.*/
    
    XDEBUG_DEFINE_FUNC_INFO("MSTSUTILS_Packetizer");
    char ts_packet[PACKET_SIZE];
    int length_to_be_written = length;
    bool is_first_packet = isFirstPac;
    int scrambling_control = 0;
    static int contin_counter = 0;
    int adaptation_control = 0;
    int isPayload_available = 0;
    int numPackets = 0;
    char *buffer = buffIn;
    /*This indicates that we need more than 1 TS packet*/

    XDEBUG_TRACE1_1("Dummy Pid Used for Generating PMT used, same PID %x used for TS packetization", pid_used);
    while(length_to_be_written > 0)
    {		
	memset(ts_packet,'\0',PACKET_SIZE);
	ts_packet[0] = 0x47;

	ts_packet[1] = (pid_used & 0xFF00) >> 8;
	ts_packet[2] = pid_used & 0x00FF;
		
	if( contin_counter == 0xf )
	{
	    contin_counter = 0x0;
	}
	else
	{
	    contin_counter++;
	}
	if( is_first_packet == true )
	{
	    ts_packet[1] = 0x40;  /*Set PUSI as 1, and last 5 bits as 1*/
	    ts_packet[1] = ts_packet[1] | ((pid_used & 0xFF00) >> 8);
	    adaptation_control = 1;
	    isPayload_available = 1;
	    ts_packet[3] = ((scrambling_control << 8) | (contin_counter & 0xF)| (adaptation_control << 5 ) | ( isPayload_available << 4));
	    ts_packet[4] = 0x1; /*Only one byte adaptation field will be followed by this.*/
	    ts_packet[5] = 0x40; /*Only setting RAI*/
	    /*This means we have enough data to fill in this packet*/
	    if( length >= 182)
	    {
		memcpy((ts_packet+6),buffIn,182);
		length_to_be_written -= 182;
		buffer = buffIn + 182;
	    }
	    else
	    {	
		/*This is very fishy, where we have a PES, which is not good enough to fit even the whole TS packet
		  So now, what we will do is, we will set increase the adaptation field length to whatever it takes*/
		int numBytestobePadded = (182 - length_to_be_written);
		ts_packet[4] = (ts_packet[4] + numBytestobePadded);
				
		memset(&ts_packet[6],0xFF,numBytestobePadded);
		memcpy((ts_packet+6+(numBytestobePadded)),buffIn,length);		

		length_to_be_written = 0;
		buffer = buffIn + length;
	    }
	    is_first_packet = false; 
	}
	else
	{

	    if( length_to_be_written >= 184 )
	    {
		/*This will be payload only packet*/
		adaptation_control = 0x0;
		isPayload_available = 0x1;
		ts_packet[3] = ((scrambling_control << 8) | (contin_counter & 0xF)| (adaptation_control << 5 ) | ( isPayload_available << 4));
		memcpy((ts_packet+4),(buffIn + (length - length_to_be_written)),184);
		length_to_be_written -= 184;
	    }
	    else
	    {

		/*This is the case, where we are reaching end of PES, and thus, we have to be smart. if the size of PES
		  left is 183, no point having adaptation field, because, for adaptation field, we need at least two bytes, one length of adaptation field
		  and then adaptation field. So if it 183 bytes, left to be packetized, we will simply set last byte as 0xFF*/
		if( length_to_be_written == 183 )
		{
		    adaptation_control = 0x0;
		    isPayload_available = 0x1;
		    ts_packet[3] = ((scrambling_control << 8) | (contin_counter & 0xF)| (adaptation_control << 5 ) | ( isPayload_available << 4));
		    memcpy((ts_packet+4),(buffIn + (length - length_to_be_written)),183);
		    ts_packet[187] = 0xFF;
		    length_to_be_written = 0;
		}
		else
		{
		    adaptation_control = 0x1;
		    isPayload_available = 0x1;
		    ts_packet[3] = ((scrambling_control << 8) | (contin_counter & 0xF)| (adaptation_control << 5 ) | ( isPayload_available << 4));
		    ts_packet[4] = ( 183 -length_to_be_written );/* So whatever is left, will be adaptation field*/
		    ts_packet[5] = 0x0; /*Making sure that all the flags are reset.*/
		    memset((ts_packet+6),0xFF,(182-length_to_be_written));
		    /*Now copy rest of the content*/
			memcpy((ts_packet+5 + (unsigned char)ts_packet[4]), (buffIn + (length - length_to_be_written)) ,length_to_be_written);
		    length_to_be_written = 0;
		}
	    }
	}
	memcpy(buffOut + numPackets*PACKET_SIZE,ts_packet,PACKET_SIZE);/*Todo-avoid addional memcopy*/
		
	numPackets++;	
    }
    return numPackets;
}

#define TEMP_BUFFER_SIZE 3008 // 16 ts packets
/*
*	ES bytes + 14 bytes pes header + 16*4 ts header bytes
*	ES bytes copy per cycle 184*16 => 2944 except one.
*	For first 2944 - 14 - 2 = 2928
*	bytescopied = 0;
*	while(lengthIn > 0){
*	if (lengthIn > 2944) ->{ lengthIn = lengthIn -2944; memcpy(buffer+14, buffin, 2944);
*	TSbufferOffeset = tspacket(buffer,14+2944,buffout) }
*	bytescopied += 2944;
*	else 
*	if (bytescopied > 0)
*	memcpy(buffer,buffIn+bytescopied,lengthIn); 
*	TSbufferOffeset=tspacket(buffer,14+2944,buffout)
*	bytescopied += lengthIn;
*	else 
*	memcpy(buffer+14,buffIn,lengthIn); 
*	bytescopied=tspacket(buffer,lengthIn,buffout)
*/

PUBFUNC XULONG MSTSUTILS_ProcessBuffer(char *buffIn, int lengthIn,int64_t  ptsIn,  char *buffOut, uint16_t pid_used,XBOOL is_pts_used, XBOOL is_secure)
{
    /*What this function will do is that read a configurable amount of data from file, convert to
      audio PES. Once the same is done, if will the PES to next function, which will packetize to TS.
      Please note, since soft muxing of audio PES getting done, all the PES has to be bounded*/
    XDEBUG_DEFINE_FUNC_INFO("MSTSUTILS_ProcessBuffer");
    char buffer[TEMP_BUFFER_SIZE];
    memset(buffer,'\0',TEMP_BUFFER_SIZE);
    PES_PREFIX 			*p_pes_prefix;	/* needed in case pes header should be added  */   
    PES_CONTENT_DESCRIPTION   	 content_description;
    char                         pes_packet_title[255];
    int  			 num_bytes_in_pes_packet = 0;
    XULONG   tsDataLength = 0;
    int bytes_copied = 0;
    int bytesOffsetinTSBuffer = 0;

    content_description.stream_type 		       = MS_COMPONENT_AUDIO;
    content_description.data_length 		       = lengthIn;
    content_description.is_VC1 			       	   = XFALSE;
    content_description.should_add_vc1_sequence_header = XFALSE;
    content_description.video_height 		       = 0;
    content_description.video_width 		       = 0;
    content_description.p_extra_data      		   = NULL;
    content_description.extra_data_length 		   = 0;	
    content_description.is_secure                      = is_secure;

    p_pes_prefix = PES_UTILS_GetHeader(&content_description,
				       ptsIn,
					       is_pts_used,
				       XTRUE,
				       XFALSE,
				       MAX_BYTES_IN_PES_PACKET,
				       &num_bytes_in_pes_packet);

    sprintf(pes_packet_title, " ---- PES HEADER ----");
    MSUTILS_PrintPacket(pes_packet_title,
			(char*)p_pes_prefix->buffer,					      
			p_pes_prefix->size);
		
    memcpy(buffer,p_pes_prefix->buffer,p_pes_prefix->size);
    while(lengthIn > 0)
    {			
	XDEBUG_TRACE1_1("lengthIn_else = %ld",lengthIn);

	if (lengthIn > 2944)
	{				
	    if(bytes_copied == 0)
	    {
		XDEBUG_TRACE1_0("bytes_copied_if == 0");
				
		memcpy(buffer+p_pes_prefix->size,buffIn,2928);
		bytes_copied += 2928;
		tsDataLength = MSTSUTILS_Packetizer(buffer,(bytes_copied+p_pes_prefix->size),buffOut,true,pid_used);	
		lengthIn -= 2928;
	    }
	    else
	    {
		XDEBUG_TRACE1_1("bytes_copied > 0 bytes_copied=%d",bytes_copied);			
		memcpy(buffer,buffIn+bytes_copied,2944);
		bytes_copied += 2944;
		tsDataLength = MSTSUTILS_Packetizer(buffer,2944,buffOut+bytesOffsetinTSBuffer,false,pid_used);	
		lengthIn -= 2944;
	    }							
	}
	else 
	{				
	    if(bytes_copied == 0)
	    {
		XDEBUG_TRACE1_1("bytes_copied_else == 0 bytes_copied=%d",bytes_copied);					
		memcpy(buffer+p_pes_prefix->size,buffIn,lengthIn);		
		tsDataLength = MSTSUTILS_Packetizer(buffer,(lengthIn+p_pes_prefix->size),buffOut,true,pid_used);											
	    }
	    else
	    {
		XDEBUG_TRACE1_1("bytes_copied_else > 0 bytes_copied=%d",bytes_copied);				
		memcpy(buffer,buffIn+bytes_copied,lengthIn);		
		tsDataLength = MSTSUTILS_Packetizer(buffer,lengthIn,buffOut+bytesOffsetinTSBuffer,false,pid_used);						
	    }
	    bytes_copied += lengthIn;
	    lengthIn = 0;			
	}
	XDEBUG_TRACE1_1("processBuffer-out tsDataLength=%ld", tsDataLength);
	bytesOffsetinTSBuffer += (tsDataLength*188);
    }		
		
    XDEBUG_TRACE1_1("processBuffer-out bytesOffsetinTSBuffer=%ld", bytesOffsetinTSBuffer);
		
    return bytesOffsetinTSBuffer;	
}

PUBFUNC XULONG MSTSUTILS_RestampAllPidsInTs(char *p_ts_data, uint32_t data_length, uint16_t restamp_pid)
{
    XULONG number_of_packets=0;
    XULONG idx = 0;
    uint16_t pid=0;
   
    uint16_t pid_in_ts=0;
   
    XDEBUG_DEFINE_FUNC_INFO("MSTSUTILS_RestampPIDinTS");
    XDEBUG_TRACE1_2("PID is used to Restamp TS  %u, Data Lenth data_length %u ",restamp_pid,data_length);

    /*The method only does the restamping of TS data  */
    MS_ASSERT((data_length % 188) == 0);

    while(idx < data_length)   
    {
	if(p_ts_data[idx] == 0x47)
	{
	    /*If packet is PAT, we shouldn't restamp, skip */
	    pid = ((p_ts_data[idx+1] & 0x1F) << 8) | (p_ts_data[idx+2] && 0xFF);
	    XDEBUG_TRACE1_1("PID in TS %x ",pid);
	    if(0x0000 ==  pid) 
	    {
		XDEBUG_TRACE1_1("It is a PAT pid at idx %d ",idx);
		idx=idx+188;
		continue;
	    }

	    /*if packet is PMT we shoudn't restamp skip,(The packet is PMT) */
	    if(p_ts_data[idx+5] == 0x02)
	    {
		XDEBUG_TRACE1_1("It is a PMT pid at idx %d ",idx);
		idx=idx+188;
		number_of_packets ++;
		continue;
	    }

	    if(!pid_in_ts)
	    {
		pid_in_ts = ((p_ts_data[idx+1] & 0x1F) << 8)|(p_ts_data[idx+2] & 0xFF);
		XDEBUG_TRACE1_1("PID in Actual TS %x ",pid_in_ts); 
		if(pid_in_ts == restamp_pid )
		{
		    XDEBUG_TRACE1_0("Pid is used in the TS and Restamp Pid is same No need to Restamp");
		    break;
		}

	    }

	    /*Restamp the PID for audio data*/
	    p_ts_data[idx+1] = p_ts_data[idx+1] & 0xE0;
	    p_ts_data[idx+1] = p_ts_data[idx+1]| ((restamp_pid & 0xFF00 )>>8);
	    p_ts_data[idx+2] = (restamp_pid & 0x00FF );
	    idx=idx+188;
	    number_of_packets ++;

	}
         
    }

    XDEBUG_TRACE1_2("Total number of packets  %u, Number of Packets Restamped %u ",data_length/188,number_of_packets);
    return number_of_packets;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Analses the PMT and Adds Alternate audio info in PMT
 * @pre
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void MSTSUTILS_AddAltAudioToPMT(char *p_pmt, int pmt_length, MS_ALTERNATE_AUDIO_INFO *alt_audio) 
{
    XDEBUG_DEFINE_FUNC_INFO("MSTSUTILS_AddAltAudioToPMT");
    unsigned short   pmt_section_length = 0;
    char        *p_pmt_section;
    
    /* Alternate Audio */
    char     l_pmt_buff[PAT_PMT_BUFFER_MAX_SIZE];
    XULONG   l_pmt_length;
    char     audio[188];
    int idx = 0;
    uint8_t adaptation_field_control = 0;
    uint8_t adaptation_field_length = 0;

    /* figure out if there's adaptation field (AF) before PMT data and skip it */
    /*  01 . no adaptation field, payload only, */
    /*  10 . adaptation field only, no payload, */
    /*  11 . adaptation field followed by payload, */
    /*  00 - RESERVED for future use [9] */

    adaptation_field_control = ((uint8_t)p_pmt[3] & 0x30) >> 4;
    XDEBUG_TRACE1_1("adaptation field control is: %d", adaptation_field_control);

    if (adaptation_field_control == 0x01)
    {
        XDEBUG_TRACE1_0("no adaptation field, using adaptation_field_length of 0");
    }
    else if (adaptation_field_control == 0x02)
    {
        adaptation_field_length = (uint8_t) p_pmt[4];
        XDEBUG_ERR1_1("adaptation field only, adaptation_field_length = %d PMT will be wrong", adaptation_field_length);
    }   
    else if (adaptation_field_control == 0x03)
    {
        adaptation_field_length = (uint8_t) p_pmt[4];
        XDEBUG_TRACE1_1("adaptation field + payload , adaptation_field_length = %u", adaptation_field_length);
    }   
    else if (adaptation_field_control == 0x00)
    {
        XDEBUG_ERR1_0("should not happen, reseved for future case");
    }

    /* PMT section is at 5 bytes from the start or at 5 bytes + adaptation filed bytes + 1 byte for adaptation field length */
    size_t pmt_section_offset =  (adaptation_field_length > 0)? (adaptation_field_length + PMT_SECTION_OFFSET + 1):PMT_SECTION_OFFSET;

    p_pmt_section = (char*)(p_pmt + pmt_section_offset);
    pmt_section_length = (unsigned short)((unsigned char)p_pmt_section[2] + 3);/*p_pmt_section is of type signed char
                                                                                 this causes an issue when p_pmt_section[2] is greater than 127.*/

    /*Copy to the local buffer */
    l_pmt_length = pmt_length;
    memcpy(l_pmt_buff,p_pmt,l_pmt_length);
    char *ptr_to_pmt_section = &p_pmt[PMT_SECTION_OFFSET];            
    /*Alternate Audio */
    memset(audio,0,188);
    
    /*section length */
    uint32_t section_length = 0;
    uint32_t bytes_from_section_length = 0;

    /*section length */
    //uint32_t section_length = 0;
    //uint32_t bytes_from_section_length = 0;
    section_length = ((ptr_to_pmt_section[1] & 0x0F) << 8);
    section_length |= ptr_to_pmt_section[2];            
    XDEBUG_TRACE1_1("section length ( must be max 1021) = %d", section_length);
                
    /*program info length:*/
    uint32_t program_info_length = 0;
    bytes_from_section_length = bytes_from_section_length +7;
            
    program_info_length = ((ptr_to_pmt_section[10] & 0x0F) << 8);
    program_info_length |= ptr_to_pmt_section[11];            
    XDEBUG_TRACE1_1("program_info_length = %d", program_info_length);
    bytes_from_section_length += 2;

    bytes_from_section_length+=program_info_length;
                
    /*ES related information. */
    char *p_es_info = &ptr_to_pmt_section[12 + program_info_length];
    char *p_start_of_es_info = &ptr_to_pmt_section[12 + program_info_length ];
    uint32_t bytes_used_for_ES_analysis = 0;
    
    XDEBUG_TRACE1_2("bytes_from_section_length = %d remaining bytes = %d", bytes_from_section_length, section_length - bytes_from_section_length);            
    uint32_t es_information_length = section_length - bytes_from_section_length - 4/*CRC data in RPCHOF format, 4 bytes*/;            
    XDEBUG_TRACE1_1("elementary stream related info is %d bytes", es_information_length);
                
    uint32_t es_number = 0;
    /*when bytes_used_for_ES_analysis == es_information_length we stop.*/


/*   PMT Example
     >packet length is 79
     2 B0 4C  0 F0 C9   0  0 E6 94 F0  6  5  4 47 41 39 34 *1B 
     E6 94 F0 19 11  1 FF 28  4 4D 40 1E 3F  E  3 C0 1E 46 
     97  0 E9  7 10 83  A 41 85  2 41  F E6 95 F0 16  A  4 
     65 6E 67  0  E  3 C0  1 40 97  0 E9  7 10 83  A 40 85 
     2 40 28  F  7 68 
*/           

    int audio_length=0;
    uint16_t max_pid=0; /*Max is used as reference to generate alternate Audio Pids*/
    int pid_idx=0;

    while (bytes_used_for_ES_analysis < es_information_length)
    {
        uint32_t stream_type = p_es_info[0];
        uint16_t es_pid = 0;
        uint32_t es_info_len = 0;
                    
        es_pid = ((p_es_info[1] & 0x001F) << 8);
        es_pid |= (p_es_info[2] & 0x00FF);  

                
        if(max_pid == 0)
        {
            max_pid = es_pid;
        }
        else
        {
            if(es_pid > max_pid)
            {
                max_pid = es_pid; /*Max Pid is always used as reference */
            }
                    
        }
        pid_idx ++;
                                    
        es_info_len = ((p_es_info[3] & 0x0000000F) << 8);
        es_info_len |= (p_es_info[4] & 0x000000FF);            
                            
        XDEBUG_TRACE1_5("for ES %u, stream_type = %d = %#x ES PID = %u = %#x", es_number, stream_type, stream_type, es_pid, es_pid);
        XDEBUG_TRACE1_2("for ES %u, ES info length = %u", es_number, es_info_len);
                    
        /* parse only for HLS : Audio AAC-ADTS and video H264. */
        if (0x0F == stream_type)
        {
            /* Copy The The Stream Block here  case we go with approach using existing Audio*/
            memcpy(audio,p_es_info+3,es_info_len+2);
            audio_length = es_info_len;     
                    
        }
        else if (0x1B == stream_type)
        {
            XDEBUG_TRACE1_4("Video Data; stream_type %u,es_number %d ,es_info_len %d, PID 0x%x", stream_type, es_number,es_info_len,es_pid);
        }
        /*This won't come as it is private date */
        else if (0x06 == stream_type)
        {
            XDEBUG_TRACE1_3("Private Data Will be Subtitble I think; stream_type %u,es_number %d ,es_info_len %d", stream_type, es_number,es_info_len);
        }
        else
        {
            /* TODO parse other stream types : Take these from the dvb.h file in CORE. */
            MS_ASSERT(false && "stream types parsing is not completely implemented");
        }
    
        bytes_used_for_ES_analysis += (5 + es_info_len);
        p_es_info += (5 + es_info_len);
        XDEBUG_TRACE1_1("bytes_used_for_ES_analysis = %u", bytes_used_for_ES_analysis);
        es_number += 1;
                
    }

    XDEBUG_TRACE1_1(" the number for components in main TS %d ", pid_idx);
    XDEBUG_TRACE1_1(" The Alternate Audio Reference pid_id %x ", max_pid);
    /*Adding Audio Stream to PMT */
    {
        int bytes_added=0;
                
        /*Loop for the number of Audio streams  */
        for(idx=0;idx < alt_audio->num_components; idx++)
        {

            XDEBUG_TRACE1_4(" selectionProperties %x,StreamID %x ,lang %s dvb stream type 0x%x", 
                            alt_audio->audio_detail[idx].selection_properties, alt_audio->audio_detail[idx].stream_id, 
                            alt_audio->audio_detail[idx].lang,alt_audio->audio_detail[idx].dvb_stream_type);
                    
            /*Adding the audio streams which is not present in the main TS */
            if(!(alt_audio->audio_detail[idx].selection_properties & ABR_MEDIA_SELECTION_DEFAULT ) )    
            {

                uint32_t audio_pid = 0; 
                /*Generating unique Audio PID which is not main ts */
                /*0x0020-0x1FFA PID range for ES PID's */
                if((max_pid > 0) && ((max_pid > 0x0020 && max_pid < 0x1FFFA )))
                {
                    audio_pid = max_pid + 1;
                    max_pid = audio_pid;
                }

                /*Audio TAG */
                XDEBUG_TRACE1_1("adding DVB stream type 0x%x to PMT", alt_audio->audio_detail[idx].dvb_stream_type);
                p_es_info[0] = alt_audio->audio_detail[idx].dvb_stream_type;
                p_es_info[1] = (audio_pid & 0xFF00) >> 8;
                p_es_info[2] = audio_pid & 0x00FF;

                alt_audio->audio_detail[idx].dummy_audio_pid = audio_pid & 0x1FFFFFF;

                XDEBUG_TRACE1_1(" Dummy Audio_Pid %x", alt_audio->audio_detail[idx].dummy_audio_pid);
                        

                memcpy(&p_es_info[3],audio,audio_length+2);
                XDEBUG_TRACE1_1("Alternate Audio from Refresh Streams  = %s", alt_audio->audio_detail[idx].lang);

                /*Copy the Audio Language we got from RefreshStreams*/
                memcpy(&p_es_info[7],alt_audio->audio_detail[idx].lang,MS_ISO_639_2B_LANG_SIZE);
                bytes_used_for_ES_analysis +=(5 + audio_length );   
                bytes_added=audio_length + 5;
                pmt_section_length = pmt_section_length + bytes_added;

                /*Move the pointer to hold the next Audio info*/
                p_es_info=p_es_info+ audio_length + 5 ;
                es_number++;
            }
        }
    }
    /*Need to modify the section Length */
    ptr_to_pmt_section[1]=0x00;
    ptr_to_pmt_section[2]=pmt_section_length;
            
    XDEBUG_TRACE1_2("number of components in this PMT = %u, modified pmt_section_length %d", es_number,pmt_section_length);


    /*Need to calculate the New CRC to raise with CORE */
    XULONG  section_crc;

    char *orig_crc = NULL;

    CalculateCrc(ptr_to_pmt_section, pmt_section_length-4, &section_crc);

    orig_crc = l_pmt_buff + 8 + section_length - 4; 
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    XDEBUG_TRACE1_0("Original CRC is");
    int i;
    for ( i = 0; i< 4; i++)
    {    
        XDEBUG_TRACE1_1("%02X ", (orig_crc[i] & 0x00FF));
    }
#endif 
    XDEBUG_TRACE1_0("New CRC is");
    XDEBUG_TRACE1_1("%x ", (section_crc));
            
    StoreCrc(ptr_to_pmt_section,pmt_section_length-4,section_crc);                  
}
/*---------------------------------------------------------------------------*/
PUBFUNC const char* MSTSUTILS_TSPacketizationOperationToString(_in_ TS_PACKETIZATION_OP_TYPE op)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSTSUTILS_TSPacketizationOperationToString");

    switch (op)
    {
	case E_TS_PACKETIZATION_OP_MAKE_TS:
	    return "E_TS_PACKETIZATION_OP_MAKE_TS";	
    }  
}

/* This function may be enhanced to return CODEC profiles and levels 
   and also to indicate that the parsing was not conclusive and the value returned is 
   indicative */
/*---------------------------------------------------------------------------*/
PUBFUNC MS_COMPONENT_ENCODING_TYPE MSTSUTILS_CodecValueToMsStreamType(const char *codec_value)
{
    XDEBUG_DEFINE_FUNC_INFO("CodecValueToMsStreamType");
    
    MS_COMPONENT_ENCODING_TYPE ms_component_type = MS_COMPONENT_ENC_TYPE_INVALID; 
    
    XDEBUG_TRACE1_1("codec value=%s", codec_value);


    /* This implementation is based on IETF RFC 6381.
       This is the parsing logic: 
       Each codec value is a string which containts multiple elements. 
       String elements are separated by "."    
       First element is made up of the first 4 characters. It indicates the "namespace".   
       The interpretation of the second element depends on the first. For mp4a, mp4v and mp4s
       the second element is the hexadecimal representation of the MP4 Registration Authority
       ObjectTypeIndication (OTI), as specified in [MP4RA] and [MP41]
       (including amendments). One of the OTI values for 'mp4a' is 40 (identifying MPEG-4 audio).
       For this value, the third element identifies the audio
       ObjectTypeIndication (OTI) as defined in [MP4A] (including amendments), expressed as a decimal number.
    */

    /* This if else ladder checks for most commonly found types first; start with mpeg4 audio */
    if (strncmp(codec_value, "mp4a", 4) == 0)
    {
        /* The following values are handled now: 
           mp4a.66            - MPEG-2 AAC MAIN
           mp4a.67            - MPEG-2 AAC LC
           mp4a.68            - MPEG-2 AAC SSR
           mp4a.69            - MPEG-2 extension to MPEG-1
           mp4a.6B            - MPEG-1 audio
           mp4a.40.2          - MPEG-4 AAC LC
           mp4a.40.5          - MPEG-4 HE-AAC v1 (AAC LC + SBR) 
           mp4a.40.29         - MPEG-4 HE-AAC v2 (AAC LC + SBR + PS)  
           mp4a.a5 OR mp4a.A5 - AC3 audio
           mp4a.a6 OR mp4a.A6 - Enhanced AC3 audio
           any other  - generic AAC ADTS audio is chosen.
        */

        XDEBUG_TRACE1_0("Found Mpeg 4 audio type namespace. Going to check for codec type now...");

        /* Now check for the exact encoding type: Leaving "mp4a." i.e. 5 characters
           and checking from the 6th */
        const char *p_second_elemnt = &codec_value[5];        

        if (strncmp(p_second_elemnt, "66", 2) == 0)
        {
            XDEBUG_TRACE1_0("Found mpeg2 AAC Main audio");
            ms_component_type = MS_COMPONENT_ENC_AUDIO_AAC_ADTS;
        }
        else if (strncmp(p_second_elemnt, "67", 2) == 0)
        {
            XDEBUG_TRACE1_0("Found mpeg2 AAC LC audio");
            ms_component_type = MS_COMPONENT_ENC_AUDIO_AAC_ADTS;
        }
        else if (strncmp(p_second_elemnt, "68", 2) == 0)
        {
            XDEBUG_TRACE1_0("Found mpeg2 AAC SSR audio");
            ms_component_type = MS_COMPONENT_ENC_AUDIO_AAC_ADTS;
        }
        else if (strncmp(p_second_elemnt, "69", 2) == 0)
        {
            XDEBUG_TRACE1_0("Found mpeg2 extension to mpeg-1 audio");
            ms_component_type = MS_COMPONENT_ENC_AUDIO_MPEG_ISO;
        }
        else if ((strncmp(p_second_elemnt, "6B", 2) == 0) || (strncmp(p_second_elemnt, "6b", 2) == 0))
        {
            XDEBUG_TRACE1_0("Found mpeg-1 audio");
            ms_component_type = MS_COMPONENT_ENC_AUDIO_MPEG_ISO;
        }
        else if (strncmp(p_second_elemnt, "40.2", 4) == 0)
        {
            XDEBUG_TRACE1_0("Found mpeg-4 AAC LC type");
            ms_component_type = MS_COMPONENT_ENC_AUDIO_AAC_LOAS;
        }
        else if (strncmp(p_second_elemnt, "40.5", 4) == 0)
        {
            XDEBUG_TRACE1_0("Found mpeg-4 HE AAC v1 ( AAC LC + SBR)");
            ms_component_type = MS_COMPONENT_ENC_AUDIO_AAC_LOAS;
        }
        else if (strncmp(p_second_elemnt, "40.29", 5) == 0)
        {
            XDEBUG_TRACE1_0("Found mpeg-4 HE AAC v2 ( AAC LC + SBR +PS)");
            ms_component_type = MS_COMPONENT_ENC_AUDIO_AAC_LOAS;
        }
        else if ((strncmp(p_second_elemnt, "A5", 2) == 0) || (strncmp(p_second_elemnt, "a5", 2) == 0))
        {
            XDEBUG_TRACE1_0("Found AC3 audio");
            ms_component_type = MS_COMPONENT_ENC_AUDIO_AC3;
        }
        else if ((strncmp(p_second_elemnt, "A6", 2) == 0) || (strncmp(p_second_elemnt, "a6", 2) == 0))
        {
            XDEBUG_TRACE1_0("Found E-AC3 audio");
            ms_component_type = MS_COMPONENT_ENC_AUDIO_AC3_PLUS;
        }
        else
        {
            XDEBUG_WARN1_0("Unrecognised mpeg4 audio type, choosing AAC");
            ms_component_type = MS_COMPONENT_ENC_AUDIO_AAC_ADTS;
        }   
    }
    /* check for AVC video */
    else if ((strncmp(codec_value, "avc1", 4) == 0) || (strncmp(codec_value, "avc3", 4) == 0))   
    {
        /*  The values can be 
            avc1.42E0xx - H.264 Baseline
            avc1.4D40xx - H.264 Main
            avc1.6400xx - H.264 High */
        XDEBUG_TRACE1_0("Found AVC VIDEO type");
        ms_component_type = MS_COMPONENT_ENC_VIDEO_MPEG4;
    }
    /* check for HEVC video */
    else if ((strncmp(codec_value, "hev1", 4) == 0) || (strncmp(codec_value, "hvc1", 4) == 0))   
    {
        XDEBUG_TRACE1_0("Found HEVC VIDEO type");
        ms_component_type = MS_COMPONENT_ENC_VIDEO_HEVC;
    }
    else
    {
        /* Some codec type for which this code needs to be extended */
        MS_ASSERT_ZERO("Unexpeted first element, please add parsing for this type!!");
    }
    return ms_component_type;
}
/*---------------------------------------------------------------------------*/
PUBFUNC uint8_t MSTSUTILS_MsStreamTypeToDVBStreamType(MS_COMPONENT_ENCODING_TYPE ms_stream_type)
{
    XDEBUG_DEFINE_FUNC_INFO("MSTSUTILS_MsStreamTypeToDVBStreamType");
    uint8_t mpeg_es_type = 0;
    
    switch(ms_stream_type)  
    {
    case MS_COMPONENT_ENC_TYPE_INVALID:
        MS_ASSERT_ZERO("Invalid encoding type passed.");
        break;
    case MS_COMPONENT_ENC_VIDEO_MPEG1:
        mpeg_es_type = MPEG_1_VIDEO;
        break;
    case MS_COMPONENT_ENC_VIDEO_MPEG2:
        mpeg_es_type = MPEG_2_VIDEO;
        break;
    case MS_COMPONENT_ENC_VIDEO_MPEG4:
        mpeg_es_type = MPEG_4_VIDEO;
        break;
    case MS_COMPONENT_ENC_VIDEO_MPEG4_P2:
        mpeg_es_type = MPEG_4_PART2_VIDEO;
        break;
    case MS_COMPONENT_ENC_VIDEO_VC1:
        /* This is not there in DVB.h file yet; 
           It should be added when there's a requirement to signal it in PMT */
        mpeg_es_type = 0xEA; 
        break;
    case MS_COMPONENT_ENC_VIDEO_HEVC:
        mpeg_es_type = HEVC_VIDEO;
        break;
    case MS_COMPONENT_ENC_VIDEO_LAST:
        MS_ASSERT_ZERO("Invalid encoding type (MS_COMPONENT_ENC_VIDEO_LAST) passed.");
        break;
    case MS_COMPONENT_ENC_AUDIO_MPEG_ISO:
        mpeg_es_type = MPEG_1_AUDIO;
        break;
    case MS_COMPONENT_ENC_AUDIO_AAC_ADTS:
        mpeg_es_type = MPEG_2_AAC_AUDIO;
        break;
    case MS_COMPONENT_ENC_AUDIO_AAC_LOAS:
        mpeg_es_type = MPEG_4_AAC_AUDIO;
        break;
    case MS_COMPONENT_ENC_AUDIO_AC3:
        mpeg_es_type = DT_AC3_DVB_AUDIO_STREAM; /* 0x6A */
        break;
    case MS_COMPONENT_ENC_AUDIO_DTS:
        /* This is not there in DVB.h file yet; 
           It should be added when there's a requirement to signal it in PMT */
        mpeg_es_type = 0x82; 
        break;
    case MS_COMPONENT_ENC_AUDIO_AC3_PLUS:
        mpeg_es_type = DT_AC3_PLUS_DVB_AUDIO_STREAM; 
        break;
    case MS_COMPONENT_ENC_AUDIO_DOLBY_TRUE_HD:
        /* This is not there in DVB.h file yet; 
           It should be added when there's a requirement to signal it in PMT */
        mpeg_es_type = 0x83; 
        break;
    case MS_COMPONENT_ENC_AUDIO_WMA9:
    case MS_COMPONENT_ENC_AUDIO_WMA_PRO:
        MS_ASSERT_ZERO("WMA audio is not handled here");
        mpeg_es_type = 0x0; 
        break;
    case MS_COMPONENT_ENC_AUDIO_PCM:
        /* This is not there in DVB.h file yet; 
           It should be added when there's a requirement to signal it in PMT */
        mpeg_es_type = 0x80; 
        break;
    case MS_COMPONENT_ENC_SUBTITLE_SRT:
    case MS_COMPONENT_ENC_SUBS_TTML:
    case MS_COMPONENT_ENC_SUBS_SRT:
        XDEBUG_WARN1_0("Chosing 0x06 (STREAM_PRIVATE_DATA) for subtitles");
        mpeg_es_type = STREAM_PRIVATE_DATA; 
        break;
    case MS_COMPONENT_ENC_AUDIO_ANY:
        MS_ASSERT_ZERO("audio type ANY is not handled here");
        mpeg_es_type = 0x0; 
        break;
    case MS_COMPONENT_ENC_TYPE_LAST:
        MS_ASSERT_ZERO("MS_COMPONENT_ENC_TYPE_LAST is not handled here");
        mpeg_es_type = 0x0; 
        break;
    }
    XDEBUG_TRACE1_2("Converted MS type %d to DVB type 0x%x", ms_stream_type, mpeg_es_type);
    return mpeg_es_type;
}
/*---------------------------------------------------------------------------*/
#ifdef MS_RESTAMP_PID_IN_TS_FOR_HLS 
PUBFUNC void MSTSUTILS_RestampRemappedPidsInTs(char *p_writeable_data, uint32_t data_length, remapped_pid *ts_remap_info)
{
    XDEBUG_DEFINE_FUNC_INFO("MSTSUTILS_RestampRemappedPidsInTs");
    size_t offset = 0;
    uint32_t i = 0;
    uint32_t input_pid = 0;
    uint32_t result_pid = 0;
    uint32_t pid = 0;

    for (i = 0, offset = 0; offset < data_length ; offset += 188, i++)
    {
        /* clear loop vars */
        input_pid = 0;
        result_pid = 0;
        pid = 0;
            
        /* read the pid */ 
        pid = 0;
        /* set higher 5 bits and then set lower 8 bits */ 
        pid |= ((p_writeable_data[offset+1] << 8) & 0x00001F00);
        pid |= (p_writeable_data[offset+2] & 0x000000FF);

        /* dont bomb the debug file.
           XDEBUG_TRACE1_3("for packet # %i pid is = %u =%#x", i, pid, pid); */ 

        input_pid = pid;

        /* see if this PID is being remapped as audio - at index 0 */
        if((ts_remap_info[REMAP_PID_TYPE_AUDIO].from_pid == input_pid) && (ts_remap_info[REMAP_PID_TYPE_AUDIO].remap_this_pid))
        {
            result_pid = ts_remap_info[REMAP_PID_TYPE_AUDIO].to_pid;           
        }
        /* see if this PID is being remapped as video - at index 1 */
        else if((ts_remap_info[REMAP_PID_TYPE_VIDEO].from_pid == input_pid) && (ts_remap_info[REMAP_PID_TYPE_VIDEO].remap_this_pid))
        {
            result_pid = ts_remap_info[REMAP_PID_TYPE_VIDEO].to_pid;           
        }
        /*check if need to set new pid */ 
        if (result_pid != 0)
        {
            /* higher 5 bits: first turn them off and then set the 5 bits from the result pid */
            p_writeable_data[offset+1] &= 0x000000E0;
            p_writeable_data[offset+1] |= ((result_pid & 0x00001F00) >> 8);
            /* now lower 8 bits  */ 
            p_writeable_data[offset+2] = 0;
            p_writeable_data[offset+2] |= (result_pid & 0x000000FF);

            /* read the pid and print again. */
            /*  don't bomb the debug file.
                pid = 0;
                pid |= ((p_writeable_data[offset+1] << 8) & 0x00001F00);
                pid |= (p_writeable_data[offset+2] & 0x000000FF);
                XDEBUG_TRACE1_3("for packet # %i pid is now = %u =%#x", i, pid, pid); */
        }
    } 
}

PUBFUNC void MSTSUTILS_ParsePMT(char *p_pmt, pmt_info *p_parsed_pmt)
{
    XDEBUG_DEFINE_FUNC_INFO("MSTSUTILS_ParsePMT");
    XDEBUG_TRACE1_0("starting the PMT analysis");
            
    /* sanity checks:  TS sync byte */ 
    XDEBUG_TRACE1_1("TS header is: %#x", p_pmt[0]);
            
    /* see if PUSI bit is set */ 
    XDEBUG_TRACE1_1("PUSI bit (must be 1 for start of section): %d", (p_pmt[1] & 0x40)>>6);

    /* print the PMT pid here. */ 
    uint32_t pmt_pid = 0;
    pmt_pid |= ((p_pmt[1] & 0x0000001F) << 8);
    pmt_pid |= (p_pmt[2] & 0x000000FF);            
    XDEBUG_TRACE1_2("pmt_pid = %d = %#x", pmt_pid, pmt_pid);
    p_parsed_pmt->pmt_pid = pmt_pid;

	uint8_t adaptation_field_control = 0;
	uint8_t adaptation_field_length = 0;
	adaptation_field_control = ((uint8_t)p_pmt[3] & 0x30) >> 4;
	XDEBUG_TRACE1_1("adaptation field control is: %d", adaptation_field_control);

    /* figure out if there's adaptation field (AF) before PMT data and skip it */
    /*  01 . no adaptation field, payload only, */
    /*  10 . adaptation field only, no payload, */
    /*  11 . adaptation field followed by payload, */
    /*  00 - RESERVED for future use [9] */
          
	if (adaptation_field_control == 0x01)
	{
		XDEBUG_TRACE1_0("no adaptation field, using adaptation_field_length of 0");
	}
	else if (adaptation_field_control == 0x02)
	{
		adaptation_field_length = (uint8_t) p_pmt[4];
		XDEBUG_TRACE1_1("adaptation field only, adaptation_field_length = %d but skipping PMT analysis", adaptation_field_length);
		return;
	}	
	else if (adaptation_field_control == 0x03)
	{
		adaptation_field_length = (uint8_t) p_pmt[4];
		XDEBUG_TRACE1_1("adaptation field + payload , adaptation_field_length = %u skipping to PMT analysis", adaptation_field_length);
	}	
	else if (adaptation_field_control == 0x00)
	{
		XDEBUG_ERR1_0("should not happen, reseved for future case");
	}

	p_parsed_pmt->adaptation_field_length = adaptation_field_length;

	/* PMT section is at 5 bytes from the start or at 5 bytes + adaptation filed bytes + 1 byte for adaptation field length */
	size_t pmt_section_offset =  (adaptation_field_length > 0)? (adaptation_field_length + PMT_SECTION_OFFSET + 1): PMT_SECTION_OFFSET;

	XDEBUG_TRACE1_1("accessing PMT section at offset = %u", pmt_section_offset);
	XDEBUG_TRACE1_1("PMT section remaining bytes = %u", 188 - pmt_section_offset);


    MSUTILS_PrintPacket("PMT section being analysed",
			(char*)&p_pmt[pmt_section_offset],					      
			188 - pmt_section_offset);

    /* for easier access to section data. */
    char *ptr_to_pmt_section = &p_pmt[pmt_section_offset];            
    XDEBUG_TRACE1_1("table id ( must be 0x2 for PMT) = %#.2x", ptr_to_pmt_section[0]);
            
    /* section length */
    uint32_t section_length = 0;
    uint32_t bytes_from_section_length = 0;
    section_length = ((ptr_to_pmt_section[1] & 0x0F) << 8);
    section_length |= ptr_to_pmt_section[2];            
    XDEBUG_TRACE1_1("section length ( must be max 1021) = %d", section_length);
    p_parsed_pmt->section_len = section_length;
                       
    /* program number: */ 
    uint32_t program_number = 0;
    program_number = ((ptr_to_pmt_section[3]) << 8);
    program_number |= ptr_to_pmt_section[4];            
    XDEBUG_TRACE1_1("program number = %d", program_number);
    bytes_from_section_length += 2; 
    p_parsed_pmt->program_num = program_number;
            
    /* version number: */
    uint32_t version_number = 0;
    version_number = (ptr_to_pmt_section[5] & 0x0000003E > 1);                        
    XDEBUG_TRACE1_1("version_number = %d", version_number);
    bytes_from_section_length += 1;
    p_parsed_pmt->pmt_version = version_number;
            
    /* current_next_indicator: */
    bool current_next_indicator = false;
    current_next_indicator = ((ptr_to_pmt_section[5]) & 0x01 );                        
    XDEBUG_TRACE1_1("current_next_indicator = %s (current is good)", current_next_indicator?"current":"next");
            
    /* section number: */
    uint32_t section_number = 0;
    section_number = ptr_to_pmt_section[6];                        
    XDEBUG_TRACE1_1("section_number (must be 0)= %d", section_number);
    bytes_from_section_length += 1;
            
    /* last_section_number: */
    uint32_t last_section_number = 0;
    last_section_number = ptr_to_pmt_section[7];                        
    XDEBUG_TRACE1_1("last_section_number (must be 0)  = %d", last_section_number);
    bytes_from_section_length += 1;
            
    /* PCR PID: */
    uint32_t pcr_pid = 0;
    pcr_pid |= ((ptr_to_pmt_section[8] & 0x0000001F) << 8);
    pcr_pid |= (ptr_to_pmt_section[9] & 0x000000FF);            
    XDEBUG_TRACE1_2("pcr_pid usually same as video PID = %d = %#x", pcr_pid, pcr_pid);
    bytes_from_section_length += 2;
    p_parsed_pmt->pcr_pid = pcr_pid;
            
    /* program info length: */
    uint32_t program_info_length = 0;
    program_info_length = ((ptr_to_pmt_section[10] & 0x0F) << 8);
    program_info_length |= ptr_to_pmt_section[11];            
    XDEBUG_TRACE1_1("program_info_length = %d", program_info_length);
    bytes_from_section_length += 2;
            
    /* program information parsin is not yet implemented, so skip that */
    bytes_from_section_length+=program_info_length;
            
    /* ES related information. */
    char *p_es_info = &ptr_to_pmt_section[12 + program_info_length];
    char *p_start_of_es_info = &ptr_to_pmt_section[12 + program_info_length];
    uint32_t bytes_used_for_ES_analysis = 0;
    XDEBUG_TRACE1_2("bytes_from_section_length = %d remaining bytes = %d", bytes_from_section_length, section_length - bytes_from_section_length);            
    uint32_t es_information_length = section_length - bytes_from_section_length - 4; /*CRC data in RPCHOF format, 4 bytes*/           
    XDEBUG_TRACE1_1("elementary stream related info is %d bytes", es_information_length);
            
    uint32_t es_number = 0;

    /* when bytes_used_for_ES_analysis == es_information_length we stop. */
    int audio_length=0;
    int pid_idx=0;

    while (bytes_used_for_ES_analysis < es_information_length)
    {
        p_es_info += bytes_used_for_ES_analysis;             
        uint32_t stream_type = p_es_info[0];
        uint32_t ES_pid = 0;
        uint32_t ES_info_len = 0;
                
        ES_pid = ((p_es_info[1] & 0x0000001F) << 8);
        ES_pid |= (p_es_info[2] & 0x000000FF);            
                                
        ES_info_len = ((p_es_info[3] & 0x0000000F) << 8);
        ES_info_len |= (p_es_info[4] & 0x000000FF);            
                        
        XDEBUG_TRACE1_5("for ES %u, stream_type = %d = %#x ES PID = %u = %#x", es_number, stream_type, stream_type, ES_pid, ES_pid);
        XDEBUG_TRACE1_2("for ES %u, ES info length = %u", es_number, ES_info_len);
                
        /* Note that HLS stream types are usually : Audio AAC-ADTS and video H264. */
        if ((MPEG_2_AAC_AUDIO == stream_type) || (MPEG_4_AUDIO == stream_type) || (MPEG_4_AAC_AUDIO == stream_type))
        {
            uint32_t audio_tracks_found = p_parsed_pmt->num_audio_langs;
            strcpy(p_parsed_pmt->audio_streams[audio_tracks_found].audio_language, "ISO 639 Language Descriptor parsing TBD");
            p_parsed_pmt->audio_streams[audio_tracks_found].audio_pid = ES_pid;        
            p_parsed_pmt->audio_streams[audio_tracks_found].audio_stream_type = stream_type;
            p_parsed_pmt->num_audio_langs += 1;        

        }
        else if ((MPEG_4_VIDEO == stream_type) || (MPEG_4_PART2_VIDEO == stream_type) || (HEVC_VIDEO == stream_type))
        {
            p_parsed_pmt->video_pid = ES_pid;
            p_parsed_pmt->video_stream_type = stream_type;
        }
        else
        {
            /* TODO parse other stream types : Take these from the dvb.h file in CORE. */
            MS_ASSERT(false && "stream types parsing is not completely implemented");
        }
                        
        bytes_used_for_ES_analysis += (5 + ES_info_len);
        es_number += 1;
            
    }
    p_parsed_pmt->num_components = es_number;
    XDEBUG_TRACE1_1("number of components in this PMT = %u", es_number);
        
    /* store the CRC here for reference. */
    MS_ASSERT((bytes_used_for_ES_analysis == es_information_length) && "looks like some bytes are skipped in ES information.");
    char *p_crc_section = p_start_of_es_info + es_information_length; 
    memcpy(p_parsed_pmt->crc, p_crc_section, 4);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    XDEBUG_TRACE1_0("the CRC is:");
    size_t i;
    for (i = 0; i< 4; i++)
    {    
        XDEBUG_TRACE1_1("%02X ", (p_parsed_pmt->crc[i] & 0x00FF));
    }
#endif 
}
#endif /* MS_RESTAMP_PID_IN_TS_FOR_HLS */

