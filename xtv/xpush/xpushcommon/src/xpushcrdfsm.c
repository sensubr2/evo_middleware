/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xpushcommon_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSH)

/*how much time todelay work on queue*/
#define XPUSHCRDFSM_DELAY_DURATION (MILI_PER_SEC*10)

/*****************************************************************************\
  \Constants
\*****************************************************************************/



/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHCRDFSM_Add (_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
							_in_ XSIGNUP_HANDLE			signup_handle,
							_in_ E_XPUSHCRDFSM_STATE		state,
							_out_ XBOOL					*pIsChanged,
							_out_ XSTATUS				*pCridresStat);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHCRDFSM_Delete (_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
							_in_ XSIGNUP_HANDLE			signup_handle,
							_in_ E_XPUSHCRDFSM_STATE		state,
							_out_ XBOOL					*pIsChanged,
							_out_ XSTATUS				*pCridresStat);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHCRDFSM_Update (_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
							_in_ XSIGNUP_HANDLE			signup_handle,
							_in_ E_XPUSHCRDFSM_STATE		state,
							_out_ XBOOL					*pIsChanged,
							_out_ XSTATUS				*pCridresStat);

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHCRDFSM_Change (_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
							_in_ XSIGNUP_HANDLE			signup_handle,
							_in_ E_XPUSHCRDFSM_STATE		state,
							_out_ XBOOL					*pIsChanged,
							_out_ XSTATUS				*pCridresStat);


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHCRDFSM_DelayTimer (ALARM_ABS* data);

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHCRDFSM_Modify (void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/



/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS	XPUSHCRDFSM_HandleEvent (XSIGNUP_LIST_HANDLE signup_list_handle,
								 XSIGNUP_HANDLE signup_handle, 
								 E_XPUSHCRDFSM_EVENT event,
								 XSTRING str,
								 XSTATUS *pCridresStat){
/*!<
  \Description: fsm-change state when init
  \Parameters: 
      \- signup_list_handle : view to db
      \- signup_handle : signup handle
	  \-event-what event to do
	  \-str-string for debug
  \Returns: 
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHCRDFSM_HandleEvent)
	XSTATUS stat=X_OK;									/*function status*/
	/*XSTATUS cridres_stat=X_OK;	*/					/*cridres status*/
	XULONG temp_long=0;									/*temporary to read state*/
	E_XPUSHCRDFSM_STATE old_state=E_XPUSHCRDFSM_STATE_LAST;		/*old state*/
	E_XPUSHCRDFSM_STATE new_state=E_XPUSHCRDFSM_STATE_LAST;		/*new state*/
	XUCHAR old_state_name [16];							/*name of old state*/
	XUCHAR new_state_name [16];							/*name of new state*/
	XUCHAR event_name [16];								/*event name*/
	XBOOL is_changed=XFALSE;

	old_state_name[0]= '\0';
	new_state_name[0]= '\0';
	event_name[0]	 = '\0';

	*pCridresStat=X_OK;

	/*get event name*/
	if (stat==X_OK){
		stat=XPUSHCRDFSM_GetEventName (event,event_name);
	}

	/*get current state*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,&temp_long);
	}
	if (stat==X_OK){
		old_state=(E_XPUSHCRDFSM_STATE) temp_long;
	}

	/*get state name*/
	if (stat==X_OK){
		stat=XPUSHCRDFSM_GetStateName (old_state,old_state_name);
	}
	
	/*XDEBUG_LOW_REPORT_7(0u, "In:[%d,%d](%d,%12s)[%d,%8s]0x%x\n",
		signup_handle.id,signup_handle.row,
		old_state,old_state_name,
		event,event_name,stat);*/
	/*do state function*/
	if (stat==X_OK){
		switch (event){
		case E_XPUSHCRDFSM_EVENT_ADD:
			stat=XPUSHCRDFSM_Add (signup_list_handle,signup_handle,old_state,&is_changed,pCridresStat);
		break;
		case E_XPUSHCRDFSM_EVENT_DEL:
			stat=XPUSHCRDFSM_Delete (signup_list_handle,signup_handle,old_state,&is_changed,pCridresStat);
		break;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE			
        case E_XPUSHCRDFSM_EVENT_UPDATE:
            stat=XPUSHCRDFSM_Update (signup_list_handle,signup_handle,old_state,&is_changed,pCridresStat);
        break;
#endif		
		case E_XPUSHCRDFSM_EVENT_CRIDRES:
			stat=XPUSHCRDFSM_Change (signup_list_handle,signup_handle,old_state,&is_changed,pCridresStat);
		break;
		default:
		break;
		}
	}

	/*get new state*/
	if (stat==X_OK){	
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,&temp_long);
	}
	if (stat==X_OK){
		new_state=(E_XPUSHCRDFSM_STATE) temp_long;
	}

	/*get state name*/
	if (stat==X_OK){
		stat=XPUSHCRDFSM_GetStateName (new_state,new_state_name);
	}

	/*if state was changed -commit db*/
	if ((stat==X_OK)&&(is_changed==XTRUE)){
		stat=XSIGNUP_CommitItem (signup_list_handle,signup_handle);
	}
	/*if something has changed or there was an error*/
	if ((is_changed==XTRUE)||(stat !=X_OK)||((*pCridresStat) !=X_OK)){
		XDEBUG_LOW_REPORT_1(0u, "%16s\n",str);

		XDEBUG_LOW_REPORT_7(0u, "<[%d,%d](%d,%12s)[%d,%8s]0x%x\n",
		signup_handle.id,signup_handle.row,
		old_state,old_state_name,
		event,event_name,stat);
		XDEBUG_LOW_REPORT_7(0u, ">[%d,%d](%d,%12s)[%d,%8s]0x%x\n",
		signup_handle.id,signup_handle.row,
		new_state,new_state_name,
		event,event_name,stat);
	}
	
	
	return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHCRDFSM_GetStateName  (_in_ E_XPUSHCRDFSM_STATE state,_out_ XSTRING name){
/*!<
  \Description: get the name of the state
  \Parameters: 
      \- state : the state of signup
      \- name : the name of the signup
  \Returns: 
\*---------------------------------------------------------------------------*/

	XSTATUS stat=X_OK;
	switch (state){
	case E_XPUSHCRDFSM_STATE_NONE:
		strcpy ((char*)name,"NONE");
		break;
	case E_XPUSHCRDFSM_STATE_TO_ADD:
		strcpy ((char*)name,"TO_ADD");
		break;
	case E_XPUSHCRDFSM_STATE_IN_CRIDRES:
		strcpy ((char*)name,"IN_CRIDRES");
		break;
	case E_XPUSHCRDFSM_STATE_TO_DEL:
		strcpy ((char*)name,"TO_DEL");
		break;
	case E_XPUSHCRDFSM_STATE_OUT_CRIDRES:
		strcpy ((char*)name,"OUT_CRIDRES");
		break;
	case E_XPUSHCRDFSM_STATE_LAST:
		strcpy ((char*)name,"LAST");
		break;
	default:
		strcpy ((char*)name,"UNKNOWN STATE");
		break;
	}
	return stat;
} 


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHCRDFSM_GetEventName  (_in_ E_XPUSHCRDFSM_EVENT event,_out_ XSTRING name){
/*!<
  \Description: get name of event
  \Parameters: 
      \- event : the event
      \- name : its string name
  \Returns: 
\*---------------------------------------------------------------------------*/

	XSTATUS stat=X_OK;
	switch (event){
	case E_XPUSHCRDFSM_EVENT_ADD:
		strcpy ((char*)name,"ADD");
		break;
	case E_XPUSHCRDFSM_EVENT_DEL:
		strcpy ((char*)name,"DEL");
		break;
	case E_XPUSHCRDFSM_EVENT_CRIDRES:
		strcpy ((char*)name,"CRIDRES");
		break;
	default:
		strcpy ((char*)name,"UNKNOWN");
		break;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	XPUSHCRDFSM_Add (XSIGNUP_LIST_HANDLE signup_list_handle,
								 XSIGNUP_HANDLE signup_handle, 
								 E_XPUSHCRDFSM_STATE state,
								 XBOOL *pIsChanged,
								 XSTATUS *pCridresStat){
/*!<
  \Description: fsm-change state when adding
  \Parameters: 
      \- signup_list_handle : 
      \- signup_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHCRDFSM_Add)
	XSTATUS stat=X_OK;
	XBOOL is_manrec=XFALSE;

	*pIsChanged=XFALSE;
	*pCridresStat=X_OK;

/*#ifdef XPUSH_CONFIG_MANREC*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC,&is_manrec);
	}
/*#endif	XPUSH_CONFIG_MANREC*/

	if (stat==X_OK){
		switch (state){
			case E_XPUSHCRDFSM_STATE_TO_ADD:
			break;
			case E_XPUSHCRDFSM_STATE_IN_CRIDRES:
			break;
			case E_XPUSHCRDFSM_STATE_TO_DEL:
				*pIsChanged=XTRUE;
				stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_IN_CRIDRES);
			break;
			case E_XPUSHCRDFSM_STATE_OUT_CRIDRES:
			case E_XPUSHCRDFSM_STATE_NONE:
				*pIsChanged=XTRUE;
				if (is_manrec==XTRUE){
					stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_IN_CRIDRES);
				}
				else {
					stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_TO_ADD);
					if (stat==X_OK){
						stat=XPUSHCRDFSM_Modify ();
					}
				}
			break;
			default:
			break;
		}
	}
	return stat;
}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE	
/****************************************************************************

Description : Handles the CRID string update case. New state - UPDATE  added

Input       : signup_list_handle - XSIGNUP_LIST_HANDLE 
              signup_handle - XSIGNUP_HANDLE
              state - E_XPUSHCRDFSM_STATE        

OutPut      : pIsChanged    
              pCridresStat   

Returns     : X_OK on success , appropriate errors otherwise        
****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	XPUSHCRDFSM_Update ( _in_  XSIGNUP_LIST_HANDLE signup_list_handle,
                                     _in_  XSIGNUP_HANDLE signup_handle, 
                                     _in_  E_XPUSHCRDFSM_STATE state,
                                     _out_ XBOOL *pIsChanged,
                                     _out_ XSTATUS *pCridresStat){
/*!<
  \Description: fsm-change state when Updating
  \Parameters: 
      \- signup_list_handle : 
      \- signup_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XPUSHCRDFSM_Update)
    XSTATUS stat=X_OK;

    *pIsChanged=XFALSE;
    *pCridresStat=X_OK;
    

    if (stat==X_OK){
         switch (state){

            case E_XPUSHCRDFSM_STATE_TO_ADD:
            break;

            case E_XPUSHCRDFSM_STATE_IN_CRIDRES:
                *pIsChanged=XFALSE;				
                stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_TO_UPDATE);				
                if (stat==X_OK){
                    stat=XPUSHCRDFSM_Modify ();
                }
            break;

            case E_XPUSHCRDFSM_STATE_TO_DEL:
                *pIsChanged=XTRUE;
                stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_IN_CRIDRES);
            break;

            case E_XPUSHCRDFSM_STATE_OUT_CRIDRES:
            case E_XPUSHCRDFSM_STATE_NONE:
            break;

            default:
            break;
        }
    }
    return stat;
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	XPUSHCRDFSM_Delete (XSIGNUP_LIST_HANDLE signup_list_handle,
								 XSIGNUP_HANDLE signup_handle, 
								 E_XPUSHCRDFSM_STATE state,
								 XBOOL *pIsChanged,
								 XSTATUS 	*pCridresStat){
/*!<
  \Description: fsm-change state when deleting
  \Parameters: 
      \- signup_list_handle : 
      \- signup_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHCRDFSM_Delete)
	XSTATUS stat=X_OK;
	XBOOL is_manrec=XFALSE;
	*pIsChanged=XFALSE;
	*pCridresStat=X_OK;

/*#ifdef XPUSH_CONFIG_MANREC*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC,&is_manrec);
	}
/*#endif	XPUSH_CONFIG_MANREC*/

	*pIsChanged=XFALSE;
	if (stat==X_OK){
		switch (state){
			case E_XPUSHCRDFSM_STATE_TO_ADD:
			case E_XPUSHCRDFSM_STATE_NONE:
				*pIsChanged=XTRUE;
				stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_OUT_CRIDRES);
				break;
			case E_XPUSHCRDFSM_STATE_IN_CRIDRES:
				*pIsChanged=XTRUE;
				if (is_manrec==XTRUE){
					stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_OUT_CRIDRES);
				}
				else {
					stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_TO_DEL);
					if (stat==X_OK){
						stat=XPUSHCRDFSM_Modify ();
					}
				}			
			break;
			case E_XPUSHCRDFSM_STATE_TO_DEL:	
			break;
			case E_XPUSHCRDFSM_STATE_OUT_CRIDRES:
			break;
			default:
			break;
		}
	}

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	XPUSHCRDFSM_Change (XSIGNUP_LIST_HANDLE signup_list_handle,
									XSIGNUP_HANDLE signup_handle, 
									E_XPUSHCRDFSM_STATE state,
									XBOOL *pIsChanged,
									XSTATUS *pCridresStat){
/*!<
  \Description: fsm-change state when adding/deleting from cridres
  \Parameters: 
      \- signup_list_handle : 
      \- signup_handle : 
  \Returns: 
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHCRDFSM_Change)	
	XSTATUS stat=X_OK;
	XBOOL is_manrec=XFALSE;
	XPUSH_CRID crid;
#ifdef XTVSER_FEATURE_XADS
	XBOOL is_reduced_resolution_window = XFALSE;
#endif

#ifdef XPUSH_CONFIG_DEBUG_ON
	XUCHAR     partial_crid[XPUSH_PARTIAL_CRID_LENGTH];
#endif /*XPUSH_CONFIG_DEBUG_ON*/


#ifdef XPUSH_CONFIG_DEBUG_ON
	partial_crid[0] = '\0'; /* For debug purposes */
#endif /*XPUSH_CONFIG_DEBUG_ON*/

	*pIsChanged=XFALSE;
	*pCridresStat=X_OK;


/*#ifdef XPUSH_CONFIG_MANREC*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC,&is_manrec);
	}
/*#endif XPUSH_CONFIG_MANREC*/

	if (stat==X_OK){
		switch (state){
			case E_XPUSHCRDFSM_STATE_TO_ADD:
				if (stat==X_OK){
					stat=XSIGNUP_GetPropCridInternal (signup_list_handle,signup_handle,&crid);
					if (stat==X_OK){
#ifdef XPUSH_CONFIG_DEBUG_ON
					XPUSHUTIL_CutCrid(&crid,partial_crid);
#endif /*XPUSH_CONFIG_DEBUG_ON*/
				}
				}
				if ((stat==X_OK)&&(is_manrec==XFALSE)){
					(*pCridresStat)=CRIDRES_Add (crid,signup_handle);

#ifdef XTVSER_FEATURE_XADS
				if ((*pCridresStat) == XSTATUS_OK){
		                stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_REDUCED_RESOLUTION_WINDOW,&is_reduced_resolution_window);
		                if(is_reduced_resolution_window == XTRUE){
		                    stat = CRIDRES_SetMaxDepth ( crid, (XUSHORT)(XAD_REDUCED_RESOLUTION_WINDOW_SEC/TD_MINUTE));
		                    if(stat != XSTATUS_OK){
		                        XDEBUG_WARN1_2 ("Schedule depth was not set for CRID:%s ! handle:0x%x\n",crid.buf,signup_handle);
		                        stat = XSTATUS_OK;/*even there is an error we don't want to stop here*/
				                    }
				                }
			                }
#endif /*XTVSER_FEATURE_XADS*/
				}
				if ((stat==X_OK)&&((*pCridresStat)==X_OK)){
					*pIsChanged=XTRUE;
					stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_IN_CRIDRES);
				}

#ifdef XPUSH_CONFIG_DEBUG_ON
				XDEBUG_LOW_REPORT_2(0u, "partial_crid: %s, in:0x%x\n",partial_crid,stat);
#endif /*XPUSH_CONFIG_DEBUG_ON*/

			break;
			case E_XPUSHCRDFSM_STATE_IN_CRIDRES:
			break;
			case E_XPUSHCRDFSM_STATE_TO_DEL:
				if (stat==X_OK){
					stat=XSIGNUP_GetPropCridInternal (signup_list_handle,signup_handle,&crid);
					if (stat==X_OK){
#ifdef XPUSH_CONFIG_DEBUG_ON
					XPUSHUTIL_CutCrid(&crid,partial_crid);
#endif /*XPUSH_CONFIG_DEBUG_ON*/
				}
				}
				if ((stat==X_OK)&&(is_manrec==XFALSE)){
					(*pCridresStat)=CRIDRES_Delete (signup_handle);
				}
				if ((*pCridresStat)==E_CRIDRES_NOT_IN_LIST){
#ifdef XPUSH_CONFIG_DEBUG_ON
					XDEBUG_LOW_REPORT_3(0u, "partial_crid: %s, [%d,%d] not in list\n",partial_crid,signup_handle.row,signup_handle.id);
#endif /*XPUSH_CONFIG_DEBUG_ON*/
					(*pCridresStat)=X_OK;
				}
				if ((stat==X_OK)&&((*pCridresStat)==X_OK)){
					*pIsChanged=XTRUE;
					stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_OUT_CRIDRES);
				}	
