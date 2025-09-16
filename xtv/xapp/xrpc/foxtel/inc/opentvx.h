/*  This file is intended for use of RPC Generation purpose only, and contains only some of the content of the full OPENTVX.h file */

#ifndef __OPTVX_H__
#define __OPTVX_H__

#include <stddef.h>

/* for Foxtel from coreportingcommon.h */

#define SVC_TYPE_ALL            0xffff
#define DIGITAL_TV_SVC          0x01
#define DIGITAL_RADIO_SVC       0x02
#define TELETEXT_SVC            0x04
#define NVOD_REF_SVC            0x08
#define NVOD_TIME_SHIFTED_SVC   0x10
#define VIDEO_INSET_SVC         0x20
#define INTERACTIVE_SVC         0x40
#define IEPG_DATA_SVC           0x80
#define DATA_CAROUSEL_SVC       0x100
#define MOSAIC_SVC              0x200  /* DVB mosaic 0x06 */
#define GENERIC_INTERACTIVE_SVC 0x400
#define HD_NVOD_REF_SVC         0x800  /* CR2019924 */
#define HD_NVOD_TIME_SHIFTED_SVC    0x1000  /* CR2019924 */  
#define HD_VIDEO_SVC                0x2000  /* CR2019924 */
#define HD_GENERIC_INTERACTIVE_SVC  0X4000  /* CR2020299 */


#define     OTV_MAX_FILE_NAME_LENGTH            15  
#define		ILLEGAL_HANDLE 0
#define     ASTRA_SVL_ID   2
#define     MAX_FS_PROCESS                      5
#define     MAX_SI_NAME 32
#define     MAX_TEXT_NAME 256
#define    MAX_DVB_NAME		32
#define     MAX_DVB_TEXT   40
#define		OTV_WORLD_READ_WRITE_PERMISSION		0x300
#define		PPV_EVENT 		    0x400

#define O_PIPE_NAME_MAX		64

typedef signed char     int8;
typedef signed short	int16;
typedef signed long		int32;

typedef unsigned char	u_int8;
typedef unsigned short	u_int16;
typedef unsigned long	u_int32;

// typedef u_int32			handle_t; /* was closed*/
typedef unsigned long 	far_size_t;


typedef unsigned int o_sky_tag;       /* was changed*/

typedef	u_int32	date_t;

typedef u_int16	ot_mode;

typedef u_int16 o_handle;

typedef o_handle o_svl_handle;

typedef void *o_svl_tag;

//  only in SKy typedef	u_int32						module_handle_t;
//  only in SKy typedef u_int32						module_version_t;
//  only in SKy typedef u_int32						module_size_t;

typedef unsigned short	 hash_handle;

// only in Sky typedef	hash_handle			shandle_t;
// only in Sky typedef hash_handle	carousel_handle;

typedef u_int32 	application_id_t;
typedef u_int32 	producer_id_t;



typedef u_int32		ot_uid;
typedef int32		av_stream;

typedef u_int32 o_pipe_tag_t;
typedef hash_handle		program_h;		/* program connection handle */
typedef o_handle record_h;

typedef struct  _carousel_id_t {
	producer_id_t		producer;
	application_id_t	application;
} carousel_id_t;


//union optv_message_info {
//	char	c[8];
//	short	s[4];
//	long	l[2];
//	void*	vfp[2];
//};


union optv_message_info {
	char	c[8];
	short	s[4];
	long	l[2];
};

typedef struct _optv_message
{
#ifndef XAPP
//	u_int16					class, type;
#else
	u_int16					xclass, type;
#endif
	union optv_message_info	info;
} optv_message;

//typedef struct _optv_message
//{
//	u_int16					class_, type;
//	union optv_message_info	info;
//} optv_message;



typedef struct _o_time {
	long standard;
	unsigned long msec;
} o_time; /* OpenTV time */

typedef struct _o_time_in {
	long seconds;
	unsigned long msec;
} o_time_in;    /* Time intervel */



typedef struct _time_o{
  int32 	standard;	/* seconds from Jan 1, 00:00:00, 1970 GMT
				   NOTE: this field could be negative */
  u_int32 	msec;	/* extra millisecond field for more accurate use
			   NOTE: This field is always positive!!
			   so actual offset is
			   standard + msec */
} time_o;  				/* structure of OpenTV Time */



