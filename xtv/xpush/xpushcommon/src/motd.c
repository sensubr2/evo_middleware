
#ifdef MOTD_DEMO

#include "xpush_types.h"
#include "xsignup.h"

/*for debug purpuse only*/
#include "xpush_common.h"

XDEBUG_DEFINE_FILE(__FILE__, XPSH)

static XSIGNUP_LIST_HANDLE motd_signup_list_handle;

static XCATHANDLE motd_cat_handle;

typedef enum {
	E_XPUSH_CHANGE_PRIORITY=1,
	E_XPUSH_CHANGE_NUM_CONTENT=2,
	E_XPUSH_CHANGE_START_EXT=3,
	E_XPUSH_CHANGE_END_EXT=4,
	E_XPUSH_CHANGE_LAST
} E_XPUSH_CHANGE;


/*------------------------
init motd
------------------------*/
XSTATUS MOTD_DemoInit (void);


/*=================================*/
XSTATUS XPUSH_Add	(XUCHAR *crid_str,
					XBOOKING_STRATEGY strategy,
					XULONG priority,
					XULONG branding_id,
					XPLANNER_VISIBILITY planner_visibility,
					F_BOOKING_PLAY_FLAGS	booking_play_flags,				/*VISIBILITY flags*/
					F_XSIGNUP_VISIBILITY_FLAGS	signup_vis_flags,				/*VISIBILITY flags*/
					XULONG rec_ext,								/*record extenstion*/
					F_XBOOKING_TYPE type,					/*content type*/
					E_XSIGNUP_DELETION_ACTION del_action,
					F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria,
					XULONG num_content);
/*--------------------
delete
---------------------*/
XSTATUS XPUSH_Del (XUCHAR *crid_str);
/*--------------------
change
---------------------*/
XSTATUS XPUSH_Change (XUCHAR *crid_str, XULONG change, XULONG val);
/*--------------------
add manrec
---------------------*/
XSTATUS MANUAL_Add (XUCHAR *crid_str);

/*--------------------
add series
---------------------*/
XSTATUS SER_Add (XUCHAR *crid_str);
/*--------------------
add
---------------------*/
XSTATUS MOTD_Add (XUCHAR *crid_str);


/*===========================================================================
DEMO Init
========================================================================*/
XSTATUS MOTD_DemoInit (void){

	XDEBUG_DEFINE_FUNC(MOTD_Init)    

	XSTATUS stat=X_OK;
	
	if (stat==X_OK){
		stat=XSIGNUP_Open (&(motd_signup_list_handle),(XSTRING)"MOTD");
	}
	if (stat==X_OK){
	    stat=XCATALOG_Open (&motd_cat_handle,(XUCHAR *)"MOTD");
	}
	return stat;
}

