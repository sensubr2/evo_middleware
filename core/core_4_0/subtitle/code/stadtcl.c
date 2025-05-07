/* File: stadtcl.c */
/****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  %qEnter Task/Module name:$
*  File Name           :  %-r%%-e%
*  Author              :  %qEnter Author / company:$
*  Originated          :  %date%ml2%dc2%ml6%dc3%mr3%date%ml5%dc3%mr2 %time
*
*  Description         :  stadtcl.c CLUT ADT definition - Access functions
*                      :  Default CLUTs are loaded when a new CLUT download 
*                      :  starts.  Clut Entries are then overwritten with
*                      :  updates to the CLUT.
*
*
* Changes:-                                     
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |15/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |21/03/96|K Weatherhead SSL|OBS7533 palette inverted between GUI and DVB.
* |29/03/96|A.G.McDowell  SSL|OBS7542 propogate full range flag
* |29/03/96|A.G.McDowell  SSL|OBS7545 use offset of handle in CLSet/GetEntry
* |01/04/96|A.G.McDowell  SSL|OBS7546 remove unnecessary check, unsigned>=0
* |01/04/96|A.G.McDowell  SSL|OBS7549 reverse order tests around && for safety 
* 
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   HAYESA  $$Date:   26 Jan 1998 12:01:00  $
*
****************************************************************************/

#include "type.h"
#include "apitype.h" 
#include "stcnst.h"
#include "sttype.h" 
#include "stadtcl.h"  
                               
#ifdef TRACE_OUTPUT          
#include <stdio.h>
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif

/* function prototypes that we should get from elsewhere */
typedef struct
{
  UBYTE Y_value;
  UBYTE Cr_value;
  UBYTE Cb_value;
  UBYTE T_value;
} OSDYUVAREA;

                                             
/*******************************************/
/* Declaration of global variables for     */
/* managing the ADT                        */
/*******************************************/
static USHORT     cl_tally = 0;

static CL_HEADER   cl_headers[GC_MAX_NUM_REGIONS_PER_PAGE];
static CL_ENTRY    cl_entries[GC_MAX_NUM_REGIONS_PER_PAGE*256];

static void load_default_clut(USHORT hndcl,
                              UBYTE  clut_size);

static const OSDYUVAREA default_CLUT_4[4] =
{
   {0x00, 0x80, 0x80, 0xFF}, {0xFF, 0x80, 0x80, 0x00},
   {0x00, 0x80, 0x80, 0x00}, {0x7F, 0x80, 0x80, 0x00}
};


static const OSDYUVAREA default_CLUT_16[16] =
{
    { 0x00, 0x80, 0x80, 0xFF }, { 0x4C, 0xFF, 0x54, 0x00 }, 
    { 0x95, 0x15, 0x2B, 0x00 }, { 0xE1, 0x94, 0x00, 0x00 }, 
    { 0x1D, 0x6B, 0xFF, 0x00 }, { 0x69, 0xEA, 0xD4, 0x00 }, 
    { 0xB2, 0x00, 0xAB, 0x00 }, { 0xFF, 0x80, 0x80, 0x00 }, 
    { 0x00, 0x80, 0x80, 0x00 }, { 0x25, 0xBF, 0x6A, 0x00 }, 
    { 0x4A, 0x4A, 0x55, 0x00 }, { 0x70, 0x8A, 0x40, 0x00 }, 
    { 0x0E, 0x75, 0xBF, 0x00 }, { 0x34, 0xB5, 0xAA, 0x00 }, 
    { 0x59, 0x40, 0x95, 0x00 }, { 0x7F, 0x80, 0x80, 0x00 }
};

