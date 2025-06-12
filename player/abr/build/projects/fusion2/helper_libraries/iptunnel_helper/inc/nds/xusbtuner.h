/* USB Tuner Helper Header file.

Copyright NDS Ltd 2010

 *
 * Not generated automatically.
 *
 * For further information, see the USB Tuner Helper API document.
 * This header file goes with API version of 24th June 2011.
 *
 * Changes
 * -------
 *
 * Added function, defines for getting TPS information from RF signal.
 * CNR caps moved from generic tuner caps to specific CNRcaps function.
 * BER support put into status structure.
 *
 * 10-12-2010 - Fixed typo in XUSBTunerTpsDVBT: hp, lpCodeRate fields.
 *
 * 19-04-2011 - Added mod'n QAM, QPSK_AUTO. 
 *              Added NON_ALIGN feature bit.
 *              Removed BANDWIDTH_AUTO (FOSH issues).
 *      Goes with version 0.11 of the PDF draft DTT API document (24-03-2011).
 *
 * 20-04-2011 - Removed '+' typo from XUSB_TUNER_HIERARCHY_AUTO
 *              No changes in API.
 *  
 * 27-04-2011 - At the insistence of the FOSH team, changed 
 *              XUSB_TUNER_MOD_QPSK/QAM_AUTO from 0xFFFFFFFF to 0x80000000.
 *              API document unchanged.
 *
 * 24-06-2011 - 2nd param to xusb_tuner_get_caps_ex changed from void* to XUSBTunerCapsEx*.
 *              Worst case, one extra warning will be generated.
 *              Goes with 1st published version - no longer draft.
 *
 * Ian Walker.
 */

#ifndef __XUSBTUNER_H__
#define __XUSBTUNER_H__

/*****************************************************************************\
  Include dependencies - Version 1.
\*****************************************************************************/
/* Posix headers */
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif


/************       Definitions         ***********/


/* Tuner Mode Definitions */

/*
 * The tuner mode definitions are used to report or set 
 * the hardware mode of the USB Tuner device. The 
 * function xusb_tuner_get_modes returns a bitfield 
 * indicating which modes the tuner supports.
 */

/* Only one hardware mode is supported for the USB Tuner device
 * - a DVB terrestrial tuner. See section 2.1 above. */
#define XUSB_TUNER_MODE_TER_DVB_T       (0x40000000)

/* Tuner FEC Definitions */
/*
 * These definitions are used to report or set the 
 * Forward Error Correction settings of a USB Tuner device.
 */
#define XUSB_TUNER_FEC_1_2     (0x00000010)
#define XUSB_TUNER_FEC_2_3     (0x00000040)
#define XUSB_TUNER_FEC_3_4     (0x00000080)
#define XUSB_TUNER_FEC_5_6     (0x00000200)
#define XUSB_TUNER_FEC_7_8     (0x00000800)
#define XUSB_TUNER_FEC_AUTO    (0x80000000)

/* Tuner Modulation Definitions */
/*
 * These definitions are used to report or set
 * the modulation type of a USB Tuner device.
 */
/* QAM Modulations */
#define XUSB_TUNER_MODULATION_16_QAM     (0x00000002)
#define XUSB_TUNER_MODULATION_64_QAM     (0x00000008)
#define XUSB_TUNER_MODULATION_QAM_AUTO   (0x80000000)
/* PSK Modulations */
#define XUSB_TUNER_MODULATION_QPSK      (0x00000001)
#define XUSB_TUNER_MODULATION_QPSK_AUTO (0x80000000)

/* USB Tuner Event Definitions */
/* 
 * The USB Tuner event definitions are used to indicate 
 * changes to the tuner status. The client retrieves 
 * tuner events by calling the function xusb_tuner_get_events().
 */
/* XUSB_TUNER_EVENT_CARRIER_LOCKED
 * A signal above noise level has been detected.
 */
