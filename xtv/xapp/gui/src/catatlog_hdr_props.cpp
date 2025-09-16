#if defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD

/******************************************************************
							catalogHdrProps.cpp

 implementation of the catalogHdrProps class.
*******************************************************************/

#include "stdafx.h"
#include "testappl.h"
#include "catalog_hdr_props.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//===================================================================
// Default Construction
//===================================================================

catalogHdrProps::catalogHdrProps()
{

}

//===================================================================
//another ctor
//===================================================================

catalogHdrProps::catalogHdrProps(char *headrFileName)
{
	int propsIndex = 1;
	propsNum = 1;
	
	PropsParser *parser = new PropsParser;

	parser->Get37PropName(headrFileName, "_E_XCATALOG_PROP", "E_XCATALOG_PROP", "E_XCATALOG_PROP_LAST ", propsIndex, (char*)props[propsNum-1].propName);

	while(strcmp((char *)props[propsNum-1].propName,"E_XCATALOG_PROP_LAST ")!=0)
	{
		propsNum++;
		propsIndex++;
		parser->Get37PropName(headrFileName, "_E_XCATALOG_PROP", "E_XCATALOG_PROP", "E_XCATALOG_PROP_LAST ", propsIndex, (char*)props[propsNum-1].propName);
		
		/* this is not a real property */
		if ( strcmp ((char*)props[propsNum-1].propName, "NULL_STRING") == 0 )
		{
			propsNum--;
		}
	}

	propsNum-=1;

	delete parser;

	for (int i=0; i<propsNum; i++)
	{
		props[i].propType = getType(i);
		props[i].propDispName = getDisplayName(i);
	}

}

//===================================================================
//return property type
//===================================================================
   
XPROP_TYPE catalogHdrProps::getPropType(int propNum)
{
	return(props[propNum].propType);
}

//===================================================================
//return property name for displaying
//===================================================================

char *catalogHdrProps::getDisplayName(int propNum)
{
	{
/*	switch(propNum)
	{
		case E_XSIGNUP_PROP_ID:						     /* XULONG-AutoNum*/
/*			return "ID";
		
		case E_XSIGNUP_PROP_CRID:  				        /* XSTRING-Null-Terminated STRING STRINGSIZE - disk*/
/*			return "CRID"; 
			
		case E_XSIGNUP_PROP_TYPE:					    /* XULONG-one of:series,push,pull,reoccuring*/
//			return "type";
		
//		case E_XSIGNUP_PROP_BRANDING_ID:			    /* XULONG-represnt signup logo*/
//			return "branding ID";
			
//		case E_XSIGNUP_PROP_SHORT_NAME:				    /* XSTRING-string names*/
//			return "short name";

//		case E_XSIGNUP_PROP_BOOKING_TIME:			    /* XULONG - Time this crid was booked by the STB*/
//			return "booking time";
//
//		case E_XSIGNUP_PROP_EXPIRE_TIME:				/* XULONG - Time this entry will be removed from the DB*/
//			return "expiration time";	
//			
//		case E_XSIGNUP_PROP_DELETION_ACTION:			/* XUCHAR-one of: delete future,delete all but but viewed ppv,delete all*/
//			return "deletion action";

//		case E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA:	/* XUCHAR-any of: delete failed, delete partial*/
//			return "deletion criteria";

//		case E_XSIGNUP_PROP_DONT_BOOK_CRITERIA:			/* XUCHAR-any of: none, if suppressed*/
//			return "dont book criteria";

//		case E_XSIGNUP_PROP_NUM_CONTENT:				/* XULONG-max num of content- a number*/
//			return "max content";

//		case E_XSIGNUP_PROP_BOOKING_PRIORITY:		    /* XULONG-booking priority*/
//			return "booking priority";

///		case E_XSIGNUP_PROP_START_EXT:					/* XULONG-recording extention start in milli seconds*/
//			return "start extension";

//		case E_XSIGNUP_PROP_END_EXT:					/* XULONG-recording extention start in milli seconds*/	
//			return "end extension";

//		case E_XSIGNUP_PROP_DISK_QUOTA:					/* XULONG-disk quota (user,network etc...)*/
//			return "disk quota";
//
//		case E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS:	/* XUCHAR-bitmask*/
//			return "visibility flags";

//		case E_XSIGNUP_PROP_PLANNER_VISIBILITY:		    /* XUCHAR-bit mask*/
//			return "planner visibility";

//		case E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS:		    /* XUCHAR-bitmask*/
//			return "play flags";

//		case E_XSIGNUP_PROP_BOOKING_STRATEGY:			/* XUCHAR-bitmask*/
//			return "booking strategy";
			
//		case E_XSIGNUP_PROP_BOOKING_SAVE:    			/* XUCHAR-save bookings*/
//			return "booking save";

//		case E_XSIGNUP_PROP_RESOLVE:					/* bool - part of bits*/
//			return "resolve";

//		case E_XSIGNUP_PROP_PRIV_DATA_RAM:				/* XDATA-data size=XSIGNUP_PRIV_RAM_SIZE*/
//			return "private data ram";

//		case E_XSIGNUP_PROP_PRIV_DATA_DISK: 			/* XDATA-data size=XSIGNUP_PRIV_DISK_SIZE*/	
//			return "private data disk";

//		case E_XSIGNUP_PROP_LONG_NAME:					/* XSTRING-string names-disk*/
//			return "long name";

//		case E_XSIGNUP_PROP_HISTORY_STATE:             /*XULONG - history state of signup*/
//			return "history state";
// next properties are only in sky
//		case E_XSIGNUP_PROP_IS_GUARD_TIME_ON:			/* XBOOL - is GuardTime used*/
//			return "guard time";
//		case E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON:		/* XBOOL -is automatic mode of GT is used*/
//			return "automatic GT";
//		case E_XSIGNUP_PROP_IS_RECORD_LED_ON:			/* XBOOL -is record led on when contnent is recorded*/
//			return "recroding led";
//		case E_XSIGNUP_PROP_IS_ACTIVE:						/* XBOOL -Reserved for future use*/
//			return "reserved";
//		default:
			return (char *)props[propNum].propName;
	}
}