static const OSDYUVAREA default_CLUT_256[256] =
{
    { 0x00, 0x80, 0x80, 0xFF }, { 0x4C, 0xFF, 0x54, 0xBF }, 
    { 0x95, 0x15, 0x2B, 0xBF }, { 0xE1, 0x94, 0x00, 0xBF }, 
    { 0x1D, 0x6B, 0xFF, 0xBF }, { 0x69, 0xEA, 0xD4, 0xBF }, 
    { 0xB2, 0x00, 0xAB, 0xBF }, { 0xFF, 0x80, 0x80, 0xBF }, 
    { 0x00, 0x80, 0x80, 0x7F }, { 0x19, 0xAA, 0x71, 0x7F }, 
    { 0x31, 0x5C, 0x63, 0x7F }, { 0x4B, 0x86, 0x55, 0x7F }, 
    { 0x09, 0x79, 0xAA, 0x7F }, { 0x23, 0xA3, 0x9C, 0x7F }, 
    { 0x3B, 0x55, 0x8E, 0x7F }, { 0x55, 0x80, 0x80, 0x7F }, 
    { 0x32, 0xD4, 0x63, 0x00 }, { 0x4C, 0xFF, 0x54, 0x00 }, 
    { 0x64, 0xB1, 0x47, 0x00 }, { 0x7E, 0xDB, 0x38, 0x00 }, 
    { 0x3C, 0xCE, 0x8D, 0x00 }, { 0x55, 0xF8, 0x7F, 0x00 }, 
    { 0x6E, 0xAA, 0x71, 0x00 }, { 0x87, 0xD4, 0x63, 0x00 }, 
    { 0x32, 0xD4, 0x63, 0x7F }, { 0x4C, 0xFF, 0x54, 0x7F }, 
    { 0x64, 0xB1, 0x47, 0x7F }, { 0x7E, 0xDB, 0x38, 0x7F }, 
    { 0x3C, 0xCE, 0x8D, 0x7F }, { 0x55, 0xF8, 0x7F, 0x7F }, 
    { 0x6E, 0xAA, 0x71, 0x7F }, { 0x87, 0xD4, 0x63, 0x7F }, 
    { 0x63, 0x38, 0x47, 0x00 }, { 0x7D, 0x63, 0x39, 0x00 }, 
    { 0x95, 0x15, 0x2B, 0x00 }, { 0xAF, 0x3F, 0x1D, 0x00 }, 
    { 0x6D, 0x31, 0x72, 0x00 }, { 0x86, 0x5C, 0x63, 0x00 }, 
    { 0x9F, 0x0E, 0x56, 0x00 }, { 0xB8, 0x38, 0x47, 0x00 }, 
    { 0x63, 0x38, 0x47, 0x7F }, { 0x7D, 0x63, 0x39, 0x7F }, 
    { 0x95, 0x15, 0x2B, 0x7F }, { 0xAF, 0x3F, 0x1D, 0x7F }, 
    { 0x6D, 0x31, 0x72, 0x7F }, { 0x86, 0x5C, 0x63, 0x7F }, 
    { 0x9F, 0x0E, 0x56, 0x7F }, { 0xB8, 0x38, 0x47, 0x7F }, 
    { 0x96, 0x8D, 0x2B, 0x00 }, { 0xB0, 0xB8, 0x1C, 0x00 }, 
    { 0xC8, 0x6A, 0x0E, 0x00 }, { 0xE1, 0x94, 0x00, 0x00 }, 
    { 0xA0, 0x86, 0x55, 0x00 }, { 0xB9, 0xB1, 0x47, 0x00 }, 
    { 0xD2, 0x63, 0x39, 0x00 }, { 0xEB, 0x8D, 0x2B, 0x00 }, 
    { 0x96, 0x8D, 0x2B, 0x7F }, { 0xB0, 0xB8, 0x1C, 0x7F }, 
    { 0xC8, 0x6A, 0x0E, 0x7F }, { 0xE1, 0x94, 0x00, 0x7F }, 
    { 0xA0, 0x86, 0x55, 0x7F }, { 0xB9, 0xB1, 0x47, 0x7F }, 
    { 0xD2, 0x63, 0x39, 0x7F }, { 0xEB, 0x8D, 0x2B, 0x7F }, 
    { 0x13, 0x72, 0xD4, 0x00 }, { 0x2C, 0x9C, 0xC6, 0x00 }, 
    { 0x45, 0x4E, 0xB8, 0x00 }, { 0x5E, 0x79, 0xAA, 0x00 }, 
    { 0x1D, 0x6B, 0xFF, 0x00 }, { 0x36, 0x95, 0xF1, 0x00 }, 
    { 0x4E, 0x47, 0xE3, 0x00 }, { 0x68, 0x72, 0xD4, 0x00 }, 
    { 0x13, 0x72, 0xD4, 0x7F }, { 0x2C, 0x9C, 0xC6, 0x7F }, 
    { 0x45, 0x4E, 0xB8, 0x7F }, { 0x5E, 0x79, 0xAA, 0x7F }, 
    { 0x1D, 0x6B, 0xFF, 0x7F }, { 0x36, 0x95, 0xF1, 0x7F }, 
    { 0x4E, 0x47, 0xE3, 0x7F }, { 0x68, 0x72, 0xD4, 0x7F }, 
    { 0x46, 0xC7, 0xB8, 0x00 }, { 0x5F, 0xF1, 0xA9, 0x00 }, 
    { 0x78, 0xA3, 0x9C, 0x00 }, { 0x91, 0xCE, 0x8D, 0x00 }, 
    { 0x4F, 0xC0, 0xE2, 0x00 }, { 0x69, 0xEA, 0xD4, 0x00 }, 
    { 0x81, 0x9C, 0xC6, 0x00 }, { 0x9B, 0xC7, 0xB8, 0x00 }, 
    { 0x46, 0xC7, 0xB8, 0x7F }, { 0x5F, 0xF1, 0xA9, 0x7F }, 
    { 0x78, 0xA3, 0x9C, 0x7F }, { 0x91, 0xCE, 0x8D, 0x7F }, 
    { 0x4F, 0xC0, 0xE2, 0x7F }, { 0x69, 0xEA, 0xD4, 0x7F }, 
    { 0x81, 0x9C, 0xC6, 0x7F }, { 0x9B, 0xC7, 0xB8, 0x7F }, 
    { 0x77, 0x2B, 0x9C, 0x00 }, { 0x90, 0x55, 0x8E, 0x00 }, 
    { 0xA9, 0x07, 0x80, 0x00 }, { 0xC2, 0x31, 0x72, 0x00 }, 
    { 0x80, 0x24, 0xC7, 0x00 }, { 0x9A, 0x4E, 0xB8, 0x00 }, 
    { 0xB2, 0x00, 0xAB, 0x00 }, { 0xCC, 0x2B, 0x9C, 0x00 }, 
    { 0x77, 0x2B, 0x9C, 0x7F }, { 0x90, 0x55, 0x8E, 0x7F }, 
    { 0xA9, 0x07, 0x80, 0x7F }, { 0xC2, 0x31, 0x72, 0x7F }, 
    { 0x80, 0x24, 0xC7, 0x7F }, { 0x9A, 0x4E, 0xB8, 0x7F }, 
    { 0xB2, 0x00, 0xAB, 0x7F }, { 0xCC, 0x2B, 0x9C, 0x7F }, 
    { 0xAA, 0x80, 0x80, 0x00 }, { 0xC3, 0xAA, 0x71, 0x00 }, 
    { 0xDB, 0x5C, 0x63, 0x00 }, { 0xF5, 0x86, 0x55, 0x00 }, 
    { 0xB3, 0x79, 0xAA, 0x00 }, { 0xCD, 0xA3, 0x9C, 0x00 }, 
    { 0xE5, 0x55, 0x8E, 0x00 }, { 0xFF, 0x80, 0x80, 0x00 }, 
    { 0xAA, 0x80, 0x80, 0x7F }, { 0xC3, 0xAA, 0x71, 0x7F }, 
    { 0xDB, 0x5C, 0x63, 0x7F }, { 0xF5, 0x86, 0x55, 0x7F }, 
    { 0xB3, 0x79, 0xAA, 0x7F }, { 0xCD, 0xA3, 0x9C, 0x7F }, 
    { 0xE5, 0x55, 0x8E, 0x7F }, { 0xFF, 0x80, 0x80, 0x7F }, 
    { 0x7F, 0x80, 0x80, 0x00 }, { 0x8B, 0x94, 0x78, 0x00 }, 
    { 0x97, 0x6E, 0x72, 0x00 }, { 0xA4, 0x83, 0x6B, 0x00 }, 
    { 0x83, 0x7C, 0x94, 0x00 }, { 0x90, 0x91, 0x8D, 0x00 }, 
    { 0x9C, 0x6B, 0x87, 0x00 }, { 0xA9, 0x80, 0x80, 0x00 }, 
    { 0x00, 0x80, 0x80, 0x00 }, { 0x0C, 0x94, 0x78, 0x00 }, 
    { 0x18, 0x6E, 0x72, 0x00 }, { 0x25, 0x83, 0x6B, 0x00 }, 
    { 0x04, 0x7C, 0x94, 0x00 }, { 0x11, 0x91, 0x8D, 0x00 }, 
    { 0x1D, 0x6B, 0x87, 0x00 }, { 0x2A, 0x80, 0x80, 0x00 }, 
    { 0x98, 0xAA, 0x71, 0x00 }, { 0xA4, 0xBF, 0x6A, 0x00 }, 
    { 0xB1, 0x98, 0x63, 0x00 }, { 0xBD, 0xAD, 0x5C, 0x00 }, 
    { 0x9D, 0xA7, 0x86, 0x00 }, { 0xA9, 0xBC, 0x7F, 0x00 }, 
    { 0xB5, 0x95, 0x78, 0x00 }, { 0xC2, 0xAA, 0x71, 0x00 }, 
    { 0x19, 0xAA, 0x71, 0x00 }, { 0x25, 0xBF, 0x6A, 0x00 }, 
    { 0x32, 0x98, 0x63, 0x00 }, { 0x3E, 0xAD, 0x5C, 0x00 }, 
    { 0x1E, 0xA7, 0x86, 0x00 }, { 0x2A, 0xBC, 0x7F, 0x00 }, 
    { 0x36, 0x95, 0x78, 0x00 }, { 0x43, 0xAA, 0x71, 0x00 }, 
    { 0xB0, 0x5C, 0x63, 0x00 }, { 0xBD, 0x71, 0x5C, 0x00 }, 
    { 0xC9, 0x4A, 0x55, 0x00 }, { 0xD6, 0x5F, 0x4E, 0x00 }, 
    { 0xB5, 0x59, 0x78, 0x00 }, { 0xC2, 0x6E, 0x71, 0x00 }, 
    { 0xCE, 0x47, 0x6A, 0x00 }, { 0xDA, 0x5C, 0x63, 0x00 }, 
    { 0x31, 0x5C, 0x63, 0x00 }, { 0x3E, 0x71, 0x5C, 0x00 }, 
    { 0x4A, 0x4A, 0x55, 0x00 }, { 0x57, 0x5F, 0x4E, 0x00 }, 
    { 0x36, 0x59, 0x78, 0x00 }, { 0x43, 0x6E, 0x71, 0x00 }, 
    { 0x4F, 0x47, 0x6A, 0x00 }, { 0x5B, 0x5C, 0x63, 0x00 }, 
    { 0xCA, 0x86, 0x55, 0x00 }, { 0xD6, 0x9B, 0x4E, 0x00 }, 
    { 0xE2, 0x75, 0x47, 0x00 }, { 0xEF, 0x8A, 0x40, 0x00 }, 
    { 0xCF, 0x83, 0x6A, 0x00 }, { 0xDB, 0x98, 0x63, 0x00 }, 
    { 0xE7, 0x71, 0x5C, 0x00 }, { 0xF4, 0x86, 0x55, 0x00 }, 
    { 0x4B, 0x86, 0x55, 0x00 }, { 0x57, 0x9B, 0x4E, 0x00 }, 
    { 0x63, 0x75, 0x47, 0x00 }, { 0x70, 0x8A, 0x40, 0x00 }, 
    { 0x50, 0x83, 0x6A, 0x00 }, { 0x5C, 0x98, 0x63, 0x00 }, 
    { 0x68, 0x71, 0x5C, 0x00 }, { 0x75, 0x86, 0x55, 0x00 }, 
    { 0x88, 0x79, 0xAA, 0x00 }, { 0x95, 0x8E, 0xA3, 0x00 }, 
    { 0xA1, 0x67, 0x9C, 0x00 }, { 0xAD, 0x7C, 0x95, 0x00 }, 
    { 0x8D, 0x75, 0xBF, 0x00 }, { 0x9A, 0x8A, 0xB8, 0x00 }, 
    { 0xA6, 0x64, 0xB1, 0x00 }, { 0xB2, 0x79, 0xAA, 0x00 }, 
    { 0x09, 0x79, 0xAA, 0x00 }, { 0x16, 0x8E, 0xA3, 0x00 }, 
    { 0x22, 0x67, 0x9C, 0x00 }, { 0x2E, 0x7C, 0x95, 0x00 }, 
    { 0x0E, 0x75, 0xBF, 0x00 }, { 0x1B, 0x8A, 0xB8, 0x00 }, 
    { 0x27, 0x64, 0xB1, 0x00 }, { 0x33, 0x79, 0xAA, 0x00 }, 
    { 0xA2, 0xA3, 0x9C, 0x00 }, { 0xAE, 0xB8, 0x95, 0x00 }, 
    { 0xBA, 0x91, 0x8E, 0x00 }, { 0xC7, 0xA6, 0x87, 0x00 }, 
    { 0xA6, 0xA0, 0xB1, 0x00 }, { 0xB3, 0xB5, 0xAA, 0x00 }, 
    { 0xBF, 0x8E, 0xA3, 0x00 }, { 0xCC, 0xA3, 0x9C, 0x00 }, 
    { 0x23, 0xA3, 0x9C, 0x00 }, { 0x2F, 0xB8, 0x95, 0x00 }, 
    { 0x3B, 0x91, 0x8E, 0x00 }, { 0x48, 0xA6, 0x87, 0x00 }, 
    { 0x27, 0xA0, 0xB1, 0x00 }, { 0x34, 0xB5, 0xAA, 0x00 }, 
    { 0x40, 0x8E, 0xA3, 0x00 }, { 0x4D, 0xA3, 0x9C, 0x00 }, 
    { 0xBA, 0x55, 0x8E, 0x00 }, { 0xC7, 0x6A, 0x87, 0x00 }, 
    { 0xD3, 0x43, 0x80, 0x00 }, { 0xDF, 0x58, 0x79, 0x00 }, 
    { 0xBF, 0x52, 0xA3, 0x00 }, { 0xCB, 0x67, 0x9C, 0x00 }, 
    { 0xD8, 0x40, 0x95, 0x00 }, { 0xE4, 0x55, 0x8E, 0x00 }, 
    { 0x3B, 0x55, 0x8E, 0x00 }, { 0x48, 0x6A, 0x87, 0x00 }, 
    { 0x54, 0x43, 0x80, 0x00 }, { 0x60, 0x58, 0x79, 0x00 }, 
    { 0x40, 0x52, 0xA3, 0x00 }, { 0x4C, 0x67, 0x9C, 0x00 }, 
    { 0x59, 0x40, 0x95, 0x00 }, { 0x65, 0x55, 0x8E, 0x00 }, 
    { 0xD4, 0x80, 0x80, 0x00 }, { 0xE0, 0x94, 0x78, 0x00 }, 
    { 0xEC, 0x6E, 0x72, 0x00 }, { 0xF9, 0x83, 0x6B, 0x00 }, 
    { 0xD8, 0x7C, 0x94, 0x00 }, { 0xE5, 0x91, 0x8D, 0x00 }, 
    { 0xF1, 0x6B, 0x87, 0x00 }, { 0xFE, 0x80, 0x80, 0x00 }, 
    { 0x55, 0x80, 0x80, 0x00 }, { 0x61, 0x94, 0x78, 0x00 }, 
    { 0x6D, 0x6E, 0x72, 0x00 }, { 0x7A, 0x83, 0x6B, 0x00 }, 
    { 0x59, 0x7C, 0x94, 0x00 }, { 0x66, 0x91, 0x8D, 0x00 }, 
    { 0x72, 0x6B, 0x87, 0x00 }, { 0x7F, 0x80, 0x80, 0x00 }
};

                                             
/****************************************************************************
 *
 * Function Name: CLCreateClut
 *
 * Description: creates a new instance of CL data type
 *
 * parameters: o_HNDCL
 *             i_header
 *
 * returns: OK
 *          EST_CL_NO_ROOM_IN_ADT
 *
 ***************************************************************************/
 
