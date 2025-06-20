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
*  File Name           :  Mosaic.h                                            *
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
*  $Revision:   1.3  $$Author:   surendras  $$Date:   Apr 14 2006 10:10:54 *
*                                                                             *
******************************************************************************/

#ifndef MOSAIC_INCLUDED
#define MOSAIC_INCLUDED

#ifdef FEATURE_MOSAIC
#define MAX_X_CELLS                     (5)
#define MAX_Y_CELLS                     (5)

#define MAXCELLS (MAX_X_CELLS*MAX_Y_CELLS)

typedef enum 
    _CELL_LINKAGE_TYPE
    {
        UNDEFINED,
        BOUQUET_LINK,
        SERVICE_LINK,
        MOSAIC_LINK,
        EVENT_LINK
    } CELL_LINKAGE_TYPE ;

typedef enum 
    _CELL_PRESENTATION_INFO 
    {
            UNDEFINED_PRESENTATION_INFO,
            VIDEO_PRESENTATION_INFO,
            STILL_PRESENTATION_INFO,
            GRAPHICS_PRESENTATION_INFO
    } CELL_PRESENTATION_INFO;

typedef enum 
    _MOSIAC_AUDIO_SELECTION_TYPE
    {
       LOGICAL_CELL_TO_PMT_INDEX
    } MOSIAC_AUDIO_SELECTION_TYPE;

typedef enum 
    _MOSIAC_DIRECTION
    {
      DIR_UP,
      DIR_RIGHT,
      DIR_DOWN,
      DIR_LEFT
    } MOSIAC_DIRECTION;

typedef enum 
    _MOSIAC_DIRECTION_TYPE
    {
       CIRCULAR,
       INCREMENT,
       DECREMENT
    } MOSIAC_DIRECTION_TYPE;

typedef struct _MOSAIC_NAVIGATION
{
    MOSIAC_DIRECTION direction;
    MOSIAC_DIRECTION_TYPE type;
}MOSAIC_NAVIGATION;

typedef struct 
    _MOSAIC_CELL_LOCATOR
    {
        ULONG left;
        ULONG right;
        ULONG cellId;
        ULONG up;
        ULONG down;
    } MOSAIC_CELL_LOCATOR;

typedef struct 
    _MOSAIC_SERVICE_INFO
    {
        LOCATOR loc;
        SHORT numberOfHorizontalCells;
        SHORT numberOfVerticalCells;
        BOOLEAN isEntryPt;
    } MOSAIC_SERVICE_INFO;

typedef struct 
    _MOSAIC_CELL
    {
        LOCATOR locator;
        ULONG x;
        ULONG y;
        ULONG height;
        ULONG width;
        ULONG linkageType;
        ULONG presentationType;

    } MOSAIC_CELL;

/*********************External Functions exposed*****************************/


/************************************************************************************************/
/*                                                                                              */
/*  Function Name :ENGAPIMosaicGetMosaicServiceInformation                                      */
/*  Description   :Gives the Mosaic Service Information based on locator                        */
/*                :                                                                             */
/*  Parameters    :                                                                             */
/*   IN            :LOCATOR *locator                                                            */
/*                :                                                                             */
/*  OUT           :MOSAIC_SERVICE_INFO *mos_serv_info                                           */
/*                                                                                              */
/*  Modifies      :None                                                                         */
/*  Returns       :OK Or Non Zero Error Value                                                   */
/*                                                                                              */
/************************************************************************************************/
STATUS 
    ENGAPIMosaicGetMosaicServiceInformation(_in_ LOCATOR *locator, 
                                                _out_ MOSAIC_SERVICE_INFO *mos_serv_info);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name :ENGAPIMosaicGetMosaicLogicalCellListSize                                     */
/*  Description   :Gives the Mosaic logical cell list size                                      */
/*                :                                                                             */
/*  Parameters    :                                                                             */
/*   IN            :LOCATOR *srv_ref                                                            */
/*                 :                                                                            */
/*   OUT           :USHORT *size                                                                */
/*                                                                                              */
/*  Modifies      :None                                                                         */
/*  Returns       :OK Or Non Zero Error Value                                                   */
/*                                                                                              */
/************************************************************************************************/
STATUS 
    ENGAPIMosaicGetMosaicLogicalCellListSize(_in_ LOCATOR *srv_ref, _out_ USHORT *size);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name :MOSAIC_GetMosaicLogicalCellLocatorList                                       */
