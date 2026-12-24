#include "ui/VariablesForm.h"

#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QSignalSpy>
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
    void sameNamesKeepTheSameFields();
    void setValuesFillsEveryFieldWithoutSignal();
    void userEditEmitsValuesChanged();
    void computedEndDateIsReadOnly();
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

void TstVariablesForm::sameNamesKeepTheSameFields()
{
    VariablesForm form;
    form.setVariables({QStringLiteral("A"), QStringLiteral("B")});
    QLineEdit *first = form.findChild<QLineEdit *>(QStringLiteral("A"));
    QVERIFY(first);

    // Aceleași nume: nu se reconstruiește nimic, deci același widget.
    form.setVariables({QStringLiteral("A"), QStringLiteral("B")});
    QCOMPARE(form.findChild<QLineEdit *>(QStringLiteral("A")), first);
}

void TstVariablesForm::setValuesFillsEveryFieldWithoutSignal()
{
    VariablesForm form;
    form.setVariables({QStringLiteral("NUME"), QStringLiteral("DATA")});
    form.findChild<QLineEdit *>(QStringLiteral("DATA"))->setText(QStringLiteral("veche"));

    QSignalSpy spy(&form, &VariablesForm::valuesChanged);
    const QMap<QString, QString> newValues{{QStringLiteral("NUME"), QStringLiteral("Ion")}};
    form.setValues(newValues);

    QCOMPARE(spy.count(), 0);
    QCOMPARE(form.findChild<QLineEdit *>(QStringLiteral("NUME"))->text(), QStringLiteral("Ion"));
    // DATA lipsește din dicționar, deci câmpul se golește.
    QCOMPARE(form.findChild<QLineEdit *>(QStringLiteral("DATA"))->text(), QString());
}

void TstVariablesForm::userEditEmitsValuesChanged()
{
    VariablesForm form;
    form.setVariables({QStringLiteral("NUME")});

    QSignalSpy spy(&form, &VariablesForm::valuesChanged);
    form.findChild<QLineEdit *>(QStringLiteral("NUME"))->setText(QStringLiteral("Ion"));
    QCOMPARE(spy.count(), 1);
}

void TstVariablesForm::computedEndDateIsReadOnly()
{
    VariablesForm form;
    form.setVariables({QStringLiteral("DATA_INCEPUT"), QStringLiteral("DATA_SFARSIT")});
    QVERIFY(!form.findChild<QLineEdit *>(QStringLiteral("DATA_INCEPUT"))->isReadOnly());
    QVERIFY(form.findChild<QLineEdit *>(QStringLiteral("DATA_SFARSIT"))->isReadOnly());
}

QTEST_MAIN(TstVariablesForm)
#include "tst_variablesform.moc"