STATUS CLCreateCLUT(CL_HEADER *i_cl_header)
{       
   USHORT     i;
   CL_HEADER  *ptr_this_header;
   STATUS  status = OK;

   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"CLCreateCLUT\n");
   #endif
   
   /* note that a handle is used as an index into the data array */
                                          
   if (cl_tally == GC_MAX_NUM_CLUTS_PER_PAGE)
   {
      status = EST_CL_NO_ROOM_IN_ADT;
   }
   else
   {
      /* no CLUTS exist so initialise all clut data areas. */
      if (cl_tally == 0)
      {
         /*********************************************/
         /* initialise all the array elements to null */
         /*********************************************/
         for (i = 1;i < GC_MAX_NUM_CLUTS_PER_PAGE;i++)
         {
            cl_headers[i].CLUT_used = FALSE;
         };
         i = 0;    
      }
      else
      {   
         /* CLUT data exists, find a spare entry to store this data. */                 
         i = 0;
         while ( (i < GC_MAX_NUM_CLUTS_PER_PAGE)                &&
                 (cl_headers[i].CLUT_used == TRUE)              &&
                 (cl_headers[i].CLUT_id != i_cl_header->CLUT_id)  )
         {
            i++;
         }
      }

      if (i == GC_MAX_NUM_CLUTS_PER_PAGE)
      {
         status = EST_CL_NO_ROOM_IN_ADT;
      }
      else
      {
         load_default_clut(i, GC_VALUE_OF_PALETTE );
         cl_tally++;                                    
         
         ptr_this_header = cl_headers + i;
            
         ptr_this_header->CLUT_used           = TRUE;
         ptr_this_header->CLUT_id             = i_cl_header->CLUT_id;
         ptr_this_header->CLUT_version_number = i_cl_header->CLUT_version_number;
      }
   }                               
   return status; 
}

