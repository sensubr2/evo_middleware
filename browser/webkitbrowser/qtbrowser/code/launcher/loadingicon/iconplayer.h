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
*  File Name           :  iconplayer.h
*  Author              :  prashanth
*
*  Description         :  Qt loading icon Widget
*
******************************************************************************/
#ifndef _ICONPLAYER_H_
#define _ICONPLAYER_H_

#include <QWidget>

QT_BEGIN_NAMESPACE
class QLabel;
class QMovie;

QT_END_NAMESPACE

class IconPlayer : public QWidget
{
public:
    IconPlayer(QWidget *iconPlayerParent);
    static IconPlayer* getInstance();
    
    void start(QRect);
    void stop();

private:
    void create();
    
    QLabel *m_movieLabel;
    QMovie *m_movie;
};

#endif /* _ICONPLAYER_H_ */