#ifdef XPUSH_CONFIG_DEBUG_ON
				XDEBUG_LOW_REPORT_2(0u, "partial_crid: %s, out:0x%x\n",partial_crid,stat);
#endif /*XPUSH_CONFIG_DEBUG_ON*/
			break;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE	
			case E_XPUSHCRDFSM_STATE_TO_UPDATE:
               { 
           	        XPUSH_CRID crid;

           	        stat = CRIDRES_Delete(signup_handle);
                    if(stat ==  X_OK)
                    {
           	            stat = XSIGNUP_DeletePrograms_CSER(signup_list_handle,signup_handle);
						if(stat ==  X_OK)
						{
                            stat = XSIGNUP_GetPropCridInternal(signup_list_handle,signup_handle,&crid);
                            if(stat ==  X_OK)
                            {  
                                stat = CRIDRES_Add(crid,signup_handle);
                            }  								
                        }     
                    }    
           	        if ((stat==X_OK)&&((*pCridresStat)==X_OK)){
           	            *pIsChanged=XTRUE;
           	            stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_IN_CRIDRES);
           	        }
           		}	               		
           	break;
#endif
           	case E_XPUSHCRDFSM_STATE_OUT_CRIDRES:
           	break;
           	default:
           	break;
       }
    }
    return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHCRDFSM_ResetDelayTimer (XBOOL is_on)