//===================================================================
//private function: called only once for each property.
//===================================================================

XPROP_TYPE catalogHdrProps::getType(XULONG propNum)
{
	XUSHORT pNum_items;      // length of property   
	XPROP_TYPE prop_type;   // type of property
	XSTATUS status;

	status = XAPP_CTLG_GetPropertyInfo (propNum,&pNum_items, &prop_type );

    if (status != X_OK) 
	{
	//	 AfxMessageBox("Error while calling XAPP_CTLG_GetPropertyInfo. please reopen xpush tab");
		 return E_XPROP_TYPE_STRING;  //jest for compiling
	}


	if (pNum_items>1)
		prop_type = E_XPROP_TYPE_STRING;
			 
	return prop_type;
}

//===================================================================
//return props number
//===================================================================

int catalogHdrProps::getPropsNum ()
{
	return propsNum;
}

//===================================================================
//set properties No.
//===================================================================

void catalogHdrProps::setPropsNum (int propsNum)
{
	this->propsNum = propsNum;
}

//===================================================================
//return property name
//===================================================================

char *catalogHdrProps::getPropName(int propNum)
{
	return (char *)props[propNum].propName;
}

//===================================================================
//return property display name
//===================================================================

char *catalogHdrProps::getPropDispName(int propNum)
{
	return props[propNum].propDispName;
}

//===================================================================
//set property display name
//===================================================================

void catalogHdrProps::setPropDispName(int propNum, char *pDName)
{
   props[propNum].propDispName = pDName;

}

//===================================================================
//set property name
//===================================================================

void catalogHdrProps::setPropName(int propNum, char *pName)
{
	strcpy ((char *)props[propNum].propName ,pName);
}

//===================================================================
//===================================================================

XSTATUS catalogHdrProps::readCurrVal(XPROGHANDLE prog_handle, int propNum)
{
	XSTATUS stat;
	XULONG nVal;  //numeric returning value
	XBOOL bVal;   //boolean returning value
	unsigned char sVal[MAX_STRING_SIZE];  //string returning value

    switch(getPropType(propNum))
	{
		case E_XPROP_TYPE_BOOLEAN:
			stat = XAPP_CTLG_GetPropBool ( prog_handle, propNum, &bVal );
			props[propNum].currVal.bVal = bVal;
			break;

		case E_XPROP_TYPE_STRING:   
			stat = XAPP_CTLG_GetPropString ( prog_handle, propNum, sVal );
			strcpy((char *)props[propNum].currVal.sVal,(char *)sVal);
			break;

		default:
			stat = XAPP_CTLG_GetPropNumber ( prog_handle, propNum, &nVal ); 
			props[propNum].currVal.nVal = nVal;

	}

	if (stat == X_UNINITIALIZED)
	{
		props[propNum].init = false;
		stat = X_OK;
	}
	else
		props[propNum].init = true;

	return stat;

}

//===================================================================
//===================================================================

void *catalogHdrProps::getCurrVal(int propNum)
{
	  switch(getPropType(propNum))
	  {
		case E_XPROP_TYPE_BOOLEAN:
			return 	(void *)props[propNum].currVal.bVal;

		case E_XPROP_TYPE_STRING:   
			return (void *)props[propNum].currVal.sVal; 
			
        default:   //numeric
			return (void *)props[propNum].currVal.nVal;

	  }
}

//===================================================================
//===================================================================

XSTATUS catalogHdrProps::setCurrProp(XPROGHANDLE prog_handle,int propNum,char *propVal)
{
	XSTATUS stat;

	switch(getPropType(propNum))
	{
		case E_XPROP_TYPE_BOOLEAN:
			if (atoi(propVal)==0)
				stat = XAPP_CTLG_SetPropBool (  prog_handle, propNum, XFALSE);
			else
				stat = XAPP_CTLG_SetPropBool ( prog_handle, propNum, XTRUE);

			break;

		case E_XPROP_TYPE_STRING:  
			stat = XAPP_CTLG_SetPropString ( prog_handle, propNum, (unsigned char *)propVal );
			break;
			
        default:   //numeric
			stat = XAPP_CTLG_SetPropNumber ( prog_handle, propNum,atoi(propVal)); 
	}

	return stat;
}

//===================================================================
//===================================================================

bool catalogHdrProps::isInit(int propNum)
{
	return props[propNum].init; 
}

//===================================================================
//dtor
//===================================================================

catalogHdrProps::~catalogHdrProps()
{

}


#endif /* #if defined XAPP_PROJECT_DIRECTV || defined XAPP_PROJECT_PVOD */
