#ifndef _QGFX_KEYBOARD_H_
#define _QGFX_KEYBOARD_H_

#ifndef ENABLE_QT5
#include <QObject>
#include <QEvent>
#endif /* !ENABLE_QT5 */

QT_BEGIN_HEADER
QT_BEGIN_NAMESPACE

class EvoKeyEventHandler : public QObject
{
    Q_OBJECT
public:
    static EvoKeyEventHandler& getInstance();
    Q_SIGNAL void sendKeyEvent(Qt::Key key, int unicode, QEvent::Type type,  Qt::KeyboardModifiers modifiers);

private:
    Q_SLOT void receiveKeyEvent(Qt::Key key, int unicode, QEvent::Type type,  Qt::KeyboardModifiers modifiers);
    EvoKeyEventHandler();
    virtual ~EvoKeyEventHandler();
};


QT_END_NAMESPACE
QT_END_HEADER

#endif /* _QGFX_KEYBOARD_H_ */
