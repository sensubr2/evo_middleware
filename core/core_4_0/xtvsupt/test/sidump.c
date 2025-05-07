/******************************************************************************
*  Copyright (c) 1996  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*  Project Name        	: XTV
*  File Name           	: sidump.c
*  Author              		: Pramod Mohan / Ajay P.V.
*  Originated          	: 04/02/2014
*
*  Description         	: This file is to extract the SI information from various tables and generate an XML file.
*
*
*******************************************************************************/

#ifndef ENABLE_MHSI_SUPPORT

/* ANSI includes */
#include <stdio.h>
#include <time.h>               /* Needed for gdb.h */
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"                 /* General types */
#include "ucos.h"                /* needed for rtc.h */
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "tv_core.h"
#include "rtc.h"
#include "coretask.h"
#include "cmi_cmm.h"        /* Compact memory manager */
#include "crcommon.h"       /* Common CRID resolver routines */
#include "crtimes.h"             /* Common time conversion routines */
#include "crmatch.h"          /* CRID match store */
#include "xpush_types.h"     /* Needed by crievent.h ... */
#include "cridres.h"            /* ... and also needed by crievent.h, which is ... */
#include "crievent.h"           /* ... needed by cridsrs.h */
#include "cridsrs.h"             /* CRID Search store */
#include "crparser.h"          /* CRID parser */
#include "crsmain.h"           /* This module */
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"



PRVFUNC void DumpEventsInService (const SERVICE_REF  this_service,const ULONG  event_start_time,const ULONG  event_end_time);
PUBFUNC STATUS DumpEITSCData(ULONG  event_start_time,ULONG  event_end_time);
extern PUBFUNC STATUS GetFirstService(SERVICE_REF * /* Out */ first_service_ptr);
extern PUBFUNC STATUS GetNextService (SERVICE_REF * /* In/Out */ this_service_ptr);

FILE *fp = NULL;

PUBFUNC STATUS DumpEITSCData(ULONG  event_start_time,ULONG  event_end_time)
{
	STATUS            status = NOT_OK;
#ifdef CDI	
    SERVICE_REF       this_service;
	SERVICE_REF       first_service_ptr;
	BOOLEAN			  bSearch = TRUE;

    /* Find first service */
    if (OK != DBM_GetFirstService(&this_service))
    {
        /* No services in database. Odd, but return tidily all the same as
           this isn't a problem */
        /**********/
        /* RETURN */
        /**********/

        return OK;
    }

	first_service_ptr.service_id = this_service.service_id;
    first_service_ptr.original_network_id = this_service.original_network_id;
    first_service_ptr.transport_stream_id = this_service.transport_stream_id;

	fp = fopen("/NDS/bin/content.xml", "w");
	if(fp != NULL)
	{
		fprintf(fp, "<?xml version=\"1.0\"?>\n");
		fprintf(fp, "<StreamConfiguration projectName=\"Sample\">\n");
		fprintf(fp, "\t<SI_INFO>\n");

	    /* Keep searching until we search all services */
	    while (bSearch)
	    {
	        
            /* Search this service for events in time range */
            DumpEventsInService(this_service, event_start_time, event_end_time);

            /* Next service */
            status = DBM_GetNextService(&this_service);

            if(OK != status)
            {
                /* Something unexpected has happened. The safest thing to do is to tell the
                    caller that we have completed the searches for all the services. This will
                    allow the caller to schedule the start of the next search cycle as normal,
                    and hope things go a bit better then. We can't continue searching, as we have
                    an invalid next service value. */
                this_service.service_id = first_service_ptr.service_id;
                this_service.original_network_id = first_service_ptr.original_network_id;
                this_service.transport_stream_id = first_service_ptr.transport_stream_id;
            }

			if((this_service.service_id == first_service_ptr.service_id)&&
		  		(this_service.original_network_id == first_service_ptr.original_network_id)&&
		  		(this_service.transport_stream_id == first_service_ptr.transport_stream_id))
			{
				bSearch = FALSE;
			}				
	    }
		fprintf(fp, "\t</SI_INFO>\n");
		fprintf(fp, "</StreamConfiguration>\n");
		fclose(fp);

		CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DumpEITSCData","XML file created successfully"));
	}
	else
	{
		CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DumpEITSCData","ERROR!!! Not able to open the file"));
		status = NOT_OK;
	}
#else
	CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DumpEITSCData","This is NOT supported for HDI builds"));
#endif

	return status;
}