/****************************************************************************
 *
 * Function Name: CLDestroyAll
 *
 * Description: destroys all instances of CL data type
 *
 * parameters: none
 *
 * returns: OK
 *          EST_NO_CL_IN_ADT     
 *
 ***************************************************************************/

STATUS CLDestroyAll(void)
{                   
   USHORT i;
   STATUS status = OK;

   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"CLDestroyAll\n");
   #endif
   
   if (cl_tally == 0)
   { 
      status = EST_NO_CL_IN_ADT;
   }
   
   cl_tally = 0;
   for (i = 0; i < GC_MAX_NUM_CLUTS_PER_PAGE; i++)
   {
      cl_headers[i].CLUT_used = FALSE;
   }
   
   return status;
}

/****************************************************************************
 *
 * Function Name: CLGetHeader
 *
 * Description: retrieves a cl header
 *
 * parameters: i_HNDCL
 *             io_CL_HEADER
 *
 * returns: OK
 *          EST_CL_ID_UNKNOWN
 *
 ***************************************************************************/
 
STATUS CLGetHeader(const CLUT_ID i_CLUT_id, CL_HEADER *io_CL_HEADER)
{                                   
   STATUS status = OK;
   USHORT    i;
   CL_HEADER *ptr_this_header;                  
   

   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"CLGetHeader\n");
   #endif
   
   if (cl_tally == 0)
   { 
      status = EST_NO_CL_IN_ADT;
   }
   else
   {
      for (i = 0; (i < GC_MAX_NUM_CLUTS_PER_PAGE)&&
                  (cl_headers[i].CLUT_id != i_CLUT_id  )  ; i++)
         ; /* null statement */

      if (i == GC_MAX_NUM_CLUTS_PER_PAGE)
      {
         status =  EST_CL_ID_UNKNOWN;
         
         #ifdef TRACE_OUTPUT
         fprintf(test_results_file_handle,"-EST_CL_ID_UNKNOWN: NULL");
         #endif
      }
      else
      {
         ptr_this_header = cl_headers + i;
         io_CL_HEADER->CLUT_used           = ptr_this_header->CLUT_used;
         io_CL_HEADER->CLUT_id             = ptr_this_header->CLUT_id;
         io_CL_HEADER->CLUT_version_number = ptr_this_header->CLUT_version_number;
      }
   }
   return status; 
}


