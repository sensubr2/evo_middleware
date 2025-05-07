#ifdef MH_CORE_4_0_TTXT
#include "fusion2core.h"
#endif
#include "string.h"
#include "cappres_magazine_driver.h"
#include "cappres_ttx_hamming.h"
#include "cappres_friend.h"
#include "cappres_magazine.h"
#include "ttx_idp_page.h"


#ifdef MH_CORE_4_0_TTXT
SYSTEMUTIL_CTX_Context     cappres_player_systemutil_context;
#endif
SYSTEMUTIL_THR_Mutex_t     cappres_driver_mutex      = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

static void
CAPPRES_DRIVER_SendPacket(  CAPPRES_TTX_Driver            aDriver,
                            const unsigned char*          data,
                            int                           prefixlen );

static void
CAPPRES_DRIVER_SendPacket_X0(CAPPRES_TTX_Driver    aDriver);

static SYSTEM_STATUS
CAPPRES_DRIVER_SendPageToCache( CAPPRES_TTX_Driver    aDriver,int   magazine);

static SYSTEM_STATUS
CAPPRES_DRIVER_CheckSubtitlePageRequest(CAPPRES_TTX_Driver    aDriver,CAPPRES_DRIVER_PAGE    aPage);

/*CQ 788217 - Half page teletext is displayed when invoked from STB side*/

static SYSTEM_STATUS
CAPPRES_DRIVER_ReadPageFromCache(CAPPRES_TTX_Driver aDriver,
                                                 uint32_t page_key,
                                                 CAPPRES_DRIVER_page_data **Cache_Page);

static SYSTEM_STATUS
CAPPRES_DRIVER_GetPageFilledStatus(CAPPRES_TTX_Driver    aDriver,
                                            uint32_t page_key,uint32_t *page_filled_status);


typedef struct driverCurrentPageTag
{
 bool                       valid;
 uint8_t                    subtitle; /*is it a subtitle page*/
 uint8_t                    mode; /*parallel or serial*/
 CAPPRES_DRIVER_page_data   page[1];
}driverCurrentPage;

static  driverCurrentPage    driverCurrentPages[8];   /*an array of current pages: there can't be more than 8 pages.
                                                        In the worse case in parralel mode
                                                        there is a current page with each mag number*/

/*---------------------------------------------------------------------------*/
void  initDriverCurrentPages (void)
{
 int    i;

 for (i=0;i<8;i++) driverCurrentPages[i].valid = false;
 return;
}


/*---------------------------------------------------------------------------*/
Card32
CAPPRES_MagazineComputePresentationDelay(CAPPRES_TTX_Driver  aDriver, Int64 aPts)
{
  Card32           delay;
  Int64            delta;
  Int64            stc;
  Int64            tmp;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_MagazineComputePresentationDelay");

  /* STC (PCR_BASE) is 90KHz based */
  /*stc = (Int64) initintint2ll((aPlayer -> stc).high,(aPlayer -> stc).low); */
  stc.high = (Int32)( aDriver -> stc).high;
  stc.low =  ( aDriver -> stc).low;

  CAPPRES_PRINT_I(("stc .high=0x%0x, stc .low=0x0%x\n",ll_high(stc),ll_low(stc)));
  CAPPRES_PRINT_I(("pts .high=0x%0x, pts .low=0x0%x\n",ll_high(aPts),ll_low(aPts)));

  delta = ll_sub(aPts, stc);

  CAPPRES_PRINT_I(("delta_sub .high=0x%0x, delta_sub .low=0x0%x\n",ll_high(delta),ll_low(delta)));

  /* Compute delta in ms */
  tmp = int2ll(90);
  delta = ll_div(delta, tmp);
  tmp = int2ll(aDriver->subPageDisplayDelay);
  delta= ll_sub(delta, tmp);

  CAPPRES_PRINT_I(("delta_div .high=0x%0x, delta_div .low=0x0%x\n",ll_high(delta),ll_low(delta)));

  tmp  = int2ll(10);

  if(ll_le(delta, tmp))
  {
    /* Present now ! */
    delay = (Card32)10; /* ms */
  }
  else
  {
    delay = ll_low(delta);
  }

  CAPPRES_PRINT_I(("delay = %x\n",delay));
  CAPPRES_PRINT_FN_EXIT("CAPPRES_MagazineComputePresentationDelay");

  return delay;
}


/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_DRIVER_SendPes( CAPPRES_TTX_Driver          aDriver,
                                      const unsigned char*        pes,
                                      const unsigned char*        pes_limit )
{
  SYSTEM_STATUS         status  = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  const unsigned char*  p       = (const unsigned char*)pes + pes[8] + 9;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_SendPes");

  status = SYSTEMUTIL_THR_MutexLock(&cappres_driver_mutex);
  if (SYSTEM_STATUS_IS_OK (status))
  {
    if ( ! aDriver->isStarted)
    {
     CAPPRES_PRINT_E(( "Receive PES while Teletext Magazine driver is not started\n" ));
     (void) SYSTEMUTIL_THR_MutexUnlock(&cappres_driver_mutex);
     return CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    }

    if ( ((pes + 9) > pes_limit) ||
         (pes[0] != (unsigned char)0) || (pes[1] != (unsigned char)0) || (pes[2] != (unsigned char)1) || (pes[3] != (unsigned char)0xBD) )
    {
      (void) SYSTEMUTIL_THR_MutexUnlock(&cappres_driver_mutex);
      return CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    }

    if ( (p[0] < (unsigned char)0x10) || (p[0] > (unsigned char)0x1F) ) /*teletext data are carried in packet with data_identifier between 0x10 and 0x1F*/
    {
      CAPPRES_PRINT_I(( "Invalid teletext packet data_identifier\n" ));
      (void) SYSTEMUTIL_THR_MutexUnlock(&cappres_driver_mutex);
      return CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    }
    (void)pes_get_pts(pes,(size_t)pes_limit-(size_t)pes,&aDriver->ptsHi,&aDriver->ptsLow);
    p++;

    for (;;)
    {
      int                   unit_id, unit_len;
      const unsigned char*  p2;


      if ( (p + 2) > pes_limit )
        {break;}

      unit_id  = (int)NEXT_BYTE(p);
      unit_len = (int)NEXT_BYTE(p);

      p2 = p + unit_len;

       /*check the data_unit_id, should be 0x03 or 0x02 : we support teletext system B,
      625-line system, subtitle data and non subtitle data*/
       /*check the data_unit_length, shall be to 0x2C for data units carrying Teletext data*/
      if ( ((unit_id == 0x03) ||(unit_id == 0x02)) && (unit_len == 0x2C) )
      {
        if ( p[1] == (unsigned char)0xE4 )  /*teletext framing code to identify a teletext packet*/
        {
              p += 2;
          CAPPRES_DRIVER_SendPacket( aDriver, p, 3 );
        }
      }
      p = p2;
    }
    (void) SYSTEMUTIL_THR_MutexUnlock(&cappres_driver_mutex);
  }
  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_SendPes");

  return status;
}

