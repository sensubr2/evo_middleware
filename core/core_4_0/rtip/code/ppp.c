/*                                                                      */
/*  PPP.C   -- Send and receive datagrams on serial lines with          */
/*         Point-to-Point Protocol                                      */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/*  Based (in part) upon previous implementations by:                   */
/*  1989    -- Drew Daniel Perkins      (ddp@andrew.cmu.edu)            */
/*         Carnegie Mellon University                                   */
/*  09-90   -- Katie Stevens        (dkstevens@ucdavis.edu)             */
/*         UC Davis, Computing Services                                 */
/*                                                                      */
/*  Jan 91  Bill_Simpson@um.cc.umich.edu                                */
/*      Computer Systems Consulting Services                            */
/*                                                                      */
/*  Feb 91  Glenn McGregor          (ghm@merit.edu)                     */
/*      Testing and suggestions.                                        */
/*                                                                      */
/*  May 91  Bill Simpson & Glenn McGregor                               */
/*      Update to newest LCP and IPCP draft RFCs.                       */
/*      Add quick installation features.                                */
/*      Add support for echo and discard message sending.               */
/*                                                                      */
/*  Jul 91  Glenn McGregor & Bill Simpson                               */
/*      Improve PAP user interface and fix related bugs.                */
/*      Remove pwaits and "phase machine".                              */
/*                                                                      */


#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "rtip.h"
#include "slhc.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#include "osport.h"
#if (defined(INCLUDE_RTIP))
#if (defined(INCLUDE_PPP))
#include "ppp.h"
#endif
#endif
#include "os.h"
#include "inlines.h"


#define DISPLAY_FRAME_ERROR 1   /* set to 1 if want to display frame error */
                                /* on input   */
#ifdef DISPLAY_FRAME_ERROR
  #define FRAME_ERROR(a,b,c,d) DEBUG_ERROR(a,b,c,d)
#else
  #define FRAME_ERROR(a,b,c,d) /* nothing */
#endif

                                
#if (defined(INCLUDE_PPP))

#define DISPLAY_PKTS 0

/***************************************************************************  */
#define PPPFCS(fcs, c)  (((fcs) >> 8) ^ fcstab[((fcs) ^ (c)) & 0x00ff])

/***************************************************************************  */
/* EXTERNAL GLOBAL DATA                                                       */
extern const word  fcstab[256];
extern RS232_IF_INFO  rs232_if_info_arry[CFG_NUM_RS232];
extern const byte  dummy_en_addr[ETH_ALEN];

extern struct ppp_s  ppp_cb[CFG_NUM_PPP];     /* PPP  control block */
extern struct lcp_s  lcp_cb[CFG_NUM_PPP];     /* LCP  control block */
extern struct ipcp_s  ipcp_cb[CFG_NUM_PPP];   /* IPCP control block */
extern struct pap_s  pap_cb[CFG_NUM_PPP];     /* PAP  control block */
#if (INCLUDE_CHAP)
extern struct chap_s  chap_cb[CFG_NUM_PPP];       /* CHAP control block */
#endif

/***********************************************************************  */
/* Routines local to this file                                            */
static void ppp_error (DCU msg, int rtip_errno);
void ppp_skipped (PPPPS ppp_p, DCU msg, int rtip_errno);
int ppp_send(PIFACE pi, DCU msg);
static int ppp_raw(PIFACE pi, DCU msg, struct ppp_hdr ph);
void ppp_proc(PIFACE pi, DCU msg, struct ppp_hdr_alias ph);

#if (INCLUDE_TRK_PPP)
#define TRACK_WAIT 0
void track_ppp_input(word protocol, PFBYTE pb, int len);
void track_ppp_output(word protocol, PFBYTE pb, int len);
#endif


/***********************************************************************  */
/* Bad packet                                                             */
static void ppp_error(DCU msg, int rtip_errno)
{
    if (msg)
        os_free_packet(msg);
    if (rtip_errno)
        set_errno(rtip_errno);
}


/***********************************************************************  */
/* Unknown type input packet                                              */
void ppp_skipped(PPPPS ppp_p, DCU msg, int rtip_errno)
{
PIPCPS ipcp_p;

    ipcp_p = (PIPCPS)ppp_p->fsm[IPcp].pdv;
    if (ipcp_p) 
    {
#if (INCLUDE_PPP_VANJC)
        slhc_toss( ipcp_p->slhcp );
#endif
    }
    ppp_error(msg, rtip_errno);
}


/* ********************************************************************   */
/* INPUT ROUTINES (called from rs232 input routine)                       */
/* ********************************************************************   */
/* set accm value globally for use when inputting PPP packet;             */
/* it is saved in pif_info->rs232_accm for use by process_ppp_char        */
void set_ppp_accm(PIFACE pi)
{
PPPPS ppp_p;
PRS232_IF_INFO pif_info;

    /* get PPP control block   */
    ppp_p = pi->edv;

    pif_info = (PRS232_IF_INFO)&rs232_if_info_arry[pi->minor_number];

    /* Use negotiated values if LCP finished   */
    pif_info->rs232_accm = CFG_LCP_ACCM_DFLT;
    if (ppp_p->fsm[Lcp].state == fsmOPENED) 
    {
        PLCPS lcp_p = (PLCPS)ppp_p->fsm[Lcp].pdv;

        if (lcp_p->local_entry.work.negotiate & LCP_N_ACCM) 
        {
            pif_info->rs232_accm = lcp_p->local_entry.work.accm;
        }
    }
}

/* ********************************************************************   */
/* ppp_give_string() - receive string from driver                         */
/*                                                                        */
/*   Called by rs232_give_string when a packet has arrived.               */

