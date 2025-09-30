/***************************************************************************/
/* SYNTYPES.H                                                  */
/* ----------                                                */
/* Description: Standard synamedia typedefs for all applications and libraries   */
/*                                                                         */
/***************************************************************************/

/****************************************************************************/
/*                                                                          */
/*  Modification History                                                    */
/*  --------------------                                                    */
/*                                                                          */
/****************************************************************************/


#ifndef  H_SYNTYPES                   /* Check if included          */
#define  H_SYNTYPES

/***************************************************************************/
/* Type Definitions (New definitions of basic types)                       */
/***************************************************************************/

/* Session type */
typedef enum
{
	VOD=0,
	BTV
} SESSION_TYPE;

typedef enum
{
    INBAND=0,
    OOBECM
} ECM_TYPE;

/* FNAME details */
#define FNAME_MAX_SIZE			32
#define FNAME_ADDRESS_MAX_SIZE	16
#define FNAME_PORT_MAX_SIZE		8
#define FNAME_ADD_PORT_MAX_SIZE	FNAME_ADDRESS_MAX_SIZE+FNAME_PORT_MAX_SIZE

typedef char FNAME[FNAME_MAX_SIZE];
typedef char FNAME_ADDRESS[FNAME_ADDRESS_MAX_SIZE];
typedef char FNAME_PORT[FNAME_PORT_MAX_SIZE];

typedef struct {
	unsigned long		multicast_ip_addr;
	unsigned short	   recv_port;
	char				   ipPortString[FNAME_ADD_PORT_MAX_SIZE];
   unsigned long     multicast_group_addr;
} FNAME_DETAILS;

#endif