typedef struct _o_tm{
	int16 tm_msec;	/* milliseconds after second (NEW)
					   (0, 999)
					*/
	int16 tm_sec;
	                /* seconds after the minute (0, 59)
					   NOTE: no leap seconds
					*/

	int16 tm_min;		/* minutes after the hour	(0, 59)	*/
	int16 tm_hour;	/* hours since midnight		(0, 23)	*/
	int16 tm_mday;	/* day of the month			(1, 31) */
	int16 tm_mon;		/* months since Jan			(0, 11) */
	int16 tm_year;	/* years since 1900		  			*/
	int16 tm_wday;	/* days since Sunday		(0, 6)	*/
	int16 tm_yday;	/* days since Jan 1			(0, 365)*/

	int16 tm_isdt;	/* Daylight Saving Time Flag,
					   0 - no;
					   > 0 - yes;
					   < 0 - not-known
					*/
} o_tm;

typedef struct _time_in{
  int32 seconds;
  u_int32  msec;	/* NOTE this field is always POSITIVE */
} time_in;				/* Structure of opentv time interval */

typedef struct  _o_svl_info{
    size_t max_nb_entries;
    date_t expiration;
    ot_mode permissions;
    u_int16 list_id;
    char name[OTV_MAX_FILE_NAME_LENGTH+1];
}  o_svl_info;


typedef struct _secure_attb{
/****** JU@NDS ******/
//	charF	prod_name, appl_name;      
	char*	prod_name;
	char*   appl_name;
	ot_uid	prodid;
	ot_uid applid;
	date_t	expiration_date; 
	u_int32	authorization_flags;
	size_t	file_limits;
	size_t	file_usage;
} secure_attb;


typedef enum  _o_si_cond{
    /* for si library and service list */
    O_SI_BAD_HANDLE_TYPE = -5,
    O_SI_OBJECT_NON_AVAILABLE = -4,    
    O_SI_OUT_OF_HANDLE = -3,    
    O_SI_OUT_OF_MEMORY = -2,
    O_SI_OBJECT_BAD_HANDLE = -1,


    O_SI_OBJECT_FIND_RETRY_NOW,
    O_SI_OBJECT_FIND_RETRY_LATER,
    
    O_SI_OBJECT_TRANSITION,
    O_SI_OBJECT_NEW_VERSION,
    O_SI_OBJECT_AVAILABLE,


    /* for service list only */
    O_SI_OBJECT_NOT_FOUND,
    O_SI_OBJECT_NOT_ACCESSIBLE,
    O_SI_OBJECT_OUT_OF_BOUNDS,
    O_SI_HANDLE_ADDED,
    O_SI_HANDLE_REMOVED,

    O_SI_ACTUAL_NIT_CHANGED = 100,    
    O_SI_ACTUAL_SDT_CHANGED = 101,
    O_PSI_PAT_TSID_CHANGED  = 102
} o_si_cond;


/* only Sky typedef enum _o_dvb_handle_state{
    O_DVB_BAD_HANDLE_TYPE = -5,
    O_DVB_OBJECT_NON_AVAILABLE = -4,
    O_DVB_OUT_OF_HANDLE = -3,
    O_DVB_OUT_OF_MEMORY = -2,
    O_DVB_OBJECT_BAD_HANDLE = -1,

    O_DVB_OBJECT_FIND_RETRY_NOW = 0,
    O_DVB_OBJECT_TRANSITION = 2,
    O_DVB_OBJECT_NEW_VERSION = 3,
    O_DVB_OBJECT_AVAILABLE = 4,

    O_DVB_OBJECT_NOT_FOUND,
    O_DVB_OBJECT_NOT_ACCESSIBLE,
    O_DVB_OBJECT_OUT_OF_BOUNDS,
    O_DVB_HANDLE_ADDED,
    O_DVB_HANDLE_REMOVED,

    O_DVB_ACTUAL_NIT_CHANGED = 100,
    O_DVB_ACTUAL_SDT_CHANGED = 101
} o_dvb_handle_state;  */

typedef enum  _o_svl_error_cond{
    O_SVL_ENTRY_CANNOT_INSERT = -5,
    O_SVL_BAD_ARGUMENT = -4,
    O_SVL_ENTRY_NOT_FOUND = -3,
    O_SVL_ENTRY_NON_AVAILABLE = -2,
    O_SVL_ENTRY_NOT_ACCESSIBLE = -1,
    O_SVL_ENTRY_FOUND = 0
}  o_svl_error_cond;

/* keep this for backward compatibility */
/* equal to o_svl_program_info          */
typedef struct  _o_svl_service_info {
    u_int32 svl_service_flags;
    u_int16 service_id;
    u_int16 transport_stream_id;
    u_int16 original_network_id;
    u_int16 channel_key;
}  o_svl_service_info;

