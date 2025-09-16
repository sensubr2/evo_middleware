/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : XPUSH for Sky
*  Task/Module Name    : 
*  File Name           : crddata.c
*  Author              : Nitzachon Azani
*  Originated          : 1/16/2006
*  
*  Description         : handle the CRID data as found in the bDom document under CRID
*                      : The object gives the attribute and then parse the data accordingly
*                      : 
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1.0 $$Author: nazani $$Date: 9/26/2005 10:07:24 PM $
*  
******************************************************************************/

/*****************************************************************************
*                                     VSS                                    *
******************************************************************************
*$Archive: C:\Program Files\Microsoft Visual Studio\Common\MSDev98\Macros $ $Author: nazani $
*$Date: 9/26/2005 10:07:24 PM $ $Modtime: $
*$Revision: 1.0 $ $Workfile: $
*$History:  $ 	File history, VSS format
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "tv_core.h"
#include "xpush_types.h"
#include "tdate.h"
#include "xt_t048.h"
#include "string.h"

/* project include files */
#include "crdgeneral.h"
#include "crdstrg.h"
#include "crddata.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CRID)

#define CRDDATA_LOCATOR_SIZE		11	/*base 64 locators*/
#define CRDDATA_LOCATOR_SIZE_BINARY  8	/*XUSHORT+XUSHORT+(2 *XUSHORT)*/
#define CRDDATA_MAX_LOCATORS		MAX_LOCATORS_PER_UCRID
#define CRDDATA_LOCATORS_ATT_STR    "Locators"
/*#define CRDDATA_LOCATORS_ATT_SIZE	((CRDDATA_LOCATOR_SIZE*CRDDATA_MAX_LOCATORS)+1)*/
#define CRDDATA_MAX_LOCATIONS	CRDDATA_MAX_LOCATORS		/*max locations in locations string*/

#define CRDDATA_PUSHVOD_SIZE_BINARY  17	
#define CRDDATA_PUSHVOD_ATT_STR     "pushVOD"

/*MIKA ADDED NOTE: PUSHVOD must be before LOCATORS, 
since there are elements with pushvod but no locators,
and if there is a missing attribute, 
processing stops
*/

typedef enum _E_CRDDATA_ATTRIBUTES
{
	CRDDATA_ATT_PUSHVOD =0,
	CRDDATA_ATT_LOCATORS 
/*If document changed - TODO: add code here for handling the attribute if exist note the order of the attribute */
}E_CRDDATA_ATTRIBUTES;

/*retrieve from mika's declarations for her code*/
typedef struct _XLOCATION {
	XLOCATOR	locator;
	XTIME		time;
	XDURATION	duration;
} XLOCATION;
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS CRDDATA_GetLocatorsInfo (_in_out_ CRDDATA *this,
                                    _in_ XDATA *data,
                                    _out_ XRESOLVE_INFO *info);

PRVFUNC XSTATUS CRDDATA_GetPvodInfo (_in_out_ CRDDATA *this,
                                    _in_ XDATA *data,
                                    _out_ XRESOLVE_INFO *info);

/*Mika's code*/

PRVFUNC XSTATUS CRDDATA_LocatorsParser (_in_ XUCHAR *str,
							            _out_ XLOCATION  *locations,
							            _out_ XUSHORT *size );
PKGFUNC XSTATUS CRDDATA_ParseLocation (_in_ XSTRING locate_str_org,
									   _out_ XLOCATION *location );

PRVFUNC void CRDDATA_MemcpyToShort (_out_ unsigned short * target,
                                    _in_ unsigned char * src);

PKGFUNC void CRDDATA_MemcpyToLong (_out_ unsigned long * target,
                                   _in_ unsigned char * src);

PRVFUNC XSTATUS CRDDATA_ParseMjdTimeB64 (_in_ XSTRING time_str ,
										 _in_ XUSHORT first_offset,
										 _in_ XBOOL with_day_time,
								         _out_ XTIME *time);

extern void b64_decode (const char * src, int srclength,  char * target,int *counter);

#ifdef TYPE_TO_STRING_ON
    extern XSTATUS TYPE2STR_Xlocator(	_in_ const XLOCATOR *xlocator,
								        _out_ XSTRING str );
#endif /* TYPE_TO_STRING_ON */

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


