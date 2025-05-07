/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Database Manager
*  File Name           :    dea_tb.c
*  Author              :    Ian Parsons
*  Originated          :    02-02-03
*
*  Description         :    This file contains table handling functions for the digital
*                      :    emergency alert system.
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   blands  $$Date:   Sep 08 2004 13:50:34  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidea.h"

/* Intermodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "dea_tb.h"
#include "schduler.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dea.h"
#include "freelist.h"


static void NewTransportStreamDEA(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteDEA(TABLE *self, SUB_TABLE *sub_table);

static TABLE *MatchTableIdDEA(USHORT table_id);


const TABLE_CLASS dea_class =
{
	InitialiseTable,
	ScheduleTable,
	DescheduleTable,
	XconnectionCreated,
	XconnectionDestroyed,
	NewTransportStreamDEA,
	SubTableCompleteDEA,
	GetFirstSubTable,
	GetTableId,
	GetTimeout,
	GetPid,
#ifdef NORTH_AMERICAN_CABLE
	SearchForSubTable,
	SetAcqController,
	GetAcqController,
	MatchTableIdDEA
#endif /* NORTH_AMERICAN_CABLE */
};


TABLE table_dea =
{
	&dea_class,
	DEA,
	0,
	0,
	NULL,
	(ACQUISITION_CONTROLLER *)&scheduler,
	NULL
};




/*******************************************************************************
 *
 *  Function Name : DeaNewTransportStream
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void NewTransportStreamDEA(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
	SUB_TABLE *sub_table;
	TID_EXTENSIONS st_extensions = {0,0,0,EXTENSIONS_NONE};

	/* Check if the xconnection with new TS is being used to keep this table */
	if (GetCommonXconnectionNumber() == xconnection)
	{
		if(!transport_ref->valid) /* unknown network */
		{
			sub_table = (*self->class->GetFirstSubTable)(self, xconnection);

			if(sub_table == NULL)
			{
				if((sub_table = (*free_dea_sub_tables.Pop)(&free_dea_sub_tables)) != NULL)
				{
					(*sub_table->class->SetExtensions)(sub_table, &st_extensions);
					AddSubTable(self, sub_table);
				}
			}

			if(sub_table != NULL)
			{
				(void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
			}
		}
	}


}

/*******************************************************************************
 *
 *  Function Name : DeaSubTableComplete
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void SubTableCompleteDEA(TABLE *self, SUB_TABLE *sub_table)
{
    if((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
    {
        DEA_NewSection();
    }
    (*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
}



/*******************************************************************************
 *
 *  Function Name : DeaMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *MatchTableIdDEA(USHORT table_id)
{
    if(table_id == TID_DEA)
        return((TABLE *)&table_dea);

    return(NULL);
}