void ppp_give_string(PRS232_IF_INFO pif_info, PFBYTE buffer, int n)
{
  PPPPS ppp_p;
  int length;
  int hdr_size, i, j, prot_offset;
  byte in_chr;
  BOOLEAN toss_chars;
  BOOLEAN esc_chars;
  BOOLEAN in_header;
  PFBYTE pb_in;
  dword rs232_accm;      
  word calc_fcs;
  word negotiated;

  /* get PPP control block   */
  ppp_p = pif_info->rs232_pi->edv;
  
  if (ppp_p->phase == pppDEAD) 
  {
    DEBUG_LOG("ppp_send - phase dead!!! = ", LEVEL_3, EBS_INT1, ppp_p->phase, 0);
    ppp_error((DCU)0, 0);
    ppp_p->OutError++;
    return;
  }

  set_ppp_accm(pif_info->rs232_pi);
  rs232_accm = pif_info->rs232_accm;

  /* Get Local copy of state variables to start   */
  pb_in      = pif_info->pb_in;
  length     = pif_info->length;
  toss_chars = pif_info->toss_chars;
  esc_chars  = pif_info->esc_chars;
  in_header  = pif_info->in_header;
  calc_fcs   = pif_info->calc_fcs;
  
  /* Per-character loop... */
  for (i = 0; i < n; i++)
  {
    /* Allocate a buffer and reset state variables if needed */
    if (!pif_info->msg_in)
    {
      pif_info->msg_in = os_alloc_packet_input(CFG_ETHERSIZE, PPP_ALLOC);
      if (!pif_info->msg_in)      /* If the alloc failed keep track  */
      {                           /* allow the vj compression code to know */
        ppp_p->InMemory++;
        ppp_skipped(ppp_p, 0, 0);   /* Uncompressed TCP/IP not enabled */
        return;                     /* Return. Tossing the input buffer */
                                    /* Since msg_in is 0 the system    */
                                    /* will resync                     */
      }
      else
      {
        pb_in = (PFBYTE)DCUTODATA(pif_info->msg_in);
        length = 0;
        toss_chars = FALSE;
        esc_chars = FALSE;
        in_header = TRUE;
        calc_fcs = HDLC_FCS_START;
      }
    }

    /* Read the next input character */
    in_chr = *buffer++;

    /* Before decoding octet stuffing, look for the frame start/end marker */
    if (in_chr == HDLC_FLAG)
    {
      /* We got a framing char - if currently tossing chars, */
      /* resync so we can start fresh with the frame         */
      if (toss_chars)
      {
        /* Reset at end/start of frame (twice if HDLC_FLAGs present at end and start) */
        pb_in = (PFBYTE)DCUTODATA(pif_info->msg_in);
        length = 0;
        toss_chars = FALSE;
        esc_chars = FALSE;
        in_header = TRUE;
        calc_fcs = HDLC_FCS_START;
      }
      else /* not tossing chars */
      {
        if (in_header)
        {
          /* Count #empty frames   */
          ppp_p->InOpenFlag++;
        }
        else 
        {
          if (calc_fcs != HDLC_FCS_FINAL) 
          {
            FRAME_ERROR("ppp_give_string: checksum error, calc_fcs =", EBS_INT1, calc_fcs, 0);

            ppp_skipped(ppp_p, 0, 0); /* checksum error */
            ppp_p->InChecksum++;
            /* When packets are received back-to-back, there may only be
               a single framing character between them, so we should simply
               reset and start a new packet */
            pb_in = (PFBYTE)DCUTODATA(pif_info->msg_in);
            length = 0;
            toss_chars = FALSE;
            esc_chars = FALSE;
            in_header = TRUE;
            calc_fcs = HDLC_FCS_START;
          } 
          else
          {
            /* Submit the packet   */
            length -= 2;    /* Remove the FCS (2 byte checksum) */
            pif_info->stats.bytes_in += (dword)length;
            DCUTOPACKET(pif_info->msg_in)->length = (word) length;
            /* process the packet to IP.   */
            ppp_proc(pif_info->rs232_pi,pif_info->msg_in, pif_info->ph);

            /* clear the input. This will cause the state to be reset   */
            pif_info->msg_in = (DCU)0;
          }
        }
      }
    }
    else if (!toss_chars)  /* Process non-frame char if we are interested */
    {
      /* No frame marker, perform octet un-stuffing etc */
      if (in_chr == HDLC_ESC_ASYNC) 
      {
        /* Next (non-control) char is to be de-escaped */
        esc_chars = TRUE;
      }
              /* ignore (control) characters in the async control character map */
      else if (!(in_chr < SP_CHAR && rs232_accm && (rs232_accm & (1L << in_chr))))
      {
        if (esc_chars) 
        {
          /* de-escape char preceded by HDLC_ESC_ASYNC */
          esc_chars = FALSE;
          in_chr ^= HDLC_ESC_COMPL;
        } 

        /* Normal character processing */
        calc_fcs = (word)(PPPFCS(calc_fcs, in_chr));

        if (in_header)                           /** Processing PPP header **/
        {
          pif_info->header[length++] = in_chr;

          /* we have 4 bytes read (header and if compression used   */
          /* part of packet); determine what is really the          */
          /* header due to compression                              */
          if (length == CONFIG_HDR_LEN)
          {
            in_header =  FALSE;
            negotiated = 0;

            /* Use negotiated values if LCP finished   */
            if (ppp_p->fsm[Lcp].state == fsmOPENED) 
            {
              PLCPS lcp_p = (PLCPS)ppp_p->fsm[Lcp].pdv;
              negotiated = lcp_p->local_entry.work.negotiate;
            }

            /* We do not want the PPP header to be a part                   */
            /* of the packet, therefore, discard it                         */
            /* NOTE: the header is either 3 or 4 bytes, therefore, after    */
            /* four bytes have been read process it                         */
            /* if header is 3 bytes, the fourth byte already read is really */
            /* the first byte of the information field                      */
            /* NOTE: ppp_raw will output append the header before sending   */
            /*       by sending the header first                            */
              
            /* since 4 bytes have been read, get PPP header info since   */
            /* it will not be saved in the input packet                  */
            /* NOTE: header info will be overwritten below               */

            /* HDLC address and control fields may be compressed out   */
            if ( (pif_info->header[0] != HDLC_ALL_ADDR) || 
                 (pif_info->header[1] != HDLC_UI) )
            {
              DEBUG_LOG("ppp_give_string - AFCF - cp[0] =", LEVEL_3, EBS_INT1, *(pb_in-4), 0);

              /* must be compressed; if compression not   */
              /* negotiated it is an error               */
              if (!(negotiated & LCP_N_ACFC)) 
              {
                FRAME_ERROR("ppp_give_string: Framing Error, ACFC not neg, hdr =", PKT, 
                            &(pif_info->header[0]), sizeof(pif_info->header));

                ppp_skipped(ppp_p, 0, 0);
                ppp_p->InFrame++;
                toss_chars = TRUE;
                continue;
              }

              prot_offset = 0;    /* i.e. no address or control field */
            } 
            else
            {
              prot_offset = 2;
            }

            /* Initialize the expected header   */
            pif_info->ph.addr = HDLC_ALL_ADDR;
            pif_info->ph.control = HDLC_UI;
            pif_info->ph.protocol = pif_info->header[prot_offset];
            
            /* First byte of PPP protocol field may be compressed out   */
            if (pif_info->ph.protocol & 0x01)      /* only odd byte of protocol is last byte */
            {
              /* turn on for regression test   */
              if (!(negotiated & LCP_N_PFC)) 
              {
                FRAME_ERROR("ppp_give_string: Framing Error, PFC not neg, hdr =", PKT,
                            &(pif_info->header[0]), sizeof(pif_info->header)); 
                FRAME_ERROR("ppp_give_string: protocol =", EBS_INT1, pif_info->ph.protocol, 0);

                ppp_skipped(ppp_p, 0, 0);
                ppp_p->InFrame++;
                toss_chars = TRUE;
                continue;
              }

              hdr_size = (word)(1+prot_offset);  /* header size = 1 or 3 */
            }
            else   /* first byte of PPP protocol field not compressed out */
            {
              pif_info->ph.protocol = (word)((pif_info->ph.protocol << 8) | 
                                             pif_info->header[prot_offset+1]);

              /* Second byte of PPP protocol field must be odd   */
              if (!(pif_info->ph.protocol & 0x01)) 
              {
                FRAME_ERROR("ppp_give_string: Framing Error, EVEN protocol, hdr =", PKT,
                            &(pif_info->header[0]), sizeof(pif_info->header));
                FRAME_ERROR("ppp_give_string: EVEN protocol =", EBS_INT1, pif_info->ph.protocol, 0);
                    
                ppp_skipped(ppp_p, 0, 0);
                ppp_p->InFrame++;
                toss_chars = TRUE;
                continue;
              }

              hdr_size = (word)(2+prot_offset);  /* header size = 2 or 4 */
            }

            /* no compression is allowed if LCP is not   */
            /* opened (i.e. LCP echo and replys are      */
            /* allowed to be compressed)                 */
            if ((ppp_p->fsm[Lcp].state != fsmOPENED) &&
                (hdr_size != CONFIG_HDR_LEN))
            {
              FRAME_ERROR("ppp_give_string: Framing Error, LCP not open, (short) hdr =", PKT, 
                          &(pif_info->header[0]), hdr_size); 

              ppp_skipped(ppp_p, 0, 0);
              ppp_p->InFrame++;
              toss_chars = TRUE;
              continue;
            }

            /* Create an Ethernet pseudo-header in the DCU (if packet
            is IP) and append any left-over bytes that we read as header
            but which were not actually part of the header */
            
            if ((pif_info->ph.protocol == PPP_IP_PROTOCOL) ||
                (pif_info->ph.protocol == PPP_UNCOMP_PROTOCOL) ||
                (pif_info->ph.protocol == PPP_COMPR_PROTOCOL))
            {
              ((PETHER)pb_in)->eth_type = hs2net(EIP);
              tc_movebytes(((PETHER)pb_in)->eth_dest, 
                           dummy_en_addr, ETH_ALEN);
              length = ETH_HLEN_BYTES;
            }
            else
            {
              length = 0;
            }
            
            pb_in += length;

            for (j = hdr_size; j < CONFIG_HDR_LEN; j++)
            {
              *pb_in++ =  pif_info->header[j];
              length++;
            }
          }
        }
        else                                     /** Processing PPP payload **/
        {
          if (length < CFG_ETHERSIZE)
          {
            *pb_in++ = in_chr;
          }
          length++;  /* count it anyway */
        
          /* Overflow condition; +2 for the FCS */
          if (length > CFG_ETHERSIZE + 2)
          {
            FRAME_ERROR("ppp_give_string: Framing Error: excessive length =", EBS_INT1, length, 0);

            ppp_skipped(ppp_p, 0, 0);   /* frame too long */
            ppp_p->InFrame++;
            toss_chars = TRUE;
          }
        }
        
      }
    }
  } /* end of per-char for-loop */
    
  /* We're leaving so update the pif_info structure  */
  pif_info->pb_in = pb_in;
  pif_info->toss_chars = toss_chars;
  pif_info->esc_chars =  esc_chars;
  pif_info->length = length;
  pif_info->in_header = in_header;
  pif_info->calc_fcs = calc_fcs;
}

