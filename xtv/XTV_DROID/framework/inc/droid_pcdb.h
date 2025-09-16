#ifndef DROID_PCDB
#define DROID_PCDB
#ifdef XTVSER_FEATURE_PCDB

#include "pcdbif_ext.h"
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdbif_rmd.h"
#include "xtvtypes.h"
#include "x37_ctlg_proj.h"


typedef struct PCDB_PARAMBAG_STRUCT_{
	int 							no_of_params;
	PCDB_PARAM_TYPE				 	param_type[5];
	XUCHAR						 	*str[5];
	XULONG							intval[5];
	int							 	numsort;
	PCDB_SORT_FIELD 			 	sortfield [2];//PCDB_MAX_SORT_CRITERIA :3
	PCDB_SORT_ORDER 			 	sortorder[2];
	PCDB_PARAMETER_MATH_OPERATOR 	mathop[5];
	PCDB_PARAMETER_LOGIC_OPERATOR   logicop[5];
	XBOOL 						 	isuniqtitle;
	XBOOL 						 	isrelscorecal;
	int 						 	stringtype;
	PCDB_PARAM_TYPE       			comp_types[2];
}PCDB_PARAMBAG_STRUCT;

typedef struct PCDB_STRUCT_VALIDATION_{
	PCDB_PARAM_TYPE				 	param_type;
	XUCHAR						 	*str;
	int 							int_val;
	PCDB_PARAMETER_MATH_OPERATOR 	mathop;
	PCDB_PARAMETER_LOGIC_OPERATOR   logicop;
	int							 	numsort;
	PCDB_SORT_FIELD 			 	sortfield [2];//PCDB_MAX_SORT_CRITERIA :3
	PCDB_SORT_ORDER 			 	sortorder[2];
	
	
}PCDB_STRUCT_VALIDATION;

typedef struct PCDB_STRUCT_UPDATE_CALLBACK_{
	int numprogram_added;
	int programids_added[50];	

	int numprogram_updated;
	int programids_updated[100];
	int numproperties_updated;
	int updated_properties[100];

	int numprogram_deleted;
	int programids_deleted[50];
	
}	PCDB_STRUCT_UPDATE_CALLBACK;

#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
typedef struct PCDB_STRUCT_TRANSCODEUPDATE_CALLBACK_{
	
	int rec_numprogram_added;            //num of recorded programs for which transcoded entries have been added
	int rec_programids_added[10];        //List of distinct recorded entries added	
	int transcode_numprogram_added[10];  //transcode_numprogram_added[0] is the total transcoded entries added for transcode_programids_added[0][0]
	int transcode_programids_added[10][10]; //progid -transcode ids array
	
	int rec_numprogram_updated;		 //num of recorded programs for which transcoded entries have been updated
	int rec_programids_updated[10]; //List of distinct recorded entries updated
	int transcode_programids_updated[10][50];//programid and property (for a aprticular recorded id the list of transocde props updated)
	int transcode_numproperties_updated[10]; // transcode_numproperties_updated[0] is total updated propperties for transcode_programids_updated[0][0] that is for a particular rec id
	int transcode_updated_properties[50][10];// property and the transcode ids.
	int transcode_numids_updated[10];	 //transcode_numids_updated[0] is the total transcoded entries updated for a property transcode_updated_properties[0][0]
	int distinct_propsupdated; //number of distict properties updated

	int rec_numprogram_deleted;				 //num of recorded programs for which transcoded entries have been deleted
	int rec_programids_deleted[10];			//List of distinct recorded entries deleted
	int transcode_numprogram_deleted[10];	 //transcode_numprogram_deleted[0] is the total transcoded entries added for transcode_programids_deleted[0][0]
	int transcode_programids_deleted[10][10];//progid -transcode ids array
}	PCDB_STRUCT_TRANSCODEUPDATE_CALLBACK;

typedef struct transcode_event_info_
{

	XULONG trans_progid;
	XULONG trans_book_stat;
	XULONG trans_profile_id;
	XULONG trans_size;
	XULONG trans_suspend_reason;
	XULONG trans_error_reason;
	XULONG trans_book_time;
	XULONG trans_list_position;
	XULONG trans_resume_order;
	XULONG trans_session_state;
	XULONG trans_completion_time;
	XUSHORT numtranscodedids;
	XUCHAR trans_foldername[XFILE_NAME_MAX_LEN];
	XBOOL trans_is_transferred;
	
}transcode_event_info;


#endif


typedef struct PCDB_BOOKTYPE_SOURCE_STRUCT_{
	PCDB_BOOKING_TYPE booktype;
	PCDB_BASE_BOOKING_TYPE basebooktype;
	PCDB_BOOKING_SOURCE booksource;
	
}PCDB_BOOKTYPE_SOURCE_STRUCT;

#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE

typedef struct pcdb_event_info_offlineplaner_
{
	XULONG progid;
  	XUSHORT logical_channel;
	XUCHAR chan_name[61];
  	XUCHAR event_name[61];
}pcdb_event_info_offlineplanner;

#endif	