#if 0
/**************************************************************************************/
static void
CAPPRES_DRIVER_P_8_30_Process(  CAPPRES_TTX_Driver            aDriver,
                                const unsigned char*          p,
                                unsigned char                 packet[] )
{

      uint8_t                         designation;
      CAPPRES_DRIVER_Packet_8_30      packet_8_30 = aDriver->packet_8_30;

      designation = (uint8_t)CAPPRES_TTX_hamm8( p + 6 );

      packet_8_30->packet.designation_code =  designation;
      packet_8_30->packet.relative_magazine_number = ((uint8_t)(((uint8_t)CAPPRES_TTX_hamm8( p + 12 ) & (uint8_t)0x0C)<<(uint8_t)1)
                                                    |(((uint8_t)CAPPRES_TTX_hamm8( p + 10 ) & (uint8_t)0x08)>> (uint8_t)3))
                                                    & (uint8_t)0x07;
      packet_8_30->packet.page_number = ((uint8_t)(((uint8_t)CAPPRES_TTX_hamm8( p + 8 ) & (uint8_t)0x0F)  <<  (uint8_t)4)
                                        |((uint8_t)CAPPRES_TTX_hamm8( p + 7 ) & (uint8_t)0x0F))
                                        & (uint8_t)0xFF;
      packet_8_30->packet.page_subcode = (uint16_t)((uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 12 ) & (uint8_t)0x003)  <<  (uint8_t)11)
                                        |(uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 11 ) & (uint16_t)0x00F)  <<  (uint8_t)7)
                                        |(uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 10 ) & (uint16_t)0x07)  <<  (uint8_t)4)
                                        |(uint16_t)((uint16_t)CAPPRES_TTX_hamm8( p + 9 ) & (uint16_t)0x0F))
                                        & (uint16_t)0x1FFF;
      if ((designation == (uint8_t)0) || (designation == (uint8_t)1))
      {
        packet_8_30->packet.packet_type.format1.network_id = (uint16_t)((*(p + 13) & (uint16_t)0xFF) << (uint16_t)4 )
                                                           |(*(p + 14) & (uint16_t)0xFF);
        packet_8_30->packet.packet_type.format1.time_offset = *(p + 14) & (uint8_t)0xFF;
        packet_8_30->packet.packet_type.format1.julian_date = ((*(p + 16) & (uint32_t)0xFF) << (uint32_t)16 )
                                                            |((*(p + 17) & (uint32_t)0xFF) << (uint32_t)8 )
                                                            |(*(p + 18) & (uint32_t)0xFF);
        packet_8_30->packet.packet_type.format1.universal_time[0] = *(p + 19) & (uint8_t)0xFF;
        packet_8_30->packet.packet_type.format1.universal_time[1] = *(p + 20) & (uint8_t)0xFF;
        packet_8_30->packet.packet_type.format1.universal_time[2] = *(p + 21) & (uint8_t)0xFF;
      }

      {
        unsigned char*           m;
        int                      j;
        m  = packet + 26;
        for (j = 0 ; j < 20 ; j++,m++) {packet_8_30->packet.status_display[j] = *m & (uint8_t)127 ;}
      }

 return;

}
#endif
/**************************************************************************************/
static void
CAPPRES_DRIVER_P_Header_Process(  CAPPRES_DRIVER_PAGE           page,
                                  const unsigned char*          p,
                                  uint16_t                      page_subcode,
                                  uint8_t                       pageNumBcd,
                                  uint32_t                      pageKey,
                                  unsigned char                 packet[] )
{
  page->page.header.page_subcode = page_subcode;

  page->page.header.control_flags = (uint16_t)((((uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 13 ) & (uint16_t)0x00F)  <<  (uint16_t)7)
                                            |(uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 12 ) & (uint16_t)0x0F)  <<  (uint16_t)3)
                                            |(uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 11 ) & (uint16_t)0x0C)  >>  (uint16_t)1)
                                            |(uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 9 ) & (uint16_t)0x08) >> (uint16_t)3))
                                            & (uint16_t)0x07FF)<<(uint16_t)3);


  /* Header suppression ,handle Control bits C7 */
  if ((!((uint8_t)CAPPRES_TTX_hamm8( p + 12 ) & (uint8_t)0x01)) && (!driverCurrentPages[page->page.header.magazine_number].subtitle))
  {
     unsigned char*           m;
     int                      j;
     m  = packet + 13;
     for (j = 0 ; j < 32 ; j++,m++) {page->page.header.header_data[j] = (char)((unsigned char)*m & (unsigned char)127 );}
  }

  page->page.header.page_number = pageNumBcd;

  page->key = pageKey;

  page->page.page_filled_status |= 0x01;

 return;
}
/**************************************************************************************/
static void
CAPPRES_DRIVER_P_X0_Process(  CAPPRES_TTX_Driver            aDriver,
                              const unsigned char*          p,
                              uint16_t                      page_subcode,
                              unsigned char                 packet[])
{
  CAPPRES_DRIVER_Packet_X0        packet_X0 = aDriver->packet_X0;

  packet_X0->header.page_subcode = page_subcode;

  packet_X0->header.control_flags = (uint16_t)((((uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 13 ) & (uint16_t)0x00F)  <<  (uint16_t)7)
                                    |(uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 12 ) & (uint16_t)0x0F)  <<  (uint16_t)3)
                                    |(uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 11 ) & (uint16_t)0x0C)  >>  (uint16_t)1)
                                    |(uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 9 ) & (uint16_t)0x08) >> (uint16_t)3))
                                    & (uint16_t)0x07FF)<<(uint16_t)3);


  /* Handle bit C9 and C7 */
  /* This is done for CQ674195, For the ttx magazines which has valid page, when the page number 0xFF is transmitted
  with the C7 control bit not set, ttx magazine clock should be updated(whether the control bit C9 is set or not) */
  if (((packet_X0->header.page_number == 0xFF)||(!((uint8_t)CAPPRES_TTX_hamm8( p + 12 ) & (uint8_t)0x04)))
      &&(!((uint8_t)CAPPRES_TTX_hamm8( p + 12 ) & (uint8_t)0x01)))
  {
      unsigned char*           m;
      int                      j;

      m  = packet + 13;
      for (j = 0 ; j < 32 ; j++,m++) {packet_X0->header.header_data[j] = (char)((unsigned char)*m & (unsigned char)127 );}
  }

 return;
}

