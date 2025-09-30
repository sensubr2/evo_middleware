/* Copyright (c) 2019 Synamedia and/or its affiliates.
 *
 * PROPRIETARY AND CONFIDENTIAL -ALL USE MUST BE LICENSED
 *
 * The code, technical concepts, all information contained herein and related
 * documentation are the property of, proprietary to and are vested in Synamedia
 * Technology, Inc. and/or its affiliated entities, ("Synamedia") under various
   laws including copyright, international treaties, patent, trade secret and/or
 * contract. Any copying, dissemination, reverse engineering, disclosure or
 * other use of the material contained herein without an express license from
 * Synamedia is prohibited and, among other legal consequences, constitutes an
 * infringement of the intellectual property and the proprietary rights of
 * Synamedia.All use of the material herein must be in strict accordance with
 * the terms of the license you have entered into with Synamedia.
 */
#ifndef CONVIVANETWORKREPLYHANDLER_H_
#define CONVIVANETWORKREPLYHANDLER_H_

#include <QObject>
#include <QNetworkReply>
#include <QTimer>

#include "ConvivaPlatformIntegration.h"

extern "C" {
#include "ccl.h"
}

class ConvivaNetworkReplyHandler : public QObject {
  Q_OBJECT

public:
  ConvivaNetworkReplyHandler(QNetworkReply* reply, const int timeout,
                   ccl_http_callback func)
                   : QObject(reply), m_reply(reply), m_callbackFunc(func) {
      Q_ASSERT(reply);

      if (reply && reply->isRunning()) {
        m_convivaReplyTimeoutTimer.setSingleShot(true);
        m_convivaReplyTimeoutTimer.start(timeout);
        connect(reply, SIGNAL(finished()), this, SLOT(onJSONUploadFinishedSlot()));
        connect(&m_convivaReplyTimeoutTimer, SIGNAL(timeout()), this,
                                            SLOT(handleResponseTimeoutSlot()));
        }
  }

  static void set(QNetworkReply* reply, const int timeout, ccl_http_callback func) {
      new ConvivaNetworkReplyHandler(reply, timeout, func);
  }

  /**
  *This signal is emitted when the server response does not come in the defined
  * value. and will be used to abort the request.
  */
private slots:
  void handleResponseTimeoutSlot(void) {
      qDebug() <<Q_FUNC_INFO <<QDateTime::currentDateTime();

      if (NULL != m_reply) {
          // Cancel the request and callback Conviva with CCL_ERROR when timeout is
          // reached.
          if (m_reply->isRunning()) {
              void *httpData = m_reply->property("data").value<void *>();
              qDebug() << Q_FUNC_INFO << "timeout happened so aborting the reply";
              disconnect(m_reply, SIGNAL(finished()), this,
                                              SLOT(onJSONUploadFinishedSlot()));
              m_reply->abort();
              m_reply->deleteLater();
              m_reply = NULL;
              if (NULL != m_callbackFunc && NULL != httpData) {
                  qDebug() << Q_FUNC_INFO << "Notifying Conviva about the error";
                  const char *error = "timeout is reached cancelling the request";
                  m_callbackFunc(CCL_ERROR, httpData, error,
                            (unsigned int) strlen(error));
              }
          }
      }
      qDebug() << Q_FUNC_INFO << "deleting this";
      deleteLater();
  }

  /**
  * This signal is emitted whenever a pending network reply is finished.
  * The reply parameter will contain a pointer to the reply that has just
  * finished.
  */
  void onJSONUploadFinishedSlot(void) {
      qDebug() <<Q_FUNC_INFO <<QDateTime::currentDateTime();
      void *httpData = m_reply->property("data").value<void *>();

      QString data = (QString) m_reply->readAll();
      qDebug() << Q_FUNC_INFO <<"Response after Conviva report " << data;

      //Stop the ReplyTimeout timer since reply is received.
      m_convivaReplyTimeoutTimer.stop();

      switch (m_reply->error())
      {
          case QNetworkReply::NoError:
          {
              qDebug() << Q_FUNC_INFO <<"NO ERROR" << endl;
              if (NULL != m_callbackFunc && NULL != httpData)
                  m_callbackFunc(CCL_SUCCESS, httpData, data.toUtf8().data(),
                                         strlen(data.toUtf8().data()));
              break;
          }
          default:
          {
              qDebug() << Q_FUNC_INFO <<"Error occured: " << m_reply->error() << " : "
                                       << m_reply->errorString();
              if (NULL != m_callbackFunc && NULL != httpData)
                  m_callbackFunc(CCL_ERROR, httpData, data.toUtf8().data(),
                                             strlen(data.toUtf8().data()));
              break;
          }
      }
      disconnect(m_reply, SIGNAL(finished()), this, SLOT(onJSONUploadFinishedSlot()));
      m_reply->deleteLater();
      m_reply = NULL;
      deleteLater();
  }

private:
  QNetworkReply *m_reply;
  ccl_http_callback m_callbackFunc;
  QTimer m_convivaReplyTimeoutTimer;
};

#endif /*CONVIVANETWORKREPLYHANDLER_H_*/
