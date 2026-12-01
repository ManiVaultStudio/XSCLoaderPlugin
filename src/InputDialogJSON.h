#pragma once

#include <QDialog>
#include <QString>

#include <string>

class QLabel;
class QLineEdit;
class QPushButton;

/** Collects the dataset name for a validated reference tree. */
class InputDialogJSON : public QDialog {
    Q_OBJECT

public:
    InputDialogJSON(QWidget* parent, std::string& filePath, QString checkTypeValue);

signals:
    void closeDialogJSON(QString dataSetName, QString typeOfData);

public slots:
    void closeDialogAction();
    void okDialogAction();

private:
    QLineEdit* _dataNameValue = nullptr;
    QLabel* messageValue = nullptr;
    QPushButton* addButton = nullptr;
    QPushButton* okButton = nullptr;
};