/**************************************************************************************/
static
void CAPPRES_DRIVER_P_26_Process(  CAPPRES_DRIVER_PAGE           page,
                                   const unsigned char*          p,
                                   unsigned char                 packet[],
                                   int                           designation)
{

    uint32_t                        code;
    int                             j;

  for ( j=0; j< 13;j++)
  {
    code  =  (uint32_t)CAPPRES_TTX_hamm24 (p +(3*j)+7) & (uint32_t)0x3FFFF;

    page->page.p26.data[designation][j].address =  (uint8_t)((uint32_t)code & (uint32_t)0x3F);
    page->page.p26.data[designation][j].mode = (uint8_t)(((uint32_t)code  >> (uint8_t)6) & (uint32_t)0x1F );
    page->page.p26.data[designation][j].data = (uint8_t)(((uint32_t)code  >> (uint8_t)11) & (uint32_t)0x7F);
  }

  return;
}
/**************************************************************************************/
static void
CAPPRES_DRIVER_P_27_Process(  CAPPRES_DRIVER_PAGE           page,
                              const unsigned char*          p,
                              const unsigned char           packet[],
                              int  designation)
{

    int                             j;
    uint32_t                         i;
    const unsigned char*            cur_packet;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_P_27_Process");

    /* assign the start pointer of the X27 packet to cur_packet */
    cur_packet = p;

    page->page.p27.designation_code = (uint8_t)designation;
    page->page.p27.link_control = (uint8_t)CAPPRES_TTX_hamm8( p + 43 ) & (uint8_t)0x0F;
    if ((designation >=0) && (designation <=3))
    {
        for( j=0; j<6;  j++,cur_packet+=6)
        {
            page->page.p27.data[j].packet27_0.relative_magazine_number = ((((uint8_t)CAPPRES_TTX_hamm8( cur_packet + 12 ) & (uint8_t)0x0C)>>(uint8_t)1)
                                                                          |(((uint8_t)CAPPRES_TTX_hamm8( cur_packet + 10 ) & (uint8_t)0x08) >> (uint8_t)3))
                                                                          & (uint8_t)0x07;
            /* parse the link page number from X27 packet*/
            /*i = CAPPRES_TTX_hamm16( cur_packet + 7);  */
            i = ((((uint8_t)CAPPRES_TTX_hamm8( cur_packet + 8 ) & (uint8_t)0x0F) << (uint8_t)4)
                                                          |((uint8_t)CAPPRES_TTX_hamm8( cur_packet + 7 ) & (uint8_t)0x0F))
                                                          & (uint8_t)0xFF;

            /*convert the page number from BCD to decimal (the value in the stream will be in BCD) */
            page->page.p27.data[j].packet27_0.page_number = (uint8_t)( ((uint8_t)i >> 4) * 10 ) + ((uint8_t)i & (uint8_t)0x0F);

            page->page.p27.data[j].packet27_0.page_subcode = ((((uint16_t)CAPPRES_TTX_hamm8( cur_packet + 12 ) & (uint16_t)0x003)  <<  (uint8_t)11)
                                                          |(((uint16_t)CAPPRES_TTX_hamm8( cur_packet + 11 ) & (uint16_t)0x00F)  <<  (uint8_t)7)
                                                          |(((uint16_t)CAPPRES_TTX_hamm8( cur_packet + 10 ) & (uint16_t)0x07)  <<  (uint8_t)4)
                                                          |((uint16_t)CAPPRES_TTX_hamm8( cur_packet + 9 ) & (uint16_t)0x0F))
                                                          & (uint16_t)0x1FFF;
           }
      }
    else if  (designation == 4)
      {
        for( j=0; j<4;  j++,cur_packet+=6)/*only the first 3 triplets for X/27/5 are handled by Level 2.5 decoders*/
        {
            /*get the first triplet*/
            i = (uint32_t)CAPPRES_TTX_hamm24( cur_packet + 7);
            if ( (uint32_t)i & (uint32_t)0x0400 )
            {CAPPRES_PRINT_I(("Link%d/Triplet1/ : No compatibility with X27/4-7",j));}

            page->page.p27.data[j].packet27_4.link_function = (uint8_t)((uint32_t)i & (uint32_t)0x03);
            page->page.p27.data[j].packet27_4.page_validity = (uint8_t)((uint32_t)i & (uint32_t)0x0C) >> 2;
            page->page.p27.data[j].packet27_4.page_number = (uint8_t)((uint8_t)(((uint32_t)i & (uint32_t)0x03C0)>>6)
                                                            |(uint8_t)(((uint32_t)i & (uint32_t)0x03C0000)>>10));
            page->page.p27.data[j].packet27_4.relative_magazine_number = (uint8_t)(((uint32_t)i & (uint32_t)0x3800) >> 11);

            /*get the second triplet*/
            i = (uint32_t)CAPPRES_TTX_hamm24( cur_packet + 7);
            if ( (uint32_t)i & (uint32_t)0x01 )
            {CAPPRES_PRINT_I(("Link%d/Triplet2 : No compatibility with X27/4-7",j));}

            page->page.p27.data[j].packet27_4.page_subcode_flags = (uint16_t)((uint32_t)i & (uint32_t)0x3FFFC) >> 2;;
        }
      }
    else
    {
      /*MISRA*/
    }

 CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_P_27_Process");
 return;
}


