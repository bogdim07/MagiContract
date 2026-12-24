#include "VariableHighlighter.h"

#include "core/TemplateEngine.h"

#include <QColor>
#include <QFont>
#include <QRegularExpression>

VariableHighlighter::VariableHighlighter(QTextDocument *document)
    : QSyntaxHighlighter(document)
{
    variableFormat.setForeground(QColor(QStringLiteral("#0b5394")));
    variableFormat.setFontWeight(QFont::Bold);
}

void VariableHighlighter::highlightBlock(const QString &text)
{
    // Pentru fiecare variabilă din paragraful curent, setFormat colorează intervalul ei.
    // Textul nu se schimbă, se schimbă doar cum arată.
    QRegularExpressionMatchIterator it = TemplateEngine::variablePattern().globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        setFormat(match.capturedStart(), match.capturedLength(), variableFormat);
    }
}