#define XUSB_TUNER_EVENT_CARRIER_LOCKED      (0x00000001)
/* XUSB_TUNER_EVENT_CARRIER_UNLOCKED
 * The carrier has been lost.
 */
#define XUSB_TUNER_EVENT_CARRIER_UNLOCKED    (0x00000002)
/* XUSB_TUNER_EVENT_DEMOD_LOCKED
 * The USB tuner demodulator has locked.
 */#define XUSB_TUNER_EVENT_DEMOD_LOCKED        (0x00000004)
/* XUSB_TUNER_EVENT_DEMOD_UNLOCKED
 * The USB tuner demodulator has lost lock.
 */
#define XUSB_TUNER_EVENT_DEMOD_UNLOCKED      (0x00000008)
/* XUSB_TUNER_EVENT_SYNC_LOCKED
 * The USB tuner has got sync lock. This is the final stage 
 * of tuning, so if sync lock has been achieved it indicates
 * that the tuning process was successful.
 */
#define XUSB_TUNER_EVENT_SYNC_LOCKED         (0x00000010)
/* XUSB_TUNER_EVENT_SYNC_UNLOCKED
 * The USB tuner has lost sync lock. 
 * This is defined by the relevant standard.
 */
#define XUSB_TUNER_EVENT_SYNC_UNLOCKED       (0x00000020)

/* USB Tuner Signal Status Definitions */

/* 
 * The USB tuner signal status definitions are used in the
 * XUSBTunerStatus structure to indicate the current state 
 * of the tuner/demodulator. The XUSBTunerStatus signalStatus 
 * structure member is a combination of the flags listed below
 */
/* The USB tuner has detected no carrier, but is still trying to tune. */
#define XUSB_TUNER_SIGNAL_NO_CARRIER   (0x00)
/* The USB tuner has detected a carrier. */
#define XUSB_TUNER_SIGNAL_CARRIER      (0x01)
/* The USB tuner is demodulating the signal. */
#define XUSB_TUNER_SIGNAL_DEMOD        (0x02)
/* The USB tuner has successfully acquired the signal. */
#define XUSB_TUNER_SIGNAL_SYNC         (0x04)

/* Tuner Bandwidth Definitions */
/* 
 * These definitions are used to set the bandwidth when tuning.
 */
#define XUSB_TUNER_BANDWIDTH_6_MHZ    (1)
#define XUSB_TUNER_BANDWIDTH_7_MHZ    (2)
#define XUSB_TUNER_BANDWIDTH_8_MHZ    (3)

/* Tuner Hierarchy Definitions */
/* 
 * These definitions are used to set the hierarchy 
 * when tuning. Only the HP bitstream is to be demodulated.
 */
#define XUSB_TUNER_HIERARCHY_NONE        (0)
#define XUSB_TUNER_HIERARCHY_1           (1)
#define XUSB_TUNER_HIERARCHY_2           (2)
#define XUSB_TUNER_HIERARCHY_4           (4)
#define XUSB_TUNER_HIERARCHY_AUTO      (255)

/* Tuner Guard Interval Definitions */
/* 
 * These definitions are used to set 
 * the guard interval when tuning.
 */
#define XUSB_TUNER_GUARD_INTERVAL_1_4         (1)
#define XUSB_TUNER_GUARD_INTERVAL_1_8         (2)
#define XUSB_TUNER_GUARD_INTERVAL_1_16        (3)
#define XUSB_TUNER_GUARD_INTERVAL_1_32        (4)
#define XUSB_TUNER_GUARD_INTERVAL_AUTO      (255)

/* Tuner Transmission Mode Definitions */
/* 
 * These definitions are used to set the carrier
 * transmission mode when tuning.
 */
#define XUSB_TUNER_TRANSMISSION_MODE_2K      (1)
#define XUSB_TUNER_TRANSMISSION_MODE_8K      (2)
#define XUSB_TUNER_TRANSMISSION_MODE_AUTO    (255)