PUBFUNC XSTATUS CRDDATA_Construct( _in_out_ CRDDATA *this)
{
    this->attribute_list[CRDDATA_ATT_LOCATORS]=(XUCHAR*)CRDDATA_LOCATORS_ATT_STR;
    this->attribute_list[CRDDATA_ATT_PUSHVOD]=(XUCHAR*)CRDDATA_PUSHVOD_ATT_STR;
/*If document changed - TODO: add code here for handling the attribute if exist*/
    this->current_att=0;

    return XSTATUS_OK;
}

PUBFUNC XBOOL CRDDATA_GetFirstAtt (_in_out_ CRDDATA *this,
                                     _out_ XUCHAR **att)
{
   this->current_att=0;
    *att=this->attribute_list[this->current_att];
/*If document changed - TODO: add code here for handling the attribute if exist*/

    return XTRUE;
}

PUBFUNC XBOOL CRDDATA_GetNextAtt (_in_out_ CRDDATA *this,
                                     _out_ XUCHAR **att)
{
    this->current_att++;
    if(this->current_att < CRDDATA_MAX_ATTRIBUTES)
    {
        *att=this->attribute_list[this->current_att];
        return XTRUE;
    }
    this->current_att=0; /*point to the first attribute*/

    return XFALSE;
}

PUBFUNC XSTATUS CRDDATA_GetInfo (_in_out_ CRDDATA *this,
                                 _in_ XDATA *data,
                                 _out_ XRESOLVE_INFO *info)
{
    XDEBUG_DEFINE_FUNC(CRDDATA_GetInfo)

    int stat=XSTATUS_ERROR;

    switch(this->current_att)
    {
        case CRDDATA_ATT_LOCATORS:
            stat=CRDDATA_GetLocatorsInfo(this,data,info);
            break;
        case CRDDATA_ATT_PUSHVOD:
            stat=CRDDATA_GetPvodInfo(this,data,info);
            break;
/*If document changed - TODO: add code here for handling the attribute if exist*/
        default:
            XDEBUG_ASSERT_ZERO("THE ATTRIBUTE IS NOT EXIST SOMEONE DO SOMETHING WRONG IN THE CODE!!!");
            break;
    }

    return stat;
}

/*If document changed - TODO: add here function handling the attribute if exist*/

/*Clear the relevant fields of the event in the XRESOLVE_INFO structure CQ92916 5/2/2006 12:53:48 PM*/
PUBFUNC XSTATUS CRDDATA_ClearData (_in_out_ CRDDATA *this,
                                   _out_ XRESOLVE_INFO *info)
{
    /*Pvod data*/
    info->result.ucrid_info.ucrid=XPUSH_NO_UCRID;

    /*locators data*/
    memset(&info->result.loc_info,0,CRDDATA_MAX_LOCATORS*sizeof(XLOCATOR_INFO));
    info->result.loc_info_size=0;

    /*If document changed - TODO:  add here code in case of updating the document data*/

    return XSTATUS_OK;
}


PRVFUNC XSTATUS CRDDATA_GetLocatorsInfo (_in_out_ CRDDATA *this,
                                        _in_ XDATA *data,
                                        _out_ XRESOLVE_INFO *info)
{
    XDEBUG_DEFINE_FUNC(CRDDATA_GetLocatorsInfo)

    int stat=XSTATUS_OK;
    int i;
    static XLOCATION locations [CRDDATA_MAX_LOCATIONS];
    XUSHORT num_of_locators=0;

#ifdef XTVSER_CONFIG_PRINT_DOCUMENT_ON
    XUCHAR  locator_string [XPUSH_MAX_LOCATOR_STRING_LEN];
#endif/*XTVSER_CONFIG_PRINT_DOCUMENT_ON*/

    memset(locations,0,sizeof(locations));

    stat=CRDDATA_LocatorsParser(data->data,locations,&num_of_locators);
    if(stat == XSTATUS_OK)
    {
        memset(&info->result.loc_info,0,CRDDATA_MAX_LOCATORS*sizeof(XLOCATOR_INFO));
        info->result.loc_info_size=num_of_locators;
        if(num_of_locators)
        {
            for(i=0;i<num_of_locators;i++)
            {

#ifdef XTVSER_CONFIG_PRINT_DOCUMENT_ON
    #ifdef TYPE_TO_STRING_ON
                TYPE2STR_Xlocator(&(locations[i].locator),locator_string);
                XDEBUG_LOW_REPORT_1(0u, "The locator:%s\n",locator_string);
    #endif /* TYPE_TO_STRING_ON */
#endif /* XTVSER_CONFIG_PRINT_DOCUMENT_ON */


                memcpy( &(info->result.loc_info[i].locator), &(locations[i].locator),sizeof(XLOCATOR));
                info->result.loc_info[i].start_time=locations[i].time;
                info->result.loc_info[i].duration=locations[i].duration;
            }/*num_of_locators - loop*/
        }/*num_of_locators*/
        else
        {
            XDEBUG_HIGH_REPORT_0(0u, "The number of locators is  =0 !");
        }
    }/*stat - the status of CRDDATA_LocatorsParser*/
    else
    {
        XDEBUG_ERROR_0(0u, "Failed to parse the Locators !");
        return XSTATUS_ERROR;
    }
    

    return XSTATUS_OK;
}