/**************************************************************************************/
static void
CAPPRES_DRIVER_P_28_Process(  CAPPRES_DRIVER_PAGE           page,
                              const unsigned char*          p,
                              unsigned char                 packet[],
                              int                           designation)
{
    int                             j;
    uint32_t                        code;

    page->page.p28.designation_code = (uint8_t)designation;
    if (designation == 0)
    {
      page->page.p28.packet_type.packet28_0.valid_packet = 1;
      code = (uint32_t)CAPPRES_TTX_hamm24( p + 7 );

      page->page.p28.packet_type.packet28_0.page_function =  (uint8_t)((uint32_t)code & (uint32_t)0x0F);
      page->page.p28.packet_type.packet28_0.page_coding =  (uint8_t)(((uint32_t)code & (uint32_t)0x70) >> (uint8_t)4);
      page->page.p28.packet_type.packet28_0.data.tltxt_page.default_G0_G2 =  (uint8_t)(((uint32_t)code & (uint32_t)0x3F80) >> (uint8_t)7);
      page->page.p28.packet_type.packet28_0.data.tltxt_page.second_G0 =  (uint8_t)(((uint32_t)code & (uint32_t)0x3C000) >> (uint8_t)14);

      code = (uint32_t)CAPPRES_TTX_hamm24( p + 10 );
      page->page.p28.packet_type.packet28_0.data.tltxt_page.second_G0 =page->page.p28.packet_type.packet28_0.data.tltxt_page.second_G0
                                                                          || (uint8_t)(((uint32_t)code & (uint32_t)0x7) << (uint8_t)4);
      page->page.p28.packet_type.packet28_0.data.tltxt_page.left_side_panel =(uint8_t)(((uint32_t)code & (uint32_t)0x8) >> (uint8_t)3);
      page->page.p28.packet_type.packet28_0.data.tltxt_page.right_side_panel =(uint8_t)(((uint32_t)code & (uint32_t)0x10) >> (uint8_t)4);
      page->page.p28.packet_type.packet28_0.data.tltxt_page.side_panel_status_flag =(uint8_t)(((uint32_t)code & (uint32_t)0x20) >> (uint8_t)5);
      page->page.p28.packet_type.packet28_0.data.tltxt_page.number_of_columns = (uint8_t)(((uint32_t)code & (uint32_t)0x3C0) >> (uint8_t)6);
      #if 0
      page->page.p28.packet_type.packet28_0.data.tltxt_page.colour_map[0].red = (code & 0x3C00) >> 10;
      page->page.p28.packet_type.packet28_0.data.tltxt_page.colour_map[0].green = (code & 0x3C000) >> 14;
      #endif

      /*colormap processing is not yet implemented*/
      for( j=0;j<16;j++)
      {
        page->page.p28.packet_type.packet28_0.data.tltxt_page.colour_map[j].red = (uint8_t)0;
        page->page.p28.packet_type.packet28_0.data.tltxt_page.colour_map[j].green = (uint8_t)0;
        page->page.p28.packet_type.packet28_0.data.tltxt_page.colour_map[j].blue = (uint8_t)0;
      }
      page->page.p28.packet_type.packet28_0.data.tltxt_page.default_screen_colour =(uint8_t)(((uint32_t)code & (uint32_t)0x1F0) >> (uint8_t)4);
      page->page.p28.packet_type.packet28_0.data.tltxt_page.default_row_colour =(uint8_t)(((uint32_t)code & (uint32_t)0x3E00) >> (uint8_t)9);
      page->page.p28.packet_type.packet28_0.data.tltxt_page.black_background = (uint8_t)(((uint32_t)code & (uint32_t)0x4000) >> (uint8_t)14);
      page->page.p28.packet_type.packet28_0.data.tltxt_page.colour_table =(uint8_t)(((uint32_t)code & (uint32_t)0x38000) >> (uint8_t)15);
    }
    else if (designation == 1)
    {
         /*page.page.p28.packet_type.packet28_1 = */      /*not used by idp*/
    }
    else if (designation == 3)
    {
        /* page.page.p28.packet_type.packet28_3 =  */   /*not used by idp level 2.5 & 3.5*/
    }
    else if (designation == 4)
    {
         /*page.page.p28.packet_type.packet28_1 = */      /*not used by idp*/
    }
    else
    {
      /*MISRA*/
    }

    return;
}

/**************************************************************************************/
static void
CAPPRES_DRIVER_P_29_Process(  CAPPRES_DRIVER_PAGE           page,
                              const unsigned char*          p,
                              unsigned char                 packet[],
                              int                           designation)
{
  int32_t                         code;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_P_29_Process");
  page->page.p29.designation_code = (uint8_t)designation;
  if (designation == 0)
  {
    page->page.p29.packet_type.packet29_0.valid_packet = 1;

    code = CAPPRES_TTX_hamm24( p + 7 );
    page->page.p29.packet_type.packet29_0.packet_function =  (uint8_t)code & (uint8_t)0x7F;
    if (page->page.p29.packet_type.packet29_0.packet_function == 0) /*M29 have the identical coding and function as X28/0 Format1*/
    {
    page->page.p29.packet_type.packet29_0.tltxt_page.default_G0_G2 =  (uint8_t)(((uint32_t)code & (uint32_t)0x3F80) >> (uint8_t)7);
    page->page.p29.packet_type.packet29_0.tltxt_page.second_G0 =  (uint8_t)(((uint32_t)code & (uint32_t)0x3C000) >> (uint8_t)14);

    code = (uint32_t)CAPPRES_TTX_hamm24( p + 10 );
    page->page.p29.packet_type.packet29_0.tltxt_page.second_G0 =page->page.p29.packet_type.packet29_0.tltxt_page.second_G0
                                                                || (uint8_t)(((uint32_t)code & (uint32_t)0x7) << (uint8_t)4);
    /*remaining M29/0 data are not used by idp*/
    }
    else
    {
      CAPPRES_PRINT_I(("M29/0 is using a reserved page_function!!!!!!!!!!!!!"));
    }
  }
  else
  {
     CAPPRES_PRINT_I(("M29/0 is using a reserved page_function!!!!!!!!!!!!!"));
  }
  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_P_29_Process");
  return;
}

/**************************************************************************************/
static void
CAPPRES_DRIVER_CheckCurrentPagesForRow0(CAPPRES_TTX_Driver    aDriver,
                                        int                   magazine)
{
   CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_CheckCurrentPagesForRow0");

   if (driverCurrentPages[magazine].valid )
   {
    (void)CAPPRES_DRIVER_SendPageToCache( aDriver,magazine);
   }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_CheckCurrentPagesForRow0");

  return;
}