/* ********************************************************************   */
/* CHECK PPP OPEN                                                         */
/* ********************************************************************   */
/* checks if PPP connection is open; if not returns errno;                */
/* otherwise returns 0 if open                                            */
int check_ppp_open(PIFACE pi)
{
PPPPS ppp_p;

    if (!pi) 
        return(EBADIFACE);

    if (!pi->edv) 
        return(EIFACECLOSED);

    ppp_p = pi->edv;

    /* state must be opened   */
    if (ppp_p->fsm[IPcp].state != fsmOPENED) 
    {
        DEBUG_ERROR("write error: IPCP state addr and value = ", DINT2, 
            &(ppp_p->fsm[IPcp].state),  ppp_p->fsm[IPcp].state);
        ppp_error((DCU)0, 0);
        ppp_p->OutError++;
        return(EPPPNOTOPEN);
    }
    return(0);
}

/* ********************************************************************   */
/* XMIT                                                                   */
/* ********************************************************************   */
/* Send IP datagram with Point-to-Point Protocol                          */
/* Returns 0 if successful or errno if unsuccessful                       */
int ppp_xmit(PIFACE pi, DCU msg)
{
PPPPS ppp_p;
#if (INCLUDE_PPP_VANJC)
PIPCPS ipcp_p;
#endif
PRS232_IF_INFO pif_info;
word ret_val;

    DEBUG_LOG("ppp_xmit() - entered", LEVEL_3, NOVAR, 0, 0);

    /* check if interface and it has a PPP control block   */
    if (!pi) 
        return(EBADIFACE);

    if (!pi->edv) 
        return(EIFACECLOSED);

    pif_info = (PRS232_IF_INFO)&rs232_if_info_arry[pi->minor_number];

    ppp_p = pi->edv;

    if (DCUTOPACKET(msg)->protocol != PPP_IP_PROTOCOL)
    {
        /* initialize output buffers;   */
        rs232_xmit_init(pif_info, msg, FALSE);
    }
    else
    {
        /* initialize output buffers;                                                 */
        /* packet points to ethernet header but only want to send IP packet           */
        /* (along with PPP header which will be sent first by ppp_raw), therefore,    */
        /* rs232_xmit_init sets up pointer to IP part of output packet                */
        /* NOTE: size of ether header is larger than PPP header, therefore,           */
        /*       overall PPP packet is smaller than ether packet, therefore,          */
        /*       input will not overflow packet; NOTE: largest packet size            */
        /*       is based on xn_pkt_data_max (based upon CFG_ETHERSIZE) and MTU value */
        rs232_xmit_init(pif_info, msg, TRUE);

#if (INCLUDE_PPP_VANJC)
        ipcp_p = (PIPCPS)ppp_p->fsm[IPcp].pdv;
        if (ipcp_p->remote_entry.work.negotiate & IPCP_N_COMPRESS) 
        {
            /* Attempt IP/TCP header compression   */
            /* packet points to IP part of packet  */
            switch (slhc_compress(ipcp_p->slhcp, 
                                pif_info->packet_out, 
                                &pif_info->packet_out_left,
                                ipcp_p->remote_entry.work.slot_compress)) 
            {
            case SL_TYPE_IP:
                DCUTOPACKET(msg)->protocol = PPP_IP_PROTOCOL;
                break;
            case SL_TYPE_COMPRESSED_TCP:
                DCUTOPACKET(msg)->protocol = PPP_COMPR_PROTOCOL;
                break;
            case SL_TYPE_UNCOMPRESSED_TCP:
                DCUTOPACKET(msg)->protocol = PPP_UNCOMP_PROTOCOL;
                break;
            default:
                ppp_error((DCU)0, 0);
                ppp_p->OutError++;
                return(EPPPBADPKT);
            }
        }
#endif
    }
#if (INCLUDE_TRK_PPP)
    track_ppp_output(DCUTOPACKET(msg)->protocol, DCUTODATA(msg), 
                     DCUTOPACKET(msg)->length);
#endif
    ret_val = (word)ppp_send(pi, msg);
    return(ret_val);
}

/***********************************************************************  */
/* Send a packet prepending it with PPP header                            */
/* Returns 0 if successful or errno if unsuccessful                       */
int ppp_send(PIFACE pi, DCU msg)
{
PPPPS ppp_p;
struct ppp_hdr hdr;

    DEBUG_LOG("ppp_send - protocol = ", LEVEL_3, EBS_INT1, DCUTOPACKET(msg)->protocol, 0);

    /* check if interface and it has a PPP control block   */
    if (!pi) 
        return(EBADIFACE);

    if (!pi->edv) 
        return(EIFACECLOSED);

    ppp_p = pi->edv;
    DEBUG_LOG("ppp_send - phase = ", LEVEL_3, EBS_INT1, ppp_p->phase, 0);

    /* set up PPP header (which will be sent first)   */
    hdr.addr     = HDLC_ALL_ADDR;
    hdr.control  = HDLC_UI;
    hdr.protocol = DCUTOPACKET(msg)->protocol;

    return ppp_raw(pi, msg, hdr);
}


/***********************************************************************  */
/* queue char into escape buffer (i.e. into pif_info->out_buf_esc_in)     */
/* NOTE: if char needs to be escaped, 2 chars will be queued              */
static void do_ppp_queue(PRS232_IF_INFO pif_info, byte C)
{
    if ( ((C < SP_CHAR) &&                       
         (pif_info->out_buf_accm &&       
         (pif_info->out_buf_accm & (1L << C)))) || (C == HDLC_ESC_ASYNC) ||  (C == HDLC_FLAG)) 
    {
        *pif_info->out_buf_esc_in++ = (byte)HDLC_ESC_ASYNC;   
        *pif_info->out_buf_esc_in++ = (byte)((word)C ^ HDLC_ESC_COMPL); 
        pif_info->nout_esc += 2;
    } 
    else 
    {   
        *pif_info->out_buf_esc_in++ = C; 
        pif_info->nout_esc++;
    }
}

