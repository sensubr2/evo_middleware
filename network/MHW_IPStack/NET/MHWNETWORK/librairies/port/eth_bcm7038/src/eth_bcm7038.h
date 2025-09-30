/****************************************************************************
* COPYRIGHT (C) Thomson Inc. (2005)
*
* Name          : ETHERNET.H
* Author        : Angelo Mazzante
* Creation date : 6/24/2005
* Description   : Ethernet driver interface, for clm
* Library       : ETHERNET
* Target        : Generic
*
*
* History :
* Date      Author     Modification         
* 6/24/2005   Angelo     Created                     
*****************************************************************************/
#ifndef ETHERNET_H
#define ETHERNET_H

/**** Application includes "" ***********************************************/
//#include "tdefs.h"
//#include "osa.h"

/**** Definitions ***********************************************************/
/* Protocole types, usefull for testing */
#define HOST_TO_NET_16(x) (x)
#define HOST_TO_NET_32(x) (x)

#define ETHER_BUF_ALIGN         32 /* on cache line size */

#define ARP_TYPE                0x0806
#define IP_TYPE                 0x0800

#define ARP_REQ                 0x0001
#define ARP_REP                 0x0002
#define ARP_HW_TYPE_ETH         0x0001
#define ARP_PROTO_TYPE_IP       0x0800

#define ARP_P_SIZE  60
#define MTU_SIZE    1514

/****  Ethernet IOCTL stuff */
#define IOCTL_ETHER_GETHWADDR		1	/* Get hardware address (6bytes) */
#define IOCTL_ETHER_SETHWADDR   	2	/* Set hardware address (6bytes) */
#define IOCTL_ETHER_GETSPEED    	3	/* Get Speed and Media (int) */
#define IOCTL_ETHER_SETSPEED    	4	/* Set Speed and Media (int) */
#define IOCTL_ETHER_GETLINK			5	/* get link status (int) */
#define IOCTL_ETHER_GETLOOPBACK		7	/* get loopback state */
#define IOCTL_ETHER_SETLOOPBACK		8	/* set loopback state */
#define IOCTL_ETHER_SETPACKETFIFO 	9	/* set packet fifo mode (int) */
#define IOCTL_ETHER_SETSTROBESIG 	10	/* set strobe signal (int) */
#define IOCTL_ETHER_GETMIB			11	/* Dump mac statistics */
#define IOCTL_ETHER_10EYEDIAG		12	/* Set Forced link state, used for 10M eye diagram */

#define ETHER_LOOPBACK_OFF	0	/* no loopback */
#define ETHER_LOOPBACK_INT	1	/* Internal loopback */
#define ETHER_LOOPBACK_EXT	2	/* External loopback (through PHY) */

#define ETHER_SPEED_AUTO	0	/* Auto detect */
#define ETHER_SPEED_UNKNOWN	0	/* Speed not known (on link status) */
#define ETHER_SPEED_10HDX	1	/* 10MB hdx and fdx */
#define ETHER_SPEED_10FDX	2
#define ETHER_SPEED_100HDX	3	/* 100MB hdx and fdx */
#define ETHER_SPEED_100FDX	4
#define ETHER_SPEED_1000HDX	5	/* 1000MB hdx and fdx */
#define ETHER_SPEED_1000FDX	6

#define ETHER_FIFO_8		0	/* 8-bit packet fifo mode */
#define ETHER_FIFO_16		1	/* 16-bit packet fifo mode */
#define ETHER_ETHER		2	/* Standard ethernet mode */

#define ETHER_STROBE_GMII	0	/* GMII style strobe signal */
#define ETHER_STROBE_ENCODED	1	/* Encoded */
#define ETHER_STROBE_SOP	2	/* SOP flagged. Only in 8-bit mode*/
#define ETHER_STROBE_EOP	3	/* EOP flagged. Only in 8-bit mode*/

/**** Macros ****************************************************************/


/**** Declarations and externals ********************************************/

/****************************************************************************
* ENUMERATED TYPE: 
* Specify test case. 
*****************************************************************************/
typedef enum
{
    ETHERNET_TEST_ARP_REQUEST = 0,
    ETHERNET_TEST_DUMP_RX,
    ETHERNET_TEST_UNDEF,
} ethernet_test_nb_t;

/****************************************************************************
* ENUMERATED TYPE: 
* Specify mii negociation type. 
*****************************************************************************/
typedef enum {
    ETHERNET_MII_UNKNOWN     = 0,
    ETHERNET_MII_100MBIT     = 0x0001,
    ETHERNET_MII_FULLDUPLEX  = 0x0002,
    ETHERNET_MII_AUTONEG     = 0x0004,
}   ethernet_mii_config_t;

/****************************************************************************
* STRUCTURED TYPE: thdd_id_t
* Identification of an identified device. 
*****************************************************************************/
typedef struct iocb_buffer_s {
    unsigned long long  buf_offset;		/* offset on device (bytes) */
    unsigned char       *buf_ptr;			/* pointer to a buffer */
    unsigned int        buf_length;		/* length of this buffer */
    unsigned int        buf_retlen;		/* returned length (for read ops) */
    unsigned int        buf_ioctlcmd;		/* IOCTL command (used only for IOCTLs) */
} iocb_buffer_t;

typedef struct iocb_ro_buffer_s { /* read only */
    unsigned long long  buf_offset;		/* offset on device (bytes) */
    const unsigned char       *buf_ptr;			/* pointer to a buffer */
    unsigned int        buf_length;		/* length of this buffer */
    unsigned int        buf_retlen;		/* returned length (for read ops) */
    unsigned int        buf_ioctlcmd;		/* IOCTL command (used only for IOCTLs) */
} iocb_ro_buffer_t;

typedef struct iocb_inpstat_s {
    unsigned int inp_status;		/* 1 means input available */
} iocb_inpstat_t;

/**** Public function prototypes ********************************************/

/* boot and hotplug stuff */
int ethernet_init( void );
int ethernet_open( void );
int ethernet_close( void );
int ethernet_ioctl( 
    iocb_buffer_t       *pstIoctlBuffer );
int ethernet_write( 
    iocb_buffer_t       *pstIoctlBuffer );
int ethernet_read( 
    iocb_buffer_t       *pstIoctlBuffer );

/* test tool stuff */
int ethernet_test( 
    ethernet_test_nb_t  enTest, 
    int                 iOnOff, 
    iocb_buffer_t       *pstBuffer_1, 
    iocb_buffer_t       *pstBuffer_2 );
void ethernet_read_mac_adress( unsigned char *addr );


#endif  /* ETHERNET_H */
