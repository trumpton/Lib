#ifndef ATEXTEDIT_H
#define ATEXTEDIT_H

// QTBUG-148651: Qt's Windows UI Automation gives the line at a blank line the wrong range, so a screen reader (NVDA, through a
// braille display) shows the line before it.  The fix is a patch to Qt's source (the qt-qwindows repository, patches/), used when this
// define is set: ATextEdit then sets the property the patch looks for.  Comment out the define below to build without it.
#define QTBUG148651FIX

#include <QPlainTextEdit>

class ATextEdit : public QPlainTextEdit
{
    Q_OBJECT
public:
    explicit ATextEdit(QWidget *parent = 0);
    void setAutoHomeEnabled(bool state) ;
    void setMouseEnabled(bool state) ;


private:
    bool autohomeenabled, mouseenabled ;
    void keyPressEvent(QKeyEvent *event) ;

signals:

public slots:

};

#endif // ATEXTEDIT_H
