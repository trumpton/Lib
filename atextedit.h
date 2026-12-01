#ifndef ATEXTEDIT_H
#define ATEXTEDIT_H

// QTBUG-148651: Qt gives a blank line in a text edit an empty text range, so a screen reader (NVDA, through a braille display)
// shows the text of the line before it.  The workaround in atextedit.cpp is built while QTBUG148651FIX is defined here.
// Comment out the define below to build without it.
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
