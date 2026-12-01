#include "atextedit.h"
#include <QKeyEvent>
#include <QTextCursor>
#include <QApplication>

#include "../Lib/alertsound.h"

#ifdef QTBUG148651FIX
#include <QAccessible>
#include <QAccessibleWidget>
#include <QAccessibleTextInterface>
#include <QAccessibleEditableTextInterface>
#include <QTextBlock>
#include <QTextBoundaryFinder>
#include <QTextCursor>
#include <QTextDocument>
#include <QDebug>

// QTBUG-148651.  Qt's own accessible interface for a plain text edit gives a blank line an empty text range, and a screen
// reader (through a braille display) then shows the text of the line before it.  An ATextEdit is given its own accessible
// interface here.  It answers the text and editing queries from the text edit's document, and does not ask Qt for its own
// interface (asking for it while the factory is running corrupts Qt's accessibility cache).  A blank line's text is its line
// break, the one character "\n", so the blank line has text of its own.
namespace {

// A piece of text, with its range in the document
struct Span
{
    QString text ;
    int start ;
    int end ;
} ;

class BlankLineText : public QAccessibleTextInterface, public QAccessibleEditableTextInterface
{
public:
    explicit BlankLineText(ATextEdit *e) : edit(e) {}

    // The number of characters in the text (the document's end character is not part of it)
    int length() const { return edit->document()->characterCount() - 1 ; }

    // The character at a position, with a paragraph separator given as a line break
    QString charAt(int position) const
    {
        QChar c = edit->document()->characterAt(position) ;
        return (c==QChar::ParagraphSeparator) ? QStringLiteral("\n") : QString(c) ;
    }

    // The span of a line (a paragraph).  A blank line's text is its line break, when the text has one at its position.  The
    // last blank line has no character after it, so the break before it is used.
    Span lineSpan(const QTextBlock &block) const
    {
        int len = length() ;
        if (block.length()<=1) {
            int pos = block.position() ;
            if (pos < len) return Span{QStringLiteral("\n"), pos, pos+1} ;
            if (pos > 0) return Span{QStringLiteral("\n"), pos-1, pos} ;
            return Span{QString(), pos, pos} ;
        }
        return Span{block.text(), block.position(), block.position() + block.length() - 1} ;
    }

    // The span at an offset (dir 0), or the one before it (dir -1) or after it (dir +1), for a boundary type
    Span spanAt(int offset, QAccessible::TextBoundaryType boundary, int dir) const
    {
        int len = length() ;
        offset = qBound(0, offset, len) ;
        const Span none{QString(), offset, offset} ;

        if (boundary==QAccessible::CharBoundary) {
            int at = (dir==0) ? offset : (dir<0 ? offset-1 : offset+1) ;
            if (at<0 || at>=len) return none ;
            return Span{charAt(at), at, at+1} ;
        }

        if (boundary==QAccessible::LineBoundary || boundary==QAccessible::ParagraphBoundary) {
            QTextBlock block = edit->document()->findBlock(offset) ;
            if (block.isValid() && dir<0) block = block.previous() ;
            if (block.isValid() && dir>0) block = block.next() ;
            if (!block.isValid()) return none ;
            return lineSpan(block) ;
        }

        if (boundary==QAccessible::WordBoundary || boundary==QAccessible::SentenceBoundary) {
            // Words and sentences are found within a block, which is the text the offset is in
            QTextBlock block = edit->document()->findBlock(offset) ;
            if (!block.isValid()) return none ;
            QString text = block.text() ;
            int first = block.position() ;
            int rel = qBound(0, offset - first, text.length()) ;

            QTextBoundaryFinder finder(boundary==QAccessible::WordBoundary ? QTextBoundaryFinder::Word : QTextBoundaryFinder::Sentence,
                                       text) ;
            QList<int> cuts ;
            cuts << 0 ;
            while (finder.toNextBoundary() != -1) cuts << finder.position() ;
            if (cuts.last() != text.length()) cuts << text.length() ;

            int units = cuts.size() - 1 ;
            if (units<=0) return none ;
            int index = 0 ;
            while (index < units-1 && rel >= cuts[index+1]) index++ ;
            index += dir ;
            if (index<0 || index>=units) return none ;
            return Span{text.mid(cuts[index], cuts[index+1] - cuts[index]), first + cuts[index], first + cuts[index+1]} ;
        }

        return none ;
    }