/*  Description   :Gives the Mosaic Cell Locator based on Mosaic service locator                */
/*                :                                                                             */
/*  Parameters    :                                                                             */
/*   IN            :LOCATOR *locator                                                            */
/*                :                                                                             */
/*  OUT           :MOSAIC_CELL_LOCATOR **mos_cell_loc                                           */
/*                                                                                              */
/*  Modifies      :None                                                                         */
/*  Returns       :OK Or Non Zero Error Value                                                   */
/*                                                                                              */
/************************************************************************************************/
STATUS 
    ENGAPIMosaicGetMosaicLogicalCellLocatorList(_in_ LOCATOR *locator, 
                                              _out_ MOSAIC_CELL_LOCATOR **mos_cell_loc);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name :ENGAPIMosaicGetMosaicCell                                                    */
/*  Description   :Gives the Mosaic cell based on mosaic service locator and cell id            */
/*                :                                                                             */
/*  Parameters    :                                                                             */
/*   IN           :LOCATOR *loc, USHORT cellId                                                  */
/*                :                                                                             */
/*  OUT           :MOSAIC_CELL *mos_cell                                                        */
/*                                                                                              */
/*  Modifies      :None                                                                         */
/*  Returns       :OK Or Non Zero Error Value                                                   */
/*                                                                                              */
/************************************************************************************************/
STATUS 
    ENGAPIMosaicGetMosaicCell(_in_ LOCATOR *loc, _out_ MOSAIC_CELL *mos_cell, _in_ USHORT cellId);


/****************Functions Internal To AppEngine ******************************/


/************************************************************************************************/
/*                                                                                              */
/*  Function Name :MOSAIC_Init                                                                  */
/*  Description   :Gets all the mosaic-related info from the Core by making API calls           */
/*  Parameters    :                                                                             */
/*  IN            :LOCATOR *serviceLoc                                                          */
/*                                                                                              */
/*  OUT           :Initialize the mosaic structure                                              */
/*  Modifies      :                                                                             */
/*  Returns       :OK Or Non Zero Error Value                                                   */
/*                                                                                              */
/************************************************************************************************/
STATUS 
    MOSAIC_Init(_in_ LOCATOR *serviceLoc);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name :MOSAIC_GetLinkage                                                            */
/*  Description   :Gives the event_ref based on logical cell index                              */
/*                :                                                                             */
/*  Parameters    :                                                                             */
/*   IN           :LOCATOR *loc ,USHORT logical_cell_index                                      */
/*                :                                                                             */
/*  OUT           :DVB_EVENT_REF *dvb_event_ref                                                 */
/*                                                                                              */
/*  Modifies      :None                                                                         */
/*  Returns       :OK Or Non Zero Error Value                                                   */
/*                                                                                              */
/************************************************************************************************/
STATUS 
    MOSAIC_GetLinkage(_in_ LOCATOR *loc, _in_ USHORT logical_cell_index, 
                         _out_ DVB_EVENT_REF *dvb_event_ref,_out_ USHORT *link_type);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name :MOSAIC_GetNextCellIndex                                                      */
/*  Description   :Gives the next cell index w.r.t direction and current cell index             */
/*                :                                                                             */
/*  Parameters    :                                                                             */
/*   IN           :USHORT curr_log_cell_index , USHORT direction                                */
/*                :                                                                             */
/*  OUT           :                                                                             */
/*                                                                                              */
/*  Modifies      :None                                                                         */
/*  Returns       :Next cell index                                                              */
/*                                                                                              */
/************************************************************************************************/
USHORT 
    MOSAIC_GetNextCellIndex(_in_ USHORT curr_log_cell_index ,_in_ MOSIAC_DIRECTION direction);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name :MOSAIC_HandleSDTUpdate                                                       */
/*  Description   : On SDT set the condition to refresh the mosaic list                         */
/*                :                                                                             */
/*  Parameters    :                                                                             */
/*   IN           :void                                                                         */
/*                :                                                                             */
/*  OUT           :void                                                                         */
/*                                                                                              */
/*  Modifies      :reset the f_Mosaic.service_ref                                               */
/*  Returns       :None                                                                         */
/*                                                                                              */
/************************************************************************************************/
void MOSAIC_HandleSDTUpdate(void);

/************************************************************************************************/
/*                                                                                              */
/*  Function Name :ENGAPISetMosiacCellComponent                                                 */
/*  Description   : Sets the mosaic cell based on the logical cell ID                           */
/*                :                                                                             */
/*  Parameters    :                                                                             */
/*   IN           :LOCATOR *service_locator , UBYTE logicalCellId                               */
/*                :                                                                             */
/*  OUT           :                                                                             */
/*                                                                                              */
/*  Modifies      :None                                                                         */
/*  Returns       :OK on success or ERROR otherwise                                             */
/*                                                                                              */
/************************************************************************************************/
STATUS ENGAPISetMosaicCellComponent(_in_ LOCATOR *service_locator,_in_ UBYTE logicalCellId);

#endif /* FEATURE_MOSAIC */
#endif /*MOSAIC__INCLUDED*/
