#include "PdfExporter.h"

#include <QAbstractTextDocumentLayout>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QIODevice>
#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPrinter>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFormat>

#include <cmath>

namespace {

// Marginea de pe toate cele patru părți ale foii, în milimetri.
constexpr double kMarginMm = 20.0;

// Titlurile de capitol (<h2>) nu trebuie să rămână singure la baza unei pagini. QTextDocument nu are
// „păstrează cu următorul”, deci mutăm titlul la pagina următoare dacă paragraful de după el începe acolo.
void keepHeadingsWithNext(QTextDocument &document, qreal pageHeight)
{
    for (QTextBlock block = document.begin(); block.isValid(); block = block.next()) {
        const QTextBlock next = block.next();
        if (block.blockFormat().headingLevel() == 0 || !next.isValid()) {
            continue;
        }
        // pageCount() așază tot documentul, deci pozițiile de mai jos sunt la zi.
        document.pageCount();
        QAbstractTextDocumentLayout *layout = document.documentLayout();
        const int headingPage = static_cast<int>(std::floor(layout->blockBoundingRect(block).top() / pageHeight));
        const int nextPage = static_cast<int>(std::floor(layout->blockBoundingRect(next).top() / pageHeight));
        if (nextPage != headingPage) {
            QTextBlockFormat format = block.blockFormat();
            format.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
            QTextCursor(block).setBlockFormat(format);
        }
    }
}

} // namespace

bool PdfExporter::write(const QString &html, const QString &path)
{
    // Deschidem fișierul întâi, ca să aflăm dacă se poate scrie. Dacă nu, nu mai încercăm nimic.
    QFile probe(path);
    if (!probe.open(QIODevice::WriteOnly)) {
        return false;
    }
    probe.close();

    // QPrinter în format PDF: „tipărirea" scrie paginile în fișierul ales, nu la o imprimantă.
    // Pagina întreagă, cu margini de 20 mm pe toate părțile. Originea pictorului e colțul foii,
    // deci aplicăm marginea noi, când mutăm desenul.
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageMargins(QMarginsF(kMarginMm, kMarginMm, kMarginMm, kMarginMm), QPageLayout::Millimeter);
    printer.setFullPage(true);

    // Zona în care se scrie text, în pixeli ai imprimantei: foaia întreagă minus 20 mm pe fiecare parte.
    // Cu setFullPage(true), paintRectPixels întoarce foaia întreagă, deci scădem marginea noi.
    const qreal marginPx = kMarginMm / 25.4 * printer.resolution();
    const QRectF area = QRectF(printer.pageLayout().fullRectPixels(printer.resolution()))
                            .adjusted(marginPx, marginPx, -marginPx, -marginPx);

    // QTextDocument aranjează textul în rânduri și pagini, după HTML și CSS, pe lățimea zonei.
    QTextDocument document;
    document.setDocumentMargin(0);
    // Dimensiunile fontului se calculează pentru imprimantă, nu pentru ecran. Fără asta, textul
    // ar fi așezat la altă scară decât se desenează.
    document.documentLayout()->setPaintDevice(&printer);
    document.setHtml(html);
    document.setPageSize(area.size());
    keepHeadingsWithNext(document, area.height());

    QPainter painter;
    if (!painter.begin(&printer)) {
        return false;
    }
    const int pages = document.pageCount();
    for (int page = 0; page < pages; ++page) {
        if (page > 0) {
            printer.newPage();
        }
        // Pagina k a documentului începe la y = k * înălțimea zonei. O mutăm în zona de scris.
        const qreal top = page * area.height();
        painter.save();
        painter.translate(area.x(), area.y() - top);
        document.drawContents(&painter, QRectF(0, top, area.width(), area.height()));
        painter.restore();

        // Numărul paginii, în marginea de jos, aliniat la dreapta.
        QFont numberFont;
        numberFont.setPointSize(9);
        painter.save();
        painter.translate(area.x(), area.y());
        painter.setFont(numberFont);
        painter.drawText(QRectF(0, area.height() + marginPx * 0.25, area.width(), marginPx * 0.5),
                         Qt::AlignRight | Qt::AlignVCenter, QString::number(page + 1));
        painter.restore();
    }
    painter.end();

    // QPrinter nu spune dacă a reușit. Un fișier gol înseamnă că scrierea a eșuat.
    return QFileInfo(path).size() > 0;
}
