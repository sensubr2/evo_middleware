#if (defined (ST20TP4) || defined (ST20TP4_2X))
/*****************************************************************************

File name   :  ether_ne2000.c

Description :  driver for the ethernet chip RealTek 8019AS.

Bug List: 1. PSTART, PSTOP, BNRY can't initiated successful sometime.
		  2. Not handle receive error.

*****************************************************************************/

#include <string.h>
#include <interrup.h>
#include <stdlib.h>
#include <task.h>
#include "ether_ne2000.h"

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <port/eth_driver.h>

#include <mhwsys/socket.h>
#include <mhwcore/net/if.h>
#include <mhwcore/net/if_var.h>

/**
 * debug purpose
 */
#define ETH_DEBUG

extern void MhwTraces (int type, const char* msg, ...);
#define ETH_TRACES MhwTraces

/** 
 * ETH_DEBUG = 0 => output traces in all mode
 * ETH_DEBUG > 0 => output traces only in debug mode
 */
#ifdef ETH_DEBUG
#define ETH_MODULE 0
static unsigned char page_no [3*1024] = {0,};
static int  page_no_idx = 0;
#else  /* !ETH_DEBUG */
#define ETH_MODULE 1
#endif /*  ETH_DEBUG */

#define NE_TX_START_PG 	    0x40    /* First page of TX buffer */
#define NE_RX_START_PG 	    0x46    /* Starting page of RX ring */
#define NE_RX_STOP_PG 	    0x80    /* Last page +1 of RX ring */

/*--------- globales variables ---------------------------------------------*/
static unsigned int        pktsize;    /* to save the packet size for stat */

static int  STETHER_Start            (volatile unsigned char* /* mac address */);
static void STETHER_InterruptHandler (struct ifnet*  /* network interface object */);
static void frame_reception_handler (struct ifnet */* network interface object */);
static void STETHER_Write (volatile unsigned char *bufp, volatile unsigned int datalen, volatile int ne2000_page);
static void STETHER_Safe_Write (U8 * bufp, int datalen, int ne2000_page);
static void STETHER_Dump (void);
static int  STETHER_Receive_Packet_Header (void);
/**
 *
 */
void STETHER_Config (
					 volatile unsigned int Eth_BaseAddr,
					 volatile unsigned char Addr_Shift, 
					 volatile unsigned char NE2000_Interrupt, 
					 volatile unsigned char Int_Level,
					 volatile unsigned char Use16Bit, 
					 volatile unsigned char Trans_Len) {
    STETHER_Ethernet_Base_Address = Eth_BaseAddr;
    STETHER_Address_Shift         = Addr_Shift;
    STETHER_NE2000_Interrupt      = NE2000_Interrupt;
    STETHER_Interrupt_Level       = Int_Level;
    STETHER_USE16bit              = Use16Bit;
    STETHER_TRANS_Len             = Trans_Len;
}

/*
 * name        : drv_open
 * description : initialise the card ...
 * return 	   : 0 on success, negative value if an error occur.
 *
 * prerequisite : network interface not in running state !!
 * is interface already running then returns error.
 *
 * in success case, the higher layer must switch the network interface in the running state.
 *
 */
