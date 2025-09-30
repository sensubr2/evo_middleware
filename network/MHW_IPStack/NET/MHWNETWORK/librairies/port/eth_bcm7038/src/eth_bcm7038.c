/* Interface header. */
#include <port/Ethernet_Interface.h>
#include "eth_bcm7038.h"

static void ETH_Receive(void);


#define LOOP for(;;)
#define ETHERNET_PORT_COUNT 1
#define ETH_NAME_LEN 64
typedef struct {
  char                                 name[ETH_NAME_LEN];
  eth_get_free_frame_callback_t        get_free_frame_cb;
  eth_filled_frame_delivery_callback_t frame_delivery_cb;
  eth_id_t                             id;
} EthernetDriver;

EthernetDriver driver_list [ETHERNET_PORT_COUNT] = {
  {
  "BCM7038-1",
  (void *)(0),
  (void *)(0),
  (void *)(0), 
  }
};
/**
 * retrieve the list of ethernet interfaces on this STB
 */
void  eth_list_ids( int  *p_count,  eth_id_t  *p_ids ) {
  *p_count = 1;
  *p_ids = driver_list [0].id = (eth_id_t)(driver_list);
}

/**
 * Init the ethernet chip
 */
int  eth_init( eth_id_t                id,
                const unsigned char*    unique_mac_address,
                eth_get_free_frame_callback_t get_free_frame_cb,
				eth_filled_frame_delivery_callback_t frame_delivery_cb) {
int status= 0;

driver_list [0].get_free_frame_cb = get_free_frame_cb;
driver_list [0].frame_delivery_cb = frame_delivery_cb;
  
  ethernet_init();
  
ethernet_open();
status = net_thread_create("ETH_RCV", 2, ETH_Receive, 0);
 
if (status==0)
  	return -1;
else 
	return 0;

}


/**
 * start/stop a given ethernet interface. 'start' is a boolean that can
 * only take values 0 and 1.
 */
void  eth_start_stop( eth_id_t  id, int  start ) {
}


void eth_send_frame(eth_id_t id, const unsigned char* frame, unsigned int length)
{
  iocb_ro_buffer_t buffer;
  
  buffer.buf_offset =0 ;
  buffer.buf_ptr = frame;
  buffer.buf_length = (unsigned int) length;
  buffer.buf_retlen = 0;
  buffer.buf_ioctlcmd =0;
  
  ethernet_write((iocb_buffer_t *)&buffer);

  return ;
}

void eth_done(eth_id_t id)
{
  ethernet_close();
}

int  eth_option( eth_id_t    id,
                 int         option_id,
  void*       option_arg ) {
switch(option_id)
	{
	case ETH_OPTION_GET_MAC_ADDRESS:
		ethernet_read_mac_adress(option_arg);
		break;
	case ETH_OPTION_GET_STATS:
	case ETH_OPTION_JOIN_GROUP:
	case ETH_OPTION_LEAVE_GROUP:
		break;
	}
return 0;
}

/* le thread du receiver utilisera cette fonction*/
static void ETH_Receive(void) {
  unsigned short status;
  unsigned char *rx_frame;
  unsigned int *frame_length;
  iocb_buffer_t buffer;
  int num_frame;
  
       MhwNetSleep(5);/* let time to initianalise */

  LOOP {
	 	num_frame = 0;
		LOOP{
			rx_frame = driver_list [0].get_free_frame_cb (driver_list [0].id);
			if (rx_frame != 0)
				break;
			else /* no memory to store received frame. drop it :-(( */
			        MhwNetUSleep(2000);/* wait that packets are released packet. */   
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
		do {
		      MhwNetUSleep(2000);/*  */   
			status  = ethernet_read(&buffer);
		} while (buffer.buf_retlen == 0);

		frame_length = (unsigned int *)rx_frame;
		*frame_length = buffer.buf_retlen;
		driver_list [0].frame_delivery_cb (driver_list [0].id, rx_frame);
		num_frame++;
	}
}




