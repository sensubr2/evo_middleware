#include "ndstypes.h"
#include "ca_meta.h"
#include "xtvtypes.h"
#ifdef MOR_PLATFORM 
#include "tv_core.h" /* added ony for definition of MW_MAX_PURCHASE_DATA_SIZE 
			needed in ca_psc.h (Yanor) */
#endif
#ifndef DSS_PLATFORM
#include "tv_core.h" /*making trouble here, unneeded - ilya*/
#include "ca_psc.h"
#endif


#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
  #include "dit282.h"
#elif defined(DVB_PLATFORM)
  #include "cahdiver.h"
#endif

#define	_GROUP_ID_      XDEBUG_G_HARM
#define	_FILE_NAME_     "castub.c"

						   
							   							

// This stub should be used by all platforms (DVB, DSS, MOR).
#ifndef VERIFIER_IMPLEMENTS_METACA_CONTROLFUNCTION
#ifndef LLT_DRM_OTT
int METACA_ControlFunction	(NDS_ULONG							context_handle,
							 NDS_ULONG							request_type,
							 const CAMETA_REQUEST_PARAMS	   *request_params)
{

#ifdef WIN32 
	context_handle = 0;
	request_type = 0;
	if (request_params->ecm_pid == 0) return 0;

#endif
	return(CAMETA_UNRECOG_REQ_TYPE);
}
#endif
#endif
#ifndef INC_VERIFIER
int METACA_ControlPacketReady (NDS_ULONG context_handle, NDS_ULONG request_id,
                               NDS_ULONG request_status,
                               NDS_BYTE *control_packet, int control_packet_length,
                               NDS_USHORT ecm_pid,
                               NDS_BYTE ecm_polarity,
                               NDS_BYTE *tag, int tag_length,
                               NDS_BYTE *index_info, int index_info_length)
                                {
#ifdef WIN32
	      context_handle = 0;
          request_id = 0;
          request_status = 0;
          *control_packet = 0;
          control_packet_length = 0;
          ecm_pid = 0;
          ecm_polarity = 0;
          *tag = 0;
		  tag_length = 0;
          *index_info = 0;
		  index_info_length = 0;
#endif

	return(X_OK);

}

int METACA_PrepareCW (NDS_ULONG context_handle,
                      NDS_BYTE *control_packet, int control_packet_length,
                      NDS_USHORT ecm_pid,
                      NDS_BYTE ecm_polarity,
                      NDS_BYTE *tag, int tag_length,
                      NDS_BYTE *index_info, int index_info_length)
                        {

#ifdef WIN32
		context_handle = 0;
        *control_packet = 0;
        control_packet_length = 0;
        ecm_pid = 0;
        ecm_polarity = 0;
        *tag = 0;
        tag_length = 0;
        *index_info = 0;  
        index_info_length = 0;
#endif

	  return(X_OK);
}

int METACA_ApplyCW (NDS_ULONG context_handle, NDS_BYTE *control_packet,
                    int control_packet_length, NDS_USHORT ecm_pid,
                    NDS_BYTE ecm_polarity,
                    NDS_BYTE *tag, int tag_length,
                    NDS_BYTE *index_info, int index_info_length,
                    int process_if_not_ready){

#ifdef WIN32
				context_handle = 0; 
                *control_packet = 0;
                control_packet_length = 0; 
                ecm_pid = 0;
                ecm_polarity = 0;
                *tag = 0;
                tag_length = 0;
                *index_info = 0; 
                index_info_length = 0;
                process_if_not_ready = 0;
#endif

	return(X_OK);
}

int METACA_RecordGetFixedData (NDS_ULONG x_connection,
                               NDS_ULONG context_handle,
							   NDS_BYTE *data, int *data_length){
#ifdef WIN32
			   x_connection = 0;
               context_handle = 0;
               *data = 0;
			   *data_length = 0;
#endif

	return(X_OK);
}

int METACA_PlayGiveFixedData (NDS_ULONG x_connection,
                              NDS_ULONG context_handle,
							  NDS_BYTE *data, int data_length,
                              NDS_BYTE *tag, int tag_length){

#ifdef WIN32  
			   x_connection = 0;
               context_handle = 0;
               *data = 0;
               data_length = 0;
               *tag = 0; 
               tag_length = 0;
#endif

	return(X_OK);
}

#ifdef MOR_PLATFORM 

extern NDS_STATUS XHDICA_SecondaryScramblingKey (NDS_ULONG x_connection,
                                                 NDS_BYTE operation,
                                                 NDS_BYTE* key_ptr)
{
#ifdef WIN32  
			   x_connection = 0;
               operation = 0;
               *key_ptr = 0;

#endif

	return X_OK;
}

#else /* Not MOR Platform */

#ifdef _WIN32
extern NDS_STATUS XHDICA_SecondaryScramblingKey (NDS_ULONG x_connection,
                                                 NDS_BYTE operation,
                                                 NDS_BYTE* key_ptr)
{
#ifdef WIN32  
			   x_connection = 0;
               operation = 0;
               *key_ptr = 0;

#endif

	return X_OK;
}
#endif

#endif /* MOR_PLATFORM */

#ifndef RASPTEST_LIB
/* This stub will be included only at the FS and PlayRec clear harmonizer libs*/
#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
NDS_STATUS DSSX_CwpArrived (NDS_ULONG x_connection,
							NDS_USHORT cwp_scid,
							NDS_BYTE *cwp_buf,
							NDS_ODDEVEN pack,
							NDS_BYTE *tag,
							int tag_length)