/* Transmission Parameter Flags */
/*
 * These flags are used to indicate which members 
 * of the XUSBTunerTpsDVBT structure have been updated. 
 */
/* The constellation field in the XUSBTunerTpsDVBT structure is valid */
#define XUSB_TUNER_TPS_DVBT_CONSTELLATION_VALID             (0x01)
/* The hierarchy field in the XUSBTunerTpsDVBT structure is valid. */
#define XUSB_TUNER_TPS_DVBT_HIERARCHY_VALID                 (0x02)
/* The guardInterval field in the XUSBTunerTpsDVBT structure is valid. */
#define XUSB_TUNER_TPS_DVBT_GUARD_INTERVAL_VALID            (0x04)
/* The hpCodeRate field in the XUSBTunerTpsDVBT structure is valid. */
#define XUSB_TUNER_TPS_DVBT_HP_CODE_RATE_VALID              (0x08)
/* The lpCodeRate field in the XUSBTunerTpsDVBT structure is valid. */
#define XUSB_TUNER_TPS_DVBT_LP_CODE_RATE_VALID              (0x10)
/* The transmissionMode field in the XUSBTunerTpsDVBT structure is valid. */
#define XUSB_TUNER_TPS_DVBT_TRANSMISSION_MODE_VALID         (0x20)
/* The cellIdentification field in the XUSBTunerTpsDVBT structure is valid. */
#define XUSB_TUNER_TPS_DVBT_CELL_IDENT_VALID                (0x40)


/* Packet Alignment feature */
/* If the feature bit is set, the USB Tuner implementation may 
 * provide transport packets to the client within the 'chunk' 
 * structures which are not aligned and integral.
 */
#define XUSB_TUNER_FEATURE_PACKET_NON_ALIGN                    (0x01)

/* Capabilities Versions */
/*
 * The versions of capability structures available 
 * from the USB Tuner device are:
 */
#define XUSB_TUNER_CAP_V0                    (0x00000001)

/************       Structures          ***********/


/* XUSBTunerDeviceName */

/*
 * A structure used to identify the name of a USB tuner device.
 */
#define XUSB_TUNER_MAX_DEV_LENGTH	(64)
typedef struct
{
      char          *name;
      uint32_t      length;
} XUSBTunerDeviceName;

/* XUSBTunerModulation */
/* 
 * The XUSBTunerModulation structure contains the modulation
 * capabilities of a Tuner device as part of the function 
 * xusb_tuner_get_caps_ex().
 *
 * It is also used to set the modulation scheme used when tuning. 
 * When the structure is used in this way, only one of the members 
 * shall be set to a XUSB_TUNER_MODULATION_* definition and all 
 * other members shall be 0.
 * Only one of the members shall be set to a 
 * XUSB_TUNER_MODULATION_* value when this structure is used as 
 * part of the XUSBTunerTpsDVBT structure.
 */
typedef struct
{
    uint32_t    qam;
    uint32_t    psk;
    uint32_t    res1;
    uint32_t    res2;
} XUSBTunerModulation;

/* XUSBTunerCapsDVBT */
/*
 * The XUSBTunerCapsDVBT structure contains 
 * the capabilities of a USB DVB-T Tuner device. 
 */
typedef struct
{
    XUSBTunerModulation      modulations;  /* A structure containing supported modulations in bitfields.  */
    uint32_t                 frequencyMin;  /* Minimum frequency in kHz which can be tuned */
    uint32_t                 frequencyMax;  /* Maximum frequency in kHz which can be tuned */
    uint32_t                 codeRates;  /* A bitfield containing the supported code rates (FECs) for low and high priority bitstreams */
    uint32_t                 carrierLockTimeMax; /* The maximum time needed to achieve carrier lock in milliseconds */
    uint8_t                  signalStrengthMin; /* The minimum value that the signalStrength field in the TunerStatus struct shall reach */
    uint8_t                  signalStrengthMax; /* The maximum value that the signalStrength field in the TunerStatus struct shall reach */
} XUSBTunerCapsDVBT;

