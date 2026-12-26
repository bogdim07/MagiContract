#include "core/Party.h"
#include "core/PartyFile.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

// Un rând de parcelă, cu valori de test.
static ParcelRow makeParcel(const QString &tarla, const QString &parcela, double suprafata)
{
    ParcelRow row;
    row.tarla = tarla;
    row.parcela = parcela;
    row.suprafata = suprafata;
    row.vecinNord = QStringLiteral("drum");
    row.vecinSud = QStringLiteral("canal");
    row.vecinEst = QStringLiteral("parcela 2");
    row.vecinVest = QStringLiteral("parcela 4");
    return row;
}

class TstParty : public QObject
{
    Q_OBJECT
private slots:
    void areaIsReadWithCommaOrPoint();
    void invalidAreaIsRejected();
    void areaIsWrittenWithComma();
    void totalIsTheSumOfParcels();
    void actsAreJoinedWithSemicolon();
    void emptyValueRemovesTheField();
    void kindRoundTripsThroughText();
    void saveAndLoadKeepEverything();
    void saveReplacesOldRows();
    void loadMissingFileFailsWithoutCreatingIt();
    void loadNonPartyFileFails();
    void listFolderShowsOnlyPartiesSortedByName();
    void fileNameDropsDiacritics();
    void newPathAvoidsExistingFiles();
};

void TstParty::areaIsReadWithCommaOrPoint()
{
    QCOMPARE(Party::parseArea(QStringLiteral("2,5")).value(), 2.5);
    QCOMPARE(Party::parseArea(QStringLiteral("2.50")).value(), 2.5);
    QCOMPARE(Party::parseArea(QStringLiteral("  0,75 ")).value(), 0.75);
}

void TstParty::invalidAreaIsRejected()
{
    QVERIFY(!Party::parseArea(QString()).has_value());
    QVERIFY(!Party::parseArea(QStringLiteral("abc")).has_value());
    QVERIFY(!Party::parseArea(QStringLiteral("-1")).has_value());
    QVERIFY(!Party::parseArea(QStringLiteral("0")).has_value());
    QVERIFY(!Party::parseArea(QStringLiteral("2,5 ha")).has_value());
}

void TstParty::areaIsWrittenWithComma()
{
    QCOMPARE(Party::formatArea(3.5), QStringLiteral("3,50"));
    QCOMPARE(Party::formatArea(0.125), QStringLiteral("0,13"));
    QCOMPARE(Party::formatArea(12.0), QStringLiteral("12,00"));
}

void TstParty::totalIsTheSumOfParcels()
{
    Party party(QStringLiteral("Ion Popescu"), PartyKind::Persoana);
    QCOMPARE(party.totalArea(), 0.0);
    party.setParcels({makeParcel(QStringLiteral("12"), QStringLiteral("45"), 2.5),
                      makeParcel(QStringLiteral("13"), QStringLiteral("7"), 1.25)});
    QCOMPARE(party.totalArea(), 3.75);
    QCOMPARE(Party::formatArea(party.totalArea()), QStringLiteral("3,75"));
}

void TstParty::actsAreJoinedWithSemicolon()
{
    Party party(QStringLiteral("Ion Popescu"), PartyKind::Persoana);
    QCOMPARE(party.actsText(), QString());
    party.setActs({ActRow{QStringLiteral("Contract de vânzare-cumpărare"), QStringLiteral("123"),
                          QStringLiteral("01.02.2010")},
                   ActRow{QStringLiteral("Certificat de moștenitor"), QStringLiteral("45"),
                          QStringLiteral("03.04.2011")}});
    QCOMPARE(party.actsText(), QStringLiteral("Contract de vânzare-cumpărare nr. 123 / 01.02.2010; "
                                              "Certificat de moștenitor nr. 45 / 03.04.2011"));
}

void TstParty::emptyValueRemovesTheField()
{
    Party party(QStringLiteral("Ion"), PartyKind::Persoana);
    party.setValue(QStringLiteral("CNP"), QStringLiteral("1234567890123"));
    QCOMPARE(party.value(QStringLiteral("CNP")), QStringLiteral("1234567890123"));
    party.setValue(QStringLiteral("CNP"), QString());
    QVERIFY(!party.values().contains(QStringLiteral("CNP")));
}

void TstParty::kindRoundTripsThroughText()
{
    QVERIFY(Party::kindFromText(Party::kindToText(PartyKind::Persoana)) == PartyKind::Persoana);
    QVERIFY(Party::kindFromText(Party::kindToText(PartyKind::Companie)) == PartyKind::Companie);
    QVERIFY(!Party::kindFromText(QStringLiteral("altceva")).has_value());
}

