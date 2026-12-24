#ifndef VARIABLEHIGHLIGHTER_H
#define VARIABLEHIGHLIGHTER_H

#include <QSyntaxHighlighter>
#include <QTextCharFormat>

class QTextDocument;

// Colorează variabilele {{NUME}} dintr-un document, ca să se vadă în editor. Moștenește QSyntaxHighlighter:
// clasa de bază cheamă highlightBlock() pentru fiecare paragraf, iar noi spunem ce porțiuni colorăm.
class VariableHighlighter : public QSyntaxHighlighter
{
public:
    // Documentul devine părintele highlighter-ului, deci highlighter-ul se șterge odată cu el.
    explicit VariableHighlighter(QTextDocument *document);

protected:
    void highlightBlock(const QString &text) override;

private:
    QTextCharFormat variableFormat;  // culoarea și grosimea variabilelor
};

#endif // VARIABLEHIGHLIGHTER_H
