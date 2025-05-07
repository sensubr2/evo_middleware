/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: Mosaic
*  File Name           : MOS_NQ.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         : Mosaic API functions
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:15:10  $
*
******************************************************************************/

/* ANSI Includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "dvb.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"

#define ENTRY_POINT_FALSE   ((UBYTE) 0)
#define MAX_LOGICAL_CELLS_PER_DESCRIPTOR    (37)

typedef struct
{
  USHORT *horizontal;
  USHORT *vertical;
  BOOLEAN *entry_point;
  LOGICAL_CELL *logical_cell;
  UBYTE *cell_count;
  UBYTE max_cell_count;
  UBYTE logical_cell_id;
  UBYTE *linkage_type;
  CELLINK *cell_linkage;
}MOSTYP;

static STATUS MosaicEnquiry( BOOLEAN commence_finish);
static STATUS ProcessMosaicDescriptor(UBYTE *section, USHORT *bits_processed, DESCRIPTOR_HEAD *desc, MOSTYP *mostyp, MOSAIC_ENQUIRY mos_typ);
static STATUS ProcessMosaicSection(UBYTE *section, SERVICE_REF *mosaic_service, MOSTYP *mostyp, MOSAIC_ENQUIRY typ);
static STATUS ProcessMosaicTable(SERVICE_REF *mosaic_service, MOSTYP *mostyp, MOSAIC_ENQUIRY typ);
static void JumpOverMosaic(UBYTE *section, USHORT *bits_processed, DESCRIPTOR_HEAD *desc);

/*******************************************************************************
 *
 *  Function Name : APICommenceMosaicEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APICommenceMosaicEnquiry(void)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICommenceMosaicEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

    status = MosaicEnquiry((BOOLEAN)COMMENCE);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICommenceMosaicEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIFinishMosaicEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIFinishMosaicEnquiry(void)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIFinishMosaicEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

    status = MosaicEnquiry((BOOLEAN)FINISH);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIFinishMosaicEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : MosaicEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS MosaicEnquiry( BOOLEAN commence_finish)
{
  static DB_ACCESS_CONTROL access_sdt;
  static DB_ACCESS_CONTROL access_sdta;
  STATUS status;

  if(commence_finish == (BOOLEAN)COMMENCE)
  {
    status = OpenTable(&access_sdt, SDT, SDT_TIMEOUT, XCONNECTION_INVALID);
    if (status == OK)
    {
        status = OpenTable(&access_sdta, SDTA, SDT_TIMEOUT, XCONNECTION_INVALID);
        if (status != OK)
        {
            CloseTable(&access_sdt);
        }
    }
  }
  else
  {
    status = CloseTable(&access_sdt);
    status |= CloseTable(&access_sdta);
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIMosaicInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIMosaicInfo(const SERVICE_REF *mosaic_service, USHORT *horizontal, USHORT *vertical, BOOLEAN *entry_point)
{
  STATUS status;
  MOSTYP mostyp;

  mostyp.horizontal = horizontal;
  mostyp.vertical = vertical;
  mostyp.entry_point = entry_point;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIMosaicInfo", "Called by task %03lu", CORE_GET_TASK_ID));

  status = ProcessMosaicTable((SERVICE_REF *)mosaic_service, &mostyp, ELEMENTARY);

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIMosaicInfo", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIMosaicCells
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIMosaicCells(const SERVICE_REF *mosaic_service, LOGICAL_CELL *logical_cell, UBYTE *cell_count, UBYTE max_cell_count)
{
  STATUS status;
  MOSTYP mostyp;

  *cell_count = 0; /* Defensive measure. */

  mostyp.logical_cell = logical_cell;
  mostyp.cell_count = cell_count;
  mostyp.max_cell_count = max_cell_count;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIMosaicCells", "Called by task %03lu", CORE_GET_TASK_ID));

  status = ProcessMosaicTable((SERVICE_REF *)mosaic_service, &mostyp, LOGICAL);

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIMosaicCells", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIMosaicCellLinkage
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIMosaicCellLinkage(const SERVICE_REF *mosaic_service, UBYTE logical_cell_id, UBYTE *linkage_type, CELLINK *cell_linkage)
{
  STATUS status;
  MOSTYP mostyp;

  mostyp.logical_cell_id = logical_cell_id;
  mostyp.linkage_type = linkage_type;
  mostyp.cell_linkage = cell_linkage;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIMosaicCellLinkage", "Called by task %03lu", CORE_GET_TASK_ID));

  status = ProcessMosaicTable((SERVICE_REF *)mosaic_service, &mostyp, LINKAGE);

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIMosaicCellLinkage", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessMosaicTable
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessMosaicTable(SERVICE_REF *mosaic_service, MOSTYP *mostyp, MOSAIC_ENQUIRY typ)
{
  DB_ACCESS_CONTROL access;
  UBYTE *section;
  STATUS status;

  status = InitSdtAccess(mosaic_service, SDTA, &access, &section);

  if(status == OK)
  {
    do
    {
      status = ProcessMosaicSection(section, mosaic_service, mostyp, typ);

      if(status == OK)
      {
        break;
      }
      status = LocateNextSection(&access, &section);
    }while(status == OK);
    CloseTable(&access);
  }

  if (status != OK) /* Re-try with SDT-Others */
  {
      status = InitSdtAccess(mosaic_service, SDT, &access, &section);

      if(status == OK)
      {
        do
        {
          status = ProcessMosaicSection(section, mosaic_service, mostyp, typ);

          if(status == OK)
          {
            break;
          }
          status = LocateNextSection(&access, &section);
        }while(status == OK);
        CloseTable(&access);
      }
  }

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessMosaicSection
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessMosaicSection(UBYTE *section, SERVICE_REF *mosaic_service, MOSTYP *mostyp, MOSAIC_ENQUIRY typ)
{
  STATUS status;
  USHORT bits_processed = 0;
  SDT_HEADER sdthead;
  SERVICE_HEADER service_head;
  DESCRIPTOR_HEAD desc;

  status = ExtractSdtHeader(section, &bits_processed, &sdthead);

  if(status == OK)
  {
    status = ERROR;

    while(bits_processed < sdthead.end_of_section)
    {
      ExtractServiceHeader(section, &bits_processed, &service_head);

      if(service_head.service_id == mosaic_service->service_id)
      {
        while(bits_processed < service_head.end_of_service)
        {
          ExtractDescriptorHeader(section, &bits_processed, &desc);

          if(desc.tag == DT_MOSAIC)
          {
            status = ProcessMosaicDescriptor(section, &bits_processed, &desc, mostyp, typ);
            if(status == OK)
            {
              break;
            }
          }
          bits_processed = desc.end_of_descriptor;
        }
        break;
      }
      bits_processed = service_head.end_of_service;
    }
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessMosaicDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessMosaicDescriptor(UBYTE *section, USHORT *bits_processed, DESCRIPTOR_HEAD *desc, MOSTYP *mostyp, MOSAIC_ENQUIRY typ)
{
  STATUS status = NOT_AVAILABLE;
  UBYTE log_cell_cnt = 0;
  UBYTE elem_cell_id;
  UBYTE elem_cell_cnt;
  UBYTE log_cell_id;
  UBYTE length_linkage_desc = 0;

  switch(typ)
  {
    case ELEMENTARY:
      mostyp->entry_point[0] = FALSE;
      if(RetrieveByteBitsFromSection(section, bits_processed, 1) != ENTRY_POINT_FALSE)
      {
        mostyp->entry_point[0] = TRUE;
      }
      mostyp->horizontal[0] = (USHORT)(1 + RetrieveByteBitsFromSection(section, bits_processed, 3));
      bits_processed[0] += BITS_RESERVED_1;
      mostyp->vertical[0] = (USHORT)(1 + RetrieveByteBitsFromSection(section, bits_processed, 3));
      status = OK;
      break;
    case LOGICAL:
      bits_processed[0] += BITS_ELEM_CELL_INFO;
      while((bits_processed[0] < desc->end_of_descriptor) && (log_cell_cnt < mostyp->max_cell_count))
      {
        mostyp->logical_cell[log_cell_cnt].logical_cell_id = RetrieveByteBitsFromSection(section, bits_processed, 6);
        bits_processed[0] += BITS_RESERVED_7;
        mostyp->logical_cell[log_cell_cnt].cell_presentation_info = RetrieveByteBitsFromSection(section, bits_processed, 3);
        elem_cell_cnt = RetrieveByteFromSection(section, bits_processed);
        if(elem_cell_cnt > 0)
        {
          bits_processed[0] += 2;
          elem_cell_id = RetrieveByteBitsFromSection(section, bits_processed, 6);
          mostyp->logical_cell[log_cell_cnt].first_elem_cell = elem_cell_id;
          mostyp->logical_cell[log_cell_cnt].last_elem_cell = elem_cell_id;
          elem_cell_cnt--;
          while(elem_cell_cnt > 0)
          {
            bits_processed[0] += 2;
            elem_cell_id = RetrieveByteBitsFromSection(section, bits_processed, 6);
            if(mostyp->logical_cell[log_cell_cnt].first_elem_cell > elem_cell_id)
            {
              mostyp->logical_cell[log_cell_cnt].first_elem_cell = elem_cell_id;
            }
            else if(mostyp->logical_cell[log_cell_cnt].last_elem_cell < elem_cell_id)
            {
              mostyp->logical_cell[log_cell_cnt].last_elem_cell = elem_cell_id;
            }
            elem_cell_cnt--;
          }
          log_cell_cnt++;
        }
        JumpOverMosaic(section, bits_processed, desc);
      }
      mostyp->cell_count[0] = log_cell_cnt;
      status = OK;
      break;
    case LINKAGE:
      bits_processed[0] += BITS_ELEM_CELL_INFO;
      while(bits_processed[0] < desc->end_of_descriptor)
      {
        log_cell_id = RetrieveByteBitsFromSection(section, bits_processed, 6);
        bits_processed[0] += (BITS_RESERVED_7 + BITS_PRESENTATION_INFO);
        length_linkage_desc = RetrieveByteFromSection(section, bits_processed);
        /*skipping n bytes corresponding to length of elementary cell in mosaic descriptor.*/
        bits_processed[0] += (USHORT)( length_linkage_desc * BITS_IN_BYTE);
        if(log_cell_id == mostyp->logical_cell_id)
        {
          mostyp->linkage_type[0] = RetrieveByteFromSection(section, bits_processed);
          switch(mostyp->linkage_type[0])
          {
            case CLI_UNDEFINED:
              status = OK;
              break;
            case CLI_BOUQUET_RELATED:
              mostyp->cell_linkage[0].bouquet_ref.bouq_id = RetrieveShortFromSection(section, bits_processed);
              status = OK;
              break;
            case CLI_SERVICE_RELATED:
            case CLI_MOSAIC_RELATED:
              mostyp->cell_linkage[0].service_ref.original_network_id = RetrieveShortFromSection(section, bits_processed);
              mostyp->cell_linkage[0].service_ref.transport_stream_id = RetrieveShortFromSection(section, bits_processed);
              mostyp->cell_linkage[0].service_ref.service_id = RetrieveShortFromSection(section, bits_processed);
              status = OK;
              break;
            case CLI_EVENT_RELATED:
              mostyp->cell_linkage[0].dvb_event_ref.original_network_id = RetrieveShortFromSection(section, bits_processed);
              mostyp->cell_linkage[0].dvb_event_ref.transport_stream_id = RetrieveShortFromSection(section, bits_processed);
              mostyp->cell_linkage[0].dvb_event_ref.service_id = RetrieveShortFromSection(section, bits_processed);
              mostyp->cell_linkage[0].dvb_event_ref.event_id = RetrieveShortFromSection(section, bits_processed);
              status = OK;
              break;
            default:
              bits_processed[0] = desc->end_of_descriptor;
              break;
          }
          break;
        }
        else
        {
          JumpOverMosaic(section, bits_processed, desc);
        }
      }
      break;
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : JumpOverMosaic
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void JumpOverMosaic(UBYTE *section, USHORT *bits_processed, DESCRIPTOR_HEAD *desc)
{
  switch(RetrieveByteFromSection(section, bits_processed))
  {
    case CLI_BOUQUET_RELATED:
      bits_processed[0] += BITS_BOUQUET_ID;
      break;
    case CLI_SERVICE_RELATED:
    case CLI_MOSAIC_RELATED:
      bits_processed[0] += (BITS_SERVICE_ID + BITS_TS_ID + BITS_ON_ID);
      break;
    case CLI_EVENT_RELATED:
      bits_processed[0] += (BITS_SERVICE_ID + BITS_TS_ID + BITS_ON_ID + BITS_EVENT_ID);
      break;
      case CLI_UNDEFINED:
        break;
    default:    /* can't continue processing descriptor */
      bits_processed[0] = desc->end_of_descriptor;
      break;
  }
}

