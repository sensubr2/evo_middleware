/****************************************************************************/
/* N3T309.H                                                                 */
/* --------                                                                 */
/* iVerifier Interactive Application API                                    */
/* All functions and data types in this file are intended to support        */
/* N3-T309 interface between the Verifier and interactive applications.     */
/*                                                                          */
/****************************************************************************/


#ifndef H_N3T309
#define H_N3T309


/********************************************************************************/
/*                          iVideoguard Configuration                           */
/********************************************************************************/

/* Define list of functionality.. */
enum
{
	IVG_CA_FOR_ITV_SUPPORT = 1,
	IVG_INDIVIDUALIZATION_SUPPORT,
	IVG_STORE_AND_FORWARD_SUPPORT
};

/* Define property values.. */
#define IVG_SUPPORTED     0x01
#define IVG_NOT_SUPPORTED 0x00

/* Called to query set of iVideoguard functionality supported.. */
int iVG_GetIvgCapabilities (int property_id, int *property_value_length, 
						 unsigned char *property_value);

/********************************************************************************/
/*                            CA for ITV API                                    */
/********************************************************************************/

/* List of events */
#define IVG_EV_CA_STATUS 0x200

/* List of properties for iVG_GetCaProperties and iVG_GetPurchaseInfo routines */
enum
{
  IVG_CA_STATUS,
  IVG_SERVICE_REFERENCE,
  IVG_STREAM_REFERENCE,
  IVG_IS_SERVICE_AUTHORIZED,
  IVG_IS_CARD_PROBLEM,
  IVG_IS_RATING_LIMIT_EXCEEDED,
  IVG_IS_PURCHASE_INFO_AVAILABLE,
  IVG_NUM_PURCHASE_OPTIONS,
  IVG_PURCHASE_STATUS,
  IVG_IS_CREDIT_LIMIT_EXCEEDED,
  IVG_IS_SPENDING_LIMIT_EXCEEDED,
  IVG_PRICE
};

/* IVG_CA_STATUS values */
enum
{
  IVG_CA_ACCESS_ALLOWED,
  IVG_CA_ACCESS_NOT_ALLOWED,
  IVG_CA_NEGOTIABLE_ACCESS
};

/* IVG_IS_SERVICE_AUTHORIZED values */
enum
{
  IVG_AUTHORIZED_SERVICE,
  IVG_NOT_AUTHORIZED_SERVICE
};

/* IVG_IS_CARD_PROBLEM values */
enum
{
  IVG_CARD_OK,
  IVG_CARD_REMOVED,
  IVG_CARD_INITIALIZING,
  IVG_WRONG_CARD,
  IVG_CARD_FAILED
};

/* IVG_IS_RATING_LIMIT_EXCEEDED values */
enum
{
  IVG_NO_LIMIT_PROBLEM,
  IVG_RATING_LIMIT_EXCEEDED
};

/* IVG_IS_PURCHASE_INFO_AVAILABLE values */
enum
{
  IVG_NO_PURCHASE_INFO,
  IVG_PURCHASE_INFO_AVAILABLE
};

int iVG_GetCaProperties (unsigned long request_handle,
                         int property_id,
                         int *property_value_length,
                         unsigned char *property_value);

int iVG_GetAllCaStatuses (int *num_ca_events);

int iVG_QueryCaCondition (unsigned char	*ca_data,
                          unsigned char *ca_data_id,
                          unsigned char *service_ref,
                          unsigned long *request_handle,
                          unsigned char *auxiliary_data);

/********************************************************************************/
/*                            Limits API                                        */
/********************************************************************************/

#define IVG_OVERRIDE      1
#define IVG_NOT_OVERRIDE  0

int iVG_OverrideLimits (unsigned char *pin_code,
                        unsigned char override);

/********************************************************************************/
/*                            Purchase API                                      */
/********************************************************************************/

/* purchase_info action values */
enum
{
  IVG_PAY_PER_VIEW,
  IVG_PAY_PER_USE
};

/* purchase_response values */
enum
{
  IVG_PURCHASE_SUCCESS,
  IVG_PURCHASE_FAIL
};


int iVG_GetPurchaseInfo (unsigned long *request_handle,
                         int           option_num,
                         int           property_id,
                         int           *property_value_length,
                         unsigned char *property_value);

int iVG_PurchaseRequest (unsigned long *request_handle,
                         int           option_num,
                         unsigned char *purchase_info,
                         unsigned char *purchase_response);


/********************************************************************************/
/*                            Individualization API                             */
/********************************************************************************/

/* Define pre-defined properties.. */
enum
{
	IVG_PROPERTY_CARD_ID = 1,
	IVG_PROPERTY_SUBSCRIBER_ID,
	IVG_PROPERTY_ZIPCODE,
	IVG_PROPERTY_COUNTRY_CODE,
	IVG_PROPERTY_REGION_BITS,
	IVG_PROPERTY_RATING_LEVEL
};

/* To query the application profile in the STB.. */
int iVG_GetUserProfile (unsigned char *application_permission,
                        int           property_id,
                        int           *property_value_length,
                        unsigned char *property_value);


/********************************************************************************/
/*                         Return Status Codes                                  */
/********************************************************************************/

enum
{
	IVG_STATUS_OK = 0,
	IVG_STATUS_ACTION_FAILED,
	IVG_STATUS_INVALID_PARAMETERS,
	IVG_STATUS_INSUFFICIENT_BUFFER_SIZE,
	IVG_STATUS_ACCESS_DENIED,
	IVG_STATUS_INFO_NOT_AVAILABLE,
    IVG_STATUS_INVALID_PIN
};

/********************************************************************************/

#endif    /* #ifndef H_N3T309 */