/***********************************************************************  */
/* Encode a raw packet in PPP framing, put on link output queue           */
/* NOTE: frees packet                                                     */
static int ppp_raw(PIFACE pi, DCU msg, struct ppp_hdr ph)
{
PPPPS ppp_p = pi->edv;
PLCPS lcp_p = (PLCPS)ppp_p->fsm[Lcp].pdv;
BOOLEAN full_lcp;
PRS232_IF_INFO pif_info;
byte chr;

    if (!msg)
    {
        DEBUG_LOG("ERROR : ppp_raw - no packet", LEVEL_3, NOVAR, 0, 0);
        ppp_error((DCU)0, 0);
        ppp_p->OutError++;
        return(EPPPNOLINKHDR);
    }

    pif_info = (PRS232_IF_INFO)&rs232_if_info_arry[pi->minor_number];

    pif_info->out_buf_calc_fcs = HDLC_FCS_START;
    pif_info->out_buf_accm = CFG_LCP_ACCM_DFLT;

    DEBUG_LOG("ppp_raw", LEVEL_3, NOVAR, 0, 0);
    ppp_p->OutTxOctetCount += (dword)(DCUTOPACKET(msg)->length) + PPP_HDR_LEN + 2;  /* count FCS bytes */
                                /* tbd - what about compression????   */

    /* if not LCP and negotiated ACCM, get map of which bits to escape   */
    full_lcp = (BOOLEAN)(ph.protocol == PPP_LCP_PROTOCOL);
    
    if ( (full_lcp == FALSE) &&
         (lcp_p->remote_entry.work.negotiate & LCP_N_ACCM) ) 
    {
        pif_info->out_buf_accm = lcp_p->remote_entry.work.accm;
    }

    /* Send an opening flag even if the previous packet is still   */
    /* being transmitted. tbd                                      */
    /* Flush out any line garbage                                  */
    *pif_info->out_buf_esc_in++ = HDLC_FLAG; 
    pif_info->nout_esc++;
    ppp_p->OutOpenFlag++;

    /* Copy header with proper values                                       */
    /* Discard HDLC address and control fields if not LCP and negotiated    */
    if (full_lcp || !(lcp_p->remote_entry.work.negotiate & LCP_N_ACFC)) 
    {
        chr = ph.addr;
        do_ppp_queue(pif_info, chr);
        pif_info->out_buf_calc_fcs = (word)(PPPFCS(pif_info->out_buf_calc_fcs, ph.addr));
        chr = (byte)ph.control;
        do_ppp_queue(pif_info, chr);
        pif_info->out_buf_calc_fcs = (word)(PPPFCS(pif_info->out_buf_calc_fcs, ph.control));
    }

    if (full_lcp || !(lcp_p->remote_entry.work.negotiate & LCP_N_PFC) ||
        (ph.protocol >= 0x00ff) )
    {
        chr = (byte)(ph.protocol >> 8);
        do_ppp_queue(pif_info, chr);
        
        pif_info->out_buf_calc_fcs = (word)(PPPFCS(pif_info->out_buf_calc_fcs, 
                                                   (ph.protocol >> 8)));
    }
    chr = (byte)(ph.protocol & 0x00ff);
    do_ppp_queue(pif_info, chr);
    pif_info->out_buf_calc_fcs = (word)(PPPFCS(pif_info->out_buf_calc_fcs, 
                                               ph.protocol & 0x00ff));

    /* escape buffer and start transmitter   */
    if (rs232_xmit_done(pi, msg, TRUE))
    {
        return(0x3fff);     /* xmit done or error */
    }
    else
        return(0);          /* xmit not done */
}

/* escape chars from pif_info->packet_out to pif_info->out_buf_esc_in    */
/* returns TRUE if xmit complete or FALSE if xmit error or xmit not done */
BOOLEAN ppp_xmit_escape(PRS232_IF_INFO pif_info)
{
byte c;

    /* Copy input (pif_info->packet_out) to                                  */
    /* escape buffer (pif_info->out_buf_esc_in), escaping special characters */
    while (pif_info->packet_out_left)
    {
        if ( (pif_info->nout_esc > CFG_RS232_XMBUFSIZE) ||
             (pif_info->out_buf_esc_base+CFG_RS232_XMBUFSIZE <=     
              pif_info->out_buf_esc_in+1) )         /* end of buf */
                                                    /* where write char;   */
                                                    /* +1 incase esc char  */
        {
            rs232_xmit_uart(pif_info);
            uart_setouttrigger(pif_info, 0);
            return(FALSE);
        }

        c = *pif_info->packet_out++;
        pif_info->packet_out_left--;

        /* Fold char value into FCS calculated so far   */
        pif_info->out_buf_calc_fcs = (word)(PPPFCS(pif_info->out_buf_calc_fcs, c));
        do_ppp_queue(pif_info, c);

    }

    /* Final FCS calculation   */
    pif_info->out_buf_calc_fcs ^= 0xffff;
    c = (byte)(pif_info->out_buf_calc_fcs & 0x00ff); /* Least significant byte first */
    do_ppp_queue(pif_info, c);

    c = (byte)(pif_info->out_buf_calc_fcs >> 8);     /* Most significant byte next */
    do_ppp_queue(pif_info, c);

    /* Tie off the packet   */
    *pif_info->out_buf_esc_in = HDLC_FLAG; 
    pif_info->nout_esc++;

    /* send anything left in the buffer   */
    DEBUG_LOG("ppp_raw - call rs232_send", LEVEL_3, NOVAR, 0, 0);
    if (!rs232_xmit_uart(pif_info))
        return(FALSE);

    DEBUG_LOG("ppp_raw - send succeeded", LEVEL_3, NOVAR, 0, 0);
    pif_info->stats.packets_out += 1;
    return(TRUE);

}