/*!<
  \Description: delay timer incase cridres queue is full
  \Parameters: 
      \- is_on : should set timer on or off
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHCRDFSM_ResetDelayTimer)
	XSTATUS stat=X_OK;
	XSIGNUP_OBJ *this;							/*this object*/
	XTIME		 timer_time = {0,0};
	static XBOOL delay_on=XFALSE;

	this=XSIGNUP_GetThis ();
//set timer on
	if (is_on){
		stat=TDATE_GetCurrent (&timer_time);
		if (stat==X_OK){
			timer_time=TDATE_Add (timer_time,XPUSHCRDFSM_DELAY_DURATION);
		}
		if (stat==X_OK){
			this->delay_timer.timer_proc=XPUSHCRDFSM_DelayTimer;
			this->delay_timer.userdata=XNULL;
			this->delay_timer.time=timer_time;
			stat=ALARM_SetABS (&(this->delay_timer));
			delay_on=XTRUE;
		}
	}
	//set timeroff
	else {
		if (delay_on==XTRUE){
			stat=ALARM_ClearABS (&(this->delay_timer));
			delay_on=XFALSE;
			
		}
		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_1(0u, "clear abs:0x%x\n",stat);
			stat=X_OK;
		}
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHCRDFSM_DelayTimer (ALARM_ABS* data)
/*!<
  \Description: xsignup manager timer callback function, for cridres queue delay
  \Parameters: 
  \Returns: X_OK if ok, error other wise
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XPUSHCRDFSM_DelayTimer)
	XSTATUS stat=X_OK;
	

	if (stat==X_OK){
		stat=XPUSHCRDFSM_Modify ();
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHCRDFSM_Modify (void ){
/*!<
  \Description: 
  \Parameters: 
      \- void : 
  \Returns: 
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHCRDFSM_Modify)
	XSTATUS stat=X_OK;
	XMSG msg;

	msg.XCLASS=XSIGNUP_NOTIFY_CLASS;
	msg.XTYPE=E_XSIGNUP_MSG_TYPE_MODIFY_CRIDRES;
	stat=XPUSHSEQ_Notify (&msg);
	return stat;
}

/*==================================================EOF====================================*/