PRVFUNC void DumpEventsInService (const SERVICE_REF  this_service,const ULONG  event_start_time,const ULONG  event_end_time)
{
#ifdef CDI
    CR_EVENT_DATA 			event_data;
	GENRE_SCH_GRID_EVENT 	event_info;
	DVB_EVENT_REF 			dvb_event_ref;
	TABLE_TYPE				table_type = BAT;
    NDS_TIME*				nds_time = (NDS_TIME*)APIMalloc(sizeof(NDS_TIME));
	SERVICE_REF*			service_ref = (SERVICE_REF*)APIMalloc(sizeof(SERVICE_REF));
	UBYTE 					event_name[MAX_DVB_TITLE+1] = {0};
	UBYTE					start_time[50] = {0};
	UBYTE					service_name[50] = {0};
	UBYTE					service_type;
	USHORT					chNum;
	BOOLEAN 				b_event_found = FALSE;
	static USHORT			event_count = 1;
	/* Enable this to print data on console */
	/* UBYTE					msg[2000]; */
	
	/* Initialise event_name pointer */
    event_info.event_name = event_name;

    /* Find the info for the first event in the service which starts at or after event_start_time*/
    if(OK == DBM_Get_First_Event_Info(this_service, event_start_time,&event_data))
    {
        b_event_found = TRUE;
    }

	service_ref->service_id 			= event_data.service_id;
	service_ref->transport_stream_id 	= event_data.transport_stream_id;
	service_ref->original_network_id 	= event_data.original_network_id;

	/* Fetch the Service Type --- Service type definitions present in Apisvm.h*/
	APIServiceType(service_ref, &service_type);

	/* Fetch the service name */
	APIServiceName(service_ref, (UBYTE*)&service_name, 0xFF);

	/* Fetch the Channel number */
	APIServiceRefToPseudoCh(service_ref, &chNum, table_type);

	fprintf(fp, "\t<Service CHNUM=\"%d\">\n",chNum);
	fprintf(fp,"\t\t<NID>%d</NID>\n",event_data.original_network_id);
	fprintf(fp,"\t\t<TSID>%d</TSID>\n",event_data.transport_stream_id);
	fprintf(fp,"\t\t<SID>%d</SID>\n",event_data.service_id);
	fprintf(fp,"\t\t<CHNUM>%d</CHNUM>\n",chNum);
	fprintf(fp,"\t\t<SNAME>%s</SNAME>\n",service_name);
	fprintf(fp,"\t\t<STYPE>%s</STYPE>\n",(service_type == 1)?"SD":((service_type == 2)?"RADIO":((service_type == 25)?"HD":"UNKNOWN")));
	fprintf(fp, "\t\t<EventList>\n");
	event_count = 1;

    /* Loop through all programs on this service, from event_start_time to event_end_time */
    while((b_event_found) && (event_data.start_time.time <= event_end_time))
    {
		dvb_event_ref.event_id = event_data.event_id;
		dvb_event_ref.service_id = event_data.service_id;
		dvb_event_ref.transport_stream_id = event_data.transport_stream_id;
		dvb_event_ref.original_network_id = event_data.original_network_id;

		/* Populate event_info structure values*/
		APISchGetEventInfoByEventId(&dvb_event_ref,&event_info,MAX_DVB_TITLE+1);

		/* Fetch time stamp. Time stamp will be in UTC  */
		ConvertTimeStampToNdsTime(event_data.start_time.time,nds_time);
		ConvertNdsTimetoISO8601(nds_time,(UBYTE*)&start_time);

		
		/* Enable this to print data on console */
		/*
			 sprintf(msg,"nid:%d\t tsid:%d\t sid:%d\t chNum:%d\t Sname:%s\t Stype:%s\t Genre:0x%x\t eid:%d\t Ename:%s\t start_time:%s\t dur:%d\t series:%s\t Parental:%d\n",
		        event_data.original_network_id,
		        event_data.transport_stream_id,
		        event_data.service_id,
		        chNum,
		        service_name,
		        (service_type == 1)?"SD":((service_type == 2)?"RADIO":((service_type == 25)?"HD":"UNKNOWN")),
		        event_info.event_genre,
		        event_data.event_id,
		        event_info.event_name,
		        start_time,
		        event_info.event_duration/60,
		        (event_data.series_id == 0)?"NO":"YES",
		        event_info.event_rating);

			 printf("%s\n",msg);
		*/

		fprintf(fp, "\t\t\t<Event serialNumber=\"%d\">\n",event_count);

		fprintf(fp,"\t\t\t\t<GENRE>0x%x</GENRE>\n",event_info.event_genre);
		fprintf(fp,"\t\t\t\t<EID>%d</EID>\n",event_data.event_id);
		fprintf(fp,"\t\t\t\t<ENAME>%s</ENAME>\n",event_info.event_name);
		fprintf(fp,"\t\t\t\t<ESTART_TIME>%s</ESTART_TIME>\n",start_time);
		fprintf(fp,"\t\t\t\t<EDURN>%ul</EDURN>\n",event_info.event_duration/60);
		fprintf(fp,"\t\t\t\t<SERIES>%s</SERIES>\n",(event_data.series_id == 0)?"NO":"YES");
		fprintf(fp,"\t\t\t\t<PARENTAL>%d</PARENTAL>\n",event_info.event_rating);		

		fprintf(fp, "\t\t\t</Event>\n");
		event_count++;

        /*Get next event info on this service*/
        b_event_found = FALSE;
        if (OK ==  DBM_Get_Next_Event_Info(&event_data))
        {
            b_event_found = TRUE;
        }
    }
	fprintf(fp, "\t\t</EventList>\n");
	fprintf(fp, "\t</Service>\n");
#else
	CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DumpEITSCData","This is NOT supported for HDI builds"));
#endif	
}

#endif /*#ifndef ENABLE_MHSI_SUPPORT*/