/***********************************************************************  */
/* Process incoming PPP packets - called from interpret task              */
/* will free packet                                                       */
/* NOTE: msg is incoming packet without PPP header and FSC                */
/* NOTE: IP pkts have ethernet header                                     */
void ppp_proc(PIFACE pi, DCU msg, struct ppp_hdr_alias ph)
{
PPPPS ppp_p;
PFBYTE pfByte;
int i;
#if (INCLUDE_PPP_VANJC)
    PIPCPS ipcp_p;
#endif

    DEBUG_LOG("ppp_proc() - entered", LEVEL_3, NOVAR, 0, 0);
#if (DISPLAY_PKTS)
    DEBUG_LOG("PACKET = ", LEVEL_3, PKT, (PFBYTE)DCUTOETHERPKT(msg), 
        DCUTOPACKET(msg)->length);
#endif
/*  DEBUG_ERROR("PACKET = ", PKT, (PFBYTE)DCUTOETHERPKT(msg),    */
/*      DCUTOPACKET(msg)->length);                               */

#if (INCLUDE_TRK_PPP)
    track_ppp_input(ph.protocol, DCUTODATA(msg), DCUTOPACKET(msg)->length);
#endif

    ppp_p = pi->edv;
    ppp_p->InRxOctetCount += (dword)(DCUTOPACKET(msg)->length) + 2;   /* count FCS bytes */

    switch(ph.protocol) 
    {
    case PPP_IP_PROTOCOL:   /* Regular IP */
        DEBUG_LOG("ppp_proc() - IP pkt", LEVEL_3, NOVAR, 0, 0);
        if ( ppp_p->fsm[IPcp].state != fsmOPENED ) 
        {
            DEBUG_LOG("ERROR: ppp_proc() - InError - IP pkt - IPcp state is not OPENED", LEVEL_3, NOVAR, 0, 0);
            ppp_error(msg, 0);
            ppp_p->InError++;
            break;
        }
        ks_invoke_input(pi, msg);
        break;

#if (INCLUDE_PPP_VANJC)
    case PPP_COMPR_PROTOCOL:    /* Van Jacobson Compressed TCP/IP */
        if ( ppp_p->fsm[IPcp].state != fsmOPENED ) 
        {
            ppp_skipped(ppp_p, msg, 0); /* not open for Compressed TCP/IP traffic */
                                        /* NOTE: will free pkt   */
            ppp_p->InError++;
            break;
        }

        ipcp_p = (PIPCPS) ppp_p->fsm[IPcp].pdv;
        if (!(ipcp_p->local_entry.work.negotiate & IPCP_N_COMPRESS)) 
        {
            ppp_skipped( ppp_p, msg, 0); /*Compressed TCP/IP not enabled */
                                         /* NOTE: will free pkt   */
            ppp_p->InError++;
            break;
        }

        if ( slhc_uncompress(ipcp_p->slhcp, msg) <= 0 ) 
        {
            DEBUG_ERROR("Compressed TCP/IP packet error", NOVAR, 0, 0);
            ppp_error(msg, 0);
                                        /* NOTE: will free pkt   */
            ppp_p->InError++;
            break;
        }
        ks_invoke_input(pi, msg);
        break;

    case PPP_UNCOMP_PROTOCOL:   /* Van Jacobson Uncompressed TCP/IP */
        if ( ppp_p->fsm[IPcp].state != fsmOPENED ) 
        {
            ppp_skipped( ppp_p, msg, 0); /*not open for Uncompressed TCP/IP traffic */
                                         /* NOTE: will free pkt   */
            ppp_p->InError++;
            break;
        }

        ipcp_p = (PIPCPS)ppp_p->fsm[IPcp].pdv;
        if (!(ipcp_p->local_entry.work.negotiate & IPCP_N_COMPRESS)) 
        {
            ppp_skipped( ppp_p, msg, 0);    /*Uncompressed TCP/IP not enabled */
                                            /* NOTE: will free pkt   */
            ppp_p->InError++;
            break;
        }

        if ( slhc_remember(ipcp_p->slhcp, msg) <= 0 ) 
        {
            ppp_error(msg, 0);  /* Uncompressed TCP/IP packet error */
                                /* NOTE: will free pkt   */
            ppp_p->InError++;
            break;
        }
        ks_invoke_input(pi, msg);
        break;
#endif

    case PPP_LCP_PROTOCOL:  /* Link Control Protocol */
        DEBUG_LOG("ppp_proc() - LCP pkt", LEVEL_3, NOVAR, 0, 0);
        ppp_p->InNCP[Lcp]++;
        fsm_proc(pi, &(ppp_p->fsm[Lcp]), msg);  /* NOTE: will free pkt */
        break;

    case PPP_PAP_PROTOCOL:  /* Password Authenticate Protocol */
        DEBUG_LOG("ppp_proc() - PAP pkt", LEVEL_3, NOVAR, 0, 0);
        if (ppp_p->phase != pppAP && ppp_p->phase != pppREADY) 
        {
            ppp_error(msg, 0);  /* not ready for Authentication */
                                        /* NOTE: will free pkt   */
            DEBUG_LOG("ERROR: ppp_proc() - PAP pkt - incorrect phase", LEVEL_3, NOVAR, 0, 0);
            ppp_p->InError++;
            break;
        }
        ppp_p->InNCP[Pap]++;
        pap_proc(&(ppp_p->fsm[Pap]),msg);   /* NOTE: will free pkt */
        break;

#if (INCLUDE_CHAP)
    case PPP_CHAP_PROTOCOL: /* Challange-Handshake Authenticate Protocol */
        DEBUG_LOG("ppp_proc() - CHAP pkt", LEVEL_3, NOVAR, 0, 0);
        if (ppp_p->phase != pppAP && ppp_p->phase != pppREADY) 
        {
            ppp_error(msg, 0);      /* not ready for Authentication */
                                    /* NOTE: will free pkt   */
            DEBUG_LOG("ERROR: ppp_proc() - CHAP pkt - incorrect phase", LEVEL_3, NOVAR, 0, 0);
            ppp_p->InError++;
            break;
        }
        ppp_p->InNCP[Chap]++;
        chap_proc(&(ppp_p->fsm[Chap]), msg, ppp_p->phase);  
                                                    /* NOTE: will free pkt   */
        break;
#endif

    case PPP_IPCP_PROTOCOL: /* IP Control Protocol */
        DEBUG_LOG("ppp_proc() - IPCP pkt", LEVEL_3, NOVAR, 0, 0);
        if (ppp_p->phase != pppREADY) 
        {
            ppp_error(msg, 0);  /* not ready for IPCP traffic */
                                        /* NOTE: will free pkt   */
            DEBUG_LOG("ERROR: ppp_proc() - IPCP pkt - phase not ready", LEVEL_3, NOVAR, 0, 0);
            ppp_p->InError++;
            break;
        }
        ppp_p->InNCP[IPcp]++;
        fsm_proc(pi, &(ppp_p->fsm[IPcp]),msg);  /* NOTE: will free packet */
        break;

    case PPP_CCP_PROTOCOL:
        DEBUG_LOG("ppp_proc() - CCP pkt", LEVEL_3, NOVAR, 0, 0);
        if (ppp_p->phase != pppREADY) 
        {
            ppp_error(msg, 0);  /* not ready for CCP traffic */
                                        /* NOTE: will free pkt   */
            DEBUG_LOG("ERROR: ppp_proc() - CCP pkt - incorrect phase", LEVEL_3, NOVAR, 0, 0);
            ppp_p->InError++;
            break;
        }
        /* We don't support CCP, so we MUST treat it as Unknown Protocol */
        /* FALL THROUGH to default case ... */

    default:    /* ...and fall-through from CCP in Network Phase */
        DEBUG_LOG("ERROR: ppp_proc - unknown packet protocol", LEVEL_2, NOVAR, 0, 0);
        ppp_p->InUnknown++;

        /* shift the rejected information over 6 bytes and insert the rejected   */
        /* protocol into the 5th and 6th bytes (the first 4 bytes for the        */
        /* PPP header                                                            */
        pfByte = DCUTODATA(msg) + DCUTOPACKET(msg)->length - 1;
        for (i= DCUTOPACKET(msg)->length; i>0; i--, pfByte--)
            *(pfByte + 6) = *pfByte;
        DCUTOPACKET(msg)->length = DCUTOPACKET(msg)->length + 
            CONFIG_HDR_LEN + 2;
        *((PFWORD)(DCUTODATA(msg) + CONFIG_HDR_LEN)) = hs2net(ph.protocol);

        /* Send Protocol Reject as an LCP packet   */
        fsm_send(&(ppp_p->fsm[Lcp]), PROT_REJ, 0, msg); 
                            /* NOTE: packet will be freed by IP layer   */
                            /*       when xmit done                     */
        break;
    }
}


/* ********************************************************************   */
/* PPP OPEN                                                               */
/* ********************************************************************   */
/* called by interface open                                               */
BOOLEAN ppp_open(PIFACE pi)
{
PPPPS ppp_p;
PRS232_IF_INFO pif_info;

    /* Now put in a dummy ethernet address        */
    tc_movebytes(pi->addr.my_hw_addr, dummy_en_addr, ETH_ALEN); /* Get the ethernet address */

    /* set up interface structure   */
    ppp_p = os_alloc_ppp_cb(pi);
    if (!ppp_p)
    {
        DEBUG_ERROR("os_alloc_ppp_cb failed", NOVAR, 0, 0);
        set_errno(EIFACEOPENFAIL);  /* tbd - errno might already be set */
        return(FALSE);
    }

    pi->edv = ppp_p;
    ppp_p->iface = pi;
    ppp_p->phase = pppDEAD;

    /* Reset state machines i.e. state, retry info, config parameter   */
    ppp_p->fsm[Lcp].state  = fsmCLOSED;
    ppp_p->fsm[Pap].state  = fsmCLOSED;
    ppp_p->fsm[Chap].state = fsmCLOSED;
    ppp_p->fsm[IPcp].state = fsmCLOSED;

    /* allocate data structure for protocols   */
    if (!lcp_open(ppp_p) || !ipcp_open(ppp_p) || 
#if (INCLUDE_CHAP)
        !chap_open(ppp_p) ||
#endif
        !pap_open(ppp_p))
    {
        DEBUG_ERROR("PPP - protocol open failed", NOVAR, 0, 0);
        set_errno(EIFACEOPENFAIL);  /* tbd - errno might already be set */
        return(FALSE);
    }

    /* clear statistics; NOTE: minor_number was setup before this routine   */
    /* was called                                                           */
    pif_info = (PRS232_IF_INFO)&rs232_if_info_arry[pi->minor_number];
    tc_memset((PFBYTE)&(pif_info->stats), 0, sizeof(struct rs232_statistics));

    OS_BIND_PPP_SIGNAL(pi);

    if (!rs232_init(pi))
    {
        DEBUG_ERROR("rs232_init failed", NOVAR, 0, 0);
        return(FALSE);
    }

    return(TRUE);
}

