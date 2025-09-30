/*
 * Copyright Synamedia, All rights reserved
 */

#ifndef DOWNLOAD_PROGRESS_H
#define DOWNLOAD_PROGRESS_H

#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QFrame>
#include <QTimer>

#include "cmaf/WidgetBasedView.h"

class DownloadProgressView : public cmaf::WidgetBasedView
{
    Q_OBJECT

private:

    QFrame *m_CentralFrame;
    QVBoxLayout *m_FrameVerticalLayout;
    QLabel *m_WelcomeLabel;
    QLabel *m_PackageIdLabel;
    QProgressBar *m_DownloadProgressBar;
    QHBoxLayout *m_ViewHorizontalLayout;

public:
    DownloadProgressView();
    ~DownloadProgressView();

    /*******************************************************************************
    *  Function Name : setUpUI
    ******************************************************************************/
    /*!
    *  \brief      This API is used to create UI for App
    ******************************************************************************/
    void setUpUI();

    /*******************************************************************************
    *  Function Name : updateProgress
    ******************************************************************************/
    /*!
    *  \brief      This API is used to update UI
    *  \param[In]  package id and download percent to update
    ******************************************************************************/
    void updateProgress(const QString &packageId,const int & downloadPercent);

};

#endif // DOWNLOAD_PROGRESS_H