long drv_open (struct ifnet *netp, unsigned char mac_addr[]) {
  int error;
  volatile int                     id1, id2;
  ETH_TRACES (ETH_MODULE, "drv_open : ne2000 board initialisation\n");

  STETHER_Config (0x70000000, 4, 48, 9, 0, 0);

 /* Identify Ethernet Card */
  RESET_REG = RESET_REG;
  MhwNetUSleep (20 * 1000);

  CMDR_REG  = CMDR_PG0 | CMDR_RD2 | CMDR_STP;

  id1 = ID0_REG;
  id2 = ID1_REG;
  if (id1 == 0x50 && id2 == 0x70)
	ETH_TRACES (ETH_MODULE, "+++ ne2000: RTL8019AS (0x%02X, 0x%02X) +++\n", id1, id2);
  else {
	ETH_TRACES (ETH_MODULE, "+++ ne2000: Support RTL8019AS Only +++\n");
	return -1;
  }

  shared_queue_init ();

  MhwNetUSleep (2 * 1000);
  error = STETHER_Start (mac_addr);
  if (error < 0)
	return error;
  MhwNetUSleep (2 * 1000);
  IMR_REG = 0;
  
  /*install the interupt handler */
  error = interrupt_install (STETHER_NE2000_Interrupt, STETHER_Interrupt_Level,
						   (void (*)(void *netp)) STETHER_InterruptHandler, (void *) netp);
  error = interrupt_trigger_mode_number (STETHER_NE2000_Interrupt, interrupt_trigger_mode_rising);
  error = interrupt_enable_number (STETHER_NE2000_Interrupt);
  interrupt_enable_global ();
  error = interrupt_enable (STETHER_Interrupt_Level); /*FC: enabled Interrupt level because in stboot.c is disabled for backward compatibility */
  
  /* enables IRQs */
  IMR_REG = IMR_DEFAULT;

#ifdef ETH_DEBUG
/*   STETHER_Dump (); */
#endif

  return (error);
}

