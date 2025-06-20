/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Mosaic Service Module                               *
*  File Name           :  Mosaic.c                                            *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Mosaic Service               *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.9  $$Author:   santoshk  $$Date:   Apr 14 2006 11:14:54 *
*                                                                             *
******************************************************************************/

#include "type.h"

#ifdef FEATURE_MOSAIC
#include <string.h>
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
#include "mosaic.h"
#include "applog.h"
#include "stream.h"
#include "appevent.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

#if (defined _DEBUG  || defined WIN32)
        #define EPGE_DBG(params)   EPGE_MOSAIC_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

#define UNUSED_PHYSICAL_CELL (0xFF)
/*used to get the last or lowest row of a mosaic */
#define LAST_ROW                        (f_Mosaic.num_vertical_cells -1)
/*used to get the last column of a mosaic */
#define LAST_COL                        (f_Mosaic.num_horizontal_cells -1)

/* column number of  a given physical cell */
#define CELL_COL(physical_cell_index)               (physical_cell_index % (f_Mosaic.num_horizontal_cells))
/* row number of  a given physical cell */
#define CELL_ROW(physical_cell_index)               (physical_cell_index / (f_Mosaic.num_horizontal_cells))

/* used to get the height in terms of blocks */
#define LOGCELL_ROWS(logical_cell_index)        \
    (  CELL_ROW(f_Mosaic.log_cells[logical_cell_index].last_elem_cell) -       \
       CELL_ROW(f_Mosaic.log_cells[logical_cell_index].first_elem_cell) +1 )
/* used to get the width in terms of blocks */
#define LOGCELL_COLS(logical_cell_index)        \
    (  CELL_COL(f_Mosaic.log_cells[logical_cell_index].last_elem_cell) -       \
       CELL_COL(f_Mosaic.log_cells[logical_cell_index].first_elem_cell) +1 )

/* to get the X position in terms of block */
#define LOGCELL_X(logical_cell_index)            CELL_COL(f_Mosaic.log_cells[logical_cell_index].first_elem_cell)
/* to get the Y position in terms of block */
#define LOGCELL_Y(logical_cell_index)            CELL_ROW(f_Mosaic.log_cells[logical_cell_index].first_elem_cell)

static struct
{
    LOGICAL_CELL    log_cells[MAXCELLS];
    UBYTE           logcell_count;
    USHORT          num_horizontal_cells;       /*the number of physical cells in a row of mosaic*/
    USHORT          num_vertical_cells;         /*the number of physical cells in a col of mosaic*/
    UBYTE           map_physical_to_logical[MAXCELLS];
    SERVICE_REF     service_ref;
    BOOLEAN         entry_point;
} f_Mosaic;


/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
static BOOLEAN
    IsSameLogicalCell (USHORT curr_cell_index, SHORT neighbour_cell_index);
static BOOLEAN
    CompareDVBServiceRef(SERVICE_REF *first_service_ref, SERVICE_REF *second_service_ref);

/*********************External Functions exposed*****************************/

STATUS
    ENGAPIMosaicGetMosaicServiceInformation(_in_ LOCATOR *locator,
                                            _out_ MOSAIC_SERVICE_INFO *mos_serv_info)
    {
        STATUS              status              = ERROR             ;

        EPGE_ENTRY_DBG((" ENGAPIMosaicGetMosaicServiceInformation "));
        if(locator != NULL)
        {
            EPGE_DBG(("ENGAPIMosaicGetMosaicServiceInformation: Paramter: Service Ref = [%d:%d:%d]", locator->loc.srv_ref.service_id, locator->loc.srv_ref.transport_stream_id, locator->loc.srv_ref.original_network_id));
            status = MOSAIC_Init(locator);
            EPGE_DBG(("ENGAPIMosaicGetMosaicServiceInformation : MOSAIC_Init Status = %d ", status));
            if(status == OK)
            {
                if(mos_serv_info != NULL)
                {
                    mos_serv_info->isEntryPt                = f_Mosaic.entry_point;
                    mos_serv_info->numberOfHorizontalCells  = (SHORT)f_Mosaic.num_horizontal_cells;
                    mos_serv_info->numberOfVerticalCells    = (SHORT)f_Mosaic.num_vertical_cells;
                       EPGE_DBG(("ENGAPIMosaicGetMosaicServiceInformation : isEntryPt = %d,numberOfHorizontalCells = %d,numberOfVerticalCells = %d ", mos_serv_info->isEntryPt,mos_serv_info->numberOfHorizontalCells,mos_serv_info->numberOfVerticalCells));
                }
                else
                {
                    status = ERROR;
                    EPGE_ERROR_DBG(("ENGAPIMosaicGetMosaicServiceInformation :  mos_serv_info is NULL"));
                }
            }
        }
        EPGE_EXIT_DBG((" ENGAPIMosaicGetMosaicServiceInformation "));
        return status;
    }