/**************************************************************************************/
static void
CAPPRES_DRIVER_CheckCurrentPagesForRowX( const unsigned char*     p,
                                          unsigned char           packet[],
                                          int                     magazine,
                                          int                      row)
{
  int                       j,designation;
  CAPPRES_DRIVER_PAGE       page = driverCurrentPages[magazine].page;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_CheckCurrentPagesForRowX");

  if (driverCurrentPages[magazine].valid)
  {
    CAPPRES_PRINT_I(("Store row = %d", row));

    if ( (row >= 1) && (row <= 24) )
    {
      /* store page data */
      unsigned char*           m;
      m  = packet + 5;
      for (j = 0 ; j < 40 ; j++,m++)
          {
            page->page.line [row-1][j] = *m & (unsigned char)127;
          }
      driverCurrentPages[magazine].page->page.empty = 0;
    }
    else if ( row == 26 )
    {
      designation = CAPPRES_TTX_hamm8( p + 6 );
      if ( (designation < 0) || (designation > 17))
      {goto Exit;}

      (void)CAPPRES_DRIVER_P_26_Process(page,p,packet,designation);
    }
    else if ( row == 27 )
    {
      designation = CAPPRES_TTX_hamm8( p + 6 );
      if ( (designation < 0) || (designation > 5))
      {goto Exit;}

      (void)CAPPRES_DRIVER_P_27_Process(page,p,packet,designation);
    }
    else if ( row == 28 )
    {
      designation = CAPPRES_TTX_hamm8( p + 6 );
      if ( (designation != 0) || (designation == 2) || (designation > 3))
      {goto Exit;}

      (void)CAPPRES_DRIVER_P_28_Process(page,p,packet,designation);
    }
    else if ( row == 29 )
    {
    designation = CAPPRES_TTX_hamm8( p + 6 );
    if ( (designation != 0) || (designation > 1))
    {goto Exit;}

    (void)CAPPRES_DRIVER_P_29_Process(page,p,packet,designation);
    }

    /*CQ 788217 - Half page teletext is displayed when invoked from STB side*/
    /*The rows which are getting filled, the corresponding bits will be made high*/
    page->page.page_filled_status |= (1 << row);
  }

Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_CheckCurrentPagesForRowX");
  return;
}

/**************************************************************************************/
static void
CAPPRES_DRIVER_SendPacket(  CAPPRES_TTX_Driver            aDriver,
                            const unsigned char*          data,
                            int                           prefixlen )