/* ********************************************************************   */
/* PPP INIT                                                               */
/* ********************************************************************   */
/* Initialize PPP control structures for a Point-to-Point interface -
   call when PPP in initialized (xn_ppp_init) */
void ppp_init(PPPPS ppp_p, BOOLEAN async_link)
{
    DEBUG_LOG("ppp_init called", LEVEL_3, NOVAR, 0, 0);
    ppp_p->phase = pppDEAD;
#if (DEBUG_PHASE)
    DEBUG_ERROR("ppp_init: go to DEAD", NOVAR, 0, 0);
#endif

    lcp_init(ppp_p, async_link);
    pap_init(ppp_p);
#if (INCLUDE_CHAP)
    chap_init(ppp_p);
#endif
    ipcp_init(ppp_p);
}


/* ********************************************************************   */
/* PPP CLOSE                                                              */
/* ********************************************************************   */
int ppp_free(PIFACE pi)
{
PPPPS ppp_p = pi->edv;
int fsmi;

    for ( fsmi = Lcp; fsmi < fsmi_Size; ) 
    {
        fsm_free( (PFSMS)&(ppp_p->fsm[fsmi++]) );
    }
    ppp_p->peername[0] = '\0';
    os_free_ppp_cb(ppp_p);
    return 0;
}

/***********************************************************************  */
/* Close connection on PPP interface                                      */
int proc_fsm_close(PIFACE pi, int fsmi)
{
PFSMS fsm_p;
                                                    
    if (!pi->edv)
        return(-1);

    fsm_p = (PFSMS)&(pi->edv->fsm[fsmi]);

    fsm_p->flags &= (byte)(~(FSM_ACTIVE | FSM_PASSIVE));

    /* close the connection; possibly send term req depending upon state   */
    fsm_close(fsm_p);

    return 0;
}


/***********************************************************************  */
/* called from interface close                                            */
void ppp_close(PIFACE pi)
{
    fsm_down((PFSMS)&(pi->edv->fsm[Lcp]));
    fsm_down((PFSMS)&(pi->edv->fsm[Pap]));
    fsm_down((PFSMS)&(pi->edv->fsm[Chap]));
    fsm_down((PFSMS)&(pi->edv->fsm[IPcp]));

    ppp_free(pi);

    rs232_close(pi);

#if (DEBUG_SIGNAL)
    DEBUG_ERROR("ppp_close: set signal", NOVAR, 0, 0);
#endif

    /* signal LCP open; NOTE: the state will not be OPEN so xn_lcp_open()   */
    /* will return failure                                                  */
    pi->ctrl.signal_status = PPP_SIGNAL_FAIL;
    OS_SET_PPP_SIGNAL(pi);
}

/* ********************************************************************   */
/* PPP STATISTICS                                                         */
/* ********************************************************************   */
BOOLEAN ppp_statistics(PIFACE pi)
{
PPPPS ppp_p;
dword errs;
PRS232_IF_INFO pif_info;
PRS232_STATS p;

    pif_info = (PRS232_IF_INFO)&rs232_if_info_arry[pi->minor_number];
    p = (PRS232_STATS) &(pif_info->stats);

    UPDATE_SET_INFO(pi, interface_packets_in, p->packets_in)
    UPDATE_SET_INFO(pi, interface_packets_out, p->packets_out)
    UPDATE_SET_INFO(pi, interface_bytes_in, p->bytes_in)
    UPDATE_SET_INFO(pi, interface_bytes_out, p->bytes_out)
    UPDATE_SET_INFO(pi, interface_packets_lost, p->packets_lost)
    UPDATE_SET_INFO(pi, interface_errors_out, p->errors_out)

    /* check if interface has a PPP control block   */
    if (!pi || !pi->edv) 
        return(FALSE);

    ppp_p = pi->edv;

    errs = pif_info->stats.errors_in +
           ppp_p->InUnknown +       /* #unknown packets received */
           ppp_p->InChecksum +      /* #packets with bad checksum */
           ppp_p->InFrame +         /* #packets with frame error */
           ppp_p->InError +         /* #packets with other error */
           ppp_p->InMemory;         /* #alloc failures */
    
    if (errs != 0)
    {
        DEBUG_LOG("ERROR: InUnknown = ", LEVEL_3, LINT1, ppp_p->InUnknown, 0);
        DEBUG_LOG("ERROR: InChecksum = ", LEVEL_3, LINT1, ppp_p->InChecksum, 0);
        DEBUG_LOG("ERROR: InFrame = ", LEVEL_3, LINT1, ppp_p->InFrame, 0);
        DEBUG_LOG("ERROR: InError = ", LEVEL_3, LINT1, ppp_p->InError, 0);
        DEBUG_LOG("ERROR: InMemory = ", LEVEL_3, LINT1, ppp_p->InMemory, 0);
        DEBUG_LOG("ERROR: packets_lost, errors_out = ", LEVEL_3, LINT2, 
            p->packets_lost, p->errors_out);
    }

    UPDATE_SET_INFO(pi, interface_errors_in, errs)

    return(TRUE);
}

/***********************************************************************   */
/* MEMORY ALLOCATION                                                       */
/***********************************************************************   */

/***********************************************************************  */
PPPPS os_alloc_ppp_cb(PIFACE pi)
{
PPPPS ppp_p;
int   ppp_off;

    ppp_off = pi->minor_number;
    if (ppp_off >= CFG_NUM_PPP)
        return((PPPPS)0);

    ppp_p = (PPPPS)&ppp_cb[ppp_off];
    tc_memset((PFBYTE)ppp_p, 0, sizeof(*ppp_cb));
    ppp_p->id = 1;
    return(ppp_p);
}

/***********************************************************************  */
void os_free_ppp_cb(PPPPS ppp_p)
{
    /* currently does not need to do anything   */
    ARGSUSED_PVOID(ppp_p);
}

/***********************************************************************  */
PIPCPS os_alloc_ipcp_cb(PIFACE pi)
{
PIPCPS ipcp_p;
int   ppp_off;

    ppp_off = pi->minor_number;
    if (ppp_off >= CFG_NUM_PPP)
        return((PIPCPS)0);

    ipcp_p = (PIPCPS)&ipcp_cb[ppp_off];
    return(ipcp_p);
}

/***********************************************************************  */
#ifdef NDS_UNUSED_CODE
void os_free_ipcp_cb(PIPCPS ipcp_p)
{
    /* currently does not need to do anything   */
    ARGSUSED_PVOID(ipcp_p);
}
#endif /* NDS_UNUSED_CODE */

/***********************************************************************  */
PPAPS os_alloc_pap_cb(PIFACE pi)
{
PPAPS pap_p;
int   ppp_off;

    ppp_off = pi->minor_number;
    if (ppp_off >= CFG_NUM_PPP)
        return((PPAPS)0);

    pap_p = (PPAPS)&pap_cb[ppp_off];
    return(pap_p);
}

/***********************************************************************  */
#ifdef NDS_UNUSED_CODE
void os_free_pap_cb(PPAPS pap_p)
{
    /* currently does not need to do anything   */
    ARGSUSED_PVOID(pap_p);
}
#endif /* NDS_UNUSED_CODE */