STATUS
    ENGAPIMosaicGetMosaicLogicalCellListSize(_in_ LOCATOR *locator, _out_ USHORT *size)
    {
        STATUS              status              = ERROR             ;
        EPGE_ENTRY_DBG((" ENGAPIMosaicGetMosaicLogicalCellListSize "));
        if( locator != NULL )
        {
            EPGE_DBG(("ENGAPIMosaicGetMosaicLogicalCellListSize: Paramter: Service Ref = [%d:%d:%d]", locator->loc.srv_ref.service_id, locator->loc.srv_ref.transport_stream_id, locator->loc.srv_ref.original_network_id));
            status = MOSAIC_Init(locator);
            EPGE_DBG(("ENGAPIMosaicGetMosaicLogicalCellListSize : MOSAIC_Init Status = %d ", status));
            if((status == OK) && (size != NULL))
            {
                *size = f_Mosaic.logcell_count;
                EPGE_DBG(("ENGAPIMosaicGetMosaicLogicalCellListSize : size = %d ", *size));
            }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("ENGAPIMosaicGetMosaicLogicalCellListSize "));
            }
        }
        EPGE_EXIT_DBG((" ENGAPIMosaicGetMosaicLogicalCellListSize "));
        return status;
    }

STATUS
    ENGAPIMosaicGetMosaicLogicalCellLocatorList(_in_ LOCATOR *locator,
                                                _out_ MOSAIC_CELL_LOCATOR **mos_cell_loc)
    {
        STATUS              status              = ERROR             ;
        USHORT              mosaic_index               = 0                 ;
        EPGE_ENTRY_DBG((" ENGAPIMosaicGetMosaicLogicalCellLocatorList "));
        if( locator != NULL )
        {
            EPGE_DBG(("ENGAPIMosaicGetMosaicLogicalCellLocatorList: Paramter: Service Ref = [%d:%d:%d]", locator->loc.srv_ref.service_id, locator->loc.srv_ref.transport_stream_id, locator->loc.srv_ref.original_network_id));
            status = MOSAIC_Init(locator);
            EPGE_DBG(("ENGAPIMosaicGetMosaicLogicalCellLocatorList : MOSAIC_Init Status = %d ", status));
            if(status == OK)
            {
                if(*mos_cell_loc != NULL)
                {
                    EPGE_DBG(("ENGAPIMosaicGetMosaicLogicalCellLocatorList : Valid Mosaic cell locator - Logicall Cell Count = [%d]", f_Mosaic.logcell_count));
                    for(mosaic_index = 0; mosaic_index < f_Mosaic.logcell_count; mosaic_index++)
                    {
                        (*mos_cell_loc + mosaic_index)->cellId = f_Mosaic.log_cells[mosaic_index].logical_cell_id;

                        (*mos_cell_loc + mosaic_index)->left   =   MOSAIC_GetNextCellIndex(mosaic_index, DIR_LEFT);
                        (*mos_cell_loc + mosaic_index)->right  =   MOSAIC_GetNextCellIndex(mosaic_index, DIR_RIGHT);
                        (*mos_cell_loc + mosaic_index)->up     =   MOSAIC_GetNextCellIndex(mosaic_index, DIR_UP);
                        (*mos_cell_loc + mosaic_index)->down   =   MOSAIC_GetNextCellIndex(mosaic_index, DIR_DOWN);
                    }
                }
                else
                {
                    status = ERROR;
                    EPGE_ERROR_DBG(("ENGAPIMosaicGetMosaicLogicalCellLocatorList : mos_cell_loc is NULL"));
                }
            }
        }
        EPGE_EXIT_DBG((" ENGAPIMosaicGetMosaicLogicalCellLocatorList "));
        return status;
    }

