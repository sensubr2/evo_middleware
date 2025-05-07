

#define  HTTP_EVENT_BASE              (0x000D0000UL)  /* temporary value */

#define  HTTP_EV_OPEN_COMM_LINK       (HTTP_EVENT_BASE + 1)
#define  HTTP_EV_CLOSE_COMM_LINK      (HTTP_EVENT_BASE + 2)
#define  HTTP_EV_HTTP_GET             (HTTP_EVENT_BASE + 3)
#define  HTTP_EV_HTTP_POST            (HTTP_EVENT_BASE + 4)
#define  HTTP_EV_READ_OBJ             (HTTP_EVENT_BASE + 5)
#define  HTTP_EV_CONFIG_RETURN_PATH   (HTTP_EVENT_BASE + 6)
#define  HTTP_EV_SERVER_CONFIGURATION (HTTP_EVENT_BASE + 7)
#define  HTTP_EV_USER_AGENT_CONFIG    (HTTP_EVENT_BASE + 8)
#define  HTTP_EV_HTTP_HEAD            (HTTP_EVENT_BASE + 9)
#define  HTTP_EV_POLL_TIMER           (HTTP_EVENT_BASE + 10)
#define  HTTP_EV_ABORT_OBJECT         (HTTP_EVENT_BASE + 11)
#define  OOB_SI_EV_PING_REQUEST       (HTTP_EVENT_BASE + 12)
#define  HTTP_EV_OPEN_COMM_LINK_EX    (HTTP_EVENT_BASE + 13)
#define  HTTP_EV_DNS_RESP             (HTTP_EVENT_BASE + 14)
#define  HTTP_EV_CLOSE_SOCKETS        (HTTP_EVENT_BASE + 15)
#define  HTTP_EV_SYNC_RETURN          (HTTP_EVENT_BASE + 16)
#define  HTTP_EV_SUSPEND_OBJECT       (HTTP_EVENT_BASE + 17)