typedef struct pcdb_event_info_
{
 	//XULONG service_id;
 	//XULONG network_id;
	XULONG progid;
	XULONG series_id;
	XULONG start_time;
    XULONG start_time_ext;
	XULONG end_time;
	XULONG duration;
	XULONG real_duration;
	XULONG booking_time;
	XULONG quotaid;	
	XULONG service_type; 
 	XULONG pdl_download_status;  
  	XULONG ucrid;  
  	XULONG fed; 
    XULONG utc_off;  
	XULONG recorded_start_time;  
 	XULONG lastpos;
	XULONG record_reason;
	XULONG record_state;
	XULONG exp_time;
	XULONG offer;
	XULONG progsize_kb;
	XULONG signup_id;
	XULONG record_status;
	XULONG booking_type;	
	XULONG base_booking_type;
	XULONG booking_source;
	XULONG reminder_status;
	XULONG content_status;
	XULONG pdl_content_type;
	XULONG pvod_exp_time;
	XULONG med;
	XULONG ipvod_exp_date;
	XULONG disk_estimated_size;
	XULONG group_prog_id;
	XULONG remotePlayPosition;
	XULONG booking_save;
	XULONG download_endtime;
	XULONG rmd_credit_media_type[PCDB_RMD_MAX_CREDITS];
	XULONG rmd_star_rating; 
    XULONG rmd_episode_number;
    XULONG rmd_season_number;	     										  
    XULONG rmd_audio_format;
    XULONG rmd_aspect_ratio;
    XULONG rmd_year_of_release;
    XULONG rmd_media_type;
	XULONG group_type;
	XULONG group_child_count;
	XULONG group_viewed_child_count;
	XULONG group_nonviewed_child_count;	
	XULONG pdl_list_pos;
	XULONG pdl_session_stat;
	XULONG pdl_suspend_reason;
	XULONG pdl_downloadsize;
	
  	XUSHORT rating;
  	XUSHORT logical_channel;
  	XUSHORT relscore;
	XUSHORT fecm_id;
	XUSHORT pdl_catalog_id;
	
	int 	rmd_num_credits;
	int 	rmd_num_critic_review;
	int 	rmd_num_audio_language;
	int 	rmd_num_subtitle_language;
	int 	rmd_num_award_info;
	int 	rmd_num_keyword;
	int 	pdl_resume_order;
  	
	XUCHAR loc_event[24];	
  	XUCHAR event_desc[256];
  	XUCHAR prop_flags;
  	XUCHAR stream_def_type;
  	XUCHAR added_as_linked;
	XUCHAR chan_name[61];
  	XUCHAR event_name[61];
  	XUCHAR genre;
 	XUCHAR sub_genre;
    XUCHAR foldername[20];
	XUCHAR purchase_packet[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN]; 
	XUCHAR ext_ev_info[1024];
	XUCHAR series_name[64];
	XUCHAR epgPrivateData[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN];
    XUCHAR oppvCode[XCATALOG_OPPV_CODE_DATA_MAX_LEN]; 
    XUCHAR assetId[256];
    XUCHAR contentSrcUrl[XCATALOG_MAX_CONTENT_SRC_URL_LEN];
	XUCHAR signupcrid[XPUSH_CRID_BUF_SIZE];	
	XUCHAR rmd_award_info[PCDB_RMD_MAX_AWARDS][PCDB_RMD_MAX_AWARDS_LEN];
	XUCHAR rmd_market_message[PCDB_RMD_MARKET_MSG_MAX_LEN];
    XUCHAR rmd_keyword[PCDB_RMD_MAX_KEY_TAGS][PCDB_RMD_MAX_KEY_TAG_LEN];
	XUCHAR country_of_release[PCDB_RMD_COUNTRY_RELEASE_LEN];
	XUCHAR rmd_media_uri[PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN];
	XUCHAR rmd_credit_person_title		[PCDB_RMD_MAX_CREDITS][PCDB_RMD_PERSON_TITLE_MAX_LEN]; /*Title of the person*/ 
    XUCHAR rmd_credit_person_given_name [PCDB_RMD_MAX_CREDITS][PCDB_RMD_PERSON_GIVEN_NAME_MAX_LEN];/*Name of the person*/
    XUCHAR rmd_credit_person_family_name[PCDB_RMD_MAX_CREDITS][PCDB_RMD_PERSON_FAMILY_NAME_MAX_LEN];/*family name of the person*/
    XUCHAR rmd_credit_organisation		[PCDB_RMD_MAX_CREDITS][PCDB_RMD_PERSON_ORGANISATION_NAME_MAX_LEN];/*persons Organisation name*/
	XUCHAR audio_lang[PCDB_RMD_MAX_AUDIO_LANGUAGE][PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG];
	XUCHAR audio_subtitle_lang[PCDB_RMD_MAX_SUBTITLE_LANGUAGE][PCDB_RMD_MAX_LENGTH_OF_SUBTITLE_LANG]; 
    XUCHAR rmd_event_critics[PCDB_RMD_MAX_CRITIC_REVIEWS][PCDB_RMD_MAX_CRITIC_REVIEW_LEN];
	XUCHAR price_info[PCDB_MAX_STRING_LEN];
	XUCHAR suggestion_str[61];
	
	
  	XBOOL strategy_series;
  	XBOOL ippv;
  	XBOOL oppv;  
  	XBOOL keep;
  	XBOOL lock;  
    XBOOL viewed;
 	XBOOL strategy_remind;
  	XBOOL is_collapsed;
	XBOOL user_shareable;
	XBOOL system_shareable;
	XBOOL purchase_packet_valid;
	XBOOL manual_rec;
	XBOOL ful_viewed;
	XBOOL is_playing;
	XBOOL hep;
	XBOOL is_clear;
	XBOOL is_subscription;
	XBOOL is_sfrb;
	XBOOL is_temp;
	XBOOL is_pdlplay_recommend;
	 
	
	
	
 	
 }pcdb_event_info;



XSTATUS Droid_PCDB_StartSearch(XUSHORT SessionIndex);


#endif
#endif
