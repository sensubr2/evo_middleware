/*
 * Copyright Synamedia, All rights reserved
 */

#include "EvoJvmView.h"

#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonDocument>
#include <QJsonArray>

#include "cmaflogger.h"
#include "Intent.h"


static const QString ACTION_SHOW = "SHOW";
static const QString ACTION_HIDE = "HIDE";
static const QString ACTION_LOAD = "LOAD";
static const QString ACTION_DESTROY = "DESTROY";
static const QString STATUS_OK = "OK";
static const QString PROVIDER_SUCCESS = "Success";
static const QString VALIDATION_FAIL = "Provider Validation Fail";
static const QString REMOTE_FAIL = "Remote Validaion Fail";

namespace cmaf_evo_jvm
{

const QString middlewareDbusName="cisco.evo";
const QString middlewareDbusPath= "/cisco/evo";

EvoJvmView::EvoJvmView(const QString& canonicalId):
    m_url(),
    m_canonicalId(canonicalId),
    m_intent(),
    m_evojvmviewInterface(NULL)
{
    qDebug() << "EvoJvmView::EvoJvmView getting constructed here ";
    m_dbusIface = QDBusConnection::sessionBus().interface();
    connect(m_dbusIface, SIGNAL(serviceOwnerChanged(const QString&, const QString&, const QString&)), this,
                         SLOT(serviceOwnerChangedSlot(const QString&,const QString&,const QString&)) );
    m_evoengineUp = false;
}

EvoJvmView::~EvoJvmView()
{
    qDebug() << "EvoJvmView::~EvoJvmView: terminating ";
    if(m_evojvmviewInterface) {
        destroy();
        disconnect(m_evojvmviewInterface, SIGNAL(unhandledBackKey(const QString&)),this,
                                          SLOT(unhandledBackKeySlot(const QString&)));
        disconnect(m_evojvmviewInterface, SIGNAL(actionStatus(const QString&, const QString&)),this,
                                          SLOT(actionStatusSlot(const QString&, const QString&)));
        delete m_evojvmviewInterface;
        m_evojvmviewInterface = NULL;
    }
    disconnect(m_dbusIface, SIGNAL(serviceOwnerChanged(const QString&, const QString&, const QString&)), this,
                            SLOT(serviceOwnerChangedSlot(const QString&,const QString&,const QString&)) );
}

void EvoJvmView::create()
{
    qDebug() << "EvoJvmView::create";
    m_evojvmviewInterface = new CiscoEvoJvmInterface(middlewareDbusName, middlewareDbusPath, QDBusConnection::sessionBus(), this);

    if(NULL != m_evojvmviewInterface) {
        qDebug() << "printpaths ----- CiscoEvoJvmViewInterface constructed with : service: "
                 << m_evojvmviewInterface->service() << "; path : "<< m_evojvmviewInterface->path() << "; interface : "
                 << m_evojvmviewInterface->interface()<< " ; isvalid : " << m_evojvmviewInterface->isValid();
    }
    else {
        qDebug()<< "CiscoEvoJvmViewInterface creation failed";
    }
    connect(m_evojvmviewInterface, SIGNAL(unhandledBackKey(const QString&)),this,
                                      SLOT(unhandledBackKeySlot(const QString&)));
    connect(m_evojvmviewInterface, SIGNAL(actionStatus(const QString&, const QString&)),this,
                                      SLOT(actionStatusSlot(const QString&, const QString&)));
    qDebug()<<"asking Evo-middleware process to load the app for cid: "<< m_canonicalId;

    if(m_evojvmviewInterface->isValid())
    {
        m_evoengineUp = true;
        if(!m_url.isEmpty())
            loadUrl(m_url);
    }
    else
    {
        qWarning()<<"Evo-middleware interface not Valid !";
    }
}


void EvoJvmView::destroy()
{
    qDebug()<<"asking Evo-middleware process  to destroy view for cid:"<< m_canonicalId;

    if(!m_evoengineUp)
    {
        qWarning()<<"Dropping call to destroy with cid"<< m_canonicalId <<" as Evo-middleware process not on DBus!";
        return;
    }

    m_evojvmviewInterface->destroy();
}


void EvoJvmView::show()
{
    qDebug()<<"asking Evo-middleware process to show view for cid:"<< m_canonicalId;

    if(!m_evoengineUp)
    {
        qWarning()<<"Dropping call to show with cid: "<< m_canonicalId <<" as Evo-middleware process not on DBus!";
        return;
    }

    m_evojvmviewInterface->show();
}

void EvoJvmView::hide()
{
    qDebug()<<"asking middleware process to hide view for cid:"<< m_canonicalId;

    if(!m_evoengineUp)
    {
        qWarning()<<"Dropping call to hide with cid"<< m_canonicalId <<" as middleware Process not on DBus!";
        return;
    }
    m_evojvmviewInterface->hide();
    m_url = "";
}

void EvoJvmView::unhandledBackKeySlot(const QString keycode)
{
    qDebug() <<"EvoJvmview::unhandledBackKeySlot for cid:"<< m_canonicalId <<" is emitting back key (KeyCode:" << keycode << ")";
    postIntentSuccess(keycode);
}

void EvoJvmView::actionStatusSlot(const QString& action,const QString& status) {
    qDebug() << "EvoJvmView::actionStatusSlot : action : " << action << " status : " << status;
    QString responseToQML = "{\"action\":\""+ action + "\",\"status\":\"" + status +"\"}";

    if((0 == action.compare(ACTION_HIDE)) || (0 == action.compare(ACTION_DESTROY))) {
        return;
    }
    if(0 == status.compare(STATUS_OK)) {
        postIntentSuccess(responseToQML);
    }
    else {
        qWarning() << " EvoJvmView::actionStatusSlot " << action << " returned " << status;
        postIntentFailure(responseToQML);
    }
}

void EvoJvmView::serviceOwnerChangedSlot(const QString& serviceName, const QString& oldOwner, const QString& newOwner)
{
    Q_UNUSED(oldOwner);

    if( ! QString::compare(serviceName,middlewareDbusName,Qt::CaseInsensitive))
    {
        if(newOwner.isEmpty())
        {
            m_evoengineUp = false;
            qWarning()<<"middleware Process left DBus! can't control evojvm views anymore !";
        }
        else
        {
            m_evoengineUp = true;
            qDebug()<<"middleware Process back on DBus !";
        }
    }
}

void EvoJvmView::setKeyController(KeyController *controller)
{
    m_keyController = controller;
}

bool EvoJvmView::handleIntent(cmaf::Intent intent)
{
    qDebug()<<"EvoJvmView::handleIntent : asking middleware process to handle intent for cid:"<< m_canonicalId;

    QJsonParseError err;
    QJsonDocument jsonData = QJsonDocument::fromJson(intent.getIntentData().toLatin1(), &err);
    QString url = NULL;
    if(intent.isValid()) {
        m_intent = intent;
    }
    if (err.error == QJsonParseError::NoError)
    {
        QVariantMap parsedJson = jsonData.object().toVariantMap();
        qDebug() << "EvoJvmView::handleIntent : asking evolution jvm engine to  process to load url";
        if (parsedJson.contains("uri"))
        {
            url = parsedJson.value("uri").toString();
            qDebug() << "EvoJvmView::handleIntent :asking evolution jvm engine process to load url:"<< url <<" for cid:"<< m_canonicalId;
            loadUrl(url);
            return true;
        }
        else {
            qDebug() << "no url found in : " << intent.getIntentData();
            postIntentFailure(VALIDATION_FAIL);
        }
    }
    else
    {
        qDebug() << "EvoJvmView::handleIntent : intent json parse error";
        postIntentFailure(VALIDATION_FAIL);
    }

    return false;
}


void EvoJvmView::loadUrl(QString url){
    qDebug()<<"EvoJvmView::loadUrl ";
    if(!m_evoengineUp) {
        qWarning()<<"Dropping call; as middleware Process not on DBus!";
        postIntentFailure(REMOTE_FAIL);
        return;
    }
    if(!url.isEmpty())
    {
        if(m_url == url) {
            qWarning()<<"Dropping call; as the load of this URL :\"" << url << "\" was already sent to middlware process!";
            return;
        }
        else if(!m_url.isEmpty()){
            m_evojvmviewInterface->destroy();
        }
        qDebug()<<"EvoJvmView::loadUrl : asking middleware process to Load The Url:"<< url;
        m_url= url;
        if(true == m_evojvmviewInterface->load(url)) {
            qDebug() << "EvoJvmView::loadUrl:::  returned true; waiting for LOAD action signal";
        }
        else {
            qWarning() << " m_evojvmviewInterface->load(url) returned false";
            postIntentFailure(VALIDATION_FAIL);
        }
    }
    else {
        qDebug() << "EvoJvmView::loadUrl : failed: NO URL";
        postIntentFailure(VALIDATION_FAIL);
    }
}

void EvoJvmView::raiseBackKey(){
    QKeyEvent back(QEvent::KeyPress, Qt::Key_Back, Qt::NoModifier);
    m_keyController->keyPressEvent(&back);
}

void EvoJvmView::postIntentFailure(const QString& error){
    if(!m_intent.getClientFullyQualifiedName().isEmpty()) {
        qDebug() << " calling  m_intent.postFailure";
        m_intent.postFailure(error);
    }
    else {
        qDebug() << "EvoJvmView::loadUrl:::  m_intent is not Valid";
    }
}

void EvoJvmView::postIntentSuccess(const QString& msg){
    if(!m_intent.getClientFullyQualifiedName().isEmpty()) {
        qDebug() << " calling  m_intent.postResult";
        m_intent.postResult(msg);
    }
    else {
        qWarning() << "EvoJvmView::actionStatusSlot:::  m_intent is not Valid";
    }
}
} // namespace cmaf_evo_jvm