STATUS
    ENGAPIMosaicGetMosaicCell(_in_ LOCATOR *locator, _out_ MOSAIC_CELL *mos_cell, _in_ USHORT cellId)
    {
        STATUS              status              = ERROR             ;
        USHORT              mosaic_index               = 0                 ;

        EPGE_ENTRY_DBG((" ENGAPIMosaicGetMosaicCell "));
        if( locator != NULL )
        {
            EPGE_DBG(("ENGAPIMosaicGetMosaicCell: Paramter: Service Ref = [%d:%d:%d]", locator->loc.srv_ref.service_id, locator->loc.srv_ref.transport_stream_id, locator->loc.srv_ref.original_network_id));
            status = MOSAIC_Init(locator);
            EPGE_DBG(("ENGAPIMosaicGetMosaicCell : MOSAIC_Init Status = %d ", status));
            if(status == OK)
            {
                if( mos_cell != NULL)
                {
                    EPGE_DBG(("ENGAPIMosaicGetMosaicLogicalCellLocatorList : Valid Mosaic cell "));
                    for(mosaic_index = 0; mosaic_index<f_Mosaic.logcell_count; mosaic_index++)
                    {
                        if(f_Mosaic.log_cells[mosaic_index].logical_cell_id == cellId)
                        {
                            break;
                        }
                    }

                    mos_cell->x                 = LOGCELL_X(mosaic_index);
                    mos_cell->y                 = LOGCELL_Y(mosaic_index);
                    mos_cell->height            = LOGCELL_ROWS(mosaic_index);
                    mos_cell->width             = LOGCELL_COLS(mosaic_index);
                    mos_cell->presentationType  = f_Mosaic.log_cells[mosaic_index].cell_presentation_info;

                    status |= MOSAIC_GetLinkage(locator, cellId, &mos_cell->locator.loc.evt_ref,
                                                (USHORT*)&mos_cell->linkageType);
                }
                else
                {
                    status = ERROR;
                    EPGE_ERROR_DBG(("ENGAPIMosaicGetMosaicCell : mos_cell is NULL"));
                }

            }
        }

        EPGE_EXIT_DBG((" ENGAPIMosaicGetMosaicCell "));
        return status;
    }

STATUS ENGAPISetMosaicCellComponent(_in_ LOCATOR *service_locator,_in_ UBYTE logical_cell_id)
{
      MOSIAC_AUDIO_SELECTION_TYPE type = {0};
      STATUS status = ERROR;
      XCONNECTION xconn = 0;

      EPGE_ENTRY_DBG((" ENGAPISetMosaicCellComponent "));

      status = CLIENT_GetMosaicAudioSelectionType((void *)&type);
      if (OK == status)
      {
          switch(type)
          {
              case LOGICAL_CELL_TO_PMT_INDEX:
              status = STREAM_SelectAudioByIndex(logical_cell_id);
              break;

              default:
              status = ERROR;
              break;
          }
      }
      else
      {
          status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, NULL);
          if (OK == status)
          {
              status = STREAM_SelectComponent(service_locator, (UBYTE)logical_cell_id, xconn);
          }
      }

      EPGE_EXIT_DBG((" ENGAPISetMosaicCellComponent "));
      return status;
}

/****************Functions Internal To AppEngine ******************************/