PRVFUNC XSTATUS CRDDATA_GetPvodInfo (_in_out_ CRDDATA *this,
                                    _in_ XDATA *data,
                                    _out_ XRESOLVE_INFO *info)
{
    XUCHAR pvod_str [CRDDATA_PUSHVOD_SIZE_BINARY+1];
    int pvod_str_len;

    /*Add the pvod data to "info"*/
    info->result.ucrid_info.metadata.data=data->data;
    info->result.ucrid_info.metadata.length=data->length;

    /*Take out the program id and add it to "info"*/
    b64_decode ((char *)data->data, data->length,(char *) pvod_str,&pvod_str_len);
    pvod_str [pvod_str_len]='\0';

    CRDDATA_MemcpyToLong(&(info->result.ucrid_info.ucrid),(XUCHAR*)pvod_str);

    return XSTATUS_OK;
}


PUBFUNC XBOOL CRDDATA_IsValid (_in_out_ CRDDATA *this,
                               _in_ XRESOLVE_INFO *info)
{
    XTIME current_time;
    XSTATUS status = XSTATUS_OK;

    /*If we don't have locators we also want to report on this*/
    if(info->result.loc_info_size == 0 )
        return XTRUE;

    status = TDATE_GetCurrent(&current_time);
    XDEBUG_ASSERT( status ==  XSTATUS_OK);
    if(status == XSTATUS_OK)
    {
	    /*We don't want to get an event that already in te past*/
        if ( TDATE_Compare(info->result.loc_info[0].start_time,current_time) >0 )
            return XTRUE;
    }
    return XFALSE;
}


















/*===========================================================================
             Mika's code
=============================================================================*/
/*----------------------------------------
parse a string of locators as locators come one after the other:
for example:
assume locators are:
A: channel 1, event id 15, day is 9 mjd and time is 0 
B: channel 1, event id 16, day is 10 mjd and time is 0 
string will be:
"010E0900010F0A00"
----------------------------------------*/
PRVFUNC XSTATUS CRDDATA_LocatorsParser (_in_ XUCHAR *str,
							            _out_ XLOCATION  *locations,
							            _out_ XUSHORT *size )
{

	XDEBUG_DEFINE_FUNC(CRDDATA_LocatorsParser)

	int i,j,len,modu;
	XUSHORT count_words=0;
	XUCHAR locate_str [CRDDATA_LOCATOR_SIZE+2];
	XSTATUS stat=XSTATUS_OK;

	*size=0;
	len=strlen ((char *)str);
	/*ignore last \0--seems len already not include it*/
	modu=((len)%(CRDDATA_LOCATOR_SIZE));

    if(modu != 0)
    {
	    XDEBUG_WARNING_3(0u, "len=%d,size=%d,modu=%d\n",len,11,modu);
        return XSTATUS_ERROR;
    }

	j=0; 
	for (i=0;i<len;i++){
		locate_str [j]=str[i];
		j++;
		if (j==CRDDATA_LOCATOR_SIZE){
			locate_str [CRDDATA_LOCATOR_SIZE]='\0';
			XDEBUG_HIGH_REPORT_2(0u, "---%d:%s\n",count_words,str);
			stat=CRDDATA_ParseLocation (locate_str,&(locations [count_words]));
			count_words++;
			j=0;
		}
	}
	*size=count_words;
	return stat;
}


