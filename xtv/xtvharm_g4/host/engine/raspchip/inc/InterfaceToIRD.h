/*//General definitions ////////////////////////*/
typedef enum
{
	XTVHCOM_SUCCESS = 0,  				/* success								*/
	XTVHCOM_FAILURE,					/* general failure						*/
	XTVHCOM_INCORRECT_STATUS
	/* Add more error return codes here, as needed. */
} XTVHCOM_STATUS;

#define MULTIPLE_RECORDING_ADD_TUNER_MESSAGE	165

/*Functions (IRD ACTIONS) /////////////////////////////////////*/
XTVHCOM_STATUS XTVHCOM_SetIRDEvents(RASP_EVENT EventStructure[32]);
XTVHCOM_STATUS XTVHCOM_SetIRDMultipleRecordingEvents(MULTIPLE_RASP_INF *multipleRaspInf/*, int howManyRecords*/);
XTVHCOM_STATUS XTVHCOM_IRDWaikeUp(RASP_EVENT EventStructure[32]);

