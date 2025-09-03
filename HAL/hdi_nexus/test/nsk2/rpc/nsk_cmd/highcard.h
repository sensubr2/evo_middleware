/* ***** HIGHHDI.H - High level driver interface definitions ***** */
#ifndef H_HIGHCARD
#define H_HIGHCARD

#ifndef H_NDSTYPES
typedef unsigned char               NDS_BYTE;
typedef unsigned char               NDS_BOOLEAN;
typedef unsigned short              NDS_USHORT;
typedef unsigned long               NDS_ULONG;
typedef NDS_USHORT                  NDS_STATUS;
#endif

/* ***** Defines ***** */
#define HD_CARD_OK            0
#define HD_CARD_INSERTED      0
#define HD_CARD_REMOVED       1
#define HD_CARD_FAILURE       2
#define HD_RESOURCE_FAIL      4

#define HD_INCORRECT_VALUES   3

#define HD_ISO_READ_TYPE      0
#define HD_ISO_SEND_TYPE      1


typedef struct {
   NDS_BYTE ca_module_type;
   NDS_BYTE ca_module_version;
   NDS_USHORT uart_module_version;
   NDS_BYTE hw_module_id;
   NDS_BYTE spare[3];
} HDX_UARTHWINFO;

typedef struct {
   NDS_BYTE      card_clock;
   NDS_BYTE      card_baud_rate;
   NDS_BYTE      nak_retries;         /* Retries on transmit nak error. */
   NDS_BYTE      parity_retries;      /* Retries on receive parity error. */
   NDS_ULONG     work_wait_time;      /* In ETU's. */
   NDS_BYTE      guard_time;          /* Guard time to CARD in ETU's. */
    NDS_BYTE     convention;             /* 0 - inverse, 1 - direct */
    NDS_BYTE     protocol;               /* 0 - t=0, 1 - t=1  */
    NDS_BYTE     spare[4];
}HD_UARTCONFIGURATION;

/* ****** Function Prototypes ***** */
NDS_STATUS HD_CardInserted ( void );
NDS_STATUS HD_CardRemoved ( void );
NDS_STATUS HD_CheckCardPresence (void);
NDS_STATUS HD_CardError (void);
NDS_STATUS HD_ResetCard (NDS_BYTE *atr_data, NDS_BYTE *atr_len, NDS_BYTE *first_history_byte);
NDS_STATUS HD_WarmResetCard (NDS_BYTE *atr_data, NDS_BYTE *atr_len, NDS_BYTE *first_history_byte);
NDS_STATUS HD_CardIoCommand ( NDS_BYTE *to_card, int to_card_len, NDS_BYTE *from_card, int *from_card_len,
                       NDS_BOOLEAN direction, NDS_USHORT timeout );


NDS_STATUS HD_SetUartParams (HD_UARTCONFIGURATION *);
NDS_STATUS HD_GetUartParams (HD_UARTCONFIGURATION *);

NDS_STATUS HDX_SetUartHwInfo (HDX_UARTHWINFO *uart_hwinfo);

/*  VCC LEVEL  */
#define HD_CLOCK_3V    0
#define HD_CLOCK_5V    1

NDS_STATUS HD_SetVccLevel(NDS_BYTE vcc_level);

/*  VCC SWITCH */
#define HD_VCC_ON    0
#define HD_VCC_OFF   1

NDS_STATUS HD_SetVcc(NDS_BYTE vcc_switch);

/* HDICA_UART_COMMAND_MASK */
#define HD_UART_COMMAND_C4_ON 	        0x20
#define HD_UART_COMMAND_C4_OFF	        0x00
#define HD_UART_COMMAND_IO_C4_ON        0x08
/* HDICA_UART_COMMAND_C8_MASK */
#define HD_UART_COMMAND_C8_ON     	    0x40
#define HD_UART_COMMAND_C8_OFF  	    0x00
#define HD_UART_COMMAND_IO_C8_ON     	0x10

NDS_STATUS HD_SetUartCommand (NDS_BYTE pin_mask);
NDS_STATUS HD_GetUartCommand (NDS_BYTE *pin_mask);

#endif
