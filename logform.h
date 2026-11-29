#ifndef LOGFORM_H
#define LOGFORM_H

#include <QDialog>
#include <QPointer>
#include <QString>

class QTimer ;

namespace Ui {
class LogForm;
}

// The log, shown as it is written: while the form is open, new entries are added as they happen.  The log itself is kept by
// addLog and getLog (supportfunctions.h), one for each program that runs, so the window shows the entries of its own program.
class LogForm : public QDialog
{
    Q_OBJECT

public:
    explicit LogForm(QWidget *parent = 0);
    ~LogForm();
    void setText(QString& text) ;

private slots:
    void refreshLog() ;

private:
    Ui::LogForm *ui;
    QTimer *timer ;
    QString shown ;             // the text the log shows now, so that a change is only looked for when it is there
};

// The log in a window of its own (not a child of the program's window, so it is not closed with it).  Created when it is first
// shown, and brought to the front when it is already open.  The program's log window is held by the caller in window.
void showLogWindow(QPointer<LogForm> &window) ;

// Closes the log window if it is open.  A program closes it when it closes, or the program would keep running.
void closeLogWindow(QPointer<LogForm> &window) ;

#endif // LOGFORM_H
