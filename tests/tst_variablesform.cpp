#include "ui/VariablesForm.h"

#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QString>
#include <QTest>

class TstVariablesForm : public QObject
{
    Q_OBJECT

private slots:
    void createsOneFieldPerVariable();
    void keepsTypedValuesWhenRebuilding();
    void rebuildingReplacesOldFields();
    void duplicateNamesGiveOneField();
};

void TstVariablesForm::createsOneFieldPerVariable()
{
    VariablesForm form;
    form.setVariables({QStringLiteral("NUME_CLIENT"), QStringLiteral("DATA")});

    QCOMPARE(form.findChildren<QLineEdit *>().size(), qsizetype(2));
    QCOMPARE(form.findChildren<QLabel *>().size(), qsizetype(2));
    QVERIFY(form.findChild<QLineEdit *>(QStringLiteral("NUME_CLIENT")));
    QVERIFY(form.findChild<QLineEdit *>(QStringLiteral("DATA")));

    // La început, toate câmpurile sunt goale.
    const QMap<QString, QString> values = form.values();
    QCOMPARE(values.size(), qsizetype(2));
    QCOMPARE(values.value(QStringLiteral("NUME_CLIENT")), QString());
}

void TstVariablesForm::keepsTypedValuesWhenRebuilding()
{
    VariablesForm form;
    form.setVariables({QStringLiteral("NUME_CLIENT"), QStringLiteral("ADRESA")});
    form.findChild<QLineEdit *>(QStringLiteral("NUME_CLIENT"))->setText(QStringLiteral("Ion Popescu"));

    // ADRESA dispare din text, DATA apare. NUME_CLIENT trebuie să-și păstreze valoarea.
    form.setVariables({QStringLiteral("NUME_CLIENT"), QStringLiteral("DATA")});

    const QMap<QString, QString> values = form.values();
    QCOMPARE(values.value(QStringLiteral("NUME_CLIENT")), QStringLiteral("Ion Popescu"));
    QCOMPARE(values.value(QStringLiteral("DATA")), QString());
    QVERIFY(!values.contains(QStringLiteral("ADRESA")));
}

void TstVariablesForm::rebuildingReplacesOldFields()
{
    VariablesForm form;
    form.setVariables({QStringLiteral("A"), QStringLiteral("B")});
    form.setVariables({QStringLiteral("A"), QStringLiteral("B")});

    // După două reconstruiri, tot două câmpuri și două etichete, fără rămășițe.
    QCOMPARE(form.findChildren<QLineEdit *>().size(), qsizetype(2));
    QCOMPARE(form.findChildren<QLabel *>().size(), qsizetype(2));

    form.setVariables(QStringList());
    QCOMPARE(form.findChildren<QLineEdit *>().size(), qsizetype(0));
    QVERIFY(form.values().isEmpty());
}

void TstVariablesForm::duplicateNamesGiveOneField()
{
    VariablesForm form;
    form.setVariables({QStringLiteral("A"), QStringLiteral("A")});
    QCOMPARE(form.findChildren<QLineEdit *>().size(), qsizetype(1));
}

QTEST_MAIN(TstVariablesForm)
#include "tst_variablesform.moc"