/****************************************************************************
 *
 * Function Name: CLSetEntry
 *
 * Description: registers a CLUT substitution
 *
 * parameters: i_HNDCL
 *             i_CL_ENTRY
 *
 * returns: OK
 *          EST_CL_ID_UNKNOWN
 *
 ***************************************************************************/
 
STATUS CLSetEntry(const CLUT_ID i_CLUT_id, const CL_ENTRY *i_CL_ENTRY)
{
   STATUS  status = OK;
   USHORT     i;
   USHORT     in_block_offset;
   CL_ENTRY   *ptr_this_entry;
   CL_ENTRY   *ptr_to_block_of_entries;

   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"CLSetEntry\n");
   #endif
              
   if (cl_tally == 0)
   { 
      status = EST_NO_CL_IN_ADT;
   }
   else
   {              
      for (i = 0; (i < GC_MAX_NUM_CLUTS_PER_PAGE)&&
                  (cl_headers[i].CLUT_id != i_CLUT_id  )  ; i++)
         ; /* null statement */

      if (i == GC_MAX_NUM_CLUTS_PER_PAGE)
         status = EST_CL_ID_UNKNOWN;
      else
      {                                                    
         /* there are 256 entries in a clut table so...*/
         ptr_to_block_of_entries = cl_entries + i*256;        
      
         /*****************************************/
         /* CLUT_entry_id field holds the offset  */
         /* into the block                        */
         /*****************************************/
      
         in_block_offset = i_CL_ENTRY->CLUT_entry_id;
         ptr_this_entry = ptr_to_block_of_entries + in_block_offset;
      
         ptr_this_entry->CLUT_entry_id = i_CL_ENTRY->CLUT_entry_id;
         ptr_this_entry->CLUT_type     = i_CL_ENTRY->CLUT_type;
         ptr_this_entry->Y_value       = i_CL_ENTRY->Y_value;
         ptr_this_entry->Cr_value      = i_CL_ENTRY->Cr_value;
         ptr_this_entry->Cb_value      = i_CL_ENTRY->Cb_value;
         ptr_this_entry->T_value       = i_CL_ENTRY->T_value;
      }
   }             
   return status; 
}