STATUS
    MOSAIC_Init(_in_ LOCATOR *locator)
    {
        STATUS      status                  = OK;
        USHORT      horizontal              = 0;
        USHORT      vertical                = 0;
        UBYTE       actual_logcell_count    = 0;
        USHORT      total_phycell_count     = 0;
        UBYTE       i                       = 0;
        USHORT      cols                    = 0;
        USHORT      rows                    = 0;
        USHORT      cell                    = 0;
        BOOLEAN     entry_point             = FALSE;
        BOOLEAN     isSameDVBServiceRef     = FALSE;
        SERVICE_REF *service_ref            = NULL;

        EPGE_ENTRY_DBG((" MOSAIC_Init "));
        isSameDVBServiceRef = CompareDVBServiceRef(&locator->loc.srv_ref, &f_Mosaic.service_ref);
        EPGE_DBG(("MOSAIC_Init : CompareDVBServiceRef isSameDVBServiceRef = %d ", isSameDVBServiceRef));
        if(!isSameDVBServiceRef){

            service_ref = &(locator->loc.srv_ref);

            status = APICommenceMosaicEnquiry();
            EPGE_DBG(("MOSAIC_Init : APICommenceMosaicEnquiry Status = %d ", status));
            if(status == OK)
            {

#if API==31
                status = APIMosaicInfo(*service_ref, &horizontal, &vertical, &entry_point);
                EPGE_DBG(("MOSAIC_Init : APIMosaicInfo Status = %d,horizontal = %d,vertical = %d,entry_point = %d ", status,horizontal,vertical,entry_point));
                status |= APIMosaicCells(*service_ref,f_Mosaic.log_cells, &actual_logcell_count, MAXCELLS);
#else
                EPGE_DBG(("MOSAIC_Init : APIMosaicInfo: Input: service_ref = [%d:%d:%d] ", service_ref->service_id, service_ref->transport_stream_id, service_ref->original_network_id));
                status = APIMosaicInfo(service_ref, &horizontal, &vertical, &entry_point);
                EPGE_DBG(("MOSAIC_Init : APIMosaicInfo: Output:  Status = [%d] horizontal = [%d] vertical = [%d] entry_point = [%d] ", status,horizontal,vertical,entry_point));
                status |= APIMosaicCells(service_ref,f_Mosaic.log_cells, &actual_logcell_count, MAXCELLS);
#endif
                EPGE_DBG(("MOSAIC_Init: APIMosaicCells: Output: actual_logcell_count = [%d] status = [%d]", actual_logcell_count, status));

                if(status == OK)
                {
                    /*total number of cells is equal to the product of number_of_horizontal and number_of_vertical blocks*/
                    EPGE_DBG(("MOSAIC_Init: Valid Mosaic cells present "));
                    f_Mosaic.entry_point = entry_point;
                    f_Mosaic.num_horizontal_cells = horizontal;
                    f_Mosaic.num_vertical_cells  = vertical;
                    total_phycell_count = horizontal * vertical;

                    f_Mosaic.logcell_count = actual_logcell_count;

                    /* Storing the service_ref */
                    f_Mosaic.service_ref = *service_ref;


                    /* Default all physical cells to unused */
                    for (i = 0; i <total_phycell_count ; i++)
                    {
                        f_Mosaic.map_physical_to_logical[i] = UNUSED_PHYSICAL_CELL;
                    }

                    /* Assign all physical cells to relevant logical_cell_id's  if they belong to same logical cell*/
                    for (i = 0; i < actual_logcell_count; i++)
                    {
                        EPGE_DBG(("MOSAIC_Init: For logical_cell_id = %d the first_elem_cell = [%d] & last_elem_cell = [%d]", \
                            f_Mosaic.log_cells[i].logical_cell_id, f_Mosaic.log_cells[i].first_elem_cell, f_Mosaic.log_cells[i].last_elem_cell));
                        for (rows = 0; rows < LOGCELL_ROWS(i); rows ++)
                        {
                            cell = (USHORT)(f_Mosaic.log_cells[i].first_elem_cell + (f_Mosaic.num_horizontal_cells)*rows);
                            for (cols=0; cols < LOGCELL_COLS(i); cols ++, cell++)
                            {
                                f_Mosaic.map_physical_to_logical[cell] = (UBYTE)i;
                                EPGE_DBG(("MOSAIC_Init: Mapping: Physical cell index = [%d] to logical cell index = [%d]", cell, i));
                            }
                        }
                    }
                }

                APIFinishMosaicEnquiry();
            }
        }
        EPGE_EXIT_DBG((" MOSAIC_Init "));
        return status;
    }

