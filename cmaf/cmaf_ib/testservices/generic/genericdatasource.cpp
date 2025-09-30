#include "genericdatasource.h"

#include <QDebug>

GenericDataSource::GenericDataSource()
    : cmaf::DataSource()
{
}

void GenericDataSource::onCreateRequest()
{
    qDebug() << "GenericDataSource::onCreateRequest() NOT IMPLEMENTED YET";
}

void GenericDataSource::onReadRequest(const cmaf::DataRequest& request)
{
    qDebug() << "GenericDataSource::onReadRequest" << request;
    request.postResult("{ \"data\" : \"value\" }");
}

void GenericDataSource::onUpdateRequest()
{
    qDebug() << "GenericDataSource::onUpdateRequest() NOT IMPLEMENTED YET";
}

void GenericDataSource::onDeleteRequest()
{
    qDebug() << "GenericDataSource::onDeleteRequest() NOT IMPLEMENTED YET";
}
