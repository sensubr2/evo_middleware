#ifndef GENERICDATASOURCE_H
#define GENERICDATASOURCE_H

#include "DataSource.h"
#include "DataRequest.h"

class GenericDataSource : public cmaf::DataSource
{
public:
    GenericDataSource();

    virtual void onCreateRequest();
    virtual void onReadRequest(const cmaf::DataRequest& request);
    virtual void onUpdateRequest();
    virtual void onDeleteRequest();
};

#endif // GENERICDATASOURCE_H
