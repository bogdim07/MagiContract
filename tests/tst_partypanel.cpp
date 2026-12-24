#include "core/Party.h"
#include "core/PartyFile.h"
#include "ui/PartyPanel.h"

#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>

// Panoul părților, fără ecran (offscreen). Testele apelează direct metodele, fără dialoguri.

// Pune un text într-o celulă a tabelului, ca utilizatorul să fi scris acolo.
static void setCell(QTableWidget *table, int row, int column, const QString &text)
{
    table->setItem(row, column, new QTableWidgetItem(text));
}

class TstPartyPanel : public QObject
{
    Q_OBJECT
private slots:
    void createdPartyIsListedAndOpened();
    void parcelsAreSavedAndTotalIsShownAfterReopening();
    void parcelWithoutValidAreaIsRejected();
    void actNeedsTypeNumberAndDate();
    void companyShowsCompanyFieldsOnly();
};

void TstPartyPanel::createdPartyIsListedAndOpened()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    PartyPanel panel;
    panel.setFolder(dir.path());
    QVERIFY(panel.createParty(QStringLiteral("Ion Popescu"), PartyKind::Persoana));

    QListWidget *list = panel.findChild<QListWidget *>(QStringLiteral("partyList"));
    QVERIFY(list);
    QCOMPARE(list->count(), 1);
    QCOMPARE(list->item(0)->text(), QStringLiteral("Ion Popescu (persoană)"));
    QVERIFY(QFileInfo::exists(panel.currentPath()));
    QCOMPARE(panel.findChild<QLineEdit *>(QStringLiteral("partyNameEdit"))->text(), QStringLiteral("Ion Popescu"));
}

void TstPartyPanel::parcelsAreSavedAndTotalIsShownAfterReopening()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    PartyPanel panel;
    panel.setFolder(dir.path());
    QVERIFY(panel.createParty(QStringLiteral("Ion Popescu"), PartyKind::Persoana));
    const QString path = panel.currentPath();

    QTableWidget *parcels = panel.findChild<QTableWidget *>(QStringLiteral("parcelsTable"));
    QVERIFY(parcels);
    parcels->setRowCount(2);
    setCell(parcels, 0, 0, QStringLiteral("12"));
    setCell(parcels, 0, 1, QStringLiteral("45"));
    setCell(parcels, 0, 2, QStringLiteral("2,5"));
    setCell(parcels, 0, 3, QStringLiteral("drum"));
    setCell(parcels, 1, 0, QStringLiteral("13"));
    setCell(parcels, 1, 1, QStringLiteral("7"));
    setCell(parcels, 1, 2, QStringLiteral("1.25"));
    QVERIFY2(panel.saveCurrent(), qPrintable(panel.errorMessage()));

    // Deschidem din nou partea: parcelele și totalul trebuie să fie la fel.
    QVERIFY(panel.openParty(path));
    QTableWidget *reopened = panel.findChild<QTableWidget *>(QStringLiteral("parcelsTable"));
    QCOMPARE(reopened->rowCount(), 2);
    QCOMPARE(reopened->item(1, 2)->text(), QStringLiteral("1,25"));
    QCOMPARE(panel.findChild<QLabel *>(QStringLiteral("totalAreaLabel"))->text(),
             QStringLiteral("Suprafața totală: 3,75 ha"));
}

void TstPartyPanel::parcelWithoutValidAreaIsRejected()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    PartyPanel panel;
    panel.setFolder(dir.path());
    QVERIFY(panel.createParty(QStringLiteral("Firma"), PartyKind::Companie));

    QTableWidget *parcels = panel.findChild<QTableWidget *>(QStringLiteral("parcelsTable"));
    parcels->setRowCount(1);
    setCell(parcels, 0, 0, QStringLiteral("12"));
    setCell(parcels, 0, 2, QStringLiteral("multe"));
    QVERIFY(!panel.saveCurrent());
    QVERIFY(panel.errorMessage().contains(QStringLiteral("Rândul 1")));
}

void TstPartyPanel::actNeedsTypeNumberAndDate()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    PartyPanel panel;
    panel.setFolder(dir.path());
    QVERIFY(panel.createParty(QStringLiteral("Ion Popescu"), PartyKind::Persoana));

    QTableWidget *acts = panel.findChild<QTableWidget *>(QStringLiteral("actsTable"));
    acts->setRowCount(1);
    setCell(acts, 0, 0, QStringLiteral("Contract de vânzare-cumpărare"));
    QVERIFY(!panel.saveCurrent());
    setCell(acts, 0, 1, QStringLiteral("123"));
    setCell(acts, 0, 2, QStringLiteral("01.02.2010"));
    QVERIFY(panel.saveCurrent());
}

void TstPartyPanel::companyShowsCompanyFieldsOnly()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    PartyPanel panel;
    panel.setFolder(dir.path());
    QVERIFY(panel.createParty(QStringLiteral("Firma SRL"), PartyKind::Companie));

    QLineEdit *company = panel.findChild<QLineEdit *>(QStringLiteral("NUME_ASOCIATIE"));
    QLineEdit *person = panel.findChild<QLineEdit *>(QStringLiteral("CNP"));
    QVERIFY(company && person);
    QVERIFY(company->isVisibleTo(&panel));
    QVERIFY(!person->isVisibleTo(&panel));
}

QTEST_MAIN(TstPartyPanel)
#include "tst_partypanel.moc"
