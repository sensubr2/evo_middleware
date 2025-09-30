#ifndef _WIFI_NL_COMM_H_
#define _WIFI_NL_COMM_H_


#ifdef __cplusplus
extern "C"
{
#endif


#include "genetlink.h"
#include "nl80211.h"


/* cipher suite selectors */
#define WLAN_CIPHER_SUITE_USE_GROUP	0x000FAC00
#define WLAN_CIPHER_SUITE_WEP40		0x000FAC01
#define WLAN_CIPHER_SUITE_TKIP		0x000FAC02
/* reserved: 				0x000FAC03 */
#define WLAN_CIPHER_SUITE_CCMP		0x000FAC04
#define WLAN_CIPHER_SUITE_WEP104	0x000FAC05
#define WLAN_CIPHER_SUITE_AES_CMAC	0x000FAC06

/* AKM suite selectors */
#define WLAN_AKM_SUITE_8021X		0x000FAC01
#define WLAN_AKM_SUITE_PSK		0x000FAC02

#define WLAN_MAX_KEY_LEN		32

#define WLAN_PMKID_LEN			16

/**
 * enum ieee80211_band - supported frequency bands
 *
 * The bands are assigned this way because the supported
 * bitrates differ in these bands.
 *
 * @IEEE80211_BAND_2GHZ: 2.4GHz ISM band
 * @IEEE80211_BAND_5GHZ: around 5GHz band (4.9-5.7)
 */
enum ieee80211_band {
	IEEE80211_BAND_2GHZ,
	IEEE80211_BAND_5GHZ,

	/* keep last */
	IEEE80211_NUM_BANDS
};


#define SOL_NETLINK 270


#define WIFI_NL_SEND_RECV_SUCCESS 	0
#define WIFI_NL_SEND_SUCCESS		0
#define WIFI_NL_RECEIVE_SUCCESS	0

#define WIFI_NL_SEND_FAILURE		1
#define	WIFI_NL_RECEIVE_FAILURE	2
#define WIFI_NL_ERROR_RESPONSE		3
#define WIFI_NL_SEQ_MISMATCH		4
#define WIFI_NL_NAK_RECEIVED		5

#define MAX_FAMILY_LENGTH 1024
#define MAX_RESPONSE_LENGTH 1024

#define NL_ATTR_DATA_LOC(na) (void *)((char *)na + NLA_HDRLEN)

#define NL_ATTR_NEXT_ATTR_LOC(attr) (struct nlattr *)((char *) attr + NLA_ALIGN(attr->nla_len))


#define READ_NL_DATA	0
#define READ_NL_EVENT	1


#define WIFI_NL_CONNECT_SUPPORTED 		0x01
#define WIFI_NL_POWER_SAVE_SUPPORTED		0x02


typedef struct 
{
	int sfd;
	int event_fd;
	int paeFd;
	struct sockaddr_nl peer;
	struct sockaddr_nl local;
	struct sockaddr_nl local_event;
	unsigned int send_seq;
	unsigned int recv_seq;
	unsigned int family_id;
	unsigned int family_version;
	unsigned int scan_group_id;
	unsigned int config_group_id;
	unsigned int regulatory_group_id;
	unsigned int mlme_group_id;
	unsigned char nl_support_flags;
	
}WIFI_NL_SOCK;


typedef struct wifi_nl_msg	
{
	struct nlmsghdr nlhdr;
	struct genlmsghdr genlhdr;	
	unsigned char data[0];	
	
}WIFI_NL_MSG;


typedef struct wifi_msg_queue
{
	unsigned char *msg;
	int msgLength;
	struct wifi_msg_queue *next;
}WIFI_MSG_QUEUE;

extern WIFI_NL_SOCK *wifi_nl_comm_init(void);
extern int wifi_nl_get_family_id(WIFI_NL_SOCK *nlsock,char *family_name);
extern int wifi_nl_sendrecv(WIFI_NL_SOCK *nlsock, WIFI_NL_MSG *send_msg,void **data);
extern int wifi_nl_sendmsg(WIFI_NL_SOCK *nlsock,WIFI_NL_MSG *send_msg);
extern int wifi_nl_recvmsg(WIFI_NL_SOCK *nlsock,unsigned char *buf,int bufLength,int type);
extern int wifi_nl_sendto(WIFI_NL_SOCK *nlsock,WIFI_NL_MSG *msg);
extern void wifi_nl_comm_exit(WIFI_NL_SOCK *nlsock);

extern int wifi_nl_parse_cfg_msg(void *start_attr,int length,unsigned long *cfg_attributes);
extern WIFI_NL_MSG *wifi_nl_alloc_msg(WIFI_NL_SOCK *nlsock,int length,int cmd);
extern void wifi_add_to_data_queue(WIFI_MSG_QUEUE *msg);
extern WIFI_MSG_QUEUE *wifi_get_msg_from_data_queue(void);
extern void free_wifi_msg(WIFI_MSG_QUEUE *msg);
extern void wifi_empty_data_queue(void);

#ifdef __cplusplus
}
#endif
#endif