void TstParty::saveAndLoadKeepEverything()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("ion.db"));

    Party party(QStringLiteral("Ion Popescu"), PartyKind::Persoana);
    party.setCreatedAt(QStringLiteral("2026-01-02 10:11:12"));
    party.setValue(QStringLiteral("NUME_ARENDATOR"), QStringLiteral("Ion Popescu"));
    party.setValue(QStringLiteral("CNP"), QStringLiteral("1234567890123"));
    party.setParcels({makeParcel(QStringLiteral("12"), QStringLiteral("45"), 2.5)});
    party.setActs({ActRow{QStringLiteral("Contract"), QStringLiteral("1"), QStringLiteral("01.01.2020")}});
    QString error;
    QVERIFY2(PartyFile::save(path, party, &error), qPrintable(error));

    Party loaded(QString(), PartyKind::Companie);
    QVERIFY2(PartyFile::load(path, &loaded, &error), qPrintable(error));
    QCOMPARE(loaded.name(), QStringLiteral("Ion Popescu"));
    QVERIFY(loaded.kind() == PartyKind::Persoana);
    QCOMPARE(loaded.createdAt(), QStringLiteral("2026-01-02 10:11:12"));
    QCOMPARE(loaded.values(), party.values());
    QCOMPARE(loaded.parcels().size(), 1);
    QCOMPARE(loaded.parcels().first().tarla, QStringLiteral("12"));
    QCOMPARE(loaded.parcels().first().suprafata, 2.5);
    QCOMPARE(loaded.parcels().first().vecinVest, QStringLiteral("parcela 4"));
    QCOMPARE(loaded.acts().size(), 1);
    QCOMPARE(loaded.actsText(), QStringLiteral("Contract nr. 1 / 01.01.2020"));
}

void TstParty::saveReplacesOldRows()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("firma.db"));

    Party first(QStringLiteral("Firma"), PartyKind::Companie);
    first.setParcels({makeParcel(QStringLiteral("1"), QStringLiteral("1"), 1.0),
                      makeParcel(QStringLiteral("2"), QStringLiteral("2"), 2.0)});
    QVERIFY(PartyFile::save(path, first));

    Party second(QStringLiteral("Firma"), PartyKind::Companie);
    second.setParcels({makeParcel(QStringLiteral("3"), QStringLiteral("3"), 3.0)});
    QVERIFY(PartyFile::save(path, second));

    Party loaded(QString(), PartyKind::Persoana);
    QVERIFY(PartyFile::load(path, &loaded));
    QCOMPARE(loaded.parcels().size(), 1);
    QCOMPARE(loaded.parcels().first().tarla, QStringLiteral("3"));
}

void TstParty::loadMissingFileFailsWithoutCreatingIt()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("nu_exista.db"));

    Party party(QString(), PartyKind::Persoana);
    QVERIFY(!PartyFile::load(path, &party));
    QVERIFY(!QFile::exists(path));
}

void TstParty::loadNonPartyFileFails()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("text.db"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("nu sunt o baza de date");
    file.close();

    Party party(QString(), PartyKind::Persoana);
    QString error;
    QVERIFY(!PartyFile::load(path, &party, &error));
    QVERIFY(!error.isEmpty());
}

void TstParty::listFolderShowsOnlyPartiesSortedByName()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(PartyFile::save(dir.filePath(QStringLiteral("z.db")),
                            Party(QStringLiteral("Zamfir"), PartyKind::Persoana)));
    QVERIFY(PartyFile::save(dir.filePath(QStringLiteral("a.db")),
                            Party(QStringLiteral("ana SRL"), PartyKind::Companie)));
    QFile note(dir.filePath(QStringLiteral("nota.txt")));
    QVERIFY(note.open(QIODevice::WriteOnly));
    note.write("nu");
    note.close();
    QFile other(dir.filePath(QStringLiteral("altceva.db")));
    QVERIFY(other.open(QIODevice::WriteOnly));
    other.write("nu sunt parte");
    other.close();

    const QList<PartyFile::Info> infos = PartyFile::listFolder(dir.path());
    QCOMPARE(infos.size(), 2);
    QCOMPARE(infos.at(0).name, QStringLiteral("ana SRL"));
    QCOMPARE(infos.at(0).kind, QStringLiteral("companie"));
    QCOMPARE(infos.at(1).name, QStringLiteral("Zamfir"));
    QCOMPARE(infos.at(1).kind, QStringLiteral("persoana"));
}

void TstParty::fileNameDropsDiacritics()
{
    QCOMPARE(PartyFile::fileNameFor(QStringLiteral("Ion Popescu")), QStringLiteral("ion_popescu"));
    QCOMPARE(PartyFile::fileNameFor(QStringLiteral("Ștefan Țăran SRL")), QStringLiteral("stefan_taran_srl"));
    QCOMPARE(PartyFile::fileNameFor(QStringLiteral("  ???  ")), QStringLiteral("parte"));
    // Numele rezervate de Windows primesc prefix, dar numele care doar le începe rămâne neschimbat.
    QCOMPARE(PartyFile::fileNameFor(QStringLiteral("Nul")), QStringLiteral("parte_nul"));
    QCOMPARE(PartyFile::fileNameFor(QStringLiteral("CON")), QStringLiteral("parte_con"));
    QCOMPARE(PartyFile::fileNameFor(QStringLiteral("Com1")), QStringLiteral("parte_com1"));
    QCOMPARE(PartyFile::fileNameFor(QStringLiteral("Coman")), QStringLiteral("coman"));
}

void TstParty::newPathAvoidsExistingFiles()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString first = PartyFile::newPathFor(dir.path(), QStringLiteral("Ion Popescu"));
    QCOMPARE(QFileInfo(first).fileName(), QStringLiteral("ion_popescu.db"));
    QVERIFY(PartyFile::save(first, Party(QStringLiteral("Ion Popescu"), PartyKind::Persoana)));
    const QString second = PartyFile::newPathFor(dir.path(), QStringLiteral("Ion Popescu"));
    QCOMPARE(QFileInfo(second).fileName(), QStringLiteral("ion_popescu_2.db"));
}

QTEST_MAIN(TstParty)
#include "tst_party.moc"
