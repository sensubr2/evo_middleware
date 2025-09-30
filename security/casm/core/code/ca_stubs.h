/*	CA_STUBS.H
 */
typedef struct
{
	BYTE	opcode;
	BYTE	timeout[2];
	BYTE	param;
	
} SCRIPT_COMMAND;

NDS_STATUS PlayLoginScript(SCRIPT_COMMAND * cur_command, char * username, char * password);
typedef void LOGIN_SCRIPT;

/*
 * Added for modem.c
 */
#define TIMER_TICKS_P_SEC	(100L)

NDS_STATUS CarrierDroped(void);

/*
 * Added for ca_comms.c & modem.c
 *
 * Modem script command bytes
 *	Taken from N3-T003
 */
#define	SCRIPTEND	0
#define	WAITFOR		1
#define	TRANSMIT	2
#define	PAUSE		3
#define	WAITEXACT	4
#define	WAITQUICK	5
#define	TRANSMITCARDIDLINE 6
 
/* In parameter for AccessModem */
#define RELEASE  0
#define ACCESS   1

/* Return Statuses */
#define MODEM_FAILURE_STATUS    1  
#define ACCESS_MODEM_TIMEOUT    2

/* IssueModemCommand - Command Codes */
#define MODEM_DIAL_COMMAND      0
#define MODEM_ONHOOK_COMMAND    1
#define MODEM_RESET_COMMAND     2

/* IssueModemCommand dial command - dial methods */
#define PULSE_DIAL              0
#define TONE_DIAL               1
#define APP_DIAL_METHOD         2
#define APP_TELEPHONE_NUMBER    0xFF

/* Responses to IssueModemCommand - dial command */
#define NIL_CARRIER              3
#define BAD_MODEM_COMMAND       4
#define NO_DIAL_TONE            6
#define BUSY_SIGNAL             7
#define NO_ANSWER               8
#define CONNECT                 9
#define OS_ERROR_WITH_DIALING   0xFF

/* Modem Status Byte information */
#define CARRIER_PRESENT_MASK        0x01
#define PHONE_OFF_HOOK_MASK         0x02
#define MODEM_PARITY_MASK           0x04
#define MODEM_TIMEOUT_MASK          0x08
#define MODEM_OVERRUN_MASK          0x10
#define MODEM_FRAMING_MASK          0x20
#define OS_ERROR_WITH_MODEM         0x40

#define MODEM_DISCONNECTED          0    /* This value in status indicates
                                            the call has disconnected. */
#define MODEM_TRANSFER_OK           1    /* This value in status indicates
                                            there is still a connection
                                            and there has not been any failure. */
#define MODEM_TRANSFER_TIMEOUT      9    /* This value in status indicates
                                            there is still a connection and
                                            the transfer terminated on timeout. */