/*=================================*/
XSTATUS XPUSH_Add	(XUCHAR *crid_str,
					XBOOKING_STRATEGY strategy,
					XULONG priority,
					XULONG branding_id,
					XPLANNER_VISIBILITY planner_visibility,
					F_BOOKING_PLAY_FLAGS	booking_play_flags,				/*VISIBILITY flags*/
					F_XSIGNUP_VISIBILITY_FLAGS	signup_vis_flags,				/*VISIBILITY flags*/
					XULONG rec_ext,								/*record extenstion*/
					F_XBOOKING_TYPE type,					/*content type*/
					E_XSIGNUP_DELETION_ACTION del_action,
					F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria,
					XULONG num_content){

	XDEBUG_DEFINE_FUNC(XPUSH_Add)    

	XSTATUS stat=X_OK;
	XPUSH_CRID				crid;
	XTIME 					current_date = {0,0};
	XTIME 					expiry_date  = {0,0};
	XCHAR  					private_data [SIGNUP_SHORT_NAME_SIZE];
	XSIGNUP_HANDLE     signup_handle;

	int len;

	len=strlen (crid_str);
	if (len>=XPUSH_CRID_BUF_SIZE){
		stat=X_ERROR;
	}

	XDEBUG_LOW_REPORT_2(0u, "0 <%12s>0x%x\n",crid_str,stat);
	if (stat==X_OK){
		strncpy (crid.buf,crid_str,XPUSH_CRID_BUF_SIZE);
		crid.buf [XPUSH_CRID_BUF_SIZE-1]='\0';
		stat=XSIGNUP_Add (motd_signup_list_handle,&crid,&signup_handle);
	}
		XDEBUG_LOW_REPORT_2(0u, "1 <%12s>0x%x\n",crid_str,stat);

	if (stat==X_OK){
		stat=TDATE_GetCurrent (&current_date);
	}
	if (stat==X_OK){
		expiry_date=TDATE_Add (current_date,MILI_PER_DAY*3);
	}
	
	if (stat==X_OK){
		strncpy ((char*)private_data,crid_str,SIGNUP_SHORT_NAME_SIZE);
		private_data [SIGNUP_SHORT_NAME_SIZE-1]='\0';
	}
	XDEBUG_LOW_REPORT_2(0u, "2 <%12s>0x%x\n",crid_str,stat);

	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_TYPE,type);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_BRANDING_ID,321);
	}
	if (stat==X_OK){	
	    stat=XSIGNUP_SetPropString (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_SHORT_NAME,(XUCHAR *)private_data);
	}
	
	XDEBUG_LOW_REPORT_2(0u, "3 <%12s>0x%x\n",crid_str,stat);


	if (stat==X_OK){	
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_EXPIRE_TIME,expiry_date.time);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_DELETION_ACTION,del_action);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,del_criteria);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_START_EXT,rec_ext);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_END_EXT,rec_ext);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_DONT_BOOK_CRITERIA,F_XSIGNUP_DONT_BOOK_CRITERIA_IF_SUPPRESS);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_NUM_CONTENT,num_content);//NUM_CONTENT_CONTENT_ALL
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PRIORITY,priority);
	}
	XDEBUG_LOW_REPORT_2(0u, "4 <%12s>0x%x\n",crid_str,stat);


	if (stat==X_OK){
		strategy=strategy | F_XBOOKING_STRATEGY_RECORD;
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_STRATEGY,strategy);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,signup_vis_flags);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_PLANNER_VISIBILITY,planner_visibility);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,booking_play_flags);
	}
		XDEBUG_LOW_REPORT_2(0u, "5 <%12s>0x%x\n",crid_str,stat);

	if (stat==X_OK){
		stat=XSIGNUP_FinishProcess (motd_signup_list_handle,signup_handle,XTRUE);
	}
	/*if booked an already booked signup*/
	if (stat==W_XSIGNUP_SIGNUP_EXIST){
		stat=X_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "6 <%12s>0x%x\n",crid_str,stat);

	return stat;
}