typedef struct  _event_ref_t{
    unsigned short channel_key;
    unsigned short event_id;
}  event_ref_t; 

typedef struct  _sky_dvb_svc_info_t {
    unsigned short svc_type;
    unsigned short logical_channel_id;
    unsigned short service_key;
    unsigned char grid_flags;
    unsigned char service_flags;
    unsigned char SKEVT_depth_6h;
    unsigned char main_genre;
    unsigned char owning_CMS;
    unsigned char sub_upgradable;
    char service_name[MAX_DVB_NAME + 1];
    char provider_name[MAX_DVB_NAME + 1];
    char extended_svc_info[MAX_TEXT_NAME + 1];
}  sky_dvb_svc_info_t;


/* Sky state */
typedef enum _o_sky_cond{
O_SKY_BAD_HANDLE_TYPE = 995, 
O_SKY_OBJECT_NON_AVAILABLE,
O_SKY_OUT_OF_HANDLE,
O_SKY_OUT_OF_MEMORY,
O_SKY_OBJECT_BAD_HANDLE,
O_SKY_OBJECT_FIND_RETRY_NOW,
O_SKY_OBJECT_TRANSITION = 1002,
O_SKY_OBJECT_NEW_VERSION,
O_SKY_OBJECT_AVAILABLE,
O_SKY_OBJECT_NOT_FOUND,
O_SKY_OBJECT_NOT_ACCESSIBLE,
O_SKY_OBJECT_OUT_OF_BOUNDS,
O_SKY_HANDLE_ADDED,
O_SKY_HANDLE_REMOVED,
O_SKY_MEL_APPEAR,
O_SKY_MEL_CHANGE,
O_SKY_MEL_DISAPPEAR,
O_SKY_TSL_IS_CORRECT,
O_SKY_TSL_IS_NOT_CORRECT,
O_SKY_FULL_SCAN_ABORTED
} o_sky_cond;

typedef struct  _o_sky_handle_info
{
   o_handle handle;
   o_sky_cond state;
}  o_sky_handle_info;

typedef struct _o_si_handle_info {
    o_handle handle;
    o_si_cond state;
} o_si_handle_info;

typedef struct _full_event_ref_t{
	event_ref_t event_ref;  /* channel key & event ID */
	time_o      start_time;
} full_event_ref_t;


typedef struct _sky_event_info_t
{
   time_o 		start_time;
   time_in		duration;
   time_in		buying_window_start;
   time_in		buying_window_end;
   unsigned long 	flags;
   unsigned short 	dth_window_price;
   unsigned short 	telephone_code;
   unsigned short	fecm_bundle_id;
   unsigned short	video_inset_svc_key;
   unsigned char 	genre;
   unsigned char 	parental_rating;
   unsigned char	ca_flags;
   char 		short_event_name [MAX_DVB_TEXT+1];
   char 		visual_information_name [MAX_TEXT_NAME+1];
}  sky_event_info_t;

typedef struct _event_timing {
   time_o  event_start_time;
   time_in event_duration;
   u_int8  event_flags;
}  event_timing;

typedef struct _o_dvb_event_info {
   u_int16 original_network_id;
   u_int16 transport_stream_id;
   u_int16 service_id;
   u_int16 event_id;
   
   event_timing timing;
}  o_dvb_event_info;


typedef enum _o_stream_t
{
	UNDEF_T = 0, VIDEO_T, AUDIO_T, SUBTITLE_T, TELETEXT_T,
	MODULE_T, PURE_DATA_T, DVBST_T, 
	MPEG_AUDIO_T, 		/* Core 2.0 */
	AC3_AUDIO_T, 		/* Core 2.0 */
	WINK_T,
	STREAM_T_END_MARK	/* End marker */
} o_stream_t;

typedef struct _o_track_info_t 
{
	unsigned long	tag;
	o_stream_t		type;
	unsigned char	isdefault;
} o_track_info_t;

typedef void (*o_si_notify_fct )/* \XRPC_CB */ (o_si_cond cond, o_handle handle,void *private_ );
typedef void (* xsi_notify_fct) /* \XRPC_CB */(o_sky_cond cond, o_handle handle, o_sky_tag tag, u_int8 object_type, u_int16 skest_tid_ext);


typedef struct _ns_service_t
{
	u_int16		onid, tsid, svcid;
} ns_service_t;


/****************************/
/* Service list operations  */
/****************************/

void o_time_get( time_o *time /* \XRPC  IN OUT */);