    // QAccessibleTextInterface
    void selection(int selectionIndex, int *startOffset, int *endOffset) const override
    {
        QTextCursor c = edit->textCursor() ;
        if (selectionIndex==0 && c.hasSelection()) {
            *startOffset = c.selectionStart() ;
            *endOffset = c.selectionEnd() ;
        } else {
            *startOffset = 0 ;
            *endOffset = 0 ;
        }
    }
    int selectionCount() const override { return edit->textCursor().hasSelection() ? 1 : 0 ; }
    void addSelection(int startOffset, int endOffset) override { setSelection(0, startOffset, endOffset) ; }
    void removeSelection(int selectionIndex) override
    {
        if (selectionIndex!=0) return ;
        QTextCursor c = edit->textCursor() ;
        c.clearSelection() ;
        edit->setTextCursor(c) ;
    }
    void setSelection(int selectionIndex, int startOffset, int endOffset) override
    {
        if (selectionIndex!=0) return ;
        QTextCursor c(edit->document()) ;
        c.setPosition(qBound(0, startOffset, length())) ;
        c.setPosition(qBound(0, endOffset, length()), QTextCursor::KeepAnchor) ;
        edit->setTextCursor(c) ;
    }
    int cursorPosition() const override
    {
        int p = edit->textCursor().position() ;
        qDebug() << "QTBUG148651: cursorPosition ->" << p ;
        return p ;
    }
    void setCursorPosition(int position) override
    {
        QTextCursor c = edit->textCursor() ;
        c.setPosition(qBound(0, position, length())) ;
        edit->setTextCursor(c) ;
    }
    QString text(int startOffset, int endOffset) const override
    {
        QString t = edit->toPlainText().mid(startOffset, endOffset - startOffset) ;
        QString shown = t ;
        shown.replace(QLatin1Char('\n'), QStringLiteral("\\n")) ;
        qDebug().noquote() << "QTBUG148651: text" << startOffset << endOffset << "->'" << shown << "'" ;
        return t ;
    }
    QString textBeforeOffset(int offset, QAccessible::TextBoundaryType boundaryType, int *startOffset, int *endOffset) const override
    {
        Span s = spanAt(offset, boundaryType, -1) ;
        *startOffset = s.start ;
        *endOffset = s.end ;
        traceSpan("textBeforeOffset", offset, boundaryType, s) ;
        return s.text ;
    }
    QString textAfterOffset(int offset, QAccessible::TextBoundaryType boundaryType, int *startOffset, int *endOffset) const override
    {
        Span s = spanAt(offset, boundaryType, +1) ;
        *startOffset = s.start ;
        *endOffset = s.end ;
        traceSpan("textAfterOffset", offset, boundaryType, s) ;
        return s.text ;
    }
    QString textAtOffset(int offset, QAccessible::TextBoundaryType boundaryType, int *startOffset, int *endOffset) const override
    {
        Span s = spanAt(offset, boundaryType, 0) ;
        *startOffset = s.start ;
        *endOffset = s.end ;
        traceSpan("textAtOffset", offset, boundaryType, s) ;
        return s.text ;
    }

