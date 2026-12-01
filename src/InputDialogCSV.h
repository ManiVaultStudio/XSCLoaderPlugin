#pragma once

#include <QDialog>
#include <QStringList>

#include <string>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;

/** Collects the import mode, dataset name, and optional species column. */
class InputDialogCSV : public QDialog {
    Q_OBJECT

public:
    InputDialogCSV(QWidget* parent, std::string& filePath, std::string checkTypeValue, QStringList headers);

signals:
    void closeDialogCSV(QString dataSetName, QString typeOfData, QString leafColumn);

public slots:
    void closeDialogAction();
    void okDialogAction();

private:
    QLineEdit* _dataNameValue = nullptr;
    QLabel* messageValue = nullptr;
    QPushButton* addButton = nullptr;
    QRadioButton* allDataType = nullptr;
    QRadioButton* metaDataType = nullptr;
    QPushButton* okButton = nullptr;
    QComboBox* _leafOptionValues = nullptr;
};