{
  int                             magazine, pagenum = 0, row,j,i;
  unsigned char                   packet[45];
  const unsigned char*            p;
  unsigned long cur_ticks;
  unsigned long diff_ticks;
/*CQ 788217 - Half page teletext is displayed when invoked from STB side*/
  uint8_t C4_ctrl_bit = 0,C8_ctrl_bit = 0, ignore_page = 0;
  uint16_t page_subcode = 0;
  uint8_t page_number_bcd = 0;
  uint32_t page_key = 0;
  uint32_t page_filled_status = 0;
  SYSTEM_STATUS status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  CAPPRES_DRIVER_page_data *CachePage = NULL;
  CAPPRES_TTX_PAGE current_page_in_tx = NULL;


  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_SendPacket");

  if (aDriver == NULL){return;}
  if ((prefixlen < 0) || (prefixlen > 3)) {return;}

  /* copy data into packet buffer, then invert bit order */
  {
    int   nn;

    memcpy( packet + prefixlen, data, (size_t)45 - (size_t)prefixlen );

    for ( nn = 3; nn < 45; nn++ )
    {
      int  q = (int)packet[nn];

      q = (int)((((unsigned int)q >> (unsigned int)1) & (unsigned char)0x55) | (((unsigned int)q << (unsigned int)1) & (unsigned char)0xAA));
      q = (int)((((unsigned int)q >> (unsigned int)2) & (unsigned char)0x33) | (((unsigned int)q << (unsigned int)2) & (unsigned char)0xCC));
      q = (int)((((unsigned int)q >> (unsigned int)4) & (unsigned char)0x0F) | (((unsigned int)q << (unsigned int)4) & (unsigned char)0xF0));

      packet[nn] = (unsigned char)q;
    }
  }
  /* just to adress bytes as in the ETS 300 706 specification */
  p = packet - 1;

  magazine = CAPPRES_TTX_hamm8( p + 4 );
  row      = CAPPRES_TTX_hamm8( p + 5 );

  if ( (magazine < 0) || (row < 0) )
    {goto Exit;}

  /* Row is the packet number */
  row       = (int)((unsigned int)((unsigned int)row << (unsigned int)1) | (unsigned int)((unsigned int)magazine >> (unsigned int)3));
  magazine &= 7;

  if(row == 0)
  {
    /* Get the page number */
    pagenum = CAPPRES_TTX_hamm16( p + 6 );

    if (pagenum == -1)
    {
      goto Exit;
    }

    if ((unsigned int)CAPPRES_TTX_hamm8( p + 13 ) & (unsigned int)1)
    {
        aDriver->parallel = false;
    }
    else
    {
        aDriver->parallel = true;
    }

    /*Update C4 and C8 flags*/

    C4_ctrl_bit = ((uint8_t)CAPPRES_TTX_hamm8( p + 9 ) & (uint8_t)0x08) >> 3;
    C8_ctrl_bit = ((uint8_t)CAPPRES_TTX_hamm8( p + 12 ) & (uint8_t)0x02) >> 1;

    page_subcode = ((uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 11 ) & (uint16_t)0x003)  <<  (uint16_t)11)
                               |(uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 10 ) & (uint16_t)0x00F)  <<  (uint16_t)7)
                               |(uint16_t)(((uint16_t)CAPPRES_TTX_hamm8( p + 9 ) & (uint16_t)0x07)  <<  (uint16_t)4)
                               |((uint16_t)CAPPRES_TTX_hamm8( p + 8 ) & (uint16_t)0x0F))
                               & (uint16_t)0x1FFF;

    page_number_bcd = (((unsigned int)pagenum >>(unsigned int)4)*(unsigned int)10) + ((unsigned int)pagenum & (unsigned int)0x0F);

    page_key = (uint32_t)(((uint32_t)((magazine != 0)?magazine:8) << (uint16_t)24)
                         |((uint32_t)page_number_bcd << (uint16_t)16)
                         |((uint32_t)page_subcode));

    /* Check for last transmitted page completion incase of serial transmission */
    if (aDriver->parallel == false)
    {
        if (aDriver->serialPrevMagazine != CAPPRES_INVALID_MAGAZINE)
        {
            /* If we get different page data or magazine data then last transmitted
               page is considered as completed in serial transmission */
            /*** CQ796772 ***/
            /* Hexadecimal page number was compared with BCD page number instead of
               comparing with another hex page number */
            if ((driverCurrentPages[magazine].page->page.header.hex_page_number != pagenum)
                || (aDriver->serialPrevMagazine != magazine))
            {
                CAPPRES_DRIVER_CheckCurrentPagesForRow0(aDriver,aDriver->serialPrevMagazine);

                aDriver->serialPrevMagazine = (uint8_t)magazine;
            }
        }
        else
        {
            aDriver->serialPrevMagazine = (uint8_t)magazine;
        }
    }
    else     /* Check for last transmitted page completion incase of parallel transmission */
    {
        /* If we get same magazine and different page data then last transmitted
           page is considered as completed in parallel transmission */
        /*** CQ796772 ***/
        /* Hexadecimal page number was compared with BCD page number instead of
           comparing with another hex page number */
        if ((driverCurrentPages[magazine].page->page.header.hex_page_number != pagenum))
        {
           CAPPRES_DRIVER_CheckCurrentPagesForRow0( aDriver,magazine);
        }

        for (i=0;i<8;i++)
        {
            if ((magazine != i)
                && (driverCurrentPages[i].page->page.empty == 0)
                && (driverCurrentPages[i].valid == 1)
                && (driverCurrentPages[i].subtitle == 1))
            {
                cur_ticks = OSTimeGet ();

                if (cur_ticks < driverCurrentPages[i].page->page.lastPacketTicks)
                {
                    diff_ticks = (0xFFFFFFFF - driverCurrentPages[i].page->page.lastPacketTicks) + cur_ticks;
                }
                else
                {
                    diff_ticks = cur_ticks - driverCurrentPages[i].page->page.lastPacketTicks;
                }

                /* As per standard, the maximum time interval betweeen the transmission of successive
                   packets of the same page shall be 100 ms for all types of pages. This condition will
                   aid in checking last transmitted page completion. Taking into consideration of delay
                   in posting packets by driver, the check is done for 200 ms */
                if (diff_ticks > 20)
                {
                    CAPPRES_DRIVER_CheckCurrentPagesForRow0( aDriver,i);
                    driverCurrentPages[i].page->page.empty = 0;
                }
            }
        }
    }

    /* Handle bit C9 and C7 */
    /* This is done for CQ674195, For the ttx magazines which has valid page, when the page number 0xFF is transmitted
    with the C7 control bit not set, ttx magazine clock should be updated(whether the control bit C9 is set or not) */
    if (((pagenum == 0xFF)||(!((uint8_t)CAPPRES_TTX_hamm8( p + 12 ) & (uint8_t)0x04))) &&
		(!((uint8_t)CAPPRES_TTX_hamm8( p + 12 ) & (uint8_t)0x01)))
    {
      memset(aDriver->packet_X0, 0, sizeof(struct CAPPRES_DRIVER_PACKET_X0_Tag));
      aDriver->packet_X0->header.magazine_number = (uint8_t)magazine;
      aDriver->packet_X0->header.page_number = (uint8_t)pagenum;
      aDriver->packet_X0->header.hex_page_number = (uint8_t)pagenum;
      (void)CAPPRES_DRIVER_P_X0_Process(aDriver,p,page_subcode,packet);
      (void)CAPPRES_DRIVER_SendPacket_X0(aDriver);
    }

    if (pagenum == 0xFF)
    {
      goto Exit;
    }

    driverCurrentPages[magazine].subtitle = ((unsigned int)CAPPRES_TTX_hamm8( p + 11 ) & (unsigned int)0x08) >> 3;

    /*Check the status of C4 and C8 flags. If both C4 and C8 is set to 0, in case of subtitle page the
      complete page will be ignored and in case of teletext page the complete page will be ignored only if
      all the displayable rows are already received*/
    if((C4_ctrl_bit == 0)&&(C8_ctrl_bit == 0))
    {
        if(driverCurrentPages[magazine].subtitle)
        {
            driverCurrentPages[magazine].page->page.ignore_page = 1;
            ignore_page = 1;
        }
        else
        {
            status = CAPPRES_DRIVER_GetPageFilledStatus(aDriver,page_key,&page_filled_status);
            if((status == CAPPRES_TELETEXT_MAGAZINE_STATUS_OK)&&(page_filled_status == 0x3DFFFFFF))
            {
                driverCurrentPages[magazine].page->page.ignore_page = 1;
                ignore_page = 1;
            }
        }
    }

/*CQ 788217 - Half page teletext is displayed when invoked from STB side*/
/*If the erase page bit of the page is set to true, we reset the entire page as the complete page needs to
  be filled from the incoming packets*/
    if(C4_ctrl_bit == 1)
    {
        memset(driverCurrentPages[magazine].page, 0,sizeof(struct CAPPRES_DRIVER_PAGE_Tag));
    }
/*Else the complete page should be read from the cache. If something goes wrong while reading from cache, the
  incoming packets of the page should be handled. Based on whethere the page's update bit is set or not the
  incoming packets should be handled/ignored*/
    else
    {
        status = CAPPRES_DRIVER_ReadPageFromCache(aDriver,page_key,&CachePage);

        if((status == CAPPRES_TELETEXT_MAGAZINE_STATUS_OK) && (CachePage != NULL))
        {
            memcpy(driverCurrentPages[magazine].page,CachePage,sizeof(struct CAPPRES_DRIVER_PAGE_Tag));
        }
        else
        {
            memset(driverCurrentPages[magazine].page, 0,sizeof(struct CAPPRES_DRIVER_PAGE_Tag));
            ignore_page = 0;
            page_filled_status = 0;
        }
    }

    /*
     * ULive00450963, This fix is done for one of the service 'Ale Kino' in Astercity project,
     * This service contained only 4 teletext magazine pages(100, 101, 102 and 103)
     * with same content in all the pages, since it contained only 4 pages,
     * the page cycle transmission was very fast compared to normal working services,
     * number of events(10 to 15) received in this service were more compared to events(3) received
     * in normal wrking services, this leads to other threads being blocked
     * (for eg:EPG-key press are not processed) which results like App hang,
     * so to avoide page updation with same content, below condition check is done.
     */
    if(driverCurrentPages[magazine].subtitle)
    {
        driverCurrentPages[magazine].page->page.pts = intint2ll(aDriver->ptsHi, aDriver->ptsLow);
        driverCurrentPages[magazine].page->page.stc = intint2ll((aDriver->stc).high, (aDriver->stc).low);
        driverCurrentPages[magazine].page->page.delay = (uint32_t)CAPPRES_MagazineComputePresentationDelay(aDriver,driverCurrentPages[magazine].page->page.pts);
    }

    /* If the presentation delay is more than 20sec, page has to be displayed immediately
       removed the existing code as it invalidates the page if delay is more than 20sec*/
    driverCurrentPages[magazine].valid = true;

     driverCurrentPages[magazine].mode = (unsigned int)CAPPRES_TTX_hamm8( p + 13 ) & (unsigned int)1;

