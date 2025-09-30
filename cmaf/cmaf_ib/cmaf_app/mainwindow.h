/*
 * Copyright Synamedia, All rights reserved
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "KeyController.h"


namespace Ui {
class MainWindow;
}
namespace cmaf {
class Cmaf;
}
class MainWindow : public QMainWindow, public cmaf::KeyController
{
    Q_OBJECT
public:
    explicit MainWindow(cmaf::Cmaf *cmaf, QWidget *parent = 0);
    ~MainWindow();

private:
    void keyPressEvent(QKeyEvent *event);
    void keyReleaseEvent(QKeyEvent *event);

private:
    Ui::MainWindow *ui;
    cmaf::Cmaf *m_cmaf;
};

#endif // MAINWINDOW_H
