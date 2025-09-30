/* Interface header. */
#include "eth_skeleton.h" /* y mettre les infos spécifique au chip ethernet */
#include "..\..\h\ethernet\ethernet.h"
//#include "dev_dma7038.h"


#include <port/eth_driver.h> /* MANDATORY : livré par la stack IP*/
extern void MhwTraces (int type, const char* msg, ...); /* MANDATORY : livré par la stack IP*/
struct ifnet;

/* --------------------------------- Public functions -------------------------------------------- */
static long ETH_Init (struct ifnet *netif, char *mac_addr);
static void ETH_Terminate(void);
/* Send a packet.  Driver must have been initialised. */
static long ETH_Send(const unsigned char* const packet, unsigned short length);
static void ETH_Receive(void);

/**
 * Init the ethernet chip
 */
static long ETH_Init (struct ifnet *netif, char *mac_addr) {
char data[6] = {0,0,0,0,0,0};
int status= 0;
iocb_buffer_t buffer;

  (void)netif; /* not used */
  drv_queue_init ();  /* MANDATORY : livré par la stack IP*/

  ethernet_init();
  
 /* buffer.buf_offset =0 ;
  buffer.buf_ptr = data;
  buffer.buf_length = 6;
  buffer.buf_retlen = 0;
  buffer.buf_ioctlcmd = IOCTL_ETHER_GETHWADDR;
  ethernet_ioctl(&buffer);
  if (buffer.buf_retlen== 6)
  		{
  		  buffer.buf_offset =0 ;
		  buffer.buf_ptr = mac_addr;
		  buffer.buf_length = 6;
		  buffer.buf_retlen = 0;
		  buffer.buf_ioctlcmd = IOCTL_ETHER_SETHWADDR;
		  ethernet_ioctl(&buffer);
  		}
*/
ethernet_open();
status = net_thread_create("ETH_RCV", 2, ETH_Receive, 0);
 
if (status==0)
  	return -1;
else 
	return 0;

}

static long ETH_Send(const unsigned char* const frame, unsigned short length)
{
  iocb_buffer_t buffer;
  
  buffer.buf_offset =0 ;
  buffer.buf_ptr = frame;
  buffer.buf_length = (unsigned int) length;
  buffer.buf_retlen = 0;
  buffer.buf_ioctlcmd =0;
  
  ethernet_write(&buffer);

  return 0 /* RETURN_OK */;
}

static void ETH_Terminate(void)
{
  /* liberation de toutes les resources. */
  /* ... */
  ethernet_close();
}

/* le thread du receiver utilisera cette fonction*/
static void ETH_Receive(void) {
  unsigned short status;
  char *rx_frame;
  unsigned int *frame_length;
  iocb_buffer_t buffer;
  int num_frame;
  
       MhwNetSleep(5);/* Remove and release packet. */

  for(;;) {
       MhwNetUSleep(2000);/* Remove and release packet. */   
	num_frame = 0;
	do {
		rx_frame = getFreeFrame ();  /* MANDATORY : livré par la stack IP*/
		if (rx_frame == 0) { /* no memory to store received frame. drop it :-(( */
		  //continue;
		  break;
		}
			
		/* les quatres premiers octets sont réservés pour y stocker la longueur de la trame */
		/* la copy de la trame débute à partir du quatrième octet */
		/* frame_copy (dest=&rx_frame[4], src=chip fifo, frame length) */
		/* ...*/
		buffer.buf_offset=0;
		buffer.buf_ptr = &rx_frame[4];
		buffer.buf_length = 1514;
		buffer.buf_retlen = 0;
		buffer.buf_ioctlcmd=0;
		status  = ethernet_read(&buffer);
		//if (buffer.buf_ptr[0]==0xff && buffer.buf_ptr[1]==0xff) 
		//	continue;
		if (buffer.buf_retlen)
			{
			frame_length = rx_frame;
			*frame_length = buffer.buf_retlen;
			/*enqueue frame */
			drv_enqueue (rx_frame); /* MANDATORY */ 
			num_frame++;
			};
		
		} while (buffer.buf_retlen && num_frame<16);
  }
}


/* les points d\'entrée du driver */
EthernetDriver EthBroadcom7038 = { /* MANDATORY */ 
  "eth_skeleton",
  ETH_Init,
  ETH_Send,
  ETH_Terminate
};
