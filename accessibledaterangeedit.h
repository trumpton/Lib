#ifndef ACCESSIBLEDATERANGEEDIT_H
#define ACCESSIBLEDATERANGEEDIT_H

#include <QLineEdit>
#include <QDateTime>
#include <QKeyEvent>
#include <QFocusEvent>

class AccessibleDateRangeEdit : public QLineEdit
{

    Q_OBJECT

private:
    int pos ;
    bool dateonly ;                 // A date only (no time, no duration), kept as the UTC midnight of its day
    int monthdelta ;
    QDateTime datetime ;
    int duration ;
    QString datetext, durationtext ;
    QString dateprefix, dateformat, format ;
    void keyPressEvent(QKeyEvent *event) ;
    void focusInEvent(QFocusEvent *event) ;
    void updateDateText() ;

public:
    explicit AccessibleDateRangeEdit(QWidget *parent = 0);
    void setDateTime(QDateTime newdatetime, int dur=-1) ;
    void setDateOnly(bool on) ;      // Shows a date only (day, month, year) and gives its UTC midnight; on: no time and no duration
    void setRange(QDateTime& from, QDateTime& to) ;
    int getDuration() ;
    QDateTime& getDateTime() ;

public: signals:
     void valueChanged(QDateTime datetime, int duration);

public slots:

};

#endif // ACCESSIBLEDATERANGEEDIT_H