STATUS
    MOSAIC_GetLinkage(_in_ LOCATOR *locator, _in_ USHORT logical_cell_id, _out_ DVB_EVENT_REF *dvb_event_ref, _out_ USHORT *link_type)
    {
        STATUS              status           = ERROR                ;
        CELLINK             cell_linkage = {{0}};
        UBYTE               linkage_type     = (UBYTE)-1            ;
        CELL_LINKAGE_TYPE   link             = UNDEFINED            ;
        SERVICE_REF         service_ref      = {0}                  ;

        EPGE_ENTRY_DBG((" MOSAIC_GetLinkage "));
        service_ref = locator->loc.srv_ref;

        EPGE_DBG(("MOSAIC_Init : APIMosaicCellLinkage: Input: service_ref = [%d:%d:%d] logical_cell_id = [%d]",
                service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id, logical_cell_id));
        status = APIMosaicCellLinkage(&service_ref, (UBYTE)logical_cell_id, &linkage_type, &cell_linkage);
        EPGE_DBG(("MOSAIC_GetLinkage : APIMosaicCellLinkage: Output: Status = %d,linkage_type = %d ", status, linkage_type));

        *link_type = linkage_type;
        link = (CELL_LINKAGE_TYPE)linkage_type;
        switch (link)
        {
            case UNDEFINED:
            case BOUQUET_LINK:
                break;
            case SERVICE_LINK:
            case MOSAIC_LINK:
                dvb_event_ref->event_id            = 0;
                dvb_event_ref->service_id          = cell_linkage.service_ref.service_id;
                dvb_event_ref->transport_stream_id = cell_linkage.service_ref.transport_stream_id;
                dvb_event_ref->original_network_id = cell_linkage.service_ref.original_network_id;
                status = OK;
                break;
            case EVENT_LINK:
#if API==31
                dvb_event_ref->event_id            = cell_linkage.event_ref.event_id;
                dvb_event_ref->service_id          = cell_linkage.event_ref.service.service_id;
                dvb_event_ref->transport_stream_id = cell_linkage.event_ref.service.transport_stream_id;
                dvb_event_ref->original_network_id = cell_linkage.event_ref.service.original_network_id;
#else
                dvb_event_ref->event_id            = cell_linkage.dvb_event_ref.event_id;
                dvb_event_ref->service_id          = cell_linkage.dvb_event_ref.service_id;
                dvb_event_ref->transport_stream_id = cell_linkage.dvb_event_ref.transport_stream_id;
                dvb_event_ref->original_network_id = cell_linkage.dvb_event_ref.original_network_id;
#endif
                status = OK;
                break;
            default:
                 status = ERROR;
                 EPGE_ERROR_DBG((" MOSAIC_GetLinkage : Invalid link type"));
                break;
        }
        EPGE_EXIT_DBG((" MOSAIC_GetLinkage "));
        return status;
    }


