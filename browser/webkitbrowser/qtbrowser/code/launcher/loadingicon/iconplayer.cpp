/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  icon player class
*  File Name           :  iconplayer.cpp
*  Author              :  prashanth
*
*  Description         :  Qt loading icon Widget
*
******************************************************************************/
#ifdef ENABLE_QT5
#include <QtWidgets>
#else
#include <QtGui>
#endif /* ENABLE_QT5 */
#include "wkcommon.h"
#include "browserapplication.h"
#include "iconplayer.h"

#define ANIMATION_ICON_SIZE_WIDTH_HEIGHT  88

IconPlayer::IconPlayer(QWidget *iconPlayerParent)
    : QWidget(iconPlayerParent)
    , m_movieLabel(0)
    , m_movie(0)
{
    m_movieLabel = new QLabel(this);
    m_movie = new QMovie(this);

    create();

    if(m_movie)
       m_movie->setFileName(BrowserConfig::shared().getProgressIconUrl());
}

IconPlayer* IconPlayer::getInstance()
{
    return BrowserApplication::getInstance()->viewManager()->getProgressIcon();
}

void IconPlayer::start(QRect screenSize)
{
    m_movieLabel->setGeometry(QRect((screenSize.width()/2)-ANIMATION_ICON_SIZE_WIDTH_HEIGHT/2
                                    ,(screenSize.height()/2) - ANIMATION_ICON_SIZE_WIDTH_HEIGHT/2
                                    , ANIMATION_ICON_SIZE_WIDTH_HEIGHT
                                    , ANIMATION_ICON_SIZE_WIDTH_HEIGHT));
    m_movie->start();
    m_movieLabel->show();
    show();
}

void IconPlayer::stop()
{
    m_movie->stop();
    m_movieLabel->hide();
    hide();
}

void IconPlayer::create()
{
    Q_INIT_RESOURCE(icons);

    m_movie->setCacheMode(QMovie::CacheAll);
    m_movieLabel->setAlignment(Qt::AlignCenter);
    m_movieLabel->setStyleSheet(QLatin1String("QLabel { background-color : transparent; }"));
    m_movieLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_movieLabel->setMovie(m_movie);
    //m_movieLabel->setText(QString("Loading..."));
}