#if (INCLUDE_CHAP)
/***********************************************************************  */
PCHAPS os_alloc_chap_cb(PIFACE pi)
{
struct chap_s  *chap_p;
int   ppp_off;

    ppp_off = pi->minor_number;
    if (ppp_off >= CFG_NUM_PPP)
        return((PCHAPS)0);

    chap_p = (PCHAPS)&chap_cb[ppp_off];
    return(chap_p);
}

/***********************************************************************  */
void os_free_chap_cb(PCHAPS pap_p)
{
    /* currently does not need to do anything   */
    ARGSUSED_PVOID(pap_p);
}
#endif

/***********************************************************************  */
PLCPS os_alloc_lcp_cb(PIFACE pi)
{
struct lcp_s  *lcp_p;
int   ppp_off;

    ppp_off = pi->minor_number;
    if (ppp_off >= CFG_NUM_PPP)
        return((PLCPS)0);

    lcp_p = (PLCPS)&lcp_cb[ppp_off];
    return(lcp_p);
}

/***********************************************************************  */
#ifdef NDS_UNUSED_CODE
void os_free_lcp_cb(PLCPS lcp_p)
{
    /* currently does not need to do anything   */
    ARGSUSED_PVOID(lcp_p);
}
#endif /* NDS_UNUSED_CODE */



#if (INCLUDE_TRK_PPP)
/***********************************************************************   */
/* TRACK PACKETS                                                           */
/***********************************************************************   */

struct _trk_ppp_msg  track_ppp_msg[CFG_TRK_NUM_PPP];
int  trk_ppp_off = 0;

extern const byte  lcp_option_length[LCP_OPTION_LIMIT+1];
extern const byte  ipcp_option_length[IPCP_OPTION_LIMIT+1];

void track_ppp_reset(void)
{
    trk_ppp_off = 0;
}

void track_ppp_input(word protocol, PFBYTE pb, int len)
{
    if (trk_ppp_off < CFG_TRK_NUM_PPP)
    {
        track_ppp_msg[trk_ppp_off].input = TRUE;
        if (len > CFG_TRK_PPP_LEN)
            len = CFG_TRK_PPP_LEN;
        tc_movebytes(track_ppp_msg[trk_ppp_off].packet, pb, len);
        track_ppp_msg[trk_ppp_off].length = len;
        track_ppp_msg[trk_ppp_off].protocol = protocol;

        trk_ppp_off++;
    }
}

void track_ppp_output(word protocol, PFBYTE pb, int len)
{
    if (trk_ppp_off < CFG_TRK_NUM_PPP)
    {
        track_ppp_msg[trk_ppp_off].input = FALSE;
        if (len > CFG_TRK_PPP_LEN)
            len = CFG_TRK_PPP_LEN;
        tc_movebytes(track_ppp_msg[trk_ppp_off].packet, pb, len);
        track_ppp_msg[trk_ppp_off].length = len;
        track_ppp_msg[trk_ppp_off].protocol = protocol;

        trk_ppp_off++;
    }
}

void cat_opt_val(char *out_str, PFBYTE pb, int olen)
{
byte val;

    switch (olen)
    {
    case 0:
        break;
    case 1:
        val = *pb;
        tc_ltoa((dword)val, out_str+tc_strlen(out_str), 16);
        break;
    case 2:
        tc_ltoa(net2hs(*(PFWORD)pb), out_str+tc_strlen(out_str), 16);
        break;
    case 4:
        /* tc_ltoa(net2hl(*(PFDWORD)pb), out_str+tc_strlen(out_str), 16);   */
        tc_ltoa(net2hl(byte_to_long((PFDWORD)pb)), 
                out_str+tc_strlen(out_str), 16);
        break;
    default:
        break;
    }
}

void cat_opt_val_paran(char *out_str, PFBYTE pb, int olen)
{
    if (olen > 0)
    {
        tc_strcat(out_str, "(");
    	cat_opt_val(out_str, pb, olen);
        tc_strcat(out_str, ")");
	}
	tc_strcat(out_str, ", ");
}

byte trk_format_code(char *out_str, PFBYTE pb, BOOLEAN alt)
{
    switch (*pb)
    {
    case CONFIG_REQ :       /* case CONFIG_CHAL is same */
        if (!alt)
            tc_strcat(out_str, " CONF REQ:");
        else
            tc_strcat(out_str, "CONF CHAL:");
        break;
    case CONFIG_ACK :       /* case CONFIG_RESP is same */
        if (!alt)
            tc_strcat(out_str, " CONF ACK:");
        else
            tc_strcat(out_str, "CONF RESP:");
        break;
    case CONFIG_NAK :       /* case CONFIG_SUCC is same */
        if (!alt)
            tc_strcat(out_str, " CONF NAK:");
        else
            tc_strcat(out_str, " CONF SUC:");
        break;
    case CONFIG_REJ :       /* case CONFIG_FAIL is same */
        if (!alt)
            tc_strcat(out_str, " CONF REJ:");
        else
            tc_strcat(out_str, "CONF FAIL:");
        break;
    case TERM_REQ:
        tc_strcat(out_str, " TERM REQ:");
        break;
    case TERM_ACK:
        tc_strcat(out_str, " TERM ACK:");
        break;
    case CODE_REJ:
        tc_strcat(out_str, " CODE REJ:");
        break;
    case PROT_REJ:
        tc_strcat(out_str, " PROT REJ:");
        break;
    case ECHO_REQ:
        tc_strcat(out_str, " ECHO REQ:");
        break;
    case ECHO_REPLY :
        tc_strcat(out_str, " ECHO REP:");
        break;
    case DISCARD_REQ:
        tc_strcat(out_str, "  DISCARD:");
        break;
    case QUALITY_REPORT:        /* case ID_LCP: */
        if (!alt)
            tc_strcat(out_str, "     QUAL:");
        else
            tc_strcat(out_str, "   ID LCP:");
        break;
    }
    return(*pb);
}

void trk_format_lcp(char *out_str, PFBYTE pb, int length)
{
int olen;
word alg;

    while (length)
    {
        if (*pb > LCP_OPTION_LIMIT)
        {
            tc_strcat(out_str, "UNKNOWN OPTION");
            return;     /* out of range: can't handle */
        }
        if (*pb == 0)
        {
            tc_strcat(out_str, "OPTION=0");
            return;     /* avoid infinite loop since olen will be 0 */
        }

        olen = lcp_option_length[*pb];  
        switch (*pb)
        {
        case LCP_MRU:
            tc_strcat(out_str, "MRU");
            cat_opt_val_paran(out_str, pb+2, olen-2);
            break;
        case LCP_ACCM:          
            tc_strcat(out_str, "ACCM");
            cat_opt_val_paran(out_str, pb+2, olen-2);
            break;
        case LCP_AUTHENT:
            tc_strcat(out_str, "AUTHENT");
            alg = net2hs(*((PFWORD)(pb+2)));
            if (alg == PPP_CHAP_PROTOCOL)  
            {
                tc_strcat(out_str, "(CHAP,ALGORITHM=");
                cat_opt_val_paran(out_str, pb+4, 1);
                tc_strcat(out_str, "),");
                olen++;
            }
            else if (alg == PPP_PAP_PROTOCOL) 
                tc_strcat(out_str, "(PAP),");
            else
                cat_opt_val_paran(out_str, pb+2, olen-2);   /* unknown protocol */
            break;
        case LCP_ENCRYPT:           
            tc_strcat(out_str, "ENCRYPT");
            cat_opt_val_paran(out_str, pb+2, olen-2);
            break;
        case LCP_MAGIC:         
            tc_strcat(out_str, "MAGIC");
            cat_opt_val_paran(out_str, pb+2, olen-2);
            break;
        case LCP_QUALITY:
            tc_strcat(out_str, "QUALITY");
            cat_opt_val_paran(out_str, pb+2, olen-2);
            break;
        case LCP_PFC:       
            tc_strcat(out_str, "PFC");
            cat_opt_val_paran(out_str, pb+2, olen-2);
            break;
        case LCP_ACFC:          
            tc_strcat(out_str, "ACFC");
            cat_opt_val_paran(out_str, pb+2, olen-2);
            break;
        }
        length -= olen;
        pb     += olen;
    }
}