USHORT
    MOSAIC_GetNextCellIndex(_in_ USHORT curr_log_cell_index ,_in_ MOSIAC_DIRECTION direction)
    {
        UBYTE           new_physical_cell_index     = 0         ;
        UBYTE           curr_physical_cell_index    = 0         ;
        USHORT          next_log_cell_index         = 0         ;
        STATUS          status = ERROR;
        MOSIAC_DIRECTION_TYPE type = {0};

        EPGE_ENTRY_DBG((" MOSAIC_GetNextCellIndex "));

        status = CLIENT_GetMosaicNavigationDirection(direction,(void *)&type);
        curr_physical_cell_index = f_Mosaic.log_cells[curr_log_cell_index].first_elem_cell;

        /* assigning given index to required next index as the next index is to be calculated w.r.t current index*/
        new_physical_cell_index = curr_physical_cell_index;
        EPGE_DBG(("MOSAIC_GetNextCellIndex: curr_log_cell_index = [%d] direction = %d", curr_log_cell_index,direction));
        do
        {
            switch(direction)
            {
            case DIR_UP:
                if(CELL_ROW(new_physical_cell_index)==0)
                {
                        new_physical_cell_index += (SHORT)(f_Mosaic.num_horizontal_cells*(f_Mosaic.num_vertical_cells - 1));
                }
                else
                {
                        new_physical_cell_index -= f_Mosaic.num_horizontal_cells;
                }
                break;

            case DIR_RIGHT:
                if (status == OK)
                {
                    if(type != INCREMENT)
                    {
                       EPGE_ERROR_DBG(("MOSAIC_GetNextCellIndex : Only INCREMENT type is supported for RIGHT"));
                    }
                    else
                    {
                       if( new_physical_cell_index <(f_Mosaic.num_horizontal_cells*f_Mosaic.num_vertical_cells ))
                       new_physical_cell_index++;
                    }
                }
                else
                {
                   if (CELL_COL(new_physical_cell_index) == LAST_COL)
                   {
                       new_physical_cell_index -= (f_Mosaic.num_horizontal_cells -1);
                   }
                   else
                   {
                      new_physical_cell_index++;
                   }
                }
                break;

            case DIR_DOWN:
                if (CELL_ROW(new_physical_cell_index) == LAST_ROW)
                {
                    new_physical_cell_index = CELL_COL(new_physical_cell_index);
                }
                else
                {
                    new_physical_cell_index += f_Mosaic.num_horizontal_cells;
                }
                break;

            case DIR_LEFT:
                if(status == OK)
                {
                   if(type != DECREMENT)
                   {
                      EPGE_ERROR_DBG(("MOSAIC_GetNextCellIndex : Only DECREMENT type is supported for LEFT"));
                   }
                   else
                   {
                      if(new_physical_cell_index !=0)
                      new_physical_cell_index--;
                   }
                }
                else
                {
                   if (CELL_COL(new_physical_cell_index)==0)
                   {
                        new_physical_cell_index += (f_Mosaic.num_horizontal_cells -1);
                   }
                   else
                   {
                        new_physical_cell_index--;
                   }
                }
                break;

            default:
                break;
            }/* End Switch (direction) */

            /* ULive00687179: Continue to find the next cell until:: the next logical cell index is not UNUSED_PHYSICAL_CELL
            Or (the next cell belong to the same logical group && having same physical cell index ) */
        }while ( (f_Mosaic.map_physical_to_logical[new_physical_cell_index] == UNUSED_PHYSICAL_CELL)
                || ( IsSameLogicalCell(curr_physical_cell_index, new_physical_cell_index) && (curr_physical_cell_index != new_physical_cell_index) ) );

       next_log_cell_index = f_Mosaic.map_physical_to_logical[new_physical_cell_index];
       EPGE_DBG(("MOSAIC_GetNextCellIndex: New index found - next_log_cell_index = [%d]", next_log_cell_index));

       EPGE_EXIT_DBG((" MOSAIC_GetNextCellIndex "));
       return next_log_cell_index;
    }


/****************************Static Functions *************************************/

/* ''  Do the two cells passed here have the same logical cell id? */
static BOOLEAN
    IsSameLogicalCell (USHORT curr_cell_index, SHORT neighbour_cell_index)
    {
        BOOLEAN ret = FALSE;

        if(f_Mosaic.map_physical_to_logical[curr_cell_index] == f_Mosaic.map_physical_to_logical[neighbour_cell_index])
        {
            EPGE_DBG(("IsSameLogicalCell: Same logical cell - curr_cell_index = [%d] neighbour_cell_index = [%d]", curr_cell_index, neighbour_cell_index));
            ret = TRUE;
        }
        return  ret;
    }

static BOOLEAN
    CompareDVBServiceRef(SERVICE_REF *first_service_ref, SERVICE_REF *second_service_ref)
    {
        BOOLEAN ret = FALSE;

        if((first_service_ref != NULL) && (second_service_ref != NULL) &&
            (first_service_ref->original_network_id == second_service_ref->original_network_id)&&
            (first_service_ref->transport_stream_id == second_service_ref->transport_stream_id)&&
            (first_service_ref->service_id == second_service_ref->service_id))
        {
            EPGE_DBG(("CompareDVBServiceRef: Service reference are equal "));
            ret = TRUE;
        }

        return ret;
    }

void MOSAIC_HandleSDTUpdate(void)
{
   memset(&(f_Mosaic.service_ref), 0, sizeof(SERVICE_REF));
}	

#endif /* FEATURE_MOSAIC */
