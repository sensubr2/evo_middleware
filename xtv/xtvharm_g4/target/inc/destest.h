#ifndef	__SECONDSCR_H__
#define	__SECONDSCR_H__

#define	MAX_DES_X_CONNECTIONS	6

/* Message parser - app_id definition */
#define DES_PARSER_ID			150
/* Des paeser - add1 definitions */
#define	DES_ACTIVATE_MESSAGE	1	/* First time message, includes base key as first 4 bytes of the message data.*/
#define	SET_READ_KEY_MESSAGE	2	/* Includes read key as first 8 bytes of the message data.*/
#define	SET_WRITE_KEY_MESSAGE	3	/* Includes write key as first 8 bytes of the message data.*/
#define SET_AES_READ_KEY_MESSAGE    4   /* Includes read key as first add2 bytes of the message data.*/
#define	SET_AES_WRITE_KEY_MESSAGE	5	/* Includes write key as first add2 bytes of the message data.*/

typedef enum
{
 	DES_ACTION_READ,
	DES_ACTION_WRITE
}DES_ACTION;

XSTATUS 	DESTEST_SetSecondaryBaseKey(XULONG x_connection, XL_TRANSPORT_TYPE transport);
XSTATUS 	DESTEST_SetSecondaryReadingKey(XULONG x_connection, XL_TRANSPORT_TYPE transport);
XSTATUS 	DESTEST_SetSecondaryWritingKey(XULONG x_connection, XL_TRANSPORT_TYPE transport);
XSTATUS 	DESTEST_Enable(void);
XBOOL	 	DESTEST_IsEnabled(void);
void DESTESTPrintVer(void);
XSTATUS DESTESTMessageParser(HARM_MSG *item);

#endif
