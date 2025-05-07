
#ifndef __CA_PURCHASE_API_H__
#define __CA_PURCHASE_API_H__


#include "CATypes.h"

//purchasing related types
typedef struct{
	CA_BYTE* data;
	CA_UINT32 data_len;
}CA_PRIVATE_DATA;

typedef enum{
	eISTAT_ALLOWED,
	eISTAT_DENIED,
	eISTAT_CLEAR,
	eISTAT_UNKNOWN
} CA_ITEM_STATUS ;

typedef CA_INT32 (*fItemStatus)(CA_ITEM_STATUS status, void* cb_data);

typedef enum{
	 ePO_ONLINE,
	 ePO_TOKEN,
	 ePO_CREDIT
}CA_PO_TAG;

typedef struct{
	CA_PO_TAG tag; 
	CA_UINT32 price;
	CA_UINT32 currency;
	CA_UINT32 balance;
	CA_UINT32 description_len;
	CA_BYTE* description;

}CA_PURCHASE_OPTION;

typedef CA_INT32 (*fPurchaseOption)(CA_PURCHASE_OPTION* options,CA_UINT16 num_of_opt, void* cb_data);

typedef enum{
	 ePR_SENT,
	 ePR_NETWORK_PROBLEM,
	 ePR_BAD_STRUCTURE
}CA_PR_STATUS;

typedef CA_INT32 (*fPurchaseRequestStatus)(CA_PR_STATUS pr_status, void* cb_data);



CA_STATUS CA_SetRuleTable(CAHANDLE handle, CA_BYTE* data , CA_UINT32 data_len );


CA_STATUS CA_SetExpirationThreshold(CA_BYTE threshold_in_percents); 

CA_STATUS CA_GetPurchaseInfo(CAHANDLE handle,
		CA_PRIVATE_DATA ca_private_data, //retrieved from the ESG private data element
		fPurchaseOption callback,
		void* cb_data
	);  

CA_STATUS CA_SendPurchaseRequest(CAHANDLE handle,
		CA_PRIVATE_DATA ca_private_data, //retrieved from the ESG private data element
		CA_PO_TAG tag,
		CA_UINT16 quantity, 
		fPurchaseRequestStatus callback,
		void* cb_data
	);  


	CA_STATUS CA_GetItemStatus(CAHANDLE handle,
		CA_PRIVATE_DATA ca_private_data, //retrieved from the ESG private data element
		fItemStatus callback,
		void* cb_data
	);   
#endif //__CA_PURCHASE_API_H__