/* Struct XUSBTunerTuneDVBT */
/* 
 * The XUSBTunerTuneDVBT structure contains the 
 * tuning parameters required to tune a USB DVB-T Tuner device. 
 */
typedef struct
{
    XUSBTunerModulation    modulation; /* The modulation method */
    uint32_t               frequency; /* The frequency in kHz */
    uint32_t               codeRate; /* Code rate for the bitstream */
    uint8_t                bandwidth; /* The bandwidth of the signal to be received.  */
    uint8_t                hierarchy; /* Used to select the HP ?-value of the bitstream for hierarchical modulation */
    uint8_t                guardInterval; 
    uint8_t                transmissionMode; 
} XUSBTunerTuneDVBT;

/* XUSBTunerStatusDVBT */
/*
 * The XUSBTunerStatusDVBT structure contains 
 * the status of a USB DVB-T Tuner device.
 */
typedef struct
{
    XUSBTunerModulation    modulation;   /* Current modulation.  */
    uint32_t               frequency;   /* Current tuned frequency in kHz  */
    uint32_t               symbolRate;   /* Ignore. */
    uint32_t               codeRate;   /* Code rate for the HP bitstream */
    uint32_t               berWindow;   /* Bit Error Rate window. */
    uint32_t               berCount;   /* Bit Error Rate count */
    uint8_t                signalStrength;   /* Current Signal Strength.  */
    uint8_t                signalStatus;   /* Current signal status */
} XUSBTunerStatusDVBT;

/* XUSBTunerTpsDVBT */
/*
 * The XUSBTunerTpsDVBT structure contains the Transmission 
 * Parameter Signalling from a USB DVB-T Tuner device, 
 * as described in section 4.6 of ETSI EN 300 744. 
 * Only signalling parameters extracted from the DVB-T TPS 
 * carriers shall be reported in this structure.
 */
typedef struct
{
    uint8_t               validFlags;  /* A bitfield of XUSB_TUNER_TPS_VALID_* flags  */
    XUSBTunerModulation   constellation;  /* The modulation constellation used */
    uint8_t               hierarchy;  /* The alpha index for the modulation hierarchy */
    uint8_t               guardInterval;  /* The guard interval.  */
    uint32_t              hpCodeRate;  /* The error correction code rate for the high priority stream */
    uint32_t              lpCodeRate;  /* The error correction code rate for the low priority stream */
    uint8_t               transmissionMode;  /* The transmission mode.  */
    uint16_t              cellIdentification;  /* Cell identification number, in the range 0 - 65535 */
} XUSBTunerTpsDVBT;

/* XUSBTunerCapsEx Structure */
/* 
 * An XUSBTunerCapsEx structure is used to 
 * retrieve the capabilities of a USB Tuner device.
 */
typedef struct
{
    uint32_t    version;   /* Bitfield where one XUSB_TUNER_CAP_* named bit is set to indicate the capabilities structure to retrieve  */
    void        *capability;   /* Pointer to buffer containing the capability structure denoted by version member */
    uint32_t    capabilitySize;   /* Size of the buffer pointed to by the capability member */
} XUSBTunerCapsEx;

/* Struct XUSBTunerCapsV0 */
/* 
 * The XUSBTunerCapsV0 structure receives the 
 * capabilities of a USB Tuner device.
 */
typedef struct
{
    uint32_t    mode;
    union
    {
        XUSBTunerCapsDVBT        dvbt;
        uint8_t                  reserved[128];
    } u;
} XUSBTunerCapsV0;

/* Struct XUSBTunerTune */
/*
 * The XUSBTunerTune structure defines the tuning
 * parameters to use for the tuning process.
 */
