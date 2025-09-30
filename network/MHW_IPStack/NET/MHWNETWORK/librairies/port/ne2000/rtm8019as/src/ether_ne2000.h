/*****************************************************************************

File name   :  ether_ne2000.h

Description :  header module for ethernet driver.

COPYRIGHT (C) ST-Microelectronics 2002.     COMPANY CONFIDENTIAL

Date               Modification                 Name
----               ------------                -------

*****************************************************************************/

/* --- prevents recursive inclusion --------------------------------------- */
#ifndef _STETHERNET_NE2000_H_
#define _STETHERNET_NE2000_H_

/*------- includes files ----------------------------------------------------*/
/* #include <ngnet.h> */
/* #include "stddefs.h" */
typedef unsigned char U8;
#pragma ST_device(D8)
typedef volatile unsigned char D8;
#pragma ST_device(DU8)
typedef volatile U8 DU8;

/* extern const NGnetdrv ngNetDrv_ne2000; */
/*----- defines -------------------------------------------------------------*/

unsigned int            STETHER_Ethernet_Base_Address;
volatile unsigned short STETHER_Address_Shift;
volatile unsigned short STETHER_NE2000_Interrupt;
volatile unsigned short STETHER_Interrupt_Level;
volatile unsigned short STETHER_USE16bit;
volatile unsigned char  STETHER_TRANS_Len;

void STETHER_Config(unsigned int           Eth_BaseAddr,
                    volatile unsigned char Addr_Shift,
                    volatile unsigned char NE2000_Interrupt,
                    volatile unsigned char Int_Level,
                    volatile unsigned char Use16Bit,
                    volatile unsigned char Trans_Len);

/*=====================================================
 defines masks for the chip register
 =====================================================*/
/*----------------------------------------------------------------------
 . Basically, the chip has 4 banks of registers ( 0 to 3 ), which
 . are accessed by writing a number into the BANK_SELECT register
 . The banks are configured so that for most purposes, bank 2 is all
 . that is needed for simple run time tasks.
 -----------------------------------------------------------------------*/

/*================================================================
          Reset Register (RD: Bank 0-3, WR: Bank 0-3)
 =================================================================*/
#define RESET_REG         *(DU8*)(STETHER_Ethernet_Base_Address+0x001F*STETHER_Address_Shift)
/*================================================================
          Command Register (RD: Bank 0-3, WR: Bank 0-3)
 =================================================================*/
#define	CMDR_REG					*(DU8*)(STETHER_Ethernet_Base_Address+0x0000*STETHER_Address_Shift)	
#define CMDR_STP          0x01  /* Stop */
#define CMDR_STA          0x02  /* Start */
#define CMDR_TXP          0x04  /* Transmite Packet */
#define CMDR_RD0          0x08  /* Remote DMA Command (RD2, RD1, RD0) */
#define CMDR_RD1          0x10  /*   000 - Not Allowed    001 - Remote Read    010 - Remote Write */
#define CMDR_RD2          0x20  /*   011 - Send Packet    1XX - Abort/Complete Remote DMA */
#define CMDR_PG0          0x00  /* Page Select: Page 0 */
#define CMDR_PG1          0x40  /* Page Select: Page 1 */
#define CMDR_PG2          0x80  /* Page Select: Page 2 */
#define CMDR_PG3          0xC0  /* Page Select: Page 3 */

/*================================================================
          Local Transmit DMA - Start Page Start Register  (RD: Bank 2, WR: Bank 0)
 =================================================================*/
#define TPSR_REG   				*(DU8*)(STETHER_Ethernet_Base_Address+0x0004*STETHER_Address_Shift)	

/*================================================================
          Local Transmit DMA - Byte Count Register 0  (WR: Bank 0)
 =================================================================*/
#define TBCR0_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x0005*STETHER_Address_Shift)	

/*================================================================
          Local Transmit DMA - Byte Count Register 1  (WR: Bank 0)
 =================================================================*/
#define TBCR1_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x0006*STETHER_Address_Shift)	

/*================================================================
          Local Receive DMA - Current Address 0 (RD: Bank 0, WR: Bank 2)
 =================================================================*/
#define CLDA0_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x0001*STETHER_Address_Shift)	

/*================================================================
          Local Receive DMA - Current Address 1 (RD: Bank 0, WR: Bank 2)
 =================================================================*/
#define CLDA1_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x0002*STETHER_Address_Shift)	

/*================================================================
          Local Receive DMA - Page Start Register (RD: Bank 2, WR: Bank 0)
 =================================================================*/