/****************************************************************************
 *
 * Function Name: CLGetEntry
 *
 * Description: retrieves a table entry from the CLUT
 *
 * parameters: i_HNDCL
 *             io_CL_ENTRY
 *
 * returns: OK
 *          EST_CL_ID_UNKNOWN
 *
 ***************************************************************************/
 
STATUS CLGetEntry(const CLUT_ID i_CLUT_id, CL_ENTRY *io_CL_ENTRY)
{                     
   STATUS  status = OK;
   USHORT     i;
   USHORT     in_block_offset;        
   CL_ENTRY   *ptr_this_entry;
   CL_ENTRY   *ptr_to_block_of_entries;

   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"CLGetEntry\n");
   #endif   
   
   if (cl_tally == 0)
   { 
      status = EST_NO_CL_IN_ADT;
   }
   else
   {
      for (i = 0; (i < GC_MAX_NUM_CLUTS_PER_PAGE)&&
                  (cl_headers[i].CLUT_id != i_CLUT_id  )  ; i++)
         ; /* null statement */

      if (i == GC_MAX_NUM_CLUTS_PER_PAGE)
         status = EST_CL_ID_UNKNOWN;
      else
      {
         ptr_to_block_of_entries = cl_entries + i*256;        
   
         /*****************************************/
         /* CLUT_entry_id field holds the offset  */
         /* into the block                        */
         /*****************************************/
      
         in_block_offset = io_CL_ENTRY->CLUT_entry_id;
         ptr_this_entry = ptr_to_block_of_entries + in_block_offset;
      
         io_CL_ENTRY->CLUT_entry_id = ptr_this_entry->CLUT_entry_id;
         io_CL_ENTRY->CLUT_type     = ptr_this_entry->CLUT_type;
         io_CL_ENTRY->Y_value       = ptr_this_entry->Y_value;
         io_CL_ENTRY->Cr_value      = ptr_this_entry->Cr_value;
         io_CL_ENTRY->Cb_value      = ptr_this_entry->Cb_value;
         io_CL_ENTRY->T_value       = ptr_this_entry->T_value;
      }
   }
   return status; 
}