    // Trace output for the debugger (QTBUG148651): the queries Windows makes, and the answers given
    static void traceSpan(const char *query, int offset, QAccessible::TextBoundaryType boundary, const Span &s)
    {
        QString shown = s.text ;
        shown.replace(QLatin1Char('\n'), QStringLiteral("\\n")) ;
        qDebug().noquote() << "QTBUG148651:" << query << "boundary" << (int)boundary << "offset" << offset
                           << "->" << s.start << s.end << "'" << shown << "'" ;
    }
    int characterCount() const override
    {
        qDebug() << "QTBUG148651: characterCount ->" << length() ;
        return length() ;
    }
    QRect characterRect(int offset) const override
    {
        QTextCursor c(edit->document()) ;
        c.setPosition(qBound(0, offset, length())) ;
        QRect r = edit->cursorRect(c) ;
        qDebug() << "QTBUG148651: characterRect offset" << offset << "->" << r ;
        return QRect(edit->viewport()->mapToGlobal(r.topLeft()), r.size()) ;
    }
    int offsetAtPoint(const QPoint &point) const override
    {
        int o = edit->cursorForPosition(edit->viewport()->mapFromGlobal(point)).position() ;
        qDebug() << "QTBUG148651: offsetAtPoint" << point << "->" << o ;
        return o ;
    }
    void scrollToSubstring(int startIndex, int endIndex) override
    {
        QTextCursor c(edit->document()) ;
        c.setPosition(qBound(0, startIndex, length())) ;
        c.setPosition(qBound(0, endIndex, length()), QTextCursor::KeepAnchor) ;
        edit->setTextCursor(c) ;
        edit->ensureCursorVisible() ;
    }
    QString attributes(int offset, int *startOffset, int *endOffset) const override
    {
        *startOffset = offset ;
        *endOffset = offset ;
        return QString() ;
    }

    // QAccessibleEditableTextInterface
    void deleteText(int startOffset, int endOffset) override
    {
        QTextCursor c(edit->document()) ;
        c.setPosition(qBound(0, startOffset, length())) ;
        c.setPosition(qBound(0, endOffset, length()), QTextCursor::KeepAnchor) ;
        c.removeSelectedText() ;
    }
    void insertText(int offset, const QString &text) override
    {
        QTextCursor c(edit->document()) ;
        c.setPosition(qBound(0, offset, length())) ;
        c.insertText(text) ;
    }
    void replaceText(int startOffset, int endOffset, const QString &text) override
    {
        deleteText(startOffset, endOffset) ;
        insertText(startOffset, text) ;
    }

private:
    ATextEdit *edit ;
};

// The accessible interface of an ATextEdit: a multi-line editable text, whose text queries are answered by BlankLineText
class BlankLineAccessible : public QAccessibleWidget
{
public:
    explicit BlankLineAccessible(ATextEdit *edit)
        : QAccessibleWidget(edit, QAccessible::EditableText), textiface(edit), editor(edit) {}

    void *interface_cast(QAccessible::InterfaceType t) override
    {
        qDebug() << "QTBUG148651: interface_cast" << (int)t ;
        if (t==QAccessible::TextInterface) return static_cast<QAccessibleTextInterface *>(&textiface) ;
        if (t==QAccessible::EditableTextInterface) return static_cast<QAccessibleEditableTextInterface *>(&textiface) ;
        return QAccessibleWidget::interface_cast(t) ;
    }

    QString text(QAccessible::Text t) const override
    {
        if (t==QAccessible::Value) return editor->toPlainText() ;
        return QAccessibleWidget::text(t) ;
    }

    QAccessible::State state() const override
    {
        QAccessible::State s = QAccessibleWidget::state() ;
        s.multiLine = true ;
        s.readOnly = editor->isReadOnly() ;
        return s ;
    }

private:
    BlankLineText textiface ;
    ATextEdit *editor ;
};

// The factory: every ATextEdit gets BlankLineAccessible.  Nothing here asks Qt for another interface of the same object.
QAccessibleInterface *blankLineFactory(const QString &, QObject *object)
{
    ATextEdit *edit = qobject_cast<ATextEdit *>(object) ;
    qDebug() << "QTBUG148651: factory called for" << object->metaObject()->className() << "is ATextEdit:" << (edit!=nullptr) ;
    return edit ? new BlankLineAccessible(edit) : nullptr ;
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