#define PSTART_REG 				*(DU8*)(STETHER_Ethernet_Base_Address+0x0001*STETHER_Address_Shift)

/*================================================================
          Local Receive DMA - Page Stop Register (RD: Bank 2, WR: Bank 0)
 =================================================================*/
#define PSTOP_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x0002*STETHER_Address_Shift)

/*================================================================
          Local Receive DMA - Boundary Register  (RD: Bank 0, WR: Bank 0)
 =================================================================*/
#define BNRY_REG   				*(DU8*)(STETHER_Ethernet_Base_Address+0x0003*STETHER_Address_Shift)	

/*================================================================
          Local Receive DMA - Current Page Register  (RD: Bank 1, WR: Bank 1)
 =================================================================*/
#define CURR_REG   				*(DU8*)(STETHER_Ethernet_Base_Address+0x0007*STETHER_Address_Shift)	

/*================================================================
          Remote DMA - Start Address Register 0  (WR: Bank 0)
 =================================================================*/
#define RSAR0_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x0008*STETHER_Address_Shift)	

/*================================================================
          Remote DMA - Start Address Register 1  (WR: Bank 0)
 =================================================================*/
#define RSAR1_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x0009*STETHER_Address_Shift)	

/*================================================================
          Remote DMA - Byte Count Register 0  (WR: Bank 0)
 =================================================================*/
#define RBCR0_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x000A*STETHER_Address_Shift)	

/*================================================================
          Remote DMA - Byte Count Register 1  (WR: Bank 0)
 =================================================================*/
#define RBCR1_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x000B*STETHER_Address_Shift)	

/*================================================================
          Remote DMA - Current Address 0  (RD: Bank 0)
 =================================================================*/
#define CRDA0_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x0008*STETHER_Address_Shift)	

/*================================================================
          Remote DMA - Current Address 1  (RD: Bank 0)
 =================================================================*/
#define CRDA1_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x0009*STETHER_Address_Shift)	


/*================================================================
          Transmite Status Register  (RD: Bank 0)
 =================================================================*/
#define TSR_REG    				*(DU8*)(STETHER_Ethernet_Base_Address+0x0004*STETHER_Address_Shift)
#define TSR_PTX       		0x01      /* Packet Transmitted */
#define TSR_COL       		0x04      /* Transmit Collided */
#define TSR_ABT       		0x08      /* Transmit Aborted */
#define TSR_CRS       		0x10      /* Carrier Sense Lost */
#define TSR_FU        		0x20      /* FIFO Underrun */
#define TSR_CDH       		0x40      /* CD Heartbeat */
#define TSR_OWC       		0x80      /* Out of Window Collision */

/*================================================================
          Number of Collisions Register  (RD: Bank 0)
 =================================================================*/
#define NCR_REG    				*(DU8*)(STETHER_Ethernet_Base_Address+0x0005*STETHER_Address_Shift)	

/*================================================================
          FIFO  (RD: Bank 0)
 =================================================================*/
#define FIFO_REG   				*(DU8*)(STETHER_Ethernet_Base_Address+0x0006*STETHER_Address_Shift)	

/*================================================================
          Interrupt Status Register  (RD: Bank 0, WR: Bank 0)
 =================================================================*/
#define ISR_REG    				*(DU8*)(STETHER_Ethernet_Base_Address+0x0007*STETHER_Address_Shift)	
#define ISR_RST		    		0x80	    /* reset state indicator */
#define ISR_RDC 	    		0x40	    /* remote dma completed */
#define ISR_CNT 	    		0x20	    /* MSB of one of the tally counters is set */
#define ISR_OVW 	    		0x10	    /* overwrite warning */
#define ISR_TXE 	    		0x08	    /* tx with error */
#define ISR_RXE 	    		0x04	    /* rx with error */
#define ISR_PTX 	    		0x02	    /* tx with no error */
#define ISR_PRX 	    		0x01	    /* rx with no error */

/*================================================================
          Receiver Status Register  (RD: Bank 0)
 =================================================================*/
#define RSR_REG    				*(DU8*)(STETHER_Ethernet_Base_Address+0x000C*STETHER_Address_Shift)	
#define RSR_PRX       		0x01      /* Packet Received without error */
#define RSR_CRC       		0x02      /* CRC Error */
#define RSR_FAE       		0x04      /* Frame Alignement Error */
#define RSR_FO        		0x08      /* FIFO Overrun. */
#define RSR_MPA       		0x10      /* Missed Packet. Insufficient buffer or RCR_MON. */
#define RSR_PHY       		0x20      /* Physical/Multicast Address. Match multicast/broadcast address */
#define RSR_DIS       		0x40      /* Receiver Disabled */
#define RSR_DFR       		0x80      /* Deferring */