void o_time_to_gmt_tm(time_o *standardtime /* \XRPC  IN */, o_tm *gm_time /* \XRPC  IN OUT */);
void o_time_to_local_tm(time_o *standardtime/* \XRPC  IN */, o_tm *lc_time/* \XRPC  IN OUT */);

int  o_time_from_gmt_tm(time_o *otv_time /*\XRPC  IN OUT */, o_tm *gmt_time /* \XRPC  IN */);
int  o_time_from_local_tm(time_o *otv_time /*\XRPC  IN OUT */, o_tm *lc_time/* \XRPC  IN */);


o_handle o_si_client_register( o_si_notify_fct notify /* \XRPC  CALLBACK(5)*/ , int nhandle );

o_handle o_xsi_client_register (xsi_notify_fct notify /* \XRPC  CALLBACK(5)*/ , size_t n_handles);

o_si_cond o_svl_get_num_services(o_svl_handle svl_handle ,int *nb_services /* \XRPC  OUT */);



o_si_cond o_svl_retrieve_by_id(o_handle client_handle, u_int16 list_id,
    o_svl_tag tag , ot_mode permissions, date_t expiration,
    o_si_handle_info *app_handle_and_state /* \XRPC  OUT */);



 o_si_cond o_svl_retrieve_by_name(o_handle client_handle, char *name /* \XRPC  IN SIZENULL */,
    o_svl_tag tag, ot_mode permissions, date_t expiration,
    o_si_handle_info *app_handle_and_state /* \XRPC  IN OUT */);


o_si_cond o_svl_find_ids(o_svl_handle svl_handle,
    u_int16 id1, u_int16 id2,
    u_int16 id3, int *svc_index /* \XRPC  OUT */);

 
o_si_cond o_svl_get_service_info(o_svl_handle svl_handle,
    int svc_index,o_svl_service_info *svc_info /* \XRPC  IN OUT */, 
    void *private_data /* \XRPC  IN */, size_t *data_length /* \XRPC  IN OUT */,
    o_svl_error_cond *error /* \XRPC  OUT */);


 o_si_cond o_svl_get_channel(o_svl_handle svl_handle, int svc_index,
    u_int16 *ch_key /* \XRPC  OUT */, o_svl_error_cond *error/* \XRPC  OUT */);

 o_si_cond o_svl_find_channel(o_svl_handle svl_handle,
    u_int16 ch_key, int *svc_index /* \XRPC  OUT */ );



 o_si_cond o_sky_service_get_info (o_handle            svl_handle,
                                         int                 idx,
                                         sky_dvb_svc_info_t* sinfo /* \XRPC  IN OUT */,
                                         o_svl_error_cond*   error /* \XRPC  OUT */);

 o_sky_cond o_sky_event_get_info (o_handle          sky_event_handle,
                                        sky_event_info_t* info /* \XRPC  IN OUT */);



 o_si_cond o_sky_service_request_event (o_handle           svl_handle,
                                              int                svc_idx,
                                              time_in *interval /*\XRPC  IN */,
                                              time_o*            time /*\XRPC  IN */,
                                              int                next,
                                              o_sky_handle_info* event /* \XRPC  IN OUT */,
                                              o_sky_tag          tag);


 o_si_cond O_SKY_service_request_event (o_handle           svl_handle,
                                              int                svc_idx,
                                              time_in *interval /*\XRPC  IN */,
                                              time_o*            time /*\XRPC  IN */,
                                              int                next,
                                              o_sky_handle_info* event /* \XRPC IN OUT */,
                                              o_sky_tag          tag);



 int o_sky_get_event_ref (o_handle     sky_event_handle,
                                event_ref_t* event/* \XRPC  IN OUT */);

 void o_si_handle_free (o_handle handle);

 void o_sky_object_free_handle (o_handle sky_handle);


 o_si_cond o_sky_get_epg_data_svc (o_handle svl_handle, int*     index /* \XRPC IN OUT */ );

 o_si_cond O_SKY_get_EPG_data_svc (o_handle svl_handle, int*     index /* \XRPC IN OUT */ );

 int o_current_service_get_ids(ns_service_t *service /* \XRPC IN OUT */ );

/* functions for NVOD from BSkyB IEPG-Ocode API - Draft 15.00
(OTV-BEO15-D) I didn't find declaration of this function in the code of Foxtel
 */

 o_sky_cond o_sky_nvod_get_ref_event (o_handle ts_event_handle, o_sky_handle_info *ref_event  /* \XRPC IN OUT */, o_sky_tag tag);
#endif