{
#ifdef WIN32  
				x_connection = 0;
				cwp_scid     = 0;
                *cwp_buf     = 0;
                pack         = ODD;
                *tag         = 0;
                tag_length   = 0;
#endif
	return 0;
}

#elif defined(DVB_PLATFORM)
/* This stub will be included only at the FS and PlayRec clear harmonizer libs*/
NDS_STATUS XCORECA_EcmReceived (NDS_ULONG x_connection,
                                XECM_MSG *ecm_msg,
                                NDS_ULONG hi_counter,
                                NDS_ULONG lo_counter)
{
#ifdef WIN32  
				x_connection = 0;
                hi_counter   = 0;
                lo_counter   = 0;
				if (ecm_msg->rcv_status == 0) return 0;
#endif
	return 0;
}

#endif /* DVB_PLATFORM */
#endif /* RASPTEST_LIB */


#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
NDS_STATUS DSSX_CapArrived(NDS_ULONG x_connection, NDS_BYTE *cap_buf)
{
#ifdef WIN32  
				x_connection = 0;
                *cap_buf = 0;
#endif
	return 0;
}

NDS_STATUS DSSX_SetCapHwInfo (int num_cap_buffers)
{
#ifdef WIN32 
    num_cap_buffers = 0;
#endif
	return 0;
}

NDS_STATUS DSSX_SetCwpHwInfo(int num_cwp_buffers)
{
#ifdef WIN32  
     num_cwp_buffers = 0;
#endif
	return 0;
}

NDS_STATUS DSSX_SetUartHwInfo(DSSX_UARTHWINFO *uart_hwinfo)
{
#ifdef WIN32 
     uart_hwinfo->hw_module_id = 0;
#endif

	return 0;
}

NDS_STATUS DSS_CamInserted (void)
{
	return 0;
}

NDS_STATUS DSS_CamRemoved (void)
{
	return 0;
}
#ifdef _WIN32
NDS_STATUS DSSX_SecondaryScramblingKey (NDS_ULONG x_connection,
                                        NDS_BYTE operation,
                                        NDS_BYTE* key_ptr)
{
#ifdef WIN32 
			   x_connection = 0;
               operation = 0;
               *key_ptr = 0;
#endif

	return X_OK;
}
#endif
#endif /* #if defined(A3_PLATFORM) || defined(DSS_PLATFORM) */

#else

typedef struct {
NDS_BYTE authentication;
NDS_BYTE signature;
NDS_BYTE encryption;
} RPSECURITY;

typedef struct {
NDS_BYTE *phone_no;
void *login_script;
char *username;
char *password;
char *host_server;
char *targetapp;
}RPCONNECTPARAMS;

NDS_STATUS ReturnPath_Connect (NDS_ULONG        *connection,
                               NDS_UBYTE        connect_type,
                               NDS_UBYTE        protocol_type,
                               RPCONNECTPARAMS  *params,
                               RPSECURITY       *security);
							   
NDS_STATUS ReturnPath_Send (NDS_ULONG   connection,
                            NDS_BYTE    *send_data,
                            NDS_USHORT  *length);
							
NDS_STATUS ReturnPath_Receive (NDS_ULONG    connection,
                               NDS_BYTE     *receive_data,
                               NDS_USHORT   *length,
                               NDS_USHORT timeout);
							   
NDS_STATUS ReturnPath_Disconnect(NDS_ULONG connection);	

/* Callback functions stubs */
NDS_STATUS ReturnPath_Connect (NDS_ULONG        *connection,
                               NDS_UBYTE        connect_type,
                               NDS_UBYTE        protocol_type,
                               RPCONNECTPARAMS  *params,
                               RPSECURITY       *security)
{
#ifdef WIN32
			   *connection = 0;
               connect_type = 0;
               protocol_type = 0;
               params->host_server = "";
               security->authentication = 0;
#endif

    return(0);
}

NDS_STATUS ReturnPath_Send (NDS_ULONG   connection,
                            NDS_BYTE    *send_data,
                            NDS_USHORT  *length)
{
#ifdef WIN32  
				connection = 0;
                *send_data = 0;
                *length = 0;
#endif

    return(0);
}

NDS_STATUS ReturnPath_Receive (NDS_ULONG    connection,
                               NDS_BYTE     *receive_data,
                               NDS_USHORT   *length,
                               NDS_USHORT timeout)
{
#ifdef WIN32 
			   connection = 0;
               *receive_data = 0;
               *length = 0;
               timeout = 0;
#endif

   return(0);
}

NDS_STATUS ReturnPath_Disconnect(NDS_ULONG connection)
{
#ifdef WIN32 
			   connection = 0;
#endif
    
    return(0);
}
#ifdef MOR_PLATFORM
extern NDS_STATUS XHDICA_SecondaryScramblingKey (NDS_ULONG x_connection,
                                                 NDS_BYTE operation,
                                                 NDS_BYTE* key_ptr)
{
#ifdef WIN32  
			   x_connection = 0;
               operation = 0;
               *key_ptr = 0;

#endif

	return X_OK;
}
#endif /* MOR_PLATFORM */

#endif // #ifndef INC_VERIFIER


