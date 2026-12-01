#include "atextedit.h"
#include <QKeyEvent>
#include <QTextCursor>
#include <QApplication>

#include "../Lib/alertsound.h"

ATextEdit::ATextEdit(QWidget *parent) :
    QPlainTextEdit(parent)
{
#ifdef QTBUG148651FIX
    // QTBUG-148651: the Qt patch in the qt-qwindows repository gives the line range of this object the fixed
    // calculation for blank lines.  Other objects keep Qt's calculation.
    setProperty("QTBUG148651Fix", true) ;
#endif
    setAutoHomeEnabled(true) ;
    setMouseEnabled(false) ;
}

void ATextEdit::setAutoHomeEnabled(bool state)
{
    autohomeenabled=state ;
}

void ATextEdit::setMouseEnabled(bool state)
{
    setAttribute(Qt::WA_TransparentForMouseEvents, !state) ;
}

void ATextEdit::keyPressEvent(QKeyEvent *event)
{
    bool allowed=true ;
    bool selected=false ;
    int key = event->key() ;

    // A read-only box moves its cursor with the arrow keys only when its text can be selected by the keyboard.
    // setReadOnly resets that setting, so it is set here, on the key press, rather than in the constructor.
    if ((textInteractionFlags() & Qt::TextSelectableByKeyboard)==0) {
        setTextInteractionFlags(textInteractionFlags() | Qt::TextSelectableByKeyboard) ;
    }

    QTextCursor cursor = this->textCursor() ;

    if (event->type() == QKeyEvent::KeyPress) {

        allowed = (key==Qt::Key_Left || key==Qt::Key_Right || key==Qt::Key_Up ||
                        key==Qt::Key_Down || key==Qt::Key_Home || key==Qt::Key_End ||
                        key==Qt::Key_Control || key==Qt::Key_Shift || key==Qt::Key_Alt ||
                        key==Qt::Key_PageDown || key==Qt::Key_PageUp) ;

        allowed |= event->matches(QKeySequence::Copy) ;
        allowed |= (key==Qt::Key_Delete && (event->modifiers()&Qt::ShiftModifier)!=0) ;

        // move the cursor down and home or up and home
        enum QTextCursor::MoveMode shifted = QTextCursor::MoveAnchor ;
        if ((event->modifiers()&Qt::ShiftModifier)!=0) shifted=QTextCursor::KeepAnchor ;
        if (autohomeenabled && (key==Qt::Key_Up || key==Qt::Key_Down || key==Qt::Key_PageDown || key==Qt::Key_PageUp)) {
            cursor.movePosition(QTextCursor::StartOfLine, shifted) ;
            this->setTextCursor(cursor) ;
        }

        // If the cursor start and end are not the same, there is a selection
        selected = (cursor.selectionStart() != cursor.selectionEnd()) ;

    }

    if (selected && !allowed) {
        play(Disabled) ;
        cursor.setPosition(cursor.selectionEnd()) ;
        this->setTextCursor(cursor) ;
    }

    QPlainTextEdit::keyPressEvent(event);
}
