/*
 * Copyright Synamedia, All rights reserved
 */

#include "DownloadProgressView.h"
#include "DownloadProgressDefines.h"

#include <QDebug>
#include <QString>
#include <QRect>
#include <QSize>
#include <QPoint>
#include <QJsonDocument>
#include <QJsonObject>

using namespace cmaf;

//
// DownloadProgressView
//

DownloadProgressView::DownloadProgressView()
    : WidgetBasedView()
{
    qDebug() << "DownloadProgressView";

    setUpUI();
}

DownloadProgressView::~DownloadProgressView()
{
    qDebug() << Q_FUNC_INFO << "Destroying progressview ";
}

void DownloadProgressView::setUpUI()
{
    this->showFullScreen();
    this->setStyleSheet("background: black");
    m_ViewHorizontalLayout = new QHBoxLayout(this);
    m_CentralFrame = new QFrame(this);
    m_CentralFrame->setObjectName(QStringLiteral("m_CentralFrame"));
    m_CentralFrame->move(this->geometry().center()-QPoint(m_CentralFrame->width()/2,m_CentralFrame->height()/2));
    qDebug()<<this->geometry().center()-QPoint(m_CentralFrame->width()/2,m_CentralFrame->height()/2);

    m_CentralFrame->setObjectName("frame");
    m_CentralFrame->setStyleSheet("#frame{background: lightblue}");
    m_CentralFrame->setMinimumWidth(this->width()/2);
    m_CentralFrame->setMaximumWidth(this->width()/2);
    m_CentralFrame->setMinimumHeight(this->height()/4);
    m_CentralFrame->setMaximumHeight(this->height()/4);

    m_FrameVerticalLayout = new QVBoxLayout(m_CentralFrame);
    m_FrameVerticalLayout->setSpacing(6);
    m_FrameVerticalLayout->setContentsMargins(11, 11, 11, 11);
    m_FrameVerticalLayout->setObjectName(QStringLiteral("m_FrameVerticalLayout"));

    m_WelcomeLabel = new QLabel(m_CentralFrame);
    m_WelcomeLabel->setObjectName(QStringLiteral("m_WelcomeLabel"));
    m_WelcomeLabel->setAlignment(Qt::AlignCenter);
    m_WelcomeLabel->setStyleSheet("#m_WelcomeLabel{background: lightblue; font-size: 20px}");
    m_WelcomeLabel->setText(DownloadProgress::DOWNLOAD_SERVICE_WELCOME_MESSAGE);
    m_FrameVerticalLayout->addWidget(m_WelcomeLabel);

    m_PackageIdLabel = new QLabel(m_CentralFrame);
    m_PackageIdLabel->setObjectName(QStringLiteral("m_PackageIdLabel"));
    m_PackageIdLabel->setAlignment(Qt::AlignCenter);
    m_PackageIdLabel->setStyleSheet("#m_PackageIdLabel{background: lightblue; font-size: 20px}");
    m_FrameVerticalLayout->addWidget(m_PackageIdLabel);

    m_DownloadProgressBar = new QProgressBar(m_CentralFrame);
    m_DownloadProgressBar->setObjectName(QStringLiteral("m_DownloadProgressBar"));
    m_DownloadProgressBar->setValue(0);

    m_FrameVerticalLayout->addWidget(m_DownloadProgressBar);
    m_ViewHorizontalLayout->addWidget(m_CentralFrame);
}

void DownloadProgressView::updateProgress(const QString &packageId, const int & downloadPercent)
{
    m_PackageIdLabel->setText(packageId);
    m_DownloadProgressBar->setValue(downloadPercent);
    m_CentralFrame->repaint();
}

