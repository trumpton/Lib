#include "atextedit.h"
#include <QKeyEvent>
#include <QTextCursor>
#include <QApplication>

#include "../Lib/alertsound.h"

#ifdef QTBUG148651FIX
#include <QAccessible>
#include <QAccessibleInterface>
#include <QAccessibleTextInterface>
#include <QTextBlock>
#include <QTextDocument>

// QTBUG-148651.  Qt's own text interface gives a blank line an empty range, and the screen reader then shows the text of the
// line before it.  The workaround wraps the interface of every ATextEdit.  Every call is passed on to Qt's interface, except
// the text of a blank line: that is its line break, the one character "\n", so the blank line has text of its own.
namespace {

// Set while Qt's own interface for an ATextEdit is being made, so that the factory does not wrap that one as well
bool makingQtInterface = false ;

class BlankLineText : public QAccessibleTextInterface
{
public:
    BlankLineText(QAccessibleTextInterface *inner, QPlainTextEdit *edit) : inner(inner), edit(edit) {}

    void selection(int selectionIndex, int *startOffset, int *endOffset) const override
        { inner->selection(selectionIndex, startOffset, endOffset) ; }
    int selectionCount() const override { return inner->selectionCount() ; }
    void addSelection(int startOffset, int endOffset) override { inner->addSelection(startOffset, endOffset) ; }
    void removeSelection(int selectionIndex) override { inner->removeSelection(selectionIndex) ; }
    void setSelection(int selectionIndex, int startOffset, int endOffset) override
        { inner->setSelection(selectionIndex, startOffset, endOffset) ; }
    int cursorPosition() const override { return inner->cursorPosition() ; }
    void setCursorPosition(int position) override { inner->setCursorPosition(position) ; }
    QString text(int startOffset, int endOffset) const override { return inner->text(startOffset, endOffset) ; }
    QString textBeforeOffset(int offset, QAccessible::TextBoundaryType boundaryType, int *startOffset, int *endOffset) const override
        { return inner->textBeforeOffset(offset, boundaryType, startOffset, endOffset) ; }
    QString textAfterOffset(int offset, QAccessible::TextBoundaryType boundaryType, int *startOffset, int *endOffset) const override
        { return inner->textAfterOffset(offset, boundaryType, startOffset, endOffset) ; }

    QString textAtOffset(int offset, QAccessible::TextBoundaryType boundaryType, int *startOffset, int *endOffset) const override
    {
        if (boundaryType==QAccessible::LineBoundary) {
            QTextDocument *doc = edit->document() ;
            QTextBlock block = doc->findBlock(offset) ;
            if (block.isValid() && block.length()<=1) {
                // A blank line.  Its line break is the character at its position, if the text has one there.  The last
                // blank line has no character after it, so the break before it is used.
                int position = block.position() ;
                int textLength = doc->characterCount() - 1 ;
                int start = -1 ;
                if (position < textLength) start = position ;
                else if (position > 0) start = position - 1 ;
                if (start>=0) {
                    *startOffset = start ;
                    *endOffset = start + 1 ;
                    return QStringLiteral("\n") ;
                }
            }
        }
        return inner->textAtOffset(offset, boundaryType, startOffset, endOffset) ;
    }

    int characterCount() const override { return inner->characterCount() ; }
    QRect characterRect(int offset) const override { return inner->characterRect(offset) ; }
    int offsetAtPoint(const QPoint &point) const override { return inner->offsetAtPoint(point) ; }
    void scrollToSubstring(int startIndex, int endIndex) override { inner->scrollToSubstring(startIndex, endIndex) ; }
    QString attributes(int offset, int *startOffset, int *endOffset) const override
        { return inner->attributes(offset, startOffset, endOffset) ; }

private:
    QAccessibleTextInterface *inner ;
    QPlainTextEdit *edit ;
};

// The accessible interface of an ATextEdit: Qt's own interface, with the text interface replaced by BlankLineText
class BlankLineAccessible : public QAccessibleInterface
{
public:
    BlankLineAccessible(QAccessibleInterface *inner, QPlainTextEdit *edit) : inner(inner), textiface(inner->textInterface(), edit) {}

    bool isValid() const override { return inner->isValid() ; }
    QObject *object() const override { return inner->object() ; }
    QWindow *window() const override { return inner->window() ; }
    QList<QPair<QAccessibleInterface *, QAccessible::Relation>> relations(QAccessible::Relation match) const override
        { return inner->relations(match) ; }
    QAccessibleInterface *focusChild() const override { return inner->focusChild() ; }
    QAccessibleInterface *childAt(int x, int y) const override { return inner->childAt(x, y) ; }
    QAccessibleInterface *parent() const override { return inner->parent() ; }
    QAccessibleInterface *child(int index) const override { return inner->child(index) ; }
    int childCount() const override { return inner->childCount() ; }
    int indexOfChild(const QAccessibleInterface *child) const override { return inner->indexOfChild(child) ; }
    QString text(QAccessible::Text t) const override { return inner->text(t) ; }
    void setText(QAccessible::Text t, const QString &value) override { inner->setText(t, value) ; }
    QRect rect() const override { return inner->rect() ; }
    QAccessible::Role role() const override { return inner->role() ; }
    QAccessible::State state() const override { return inner->state() ; }
    QColor foregroundColor() const override { return inner->foregroundColor() ; }
    QColor backgroundColor() const override { return inner->backgroundColor() ; }

    void *interface_cast(QAccessible::InterfaceType t) override
    {
        if (t==QAccessible::TextInterface) return static_cast<QAccessibleTextInterface *>(&textiface) ;
        return inner->interface_cast(t) ;
    }

private:
    QAccessibleInterface *inner ;
    BlankLineText textiface ;
};

// Wraps the interface of an ATextEdit.  The interface Qt makes for the same object is asked for with the factory switched off.
QAccessibleInterface *blankLineFactory(const QString &, QObject *object)
{
    if (makingQtInterface) return nullptr ;
    ATextEdit *edit = qobject_cast<ATextEdit *>(object) ;
    if (!edit) return nullptr ;
    makingQtInterface = true ;
    QAccessibleInterface *inner = QAccessible::queryAccessibleInterface(edit) ;
    makingQtInterface = false ;
    if (!inner || !inner->textInterface()) return nullptr ;
    return new BlankLineAccessible(inner, edit) ;
}

}
#endif

ATextEdit::ATextEdit(QWidget *parent) :
    QPlainTextEdit(parent)
{
#ifdef QTBUG148651FIX
    static bool factoryInstalled = false ;
    if (!factoryInstalled) {
        factoryInstalled = true ;
        QAccessible::installFactory(blankLineFactory) ;
    }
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