/*================================================================
          Tally Counter 0 for Frame Alignment Errors  (RD: Bank 0)
 =================================================================*/
#define CNTR0_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x000D*STETHER_Address_Shift)	

/*================================================================
          Tally Counter 1 for CRC Errors  (RD: Bank 0)
 =================================================================*/
#define CNTR1_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x000E*STETHER_Address_Shift)	

/*================================================================
          Tally Counter 2 for Missed Packet Errors  (RD: Bank 0)
 =================================================================*/
#define CNTR2_REG  				*(DU8*)(STETHER_Ethernet_Base_Address+0x000F*STETHER_Address_Shift)	

/*================================================================
					Receive Control Register  (RD: Bank 2, WR: Bank 0)
 =================================================================*/
#define RCR_REG    				*(DU8*)(STETHER_Ethernet_Base_Address+0x000C*STETHER_Address_Shift)
#define RCR_SEP       		0x01      /* Save Errored Packets. */
#define RCR_AR        		0x02      /* Accept Runt Packets. Accept packets less than 64-bytes */
#define RCR_AB        		0x04      /* Accept Broadcast */
#define RCR_AM        		0x08      /* Accept Multicast */
#define RCR_PRO       		0x10      /* Promiscuous Physical. Full promiscuous mode, RCR_AB and RCR_AM should be set */
#define RCR_MON       		0x20      /* Monitor Mode. Only checked CRC and framing, not stored in the ring-buffer */

/* the normal settings for the RCR register : */
#define	RCR_DEFAULT				(RCR_STRIP_CRC|RCR_RXEN)
#define	RCR_CLEAR					0x0	/* set it to a base state*/

/*===========================================================
 				  Transmit Control Register  (RD: Bank 2, WR: Bank 0)
 ===========================================================*/
#define TCR_REG		    		*(DU8*)(STETHER_Ethernet_Base_Address+0x000D*STETHER_Address_Shift)
#define TCR_CRC       		0x01      /* Inhibit CRC */
#define TCR_LBMD0     		0x00      /* Encoded Loopback Control: Mode 0 */
#define TCR_LBMD1     		0x02      /* Encoded Loopback Control: Mode 1 */
#define TCR_LBMD2     		0x04      /* Encoded Loopback Control: Mode 2 */
#define TCR_LBMD3     		0x06      /* Encoded Loopback Control: Mode 3 */
#define TCR_ATD       		0x08      /* Auto Transmit Disable */
#define TCR_OFST      		0x10      /* Collision Offset Enable */

#define	TCR_CLEAR				  0	      /* do NOTHING */
/* the default settings for the TCR register : */
#define	TCR_DEFAULT  		  TCR_ENABLE

/*===========================================================
          Data Configuration Register  (RD: Bank 2, WR: Bank 0)
 ===========================================================*/
#define DCR_REG		    		*(DU8*)(STETHER_Ethernet_Base_Address+0x000E*STETHER_Address_Shift)	
#define DCR_WTS       		0x01      /* Word Transfer Select */
#define DCR_BOS       		0x02      /* Byte Order Select */
#define DCR_LAS       		0x04      /* Long Address Select */
#define DCR_LS        		0x08      /* Loopback Select */
#define DCR_AR        		0x10      /* Auto-Initialize Remote */
#define DCR_FT2       		0x00      /* FIFO Threshhold Select: 1 word/2 bytes */
#define DCR_FT4       		0x20      /* FIFO Threshhold Select: 2 words/4 bytes */
#define DCR_FT8       		0x40      /* FIFO Threshhold Select: 4 words/8 bytes */
#define DCR_FT12      		0x60      /* FIFO Threshhold Select: 6 words/12 bytes */

/*===========================================================
          Interrupt Mask Register  (RD: Bank 2, WR: Bank 0)
 ===========================================================*/
#define IMR_REG		    		*(DU8*)(STETHER_Ethernet_Base_Address+0x000F*STETHER_Address_Shift)	
#define IMR_RSTE 	    		0x80	    /* reset status */
#define IMR_RDCE 	    		0x40	    /* remote dma completed */
#define IMR_CNTE 	    		0x20	    /* MSB of one of the tally counters is set */
#define IMR_OVWE 	    		0x10	    /* overwrite warning */
#define IMR_TXEE 	    		0x08	    /* tx with error */
#define IMR_RXEE 	    		0x04	    /* rx with error */
#define IMR_PTXE 	    		0x02	    /* tx with no error */
#define IMR_PRXE 	    		0x01	    /* rx with no error */

