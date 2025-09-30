
#ifndef _PAN_DYNAMIC_DM_H
#define _PAN_DYNAMIC_DM_H






/**********************************************************************/
/*this struct holds the fields of different possible data model items:*/
/*params, obkects, numberParams, samplers*/

#define DM_FLAG_ACCESS_READ 1U
#define DM_FLAG_ACCESS_WRITE 2U
#define DM_FLAG_NOTIFICATION_SUPPORTED 4U
#define DM_FLAG_FORCED_INFORM 8U

typedef enum DataModelItemType_Tag {
    DM_UNDEFINED,
    DM_PARAM,
    DM_OBJECT,
    DM_NUMBER_PARAM,
} DataModelItemType_t; 

typedef struct DataModelItem_Tag{
    char* name;
    PAN_PARAM param;
    uint32_t instanceResolverIdx;
    DataModelItemType_t type;
    uint8_t dmFlags;
} DataModelItem_t; 

/************************************************************
PAN_DM_Init() - call this function in order to initialize 
the data model: open data model file, read total amount of items, 
read all the items into appropriate arrays.
Calling this function is necessary in order to use the data model.
************************************************************/
SYSTEM_STATUS PAN_DM_Init(void);
/**************************************************************
getTotalItemsNum() - returns the sum of data model Items.
Should be called only after the data model 
was initialized with PAN_DM_Init() call.
 *************************************************************/
int getTotalItemsNum(void);
/************************************************************
getNextDataModelItem() - iterates over the array of dmItems 
built with the CSV file input and returns the next record 
each time called. When reaches the end of the array, returns NULL
*************************************************************/
DataModelItem_t* getNextDataModelItem(void);
/*****************************************************************
PAN_DM_Term() - frees memory occupied by the arrays holding 
the dynamic data model.
 ****************************************************************/
void PAN_DM_Term(void);

#endif /* #ifndef _PAN_DYNAMIC_DM_H_ */
