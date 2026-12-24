#include "PdfExporter.h"

#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QPrinter>
#include <QTextDocument>

bool PdfExporter::write(const QString &html, const QString &path)
{
    // Deschidem fișierul întâi, ca să aflăm dacă se poate scrie. Dacă nu, nu mai încercăm nimic.
    QFile probe(path);
    if (!probe.open(QIODevice::WriteOnly)) {
        return false;
    }
    probe.close();

    // QTextDocument aranjează textul în rânduri și pagini, după HTML și CSS.
    QTextDocument document;
    document.setHtml(html);

    // QPrinter în format PDF: „tipărirea" scrie paginile în fișierul ales, nu la o imprimantă.
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    printer.setPageSize(QPageSize(QPageSize::A4));
    // QTextDocument::print() adaugă singur o margine internă de aproximativ 2 cm pe fiecare parte.
    // Marginea din QPrinter se adaugă la ea, deci 5 mm aici dau 25 mm în total pe fiecare parte.
    printer.setPageMargins(QMarginsF(5, 5, 5, 5), QPageLayout::Millimeter);
    document.print(&printer);

    // QPrinter nu spune dacă a reușit. Un fișier gol înseamnă că scrierea a eșuat.
    return QFileInfo(path).size() > 0;
}