#define IMR_DEFAULT				(IMR_RSTE|IMR_RDCE|IMR_OVWE|IMR_PRXE|IMR_PTXE|IMR_RXEE|IMR_TXEE)

/*==========================================================================
 							Individual Address Registers  (RD: Bank 1, WR: Bank 1)
 ==========================================================================*/
#define	ADDR0_REG					*(DU8*)(STETHER_Ethernet_Base_Address+0x0001*STETHER_Address_Shift)
#define	ADDR1_REG					*(DU8*)(STETHER_Ethernet_Base_Address+0x0002*STETHER_Address_Shift)
#define	ADDR2_REG					*(DU8*)(STETHER_Ethernet_Base_Address+0x0003*STETHER_Address_Shift)
#define	ADDR3_REG					*(DU8*)(STETHER_Ethernet_Base_Address+0x0004*STETHER_Address_Shift)
#define	ADDR4_REG					*(DU8*)(STETHER_Ethernet_Base_Address+0x0005*STETHER_Address_Shift)
#define	ADDR5_REG					*(DU8*)(STETHER_Ethernet_Base_Address+0x0006*STETHER_Address_Shift)

/*====================================================================================
 								Multicast Table Registers  (RD: Bank 1, WR: Bank 1)
 =====================================================================================*/
#define	MCAST_REG0				*(DU8*)(STETHER_Ethernet_Base_Address+0x0008*STETHER_Address_Shift)
#define	MCAST_REG1				*(DU8*)(STETHER_Ethernet_Base_Address+0x0009*STETHER_Address_Shift)
#define	MCAST_REG2				*(DU8*)(STETHER_Ethernet_Base_Address+0x000A*STETHER_Address_Shift)
#define	MCAST_REG3				*(DU8*)(STETHER_Ethernet_Base_Address+0x000B*STETHER_Address_Shift)
#define	MCAST_REG4				*(DU8*)(STETHER_Ethernet_Base_Address+0x000C*STETHER_Address_Shift)
#define	MCAST_REG5				*(DU8*)(STETHER_Ethernet_Base_Address+0x000D*STETHER_Address_Shift)
#define	MCAST_REG6				*(DU8*)(STETHER_Ethernet_Base_Address+0x000E*STETHER_Address_Shift)
#define	MCAST_REG7				*(DU8*)(STETHER_Ethernet_Base_Address+0x000F*STETHER_Address_Shift)

/*=================================================================================
 										Data Register
 =================================================================================*/
#define	DATA_REG8					*(DU8*)(STETHER_Ethernet_Base_Address+0x0010*STETHER_Address_Shift)


/****************************************************************************
 ****                             RTL-8019AS                             ****
 ****************************************************************************/

#define ID0_REG           *(DU8*)(STETHER_Ethernet_Base_Address+0x000A*STETHER_Address_Shift)
#define ID1_REG           *(DU8*)(STETHER_Ethernet_Base_Address+0x000B*STETHER_Address_Shift)

#define CR9346_REG        *(DU8*)(STETHER_Ethernet_Base_Address+0x0001*STETHER_Address_Shift)
#define BPAGE_REG         *(DU8*)(STETHER_Ethernet_Base_Address+0x0002*STETHER_Address_Shift)
#define CFG0_REG          *(DU8*)(STETHER_Ethernet_Base_Address+0x0003*STETHER_Address_Shift)
#define CFG1_REG          *(DU8*)(STETHER_Ethernet_Base_Address+0x0004*STETHER_Address_Shift)
#define CFG2_REG          *(DU8*)(STETHER_Ethernet_Base_Address+0x0005*STETHER_Address_Shift)
#define CFG3_REG          *(DU8*)(STETHER_Ethernet_Base_Address+0x0006*STETHER_Address_Shift)
#define CFG4_REG          *(DU8*)(STETHER_Ethernet_Base_Address+0x000D*STETHER_Address_Shift)

#define INTR_REG          *(DU8*)(STETHER_Ethernet_Base_Address+0x000B*STETHER_Address_Shift)


/* ------------------------------- End of file ---------------------------- */
#endif  /* _STETHERNET_NE2000_H_ */