void trk_format_ipcp(char *out_str, PFBYTE pb, int length)
{
int olen;
byte option;

    while (length)
    {
        option = *pb;
        if (option ==  IPCP_DNS_PRIMARY)
            option = IPCP_DNS_PRIMARY_SH;  
        else if (option ==  IPCP_DNS_SECOND)
            option = IPCP_DNS_SECOND_SH;         

        if (option > IPCP_OPTION_LIMIT)
        {
            tc_strcat(out_str, "UNKNOWN OPTION");
            return;     /* out of range: can't handle */
        }
        if (option == 0)
        {
            tc_strcat(out_str, "OPTION=0");
            return;     /* avoid infinite loop since olen will be 0 */
        }

        olen = ipcp_option_length[option];
        switch (option)
        {
        case IPCP_ADDRESSES:
            tc_strcat(out_str, "ADDRS");
            cat_opt_val_paran(out_str, pb+2, olen-2);
            break;
        case IPCP_COMPRESS:
            tc_strcat(out_str, "COMP");
            tc_strcat(out_str, "(");
            cat_opt_val(out_str, pb+2, 2);
            tc_strcat(out_str, ",");
            cat_opt_val(out_str, pb+4, 1);
            tc_strcat(out_str, ",");
            cat_opt_val(out_str, pb+5, 1);
            tc_strcat(out_str, "), ");
            break;
        case IPCP_ADDRESS:
            tc_strcat(out_str, "ADDR");
            tc_strcat(out_str, "(");
            ip_bin_to_str(out_str+tc_strlen(out_str), (PFBYTE)(pb+2));
            tc_strcat(out_str, "), ");
            break;
        case IPCP_DNS_PRIMARY_SH:
            tc_strcat(out_str, "DNS1");
            tc_strcat(out_str, "(");
            ip_bin_to_str(out_str+tc_strlen(out_str), (PFBYTE)(pb+2));
            tc_strcat(out_str, "), ");
            break;
        case IPCP_DNS_SECOND_SH:
            tc_strcat(out_str, "DNS2");
            tc_strcat(out_str, "(");
            ip_bin_to_str(out_str+tc_strlen(out_str), (PFBYTE)(pb+2));
            tc_strcat(out_str, "), ");
            break;
        default:
            tc_strcat(out_str, "UNKNOWN OPTION");
            break;
        }
        length -= olen;
        pb     += olen;
    }
}

void trk_format_pap(char *out_str, PFBYTE pb, int length)
{
int len;

    ARGSUSED_INT(length);

    len = tc_strlen(out_str);
    tc_strcat(out_str+len, "(");
    tc_movebytes((PFBYTE)(out_str+len+1), pb+1, *pb);
    *(out_str + len + *pb + 1) = '\0';
    pb = pb + *pb + 1;

    tc_strcat(out_str, ",");
    len = tc_strlen(out_str);
    tc_movebytes((PFBYTE)(out_str+len), pb+1, *pb);
    *(out_str + len + *pb) = '\0';

    tc_strcat(out_str, "), ");
}

void trk_format_chap(char *out_str, PFBYTE pb, int length, byte code)
{
int i, len;

    ARGSUSED_INT(length);

    if (code != CONFIG_FAIL)
    {
        tc_strcat(out_str, "(Value:");
        for (i=0; i<*pb; i++)
        {
            tc_itoa(*(pb+i+1)>>4, (PFCHAR)(out_str+tc_strlen(out_str)), 16);
            tc_itoa(*(pb+i+1)&0xf, (PFCHAR)(out_str+tc_strlen(out_str)), 16);
        }
        length = length - (*pb+1);
        pb = pb + *pb + 1;

        tc_strcat(out_str, ", Name:");
    }

    else
        tc_strcat(out_str, "(Message:");

    len = tc_strlen(out_str);
    tc_movebytes(out_str+len, pb, length);
    *(out_str + len + length) = '\0';
    tc_strcat(out_str, "), ");
}

void trk_format_pkt(char *out_str, PFBYTE pb, int length)
{
    if (length > (CFG_TRK_PPP_LEN-5))
        length = CFG_TRK_PPP_LEN-5;

	out_str += tc_strlen(out_str); /* now points to null termination */
	
	while (length--)
	{
		*(out_str++) = ' ';
		tc_itoa((*pb) >> 4, out_str++, 16);
		tc_itoa((*pb++) & 0x0F, out_str++, 16);
	}
}

void display_track_ppp_info(void)
{
int  i;
char out_str[300];
byte code;

    for (i=0; i < trk_ppp_off; i++)
    {
        if (track_ppp_msg[i].input)
            tc_strcpy(out_str, "PPP: IN:");
        else
            tc_strcpy(out_str, "PPP:OUT:");

        switch (track_ppp_msg[i].protocol)
        {
        case PPP_IP_PROTOCOL:
            tc_strcat(out_str, "   IP:");
            trk_format_pkt(out_str, &(track_ppp_msg[i].packet[0])+4, 
                           track_ppp_msg[i].length-4);
            break;
        case PPP_COMPR_PROTOCOL:
            tc_strcat(out_str, " COMP:");
            trk_format_pkt(out_str, &(track_ppp_msg[i].packet[0])+4, 
                           track_ppp_msg[i].length-4);
            break;
        case PPP_UNCOMP_PROTOCOL:
            tc_strcat(out_str, "UCOMP:");
            trk_format_pkt(out_str, &(track_ppp_msg[i].packet[0])+4, 
                           track_ppp_msg[i].length-4);
            break;
        case PPP_IPCP_PROTOCOL:
            tc_strcat(out_str, " IPCP:");
            trk_format_code(out_str, &(track_ppp_msg[i].packet[0]), FALSE);
            trk_format_ipcp(out_str, &(track_ppp_msg[i].packet[0])+4, 
                           track_ppp_msg[i].length-4);
            break;
        case PPP_LCP_PROTOCOL:
            tc_strcat(out_str, "  LCP:");
            code = trk_format_code(out_str, &(track_ppp_msg[i].packet[0]), FALSE);
            if (code != TERM_REQ)
                trk_format_lcp(out_str, &(track_ppp_msg[i].packet[0])+4, 
                               track_ppp_msg[i].length-4);
            break;
        case PPP_PAP_PROTOCOL:
            tc_strcat(out_str, "  PAP:");
            trk_format_code(out_str, (PFBYTE)&(track_ppp_msg[i].packet[0]), FALSE);
            trk_format_pap(out_str, (PFBYTE)&(track_ppp_msg[i].packet[0])+4, 
                           track_ppp_msg[i].length-4);
            break;
        case PPP_CHAP_PROTOCOL:
            tc_strcat(out_str, " CHAP:");
            code = trk_format_code(out_str, &(track_ppp_msg[i].packet[0]), TRUE);
            trk_format_chap(out_str, &(track_ppp_msg[i].packet[0])+4, 
                            track_ppp_msg[i].length-4, code);
            break;
        default:
            tc_strcat(out_str, " UNKN:");
            break;
        }
/*      DEBUG_ERROR(out_str, PKT, track_ppp_msg[i].packet,    */
/*                    track_ppp_msg[i].length);               */
        DEBUG_ERROR("", STR1, out_str, 0);

#if (TRACK_WAIT)
        if ( ((i % 20) == 19) || (i == (trk_ppp_off-1)) )
        {
            tm_cputs("Press any key to continue . . .");
            tm_getch();
        }
#endif
    }
}
#endif      /* INCLUDE_TRK_PPP */
#endif      /* INCLUDE_PPP */