/*=================================*/
XSTATUS MANUAL_Add (XUCHAR *crid_str){

	XSTATUS stat=X_OK;
	XBOOKING_STRATEGY strategy=0;									/*strategy*/
	XULONG priority=0x70000000;											/*priority*/
	XULONG branding_id=222;											/*need to get and set branding id*/
	XPLANNER_VISIBILITY planner_visibility=E_XPLANNER_VISIBILITY_RECORD_START;
	F_BOOKING_PLAY_FLAGS	booking_play_flags=(F_BOOKING_PLAY_FLAGS) F_XPLANNER_FLAGS_SHOWINGS;				/*VISIBILITY flags*/
	F_XSIGNUP_VISIBILITY_FLAGS	signup_vis_flags=(F_XSIGNUP_VISIBILITY_FLAGS)F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER;				/*VISIBILITY flags*/
	
	XULONG rec_ext=MILI_PER_MIN*5;											/*record extenstion*/
	F_XBOOKING_TYPE type=F_XBOOKING_TYPE_RECURRING;					/*content type*/
	E_XSIGNUP_DELETION_ACTION del_action=E_XSIGNUP_DELETION_ACTION_ALL;		/*what kind of action to do when deletion*/
	//E_XSIGNUP_DELETION_ACTION del_action=E_XSIGNUP_DELETION_ACTION_BOOKED;
	//E_XSIGNUP_DELETION_ACTION del_action=(E_XSIGNUP_DELETION_ACTION) E_XSIGNUP_DELETION_ACTION_NONE;
	
	//F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria=(F_XSIGNUP_BOOKING_DELETION_CRITERIA) F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED;		/*what kind of action to do when deletion*/
	F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria=(F_XSIGNUP_BOOKING_DELETION_CRITERIA) F_XSIGNUP_BOOKING_DELETION_CRITERIA_NONE;		/*what kind of action to do when deletion*/
	XULONG num_content=1;
	
	stat=XPUSH_Add (crid_str,strategy,priority,branding_id,
		planner_visibility,booking_play_flags,signup_vis_flags,rec_ext,
		type,del_action,del_criteria,num_content);
	return stat;
}
/*=================================*/
XSTATUS SER_Add (XUCHAR *crid_str){

	XSTATUS stat=X_OK;
	XBOOKING_STRATEGY strategy=0;									/*strategy*/
	XULONG priority=0x70000000;											/*priority*/
	XULONG branding_id=222;											/*need to get and set branding id*/
	XPLANNER_VISIBILITY planner_visibility=E_XPLANNER_VISIBILITY_RECORD_START;
	F_BOOKING_PLAY_FLAGS	booking_play_flags=(F_BOOKING_PLAY_FLAGS) F_XPLANNER_FLAGS_SHOWINGS;				/*VISIBILITY flags*/
	F_XSIGNUP_VISIBILITY_FLAGS	signup_vis_flags=(F_XSIGNUP_VISIBILITY_FLAGS)F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER;				/*VISIBILITY flags*/
	
	XULONG rec_ext=MILI_PER_MIN*5;											/*record extenstion*/
	F_XBOOKING_TYPE type=(F_XBOOKING_TYPE_SERIES | F_XBOOKING_TYPE_RECURRING);					/*content type*/
	//E_XSIGNUP_DELETION_ACTION del_action=E_XSIGNUP_DELETION_ACTION_ALL;		/*what kind of action to do when deletion*/
	E_XSIGNUP_DELETION_ACTION del_action=E_XSIGNUP_DELETION_ACTION_BOOKED;
	//E_XSIGNUP_DELETION_ACTION del_action=(E_XSIGNUP_DELETION_ACTION) E_XSIGNUP_DELETION_ACTION_NONE;
	
	//F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria=(F_XSIGNUP_BOOKING_DELETION_CRITERIA) F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED;		/*what kind of action to do when deletion*/
	F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria=(F_XSIGNUP_BOOKING_DELETION_CRITERIA) F_XSIGNUP_BOOKING_DELETION_CRITERIA_NONE;		/*what kind of action to do when deletion*/
	XULONG num_content=1;
	
	stat=XPUSH_Add (crid_str,strategy,priority,branding_id,
		planner_visibility,booking_play_flags,signup_vis_flags,rec_ext,
		type,del_action,del_criteria,num_content);
	
	return stat;
}
/*=============================================*/
XSTATUS MOTD_Add (XUCHAR *crid_str){

	XSTATUS stat=X_OK;
	
	XBOOKING_STRATEGY strategy=0;									/*strategy*/
	XULONG priority=0x70000000;											/*priority*/
	XULONG branding_id=111;											/*need to get and set branding id*/
	XPLANNER_VISIBILITY planner_visibility=E_XPLANNER_VISIBILITY_RECORD_END;
	F_BOOKING_PLAY_FLAGS	booking_play_flags=(F_BOOKING_PLAY_FLAGS) F_XPLANNER_FLAGS_SHOWINGS;				/*VISIBILITY flags*/
	F_XSIGNUP_VISIBILITY_FLAGS	signup_vis_flags=(F_XSIGNUP_VISIBILITY_FLAGS)F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER;				/*VISIBILITY flags*/
	
	XULONG rec_ext=MILI_PER_MIN*2;											/*record extenstion*/
	F_XBOOKING_TYPE type=(F_XBOOKING_TYPE_PULL |F_XBOOKING_TYPE_RECURRING);					/*content type*/
	//E_XSIGNUP_DELETION_ACTION del_action=E_XSIGNUP_DELETION_ACTION_ALL;		/*what kind of action to do when deletion*/
	E_XSIGNUP_DELETION_ACTION del_action=E_XSIGNUP_DELETION_ACTION_BOOKED;
	//E_XSIGNUP_DELETION_ACTION del_action=(E_XSIGNUP_DELETION_ACTION) E_XSIGNUP_DELETION_ACTION_NONE;
	
	//F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria=(F_XSIGNUP_BOOKING_DELETION_CRITERIA) F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED;		/*what kind of action to do when deletion*/
	F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria=(F_XSIGNUP_BOOKING_DELETION_CRITERIA) F_XSIGNUP_BOOKING_DELETION_CRITERIA_NONE;		/*what kind of action to do when deletion*/
	XULONG num_content=1;
	

	stat=XPUSH_Add (crid_str,strategy,priority,branding_id,
		planner_visibility,booking_play_flags,signup_vis_flags,rec_ext,
		type,del_action,del_criteria,num_content);

	return stat;
}
/*=============================================*/
XSTATUS XPUSH_Del (XUCHAR *crid_str){

	XPUSH_CRID				crid;
	XSIGNUP_HANDLE signup_handle;
	XSTATUS stat=X_OK;
	int len;

	len=strlen (crid_str);
	if (len>=XPUSH_CRID_BUF_SIZE){
		stat=X_ERROR;
	}
	if (stat==X_OK){
		strcpy (crid.buf,crid_str);
		crid.buf [XPUSH_CRID_BUF_SIZE-1]='\0';
		stat=XSIGNUP_FindByCrid (motd_signup_list_handle,&signup_handle,&crid);
	}
	if (stat==X_OK){
		stat=XSIGNUP_CommitDeleteItem (motd_signup_list_handle,signup_handle);
	}
	return stat;
}
/*--------------------
change
---------------------*/
XSTATUS XPUSH_Change (XUCHAR *crid_str, XULONG change, XULONG val){

	XPUSH_CRID		crid;
	XSIGNUP_HANDLE signup_handle;
	XSTATUS stat=X_OK;

	if (stat==X_OK){
		strncpy (crid.buf,crid_str,XPUSH_CRID_BUF_SIZE-2);
		crid.buf [XPUSH_CRID_BUF_SIZE-1]='\0';
		stat=XSIGNUP_FindByCrid (motd_signup_list_handle,&signup_handle,&crid);
	}
	if (stat==X_OK){
		switch (change){
			
			case E_XPUSH_CHANGE_PRIORITY:
			stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PRIORITY,val);
			if (stat==X_OK){
				stat=XSIGNUP_PropagatePriorities (motd_signup_list_handle,
									   motd_cat_handle);
			}
			break;
			case E_XPUSH_CHANGE_NUM_CONTENT:
			stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_NUM_CONTENT,val);
			if (stat==X_OK){
				stat=XSIGNUP_PropagateProperty (motd_signup_list_handle,
									   motd_cat_handle,
									   signup_handle,
									   E_XSIGNUP_PROP_NUM_CONTENT);
			}
			break;
			case E_XPUSH_CHANGE_START_EXT:
			stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_START_EXT,val);
			if (stat==X_OK){
				stat=XSIGNUP_PropagateProperty (motd_signup_list_handle,
									   motd_cat_handle,
									   signup_handle,
									   E_XSIGNUP_PROP_START_EXT);
			}
			break;
			case E_XPUSH_CHANGE_END_EXT:
			stat=XSIGNUP_SetPropNumber (motd_signup_list_handle,signup_handle,E_XSIGNUP_PROP_END_EXT,val);
			if (stat==X_OK){
				stat=XSIGNUP_PropagateProperty (motd_signup_list_handle,
									   motd_cat_handle,
									   signup_handle,
									   E_XSIGNUP_PROP_END_EXT);
			}
			break;
			default:
			break;
		}
	}
	return stat;
}


#endif /*MOTD_DEMO*/