/*CQ 788217 - Half page teletext is displayed when invoked from STB side*/
    if(ignore_page == 0)
    {
/*If the page is not an update, i.e C4 and C8 are both set to 0 we skip the header data*/
        if((C4_ctrl_bit == 0)&&(C8_ctrl_bit == 0))
        {
            if((page_filled_status & 0x01) == 1)
            {
                goto Exit;
            }
        }
    }
    else
    {
        goto Exit;
    }

    /* initialize the relative magazine number to 0xFF for all the link pages */
    for (j=0; j<6; j++)
    {
      driverCurrentPages[magazine].page->page.p27.data[j].packet27_0.relative_magazine_number = 0xFF;
    }

    /* Default Link Control byte to 0. If line 27 arrives, this byte will be updated.
       Else it will remain 0 ensuring that line 24 will not be displayed and link navigation
       will not happen. */

    driverCurrentPages[magazine].page->page.p27.link_control = 0;

     /* Store page header data */
    driverCurrentPages[magazine].page->page.header.magazine_number = (uint8_t)magazine;
    driverCurrentPages[magazine].page->page.header.page_number = (uint8_t)pagenum;
    driverCurrentPages[magazine].page->page.header.hex_page_number = (uint8_t)pagenum;
/*CQ 788217 - Half page teletext is displayed when invoked from STB side*/
    /*Moved this mode statement above to execute even if the same page is received to fecilitate the existing decoding flow*/
    driverCurrentPages[magazine].page->page.empty = 1;
    driverCurrentPages[magazine].page->displaySubpage = 1;
    driverCurrentPages[magazine].page->page.lastPacketTicks = OSTimeGet();

    (void)CAPPRES_DRIVER_P_Header_Process(driverCurrentPages[magazine].page,p,page_subcode,page_number_bcd,page_key,packet);
  }
  else
  {
    if (driverCurrentPages[magazine].valid)
    {
/*CQ 788217 - Half page teletext is displayed when invoked from STB side*/
/*CQ 1476312 - Reading the C4 and C8 flag values from 'driverCurrentPages' as for both parallel/serial
               mode transmission, this will have the latest information of the pages received wrt to
               magazine*/
       current_page_in_tx = &(driverCurrentPages[magazine].page->page);

       ignore_page = current_page_in_tx->ignore_page;

       if(ignore_page == 0)
       {
           C4_ctrl_bit = (current_page_in_tx->header.control_flags & 0x08) >> 3;
           C8_ctrl_bit = (current_page_in_tx->header.control_flags & 0x80) >> 7;
/*If C4 and C8 are set to zero, update only the rows which were never filled before*/
           if((C4_ctrl_bit == 0)&&(C8_ctrl_bit == 0))
           {
               page_filled_status = current_page_in_tx->page_filled_status;
               if((page_filled_status & (1 << row)) != 0)
               {
                   goto Exit;
               }
           }
           driverCurrentPages[magazine].page->page.lastPacketTicks = OSTimeGet();
           CAPPRES_DRIVER_CheckCurrentPagesForRowX(p,packet,magazine,row);
       }
    }
  }


Exit:
  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_SendPacket");
  return;
}

/**************************************************************************************/
static void
CAPPRES_DRIVER_SendPacket_X0(CAPPRES_TTX_Driver    aDriver)
{
  SYSTEM_STATUS                 status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  CAPPRES_Event                 event;


  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_SendPacket_X0");

  event.type = (int)CAPPRES_MAG_NEW_PACKET;
  event.data = (CAPPRES_DRIVER_Packet_X0)CAPPRES_Alloc(sizeof(struct CAPPRES_DRIVER_PACKET_X0_Tag));
  if(event.data != NULL)
  {
    memcpy(event.data,aDriver->packet_X0,sizeof(struct CAPPRES_DRIVER_PACKET_X0_Tag));
    status = CAPPRES_EVENTBUFFER_PostEvent(aDriver->eventBuffer,&event);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        CAPPRES_Free(event.data);
    }
  }
  else
  {
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_SendPacket_X0");

  return ;
}