typedef struct
{
    uint32_t mode;
    union
    {	
        XUSBTunerTuneDVBT        dvbt;
        uint8_t                  reserved[128];
    } u;
} XUSBTunerTune;

/* Struct XUSBTunerStatus */
/*
 * The XUSBTunerStatus structure receives 
 * the status of a USB Tuner device.
 */
typedef struct
{
    uint32_t mode;
    union
    {
        XUSBTunerStatusDVBT        dvbt;
        uint8_t                    reserved[128];
    } u;
} XUSBTunerStatus;

/* Struct XUSBTunerCnrCaps */
/*
 * The XUSBTunerCnrCaps structure receives the
 * CNR capabilities of a USB tuner device.
 */
typedef struct
{
    uint32_t                 cnrMin;   /* The minimum carrier/noise ratio reported by the demodulator */
    uint32_t                 cnrMax;   /* The maximum carrier/noise ratio reported by the demodulator */
    uint32_t                 cnrDelay;   /* The delay, in milliseconds, after the tuner indicates lock */
    uint8_t                  cnrSteps;   /* The size of the steps used in the cnrMin and cnrMax fields, and in the xusb_tuner_get_cnr() function. */
} XUSBTunerCnrCaps;

/* Struct XUSBTunerTps */
/*
 * The XUSBTunerTps structure receives the 
 * Transmission Parameter Signalling data as carried 
 * in the DVB-T transmission frame header, from the 
 * USB Tuner device.
 */
typedef struct
{
    uint32_t mode;
    union
    {
        XUSBTunerTpsDVBT           dvbt;
        uint8_t                    reserved[80];
    } u;
} XUSBTunerTps;

/* XUSBTunerChunkDescriptor */
/*
 * This structure describes a single block of TS packet
 * data to be transferred from the USB tuner to the Demux Chunk Input device.
 */
typedef struct
{
    uint32_t      length;
    uint8_t       *buffer;
} XUSBTunerChunkDescriptor;

/* Data transfer */
/* 
 * A callback function to perform the data transfer operation.
 */
typedef void (*USB_TUNER_DATA_XFER_FN)(int, uint32_t, uint32_t, XUSBTunerChunkDescriptor*);

/************       Prototypes          ***********/


int32_t xusb_tuner_initialise(const int priority);
void xusb_tuner_terminate(void);
void xusb_tuner_get_features(uint32_t *features);
int xusb_tuner_subscribe_events(int fd,
					 int eventMask);
int xusb_tuner_get_events	(int fd,
			 int *events);
int xusb_tuner_open(XUSBTunerDeviceName device);
int xusb_tuner_close(int fd);
int xusb_tuner_get_modes(int fd,
					uint32_t *modes);
int xusb_tuner_get_caps_ex_versions(int fd,
					uint32_t *versions);
int xusb_tuner_get_caps_ex(int      fd,
                      XUSBTunerCapsEx    *capability);    /* IW 24-06-2011 */
int xusb_tuner_tune(int fd, 
			 XUSBTunerTune *arg);
int xusb_tuner_get_status(int fd, 
			 XUSBTunerStatus *arg);
int    xusb_tuner_get_cnr_caps(int           fd,
                               XUSBTunerCnrCaps  *caps);
int xusb_tuner_get_cnr(int fd,
					uint16_t *cnr);
int xusb_tuner_get_tps(int fd,
					XUSBTunerTps  *arg);
int xusb_tuner_get_buffer_size(int       fd,
                               uint32_t *tsBufferSize);
int xusb_tuner_configure(int                     fd,
                         uint32_t                alignment,
                         void*                   tsBuffer,
                         USB_TUNER_DATA_XFER_FN  fn,
                         uint32_t*               jitter);
void xusb_tuner_transfer_complete(int     fd,
                            uint32_t  chunkListID);
void xusb_tuner_transfer_stop(int fd);


#ifdef __cplusplus 
} 
#endif

#endif    /* __XUSBTUNER_H__  */