int STETHER_Start (volatile unsigned char *mac) {
    /* 1) Program Command Register for Page 0 */
    CMDR_REG = CMDR_PG0 | CMDR_STP;
    while ((ISR_REG & ISR_RST) == 0);
	ISR_REG = ISR_RST;

    /* 2) Initialize Data Configuration Register */
    DCR_REG = DCR_LS | DCR_FT8; /* Normal Operation, 8 Bytes Burst */

    /* 3) Clear Remote Byte Count Registers */
    RBCR0_REG = 0;
    RBCR1_REG = 0;

    /* 4) Initialize Receive Configuration Register */
    RCR_REG = RCR_MON;

    /* 5) Place the NIC in LOOPBACK mode 1 or 2 */
    TCR_REG = TCR_LBMD1;        /* Internal Loopback */

    /* 6) Initialize Receive Buffer Ring: Boundary Pointer, Page Start, and Page Stop */
	BNRY_REG   = NE_RX_START_PG;
	PSTART_REG = NE_RX_START_PG;
	PSTOP_REG  = NE_RX_STOP_PG;

    /* 7) Clear Interrupt Status Register by writing 0FFh to it */
    ISR_REG = 0xFF;

    /* 8) Initialize Interrupt Mask Register */
    IMR_REG = 0x80;

    /* 9) Program Command Register for page 1 */
    CMDR_REG = CMDR_PG1 | CMDR_STP;

	ADDR0_REG = mac[0];
    ADDR1_REG = mac[1];
    ADDR2_REG = mac[2];
    ADDR3_REG = mac[3];
    ADDR4_REG = mac[4];
    ADDR5_REG = mac[5];
    CURR_REG = NE_RX_START_PG + 1;

	ETH_TRACES (ETH_MODULE, "STETHER_Start : programmed mac address : [0x%02x.0x%02x.0x%02x.0x%02x.0x%02x.0x%02x]\n", 
			   mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    /* 10) Initialize the Transmit & Receive Configuration Registers for the intended value. */
	CMDR_REG = CMDR_PG0 | CMDR_STP;
    RCR_REG = RCR_AB;
    TCR_REG = 0;

    /* X) Update MAC0-6, Current again */
    CMDR_REG = CMDR_PG1 | CMDR_STP;

    ADDR0_REG = mac[0];
    ADDR1_REG = mac[1];
    ADDR2_REG = mac[2];
    ADDR3_REG = mac[3];
    ADDR4_REG = mac[4];
    ADDR5_REG = mac[5];
    CURR_REG = NE_RX_START_PG + 1;

    /* 11) Put NIC in START mode */
    CMDR_REG = CMDR_PG0 | CMDR_STA;
    return 0;
}

/*=============================================================================
	Name			: STETHER_reset
	Description : Set the SMC91111 chip to its normal state. Called by open.
 ==============================================================================*/

int STETHER_reset (unsigned char *mac_addr) {
    ETH_TRACES (ETH_MODULE, "STETHER_reset\n");

    CMDR_REG = CMDR_PG0 | CMDR_STP;
    while ((ISR_REG & ISR_RST) == 0);
	ISR_REG = ISR_RST;

    STETHER_Start (mac_addr);

    return 0;
}

/*============================================================================
	Name  		:	STETHER_Close
	Description :	this makes the board clean up everything that it can
 						and not talk to the outside world.
 ============================================================================*/
/*
 * name        : drv_close
 * description : turn off the board ...
 * return 	   : 0 on success, negative value if an error occur.
 *
 * prerequisite :  the higher layer must switch the interface in down state ..... : ~IFF_RUNNING | ~IFF_UP
 *                 and Remove pending buffers
 *
 */
static void drv_close () {
    ETH_TRACES (ETH_MODULE, "drv_close\n");

    /* no more interrupts for me */
    CMDR_REG = CMDR_PG0 | CMDR_STP;
    while ((ISR_REG & ISR_RST) == 0);
	ISR_REG = ISR_RST;

    IMR_REG = 0;

    /* disable tx and rx */
    RCR_REG = RCR_CLEAR;
    TCR_REG = TCR_CLEAR;

    /*uninstall the irq */
    interrupt_disable_number (STETHER_NE2000_Interrupt);
    interrupt_uninstall (STETHER_NE2000_Interrupt, STETHER_Interrupt_Level);
}

/*============================================================================
	Name			: ST_InterruptHandler
	Description	: handler of the interruptions.
 =============================================================================*/
static void STETHER_InterruptHandler (struct ifnet *netp) {
  static volatile unsigned char              status;
  static volatile unsigned char              rx_status;
  static volatile unsigned char              tx_status;

  CMDR_REG = CMDR_PG0;
  status = ISR_REG;
  IMR_REG = 0;

  /* PRX : packet received OK (0x01) / RXE : error during reception ....*/
  if (status & (ISR_PRX | ISR_RXE)) {
	rx_status = RSR_REG;
	/* Got a packet(s). */
	if (status & ISR_PRX) {
	  ISR_REG = ISR_PRX;
	}

	if (status & ISR_RXE) {
	  ISR_REG = ISR_RXE;
	  netp->if_ierrors++;
	}
	/* reading frame from ne2000 */
	frame_reception_handler (netp);
  }

  /* PTX : packet transmited OK (0x02) / TXE : error during transmition ....*/
    if (status & (ISR_PTX | ISR_TXE)) {

        tx_status = TSR_REG;
        /* Acknowledge the interrupt */
        if (status & ISR_PTX)
            ISR_REG = ISR_PTX;
        if (status & ISR_TXE) {
            ISR_REG = ISR_TXE;
            netp->if_oerrors++;
        }

        /* Transmit OK */
        if (tx_status & TSR_PTX) {
            /* Update counters */
            netp->if_opackets++;
            netp->if_obytes += pktsize;
        }

        /* Check transmit error status */
        if (tx_status & (TSR_COL | TSR_ABT | TSR_CRS | TSR_FU | TSR_CDH | TSR_OWC)) {
        }

    }

    if (status & ISR_OVW) {
        /* Acknowledge the interrupt */
        ISR_REG = ISR_OVW;
        /*update statistics */
        netp->if_iqdrops++;
    }

	ISR_REG = 0xFF; /* clear all */
    IMR_REG = IMR_DEFAULT;
}

/* reception */
/* ========= */
/**
 * Name : drv_receive
 * Args : memory area to store the received ethernet frame
 * Returns : in success case, the total length of the received frame, else -1.
 *
 */
static void frame_reception_handler (struct ifnet *netp) {
  int real_length;
  unsigned char *rx_buffer;
  int i;
  unsigned char *ptr;

  /* check packet size */
  /* check page number */
  /* check reception status */
    if ((real_length = STETHER_Receive_Packet_Header ()) < 0) {
//      STETHER_reset(netp);
        netp->if_ierrors++;
        return;
    }

    /* allocate memory for the received packet */
    rx_buffer = get_cluster_from_free_list ();
    if (rx_buffer == NET_NULL) {
	  (netp->if_iqdrops)++;
	  return;
    }
	ptr = rx_buffer;

	/* 
	 * Copy the packet payload from NE2000 into the caller buffer.
	 */
    /* Setup Remote Byte Count Registers for DMA xfer */
    RBCR0_REG = (real_length >> 0) & 0xFF;
    RBCR1_REG = (real_length >> 8) & 0xFF;
	
	/* start DMA xfer */
    CMDR_REG = CMDR_PG0 | CMDR_RD0 | CMDR_STA;
	
	*((unsigned int*)rx_buffer) = real_length; /* store frame length */
	ptr += 4;

	/* reading frame*/
    for (i = 0; i < real_length; i++)
        *(ptr++) = DATA_REG8;

	/* enqueue the message */
	frame_delivery (rx_buffer);
/* 	netp->if_ipackets++; */
}

/*============================================================================
 	Name	    : 	STETHER_Receive_Packet_Header
 	Descritpion : 	Get the packet information, received by NE2000, and check the validation.
	Return		: > 0, the packet length.    < 0, error
 ============================================================================*/
int STETHER_Receive_Packet_Header () {
    volatile unsigned char              status_word;
    volatile unsigned short             data_length;
    volatile unsigned char              next_page_no, current_page_no;

    /* Get the beginning of the new packet */
    current_page_no = BNRY_REG + 1;
#ifdef ETH_DEBUG
	if (page_no_idx < 3*1024) page_no [page_no_idx++] = current_page_no;
#endif /* ETH_DEBUG */
    if (current_page_no >= NE_RX_STOP_PG)   /* last valid buffer is RSTOP - 1 */
        current_page_no = NE_RX_START_PG;

    /* Read Received Packet Header (status, next packet, byte count(L), byte count(H)) */
    /* Set the length (Remote Byte Count) of the Remote DMA  */

	/* read rx paquet status */
    RBCR0_REG = 4;
	RBCR1_REG = 0;

   /* Set the Remote Start Address for DMA read */
    RSAR0_REG = 0;
    RSAR1_REG = current_page_no;

    /* Read the length and status from what was just DMA'd in */
    CMDR_REG = CMDR_PG0 | CMDR_RD0 | CMDR_STA;
	

    status_word  = DATA_REG8;
    next_page_no = DATA_REG8;
    data_length  = DATA_REG8;
    data_length  = (DATA_REG8 << 8) | data_length;
    data_length  -= 4;           /* substract header size */

#ifdef ETH_DEBUG
	if (page_no_idx < 3*1024) page_no [page_no_idx++] = next_page_no;
	if (page_no_idx < 3*1024) page_no [page_no_idx++] = 0xff;
#endif

    if (data_length < 60 || data_length > 1518)
        return -1;

    if (next_page_no < NE_RX_START_PG || next_page_no >= NE_RX_STOP_PG) {
        return -1;
	}
    /* Update Boundary */
    if (next_page_no - 1 < NE_RX_START_PG)
        BNRY_REG = NE_RX_STOP_PG - 1;
    else
        BNRY_REG = next_page_no - 1;

    if ((status_word & RSR_PRX) == 0)
        return -1;

    return data_length;
}

/*============================================================================
 	Name			: 	STETHER_Send_Packet
 	Descritpion : 	called by start function or interrupt handler
 						to actully send the packets
 ============================================================================*/
static long STETHER_Send_Packet (volatile const unsigned char* const bufp, volatile unsigned short datalen) {
    static volatile unsigned short byte_count; /* the byte count */
	U8                      pad[64];
    /* Start NE2000, Abort/Complete Remote DMA */
    CMDR_REG = CMDR_PG0 | CMDR_RD2 | CMDR_STA;
    while (CMDR_REG & CMDR_TXP);

//    interrupt_disable_number (STETHER_NE2000_Interrupt);

    byte_count = (datalen) & 0xFFFF;

	if (byte_count < 64) {
	  ETH_TRACES (ETH_MODULE, "small packet => padding (%d)", 64-byte_count);
	  memcpy (pad, bufp, byte_count);
	  memset (&pad[byte_count], 0, 64-byte_count); /* padding */
	  byte_count = 64;
/* 	  STETHER_Write     (pad, byte_count, NE_TX_START_PG); */
	  STETHER_Safe_Write(pad, byte_count, NE_TX_START_PG);
	} else {
/* 	  STETHER_Write     (bufp, byte_count, NE_TX_START_PG); */
	  STETHER_Safe_Write(bufp, byte_count, NE_TX_START_PG);
	}

//    interrupt_enable_number (STETHER_NE2000_Interrupt);

    /* Local Transmit DMA - Byte Count Register */
    TBCR0_REG = (byte_count >> 0) & 0xFF;

    TBCR1_REG = (byte_count >> 8) & 0xFF;

    /*  Local Transmit DMA - Transmit Page Start Register */
    TPSR_REG = NE_TX_START_PG;

    /*save data length to use it in stat */
    pktsize = byte_count;

    /* Transmite Packet */
    CMDR_REG = CMDR_PG0 | CMDR_TXP | CMDR_RD2 | CMDR_STA;

	return 0;
}

void STETHER_Write (volatile unsigned char *bufp, volatile unsigned int datalen, volatile int ne2000_page) {
  volatile int                     i;
  volatile int                     tx_count;
  volatile int                     status;

  ISR_REG = ISR_RDC;
  IMR_REG = IMR_RDCE;

  RBCR0_REG = (datalen & 0x000000FF);
  RBCR1_REG = (datalen >> 8) & 0x000000FF;

  /* Remote DMA - Start Address Register */
  RSAR0_REG = 0;
  RSAR1_REG = ne2000_page;

  /* Start NE2000, Remote DMA Write */
  CMDR_REG = CMDR_PG0 | CMDR_RD1 | CMDR_STA;
  /*     OS_Sleep (OS_TU_MSEC, 1); */
  MhwNetUSleep (1 * 1000);

  /* Copy data to NE2000's FIFO */
  for (i = 0; i < datalen; i++)
	DATA_REG8 = bufp[i];

  /* Wait for Remote DMA to copy whole data to NE2000's local buffer */
  i = 0;
  ETH_TRACES (ETH_MODULE, "current remote dma address : CRDA1_REG=0x%08x / CRDA0_REG=0x%08x\n", CRDA1_REG, CRDA0_REG);
  while (!((status = ISR_REG) & ISR_RDC)) {
	/*         OS_Sleep (OS_TU_MSEC, 1); */
	MhwNetUSleep (2 * 1000);

	if (i++ > 100) {
	  tx_count = (CRDA1_REG * 0x100 + CRDA0_REG) - (NE_TX_START_PG * 0x100);
	  ETH_TRACES (ETH_MODULE, "current remote dma address : CRDA1_REG=0x%08x / CRDA0_REG=0x%08x\n", CRDA1_REG, CRDA0_REG);
	  ETH_TRACES (ETH_MODULE, "STETHER_Send fail. (miss %d bytes)", datalen - tx_count);
	  break;
	}
  }
  ISR_REG = ISR_RDC;
  IMR_REG = IMR_DEFAULT;
}

#define OS_TU_MSEC 1000
#define OS_Sleep(x,y) MhwNetUSleep(x*y)
void STETHER_Safe_Write (U8 * bufp, int datalen, int ne2000_page) {
  int                     i, retry, nb_retry = 0;
  U8                      written_data;
  int ISR_RDC_has_not_been_set_yet = 0;
  int writing_into_fifo_has_not_been_done_yet = 0;

  ISR_REG = ISR_RDC;
  IMR_REG = IMR_RDCE;
 
  RSAR0_REG = 0;
  RSAR1_REG = ne2000_page;
	
  for (i = 0; i < datalen; i++) {
	written_data = bufp[i];
 
	retry = 10;
	while (retry-- > 0) {
	  /* Write to ne2k one byte */
	  RBCR0_REG = 1;
	  RBCR1_REG = 0;
	  RSAR0_REG = i & 0xFF;
	  RSAR1_REG = ne2000_page + (i >> 8);
	  CMDR_REG = CMDR_PG0 + CMDR_RD1 + CMDR_STA;
	  OS_Sleep (OS_TU_MSEC, 1);
	  DATA_REG8 = written_data;
 
	  /* Make sure data has send to ne2k's internal buffer */
	  {
		U8                      read_data;
 
		/* Read back from ne2k internal buffer */
		RBCR0_REG = 1;
		RBCR1_REG = 0;
		RSAR0_REG = i & 0xFF;
		RSAR1_REG = ne2000_page + (i >> 8);
		CMDR_REG = CMDR_PG0 + CMDR_RD0 + CMDR_STA;
		OS_Sleep (OS_TU_MSEC, 1);
		read_data = DATA_REG8;
 
		/* Does data equal to what we want */
		if (read_data == written_data) {
		  if (ISR_REG & ISR_RDC) {
			ISR_REG = ISR_RDC;
		  } else
			ISR_RDC_has_not_been_set_yet++;
		  break;
		}
	  }
	  writing_into_fifo_has_not_been_done_yet ++;
	  /* Make sure ISR_RDC has been set */
	  {
		int                     j;
		
		j = 0;
		while (!(ISR_REG & ISR_RDC))
		  {
			OS_Sleep (OS_TU_MSEC, 1);
			if (j++ > 100)
			  break;
		  }
		if (ISR_REG & ISR_RDC)
		  {
			ISR_REG = ISR_RDC;
			break;
		  }
		else {
		  CMDR_REG = CMDR_PG0 + CMDR_RD2 + CMDR_STA; /* Abort remote DMA */
		  ETH_TRACES (ETH_MODULE, "STETHER_Safe_Write : Abort remote DMA");
		}
	  }
	}
	if (retry == 0)
	  ETH_TRACES (ETH_MODULE, "STETHER_Safe_Write fail. (at 0x%Xth)", i);
	if (retry != 9)
	  nb_retry++;
  }
  ETH_TRACES (ETH_MODULE, "STETHER_Safe_Write : data length = %d / nbre retry = %d", datalen, nb_retry);
  ETH_TRACES (ETH_MODULE, "STETHER_Safe_Write : ISR_RDC has not been set yet = %d", ISR_RDC_has_not_been_set_yet);
  ETH_TRACES (ETH_MODULE, "STETHER_Safe_Write : writing into fifo has not been done yet = %d", writing_into_fifo_has_not_been_done_yet);
  IMR_REG = IMR_DEFAULT;
}


/*===========================================================================
	Name 			:  	STETHER_Load
	Description : 	initialise the MAC address.
	returns		: 0 if success, 1 if mac adr not defined.
 ===========================================================================*/
int STETHER_MacLoad (unsigned char *phy_addr) {
    static volatile unsigned int  mac_address = 0;
    static volatile unsigned char address[6];
    static volatile unsigned int  i;

    /*read the byte */
    for (i = 0; i < 6; i++)
	  mac_address |= phy_addr [i];

    if (mac_address) {
        /* application-defined MAC address */
        for (i = 0; i < 6; i++)
            address[i] = phy_addr [i];

        /*load address */
        CMDR_REG = CMDR_PG1 | CMDR_RD2 | CMDR_STP;

        ADDR0_REG = address[0];
        ADDR1_REG = address[1];
        ADDR2_REG = address[2];
        ADDR3_REG = address[3];
        ADDR4_REG = address[4];
        ADDR5_REG = address[5];
    } else {
        /*reload the MAC address */
        CMDR_REG = CMDR_PG1 | CMDR_RD2;

        /* read EEPROM MAC address */
        address[0] = ADDR0_REG;
        address[1] = ADDR1_REG;
        address[2] = ADDR2_REG;
        address[3] = ADDR3_REG;
        address[4] = ADDR4_REG;
        address[5] = ADDR5_REG;

        /*test if the mac address is null */
        for (i = 0; i < 6; i++)
            mac_address |= address[i];

        if (!mac_address)
            return (1);

        for (i = 0; i < 6; i++)
            phy_addr [i] = address[i];
    }
    return (0);
}

void STETHER_Dump () {
    volatile unsigned char reg;
    volatile unsigned char mac[6] = {0x00, 0x4e, 0x19, 0x1a, 0x12, 0x23};

    interrupt_lock ();

    /* For NE2000 */
    ETH_TRACES (ETH_MODULE, "<<<<<<<  NE2000 Registers  >>>>>>>");
    CMDR_REG = CMDR_PG0 | CMDR_STP | !CMDR_STA;
	MhwNetUSleep (2 * 1000);

    ETH_TRACES (ETH_MODULE, " PAGE 0");
    ETH_TRACES (ETH_MODULE, "=======");
    reg = CMDR_REG;
    ETH_TRACES (ETH_MODULE, " => CMDR  : 0x%02X", reg);
    reg = CLDA0_REG;
    ETH_TRACES (ETH_MODULE, " => CLDA0 : 0x%02X", reg);
    reg = CLDA1_REG;
    ETH_TRACES (ETH_MODULE, " => CLDA1 : 0x%02X", reg);
    reg = BNRY_REG;
    ETH_TRACES (ETH_MODULE, " => BNRY  : 0x%02X", reg);
    reg = TSR_REG;
    ETH_TRACES (ETH_MODULE, " => TSR   : 0x%02X", reg);
    reg = NCR_REG;
    ETH_TRACES (ETH_MODULE, " => NCR   : 0x%02X", reg);
    reg = ISR_REG;
    ETH_TRACES (ETH_MODULE, " => ISR   : 0x%02X", reg);
    reg = CRDA0_REG;
    ETH_TRACES (ETH_MODULE, " => CRDA0 : 0x%02X", reg);
    reg = CRDA1_REG;
    ETH_TRACES (ETH_MODULE, " => CRDA1 : 0x%02X", reg);
    reg = RSR_REG;
    ETH_TRACES (ETH_MODULE, " => RSR   : 0x%02X", reg);
    reg = CNTR0_REG;
    ETH_TRACES (ETH_MODULE, " => CNTR0 : 0x%02X", reg);
    reg = CNTR1_REG;
    ETH_TRACES (ETH_MODULE, " => CNTR1 : 0x%02X", reg);
    reg = CNTR2_REG;
    ETH_TRACES (ETH_MODULE, " => CNTR2 : 0x%02X", reg);

    /* For RTL8019AS */
    ETH_TRACES (ETH_MODULE, " => <<<<<<<<<  RTL8019AS Register  >>>>>>>>>");
    CMDR_REG = CMDR_PG0 | CMDR_STP | !CMDR_STA;
	MhwNetUSleep (2 * 1000);
    reg = ID0_REG;
    ETH_TRACES (ETH_MODULE, " => ID0   : 0x%02X", reg);
    reg = ID1_REG;
    ETH_TRACES (ETH_MODULE, " => ID1   : 0x%02X", reg);

    ETH_TRACES (ETH_MODULE, "\n");
    ETH_TRACES (ETH_MODULE, " PAGE 1");
    ETH_TRACES (ETH_MODULE, "=======");
    CMDR_REG = CMDR_PG1 | CMDR_STP | !CMDR_STA;
	MhwNetUSleep (2 * 1000);

    reg = CURR_REG;
    ETH_TRACES (ETH_MODULE, " => CURR  : 0x%02X", reg);

    mac[0] = ADDR0_REG;
    mac[1] = ADDR1_REG;
    mac[2] = ADDR2_REG;
    mac[3] = ADDR3_REG;
    mac[4] = ADDR4_REG;
    mac[5] = ADDR5_REG;
    ETH_TRACES (ETH_MODULE, " => MAC ADDR : [0x%02X.0x%02X.0x%02X.0x%02X.0x%02X.0x%02X]",
				mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    mac[0] = MCAST_REG0;
    mac[1] = MCAST_REG1;
    mac[2] = MCAST_REG2;
    mac[3] = MCAST_REG3;
    mac[4] = MCAST_REG4;
    mac[5] = MCAST_REG5;
    ETH_TRACES (ETH_MODULE, " => MULTICAST MAC ADDR : [0x%02X.0x%02X.0x%02X.0x%02X.0x%02X.0x%02X]",
				mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);


    ETH_TRACES (ETH_MODULE, "\n");
    ETH_TRACES (ETH_MODULE, " PAGE 2");
    ETH_TRACES (ETH_MODULE, "=======");
    CMDR_REG = CMDR_PG2 | CMDR_STP | !CMDR_STA;
	MhwNetUSleep (20 * 1000);

    reg = PSTART_REG;
    ETH_TRACES (ETH_MODULE, " => PSTART: 0x%02X", reg);
    reg = PSTOP_REG;
    ETH_TRACES (ETH_MODULE, " => PSTOP : 0x%02X", reg);
    reg = TPSR_REG;
    ETH_TRACES (ETH_MODULE, " => TPSR  : 0x%02X", reg);
    reg = RCR_REG;
    ETH_TRACES (ETH_MODULE, " => RCR   : 0x%02X", reg);
    reg = TCR_REG;
    ETH_TRACES (ETH_MODULE, " => TCR   : 0x%02X", reg);
    reg = DCR_REG;
    ETH_TRACES (ETH_MODULE, " => DCR   : 0x%02X", reg);
    reg = IMR_REG;
    ETH_TRACES (ETH_MODULE, " => IMR   : 0x%02X\n", reg);

    ETH_TRACES (ETH_MODULE, "\n");
    ETH_TRACES (ETH_MODULE, " PAGE 3");
    ETH_TRACES (ETH_MODULE, "=======");
    CMDR_REG = CMDR_PG3 | CMDR_STP | !CMDR_STA;
	MhwNetUSleep (20 * 1000);

    reg = CR9346_REG;
    ETH_TRACES (ETH_MODULE, " => CR9346: 0x%02X", reg);
    reg = BPAGE_REG;
    ETH_TRACES (ETH_MODULE, " => BPAGE : 0x%02X", reg);
    reg = CFG0_REG;
    ETH_TRACES (ETH_MODULE, " => CFG0  : 0x%02X", reg);
    reg = CFG1_REG;
    ETH_TRACES (ETH_MODULE, " => CFG1  : 0x%02X", reg);
    reg = CFG2_REG;
    ETH_TRACES (ETH_MODULE, " => CFG2  : 0x%02X", reg);
    reg = CFG3_REG;
    ETH_TRACES (ETH_MODULE, " => CFG3  : 0x%02X", reg);
    reg = CFG4_REG;
    ETH_TRACES (ETH_MODULE, " => CFG4  : 0x%02X", reg);
    reg = INTR_REG;
    ETH_TRACES (ETH_MODULE, " => INTR  : 0x%02X", reg);

    CMDR_REG = CMDR_PG0 | CMDR_STA | !CMDR_STP;

    interrupt_unlock ();
}

/* les points d\'entrée du driver */

EthernetDriver rtm8019as = {
  "rtm8019as",
  drv_open,
  STETHER_Send_Packet,
  drv_close
};

#else

struct ifnet;
#include <port/eth_driver.h>

static long drv_open (struct ifnet *netp, unsigned char mac_addr[]) {
  (void)netp;
  (void)mac_addr;
  return -1;
}
static long STETHER_Send_Packet (volatile const unsigned char* const bufp, unsigned short datalen) {
  (void)bufp;
  (void)datalen;
  return -1;
}

static void drv_close (void) {
}
/* les points d\'entrée du driver */

EthernetDriver rtm8019as = {
  "XXXXXXXX",
  drv_open,
  STETHER_Send_Packet,
  drv_close
};

#endif

EthernetDriver* getEthernetDriverImpl(void) {
  return &rtm8019as;
}

EthernetDriver* (*getEthDrvImpl)(void) = getEthernetDriverImpl;
