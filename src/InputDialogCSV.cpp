#include "InputDialogCSV.h"

#include "QtTooltipKit.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSizePolicy>
#include <QStyle>
#include <QVBoxLayout>

InputDialogCSV::InputDialogCSV(QWidget* parent, std::string& filePath, std::string checkTypeValue, QStringList headers)
    : QDialog(parent) {
    setWindowTitle(tr("Import CSV dataset"));

    const std::string fileName = filePath.substr(filePath.find_last_of("/\\") + 1);
    _dataNameValue = new QLineEdit;
    _dataNameValue->setText(QString::fromStdString(fileName.substr(0, fileName.find_last_of('.'))));

    messageValue = new QLabel;
    messageValue->setWordWrap(true);
    messageValue->setAlignment(Qt::AlignTop | Qt::AlignCenter);
    messageValue->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    if (checkTypeValue == "AllData") {
        messageValue->setText("Choose how to import this CSV.");
    } else if (checkTypeValue == "MetaData") {
        messageValue->setText("This CSV contains species metadata.");
    } else if (checkTypeValue == "NormalData") {
        messageValue->setText("This CSV contains point and cluster data.");
    } else {
        messageValue->setText("This CSV format could not be read.");
        messageValue->setStyleSheet("QLabel { color: red; font-size: 12pt; }");
    }

    addButton = new QPushButton(tr("Import"));
    addButton->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));
    qttooltipkit::set(*addButton, tr("Import dataset"), tr("Load the selected file using the options in this dialog."));
    addButton->setDefault(true);

    allDataType = new QRadioButton("Point and Cluster");
    metaDataType = new QRadioButton("Meta");
    metaDataType->setChecked(true);

    okButton = new QPushButton(tr("Close"));
    okButton->setIcon(style()->standardIcon(QStyle::SP_DialogCloseButton));
    qttooltipkit::set(*okButton, tr("Close importer"), tr("Dismiss this dialog."));
    okButton->setDefault(true);

    _leafOptionValues = new QComboBox;
    _leafOptionValues->addItems(headers);
    qttooltipkit::set(*_leafOptionValues, tr("Species identifier column"),
                      tr("Choose the CSV column whose values match the leaf names in your reference tree."));
    _leafOptionValues->setCurrentIndex(0);

    connect(allDataType, &QRadioButton::clicked, this, [this] {
        if (allDataType->isChecked())
            _leafOptionValues->setEnabled(false);
    });
    connect(metaDataType, &QRadioButton::clicked, this, [this] {
        if (metaDataType->isChecked())
            _leafOptionValues->setEnabled(true);
    });
    connect(okButton, &QPushButton::pressed, this, &InputDialogCSV::okDialogAction);
    connect(addButton, &QPushButton::pressed, this, &InputDialogCSV::closeDialogAction);
    connect(this, &InputDialogCSV::closeDialogCSV, this, &QDialog::accept);

    auto* layout = new QVBoxLayout;
    layout->addWidget(messageValue);

    if (checkTypeValue == "MetaData" || checkTypeValue == "AllData" || checkTypeValue == "NormalData") {
        auto* nameLabel = new QLabel(tr("&File name: "));
        nameLabel->setBuddy(_dataNameValue);
        layout->addWidget(nameLabel);
        layout->addWidget(_dataNameValue);

        if (checkTypeValue == "AllData") {
            auto* dataTypeLayout = new QHBoxLayout;
            dataTypeLayout->addWidget(metaDataType);
            dataTypeLayout->addWidget(allDataType);

            layout->addWidget(new QLabel("Import as"));
            layout->addLayout(dataTypeLayout);
        } else if (checkTypeValue == "MetaData") {
            metaDataType->setChecked(true);
            allDataType->setChecked(false);
        }

        if (checkTypeValue == "NormalData") {
            metaDataType->setChecked(false);
            allDataType->setChecked(true);
        } else {
            layout->addWidget(new QLabel("Species column"));
            layout->addWidget(_leafOptionValues);
        }

        layout->addWidget(addButton);
    } else {
        layout->addWidget(okButton);
    }

    setLayout(layout);
    adjustSize();
}

void InputDialogCSV::closeDialogAction() {
    if (allDataType->isChecked()) {
        emit closeDialogCSV(_dataNameValue->text(), "Normal", _leafOptionValues->currentText());
    } else if (metaDataType->isChecked()) {
        emit closeDialogCSV(_dataNameValue->text(), "Meta", _leafOptionValues->currentText());
    }
}

void InputDialogCSV::okDialogAction() { accept(); }
