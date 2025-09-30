#ifndef IBDATAPROVIDER_H
#define IBDATAPROVIDER_H

#include "DataSource.h"
#include <QTimer>

namespace cmaf {
class UserInterfaceInfo;
class IUserInterfaceManager;
class DataRequest;
}

class IbDataSource : public cmaf::DataSource
{
    Q_OBJECT

public:
    Q_INVOKABLE IbDataSource();
    Q_INVOKABLE IbDataSource(const IbDataSource &proxy);
    virtual ~IbDataSource();

    virtual void onReadRequest(const cmaf::DataRequest& request);
    virtual void onCreateRequest() {};
    virtual void onUpdateRequest() {};
    virtual void onDeleteRequest() {};

private slots:
    void notify();

private:
    QTimer m_notification_timer;
};

#endif // IBDATAPROVIDER_H