/*---------------------------------
convert location string to locator
---------------------------------*/
PKGFUNC XSTATUS CRDDATA_ParseLocation (_in_ XSTRING locate_str_org,
									   _out_ XLOCATION *location )
{

	XDEBUG_DEFINE_FUNC(CRDDATA_ParseLocation)


	XUCHAR locate_str [CRDDATA_LOCATOR_SIZE_BINARY+1];
	int locate_str_len;
	MW_EVENT_REF mw_ev;
	XUCHAR *p_str;
	XSTATUS stat=XSTATUS_OK;
/*#ifdef SERIES_CONFIG_SERIES_QC_TEST
	XCRID_ID crid;
#endif*/

	/*init*/
    memset (&mw_ev,0,sizeof (MW_EVENT_REF));
	location->time.time=0;
	location->time.milli=0;
	location->duration=0;
	/*base64 changing*/
	if (stat==XSTATUS_OK){
		b64_decode ((char *)locate_str_org, strlen ((char *)locate_str_org),(char *) locate_str,&locate_str_len);
		locate_str [locate_str_len]='\0';
		p_str=locate_str;
	}
	/*get locator*/
	if (stat==XSTATUS_OK){
		CRDDATA_MemcpyToShort (&(mw_ev.service_ref.channel_key),(XUCHAR *)p_str);
		p_str=p_str+sizeof (XUSHORT);
		CRDDATA_MemcpyToShort (&(mw_ev.event_id),(XUCHAR *)p_str);
		p_str=p_str+sizeof (XUSHORT);
		mw_ev.service_ref.svl_id=ASTRA_SVL_ID;
		stat=XMW_LOCATOR_MakeEvent (XTRUE,mw_ev,&(location->locator));
	}
	/*get time*/
	if (stat==XSTATUS_OK)
		stat=CRDDATA_ParseMjdTimeB64 ((XSTRING) locate_str,2*sizeof (XUSHORT),XTRUE,&(location->time));
	/*get duration-duration isn't sent so it will be calulated as half an hour*/	
	if (stat==XSTATUS_OK){
		location->duration=1234567;
	}
	return stat;

}

/*---------------------------------
convert location string to locator
---------------------------------*/
PRVFUNC XSTATUS CRDDATA_ParseMjdTimeB64 (XSTRING time_str _in_,
										XUSHORT first_offset,
										XBOOL with_day_time,
								XTIME *time _out_)
{

	XDEBUG_DEFINE_FUNC(CRIDDOC_ParseMjdTimeB64)

	
	TDATE_MODIFIED_JULIAN_DATE mjd_time;
	XUSHORT start_time2=0;
	XCHAR *p_str;
	XSTATUS stat=XSTATUS_OK;


	/*note : start time 2 :
	if start time 2 is today and after: its time=real_time/2 i.e. real_time=time*2

	if its from yesterday or bfore , its time=65536-(real_time+1)/2
	i.e. real_time= 65536*2 -time*2-1-but that's how far it is from yesterday.
	I think if yesterday, what needs to be done is get today 0:0:0 and do delete of day_time*2*1000
  For mean while assume its today onwards since:
  in expiration you need to care for day only 
  in locators its only from today onwards.
  note:its in mili seconds
	*/
	
	
	p_str=(XCHAR *)time_str;
	p_str+=first_offset;
	CRDDATA_MemcpyToShort (&mjd_time.mjd,(XUCHAR *)p_str);

	p_str+=sizeof (XUSHORT);

	if (with_day_time==XTRUE){
		CRDDATA_MemcpyToShort (&start_time2,(XUCHAR *)p_str);
		*p_str+=sizeof (XUSHORT);

		if(start_time2 < 43200) /* today */
		{
			mjd_time.day_time = (XLONG)(start_time2) * 2;/*it has to be positive*/
		}
		else /* yesterday */
		{
			//should mjd be mjd--?
			mjd_time.day_time = 86400 - (65536 - (XLONG)(start_time2)) * 2 +1;/*it has to be positive*/
		}
	}
	else {
		mjd_time.day_time=0;
	}
	stat=TDATE_FromMJD (&mjd_time,time);

	return stat;
}

/*----------------------------------------
convert a decode result of b64 to short
------------------------------------*/
PRVFUNC void CRDDATA_MemcpyToShort (unsigned short * target,unsigned char * src)
{
	unsigned short target2;
	*target=0;
	/*first byte=src[0] *8 + second byte src [1]*/
	target2=((src [0] * 0x100) + (src[1]));
	*target=target2;
}

/*----------------------------------------
convert a decode result of b64 to long
------------------------------------*/
PKGFUNC void CRDDATA_MemcpyToLong (unsigned long * target,unsigned char * src)
{
	unsigned long target2;
	*target=0;
	/*first byte=src[0] *8 + second byte src [1]*/
	target2=((unsigned long)(src [0] * 0x1000000) + (unsigned long)(src [1] * 0x10000) + (unsigned long)(src [2] * 0x100) + (unsigned long)(src[3]));
	*target=target2;
}