/****************************************************************************
 *
 * Function Name: 
 *
 * Description: 
 *
 * parameters: i_HNDCL
 *             size of clut 1,2,3 for 2,4,8 bit CLUTs.
 *
 * returns: none.
 *
 ***************************************************************************/

static void load_default_clut(USHORT hndcl,
                              UBYTE clut_size)
{  
   int    i;
   CL_ENTRY *ptr_this_entry;

   ptr_this_entry = cl_entries + (hndcl * 256); 
   
   switch (clut_size)
   {
      case 1 :
         for(i = 0; i<4; i++)
         {
            ptr_this_entry->CLUT_entry_id = i;
            ptr_this_entry->CLUT_type     = 0x81; /* two bit, full range */
            ptr_this_entry->Y_value       = default_CLUT_4[i].Y_value;
            ptr_this_entry->Cr_value      = default_CLUT_4[i].Cr_value;
            ptr_this_entry->Cb_value      = default_CLUT_4[i].Cb_value;
            ptr_this_entry->T_value       = default_CLUT_4[i].T_value;
            ptr_this_entry += 1;
         }
         break;

      case 2 :
         for(i = 0; i<16; i++)
         {
            ptr_this_entry->CLUT_entry_id = i;
            ptr_this_entry->CLUT_type     = 0x41; /* four bit, full range */
            ptr_this_entry->Y_value       = default_CLUT_16[i].Y_value;
            ptr_this_entry->Cr_value      = default_CLUT_16[i].Cr_value;
            ptr_this_entry->Cb_value      = default_CLUT_16[i].Cb_value;
            ptr_this_entry->T_value       = default_CLUT_16[i].T_value;
            ptr_this_entry += 1;
         }
         break;

      case 3 :
         for(i = 0; i<256; i++)									  
         {
            ptr_this_entry->CLUT_entry_id = i;
            ptr_this_entry->CLUT_type     = 0x21; /* eight bit, full range */
            ptr_this_entry->Y_value       = default_CLUT_256[i].Y_value;
            ptr_this_entry->Cr_value      = default_CLUT_256[i].Cr_value;
            ptr_this_entry->Cb_value      = default_CLUT_256[i].Cb_value;
            ptr_this_entry->T_value       = default_CLUT_256[i].T_value;
            ptr_this_entry += 1;
         }
         break;

      default:													/* lint !e616 */
         break;
   }
}
 
/* ************************************************************************ */
