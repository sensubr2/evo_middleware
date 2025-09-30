/*
 * Copyright Synamedia, All rights reserved
 */

#include "TestIntentServiceView.h"

#include <QRect>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonDocument>
#include <QJsonArray>
#include "cmaflogger.h"
#include "Intent.h"

namespace cmaf
{

TestIntentServiceView::TestIntentServiceView(const QString& canonicalId)
{
    Q_UNUSED(canonicalId);
    qDebug() << "TestIntentServiceView::TestIntentServiceView getting constructed here ";
}

TestIntentServiceView::~TestIntentServiceView()
{
    qDebug() << "TestIntentServiceView::~TestIntentServiceView: terminating ";
    destroy();
}

void TestIntentServiceView::create()
{
    qWarning()<<"TestIntentServiceView :: CREate called... but it is empty!";

}

void TestIntentServiceView::destroy()
{
    qDebug()<<"asking TestIntentServiceView ";

}

void TestIntentServiceView::show()
{
    qDebug()<<"TestIntentServiceView show view called";
}

void TestIntentServiceView::hide()
{
    qDebug()<<"TestIntentServiceView hide view called";
}

void TestIntentServiceView::unhandledBackKeySlot()
{
    QKeyEvent back(QEvent::KeyPress, Qt::Key_Back, Qt::NoModifier);
    qDebug() << "TestIntentServiceView:is raising back key.";
    m_keyController->keyPressEvent(&back);
}

void TestIntentServiceView::setKeyController(KeyController *controller)
{
    m_keyController = controller;
}

} // namespace cmaf