/*CQ 788217 - Half page teletext is displayed when invoked from STB side*/
/*******************************************************************************
 **  Function Name : CAPPRES_DRIVER_ReadPageFromCache
 *  Description   : This function reads the page from the main teletext cache
                    If the page is found, returns the page data in the output
                    pointer 'CachePage' else returns
                    CAPPRES_TELETEXT_MAGAZINE_STATUS_NODE_NOT_FOUND
 *
 *  Parameters    : IN: aDriver: The pointer to the teletext driver structure
                  : IN: pagekey: The key of the page to read from cache
                  : OUT: CachePage: The pointer to the read page from the cache
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static SYSTEM_STATUS
CAPPRES_DRIVER_ReadPageFromCache(CAPPRES_TTX_Driver aDriver,
                                                 uint32_t page_key,
                                                 CAPPRES_DRIVER_page_data **Cache_Page)
{
    SYSTEM_STATUS status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t  node = NULL;
    CAPPRES_DRIVER_PAGE data = NULL;

    if(Cache_Page == NULL)
    {
        status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
    }
    else
    {
        node = SYSTEMUTIL_RBTREE_Lookup(aDriver->pageCache, (void *)page_key);
        if(node != NULL)
        {
             data = (CAPPRES_DRIVER_PAGE)SYSTEMUTIL_RBTREE_NodeGet(node);

             if (data!= NULL)
             {
                *Cache_Page = data;
             }
             else
             {
                status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
             }
        }
        else
        {
            status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NODE_NOT_FOUND;
        }
    }

    return status;
}

 /*******************************************************************************
 **  Function Name : CAPPRES_DRIVER_GetPageFilledStatus
 *  Description   : This function reads the page filled status from the existing
                    copy of the page in the main teletext cache.If the page is found,
                    returns the page filled status  in the output pointer 'pagefilledstatus'
                    else returns CAPPRES_TELETEXT_MAGAZINE_STATUS_NODE_NOT_FOUND
 *
 *  Parameters    : IN: aDriver: The pointer to the teletext driver structure
                  : IN: pagekey: The key of the page to read from cache
                  : OUT: pagefilledstatus: The value of page filled status of the corresponding
                         page from the cache
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static SYSTEM_STATUS
CAPPRES_DRIVER_GetPageFilledStatus(CAPPRES_TTX_Driver    aDriver,
                                            uint32_t page_key,uint32_t *page_filled_status)
{
    SYSTEM_STATUS status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t  node = NULL;
    CAPPRES_DRIVER_PAGE data = NULL;

    if(page_filled_status == NULL)
    {
        status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER;
    }
    else
    {
        node = SYSTEMUTIL_RBTREE_Lookup(aDriver->pageCache, (void *)page_key);
        if(node != NULL)
        {
             data = (CAPPRES_DRIVER_PAGE)SYSTEMUTIL_RBTREE_NodeGet(node);

             if (data!= NULL)
             {
                *page_filled_status = data->page.page_filled_status;
             }
             else
             {
                status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
             }
        }
        else
        {
            status = CAPPRES_TELETEXT_MAGAZINE_STATUS_NODE_NOT_FOUND;
        }
    }

    if((status != CAPPRES_TELETEXT_MAGAZINE_STATUS_OK) &&
        (status != CAPPRES_TELETEXT_MAGAZINE_STATUS_NULL_POINTER))
    {
/*Added if condition to remove pc lint warning*/
        if(page_filled_status != NULL)
        {
            *page_filled_status = 0;
        }
    }
    return status;
}

/**************************************************************************************/
static SYSTEM_STATUS
CAPPRES_DRIVER_SendPageToCache(CAPPRES_TTX_Driver    aDriver,
                               int                   magazine)
{
    SYSTEMUTIL_RBTREE_Node_t      node;
    SYSTEM_STATUS                 status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
    CAPPRES_DRIVER_PAGE           page = driverCurrentPages[magazine].page;
    void*                         data;
    void*                         key;
    SYSTEMUTIL_RBTREE_Node_t      n;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_SendPageToCache");

    driverCurrentPages[magazine].valid = false;

    /*Cache the teletext pages always irrespective of subtitle or teletext page. This is to handle
      an update page indicated through C4 or C8 which can indicated for both subtitle as well as teletext pages*/
    key = (void *)page->key;

    n = SYSTEMUTIL_RBTREE_Lookup(aDriver->pageCache, key);

    if (n == NULL)  /*if not found add it to the cache tree*/
    {
        page->consulted = 0;

        data = (void*)CAPPRES_Alloc(sizeof(struct CAPPRES_DRIVER_PAGE_Tag));
        if (data!= NULL)
        {
            memcpy(data,page,sizeof(struct CAPPRES_DRIVER_PAGE_Tag));
        }
        else
        {
            status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
            CAPPRES_PRINT_E(("No more memory available\n"));
            (void) CAPPRES_DRIVER_FlushCache(aDriver);
            return status;
        }

        status = SYSTEMUTIL_RBTREE_NodeCreate(&node,cappres_player_systemutil_context,data);
        if (!(SYSTEM_STATUS_IS_OK (status)))
        {
            CAPPRES_PRINT_E(("Can't create a page node\n"));
            return status;
        }
        status = SYSTEMUTIL_RBTREE_Insert(aDriver->pageCache,node, (const void *)page->key);
        if (!(SYSTEM_STATUS_IS_OK (status)))
        {
            CAPPRES_PRINT_E(("Can't insert a page node in page cache tree\n"));
            (void) SYSTEMUTIL_RBTREE_NodeDestroy(node);
            (void) CAPPRES_Free(data);
            /*CQ459008 If the teletext magazine is launched and page is put in normal mode,
            even if the main cache memory is not available for caching the txt pages,
            STB should be displaying all the sub-pages as it has mini cache which can
            accommodate 25 pages. So this function should not return from here */
        }
    }
    else /*present so update the page*/
    {
        data = SYSTEMUTIL_RBTREE_NodeGet(n);

        if (data!= NULL)
        {
            memcpy(data,page,sizeof(struct CAPPRES_DRIVER_PAGE_Tag));
        }

        status = SYSTEMUTIL_RBTREE_NodePut(n,data);
        if (!(SYSTEM_STATUS_IS_OK (status)))
        {
            CAPPRES_PRINT_E(("Can't update node data\n"));
            return status;
        }

    }

    /*test whether a page request is already present so send the page to the driver*/
    status = CAPPRES_DRIVER_CheckSubtitlePageRequest(aDriver,page);

    CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_SendPageToCache");
    return status;
}


/**************************************************************************************/
static SYSTEM_STATUS
CAPPRES_DRIVER_CheckSubtitlePageRequest(CAPPRES_TTX_Driver    aDriver,CAPPRES_DRIVER_PAGE       aPage)
{
  CAPPRES_Event                 event;
  SYSTEM_STATUS                 status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  CAPPRES_TTX_Request           request;
  int                           nbRequests = (int)CWB_ARRAY_LENGTH(aDriver->requestArray);
  int                           i;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_CheckSubtitlePageRequest");

  /*test whether a page request is already present so send the page to the driver*/
  for(i = 0; i < nbRequests; i++)
  {
    (void)CWB_arrayGetElt(aDriver->requestArray, (Int32)i, (void**)&request);
    if(request)
    {
      if(((request->key)>> 16)  == (aPage->key >> 16))
      {
        if (request->type == PAGE)
        {
          event.type = (int)CAPPRES_MAG_NEW_PAGE;
          event.data = (CAPPRES_DRIVER_PAGE)CAPPRES_Alloc(sizeof(struct CAPPRES_DRIVER_PAGE_Tag));
          if(event.data != NULL)
          {
            aPage->consulted++;
            memcpy(event.data,aPage,sizeof(struct CAPPRES_DRIVER_PAGE_Tag));
            status = CAPPRES_EVENTBUFFER_PostEvent(aDriver->eventBuffer,&event);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                CAPPRES_Free(event.data);
            }
          }
          else
          {
            status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
          }
        }
      }
    }
  }

 CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_CheckSubtitlePageRequest");
  return status;
}

