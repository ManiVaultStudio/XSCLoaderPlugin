#include "XSCLoaderPlugin.h"

#include "PointData/PointData.h"
#include "ClusterData/ClusterData.h"
#include "Set.h"
#include <vector>
#include <QtCore>
#include <QtDebug>
#include <random>
#include <QInputDialog>
#include <QSet>
#include <QString>
#include <QTextStream>
#include <QStringList>
#include <algorithm>
#include <set>
#include <iostream>
#include <string>
#include <map>
#include <limits.h>
#include <sstream>
#include <QFileDialog>
#include <QJsonObject>
#include <QJsonDocument>


Q_PLUGIN_METADATA(IID "nl.tudelft.XSCLoaderPlugin")

using namespace mv;

// =============================================================================
// View
// =============================================================================

XSCLoaderPlugin::XSCLoaderPlugin(const PluginFactory* factory):
    LoaderPlugin(factory)
{
}

XSCLoaderPlugin::~XSCLoaderPlugin(void)
{

}

/**
 * Mandatory plugin override function. Any initial state can be set here.
 * This function gets called when an instance of the plugin is created.
 * In this case when someone select the loader option from the menu.
 */
void XSCLoaderPlugin::init()
{

}

namespace {
QStringList readCsvRow(QTextStream& input, const QString& fileName)
{
    QString line = input.readLine();
    if (line.trimmed().isEmpty())
        return {};
    if (!line.contains('"'))
        return line.split(',');

    QStringList fields;
    QString value;
    bool quoted = false;
    for (;;) {
        for (qsizetype i = 0; i < line.size(); ++i) {
            const auto c = line.at(i);
            if (c == '"') {
                if (quoted && i + 1 < line.size() && line.at(i + 1) == '"') {
                    value += '"';
                    ++i;
                } else {
                    quoted = !quoted;
                }
            } else if (c == ',' && !quoted) {
                fields.append(value);
                value.clear();
            } else {
                value += c;
            }
        }
        if (!quoted)
            break;
        if (input.atEnd())
            throw DataLoadException(fileName, "Unterminated quoted CSV field.");
        value += '\n';
        line = input.readLine();
    }
    fields.append(value);
    return fields;
}

bool parseNumber(const QString& text, float& value)
{
    bool ok = false;
    value = text.contains(',') ? QLocale::c().toFloat(text, &ok) : text.toFloat(&ok);
    return ok;
}

void makeHeadersUnique(QStringList& headers)
{
    QSet<QString> used(headers.cbegin(), headers.cend());
    QHash<QString, int> counts;
    for (auto& header : headers) {
        auto& count = counts[header];
        if (count == 0) {
            count = 1;
            continue;
        }
        QString candidate;
        do {
            candidate = header + "_" + QString::number(++count);
        } while (used.contains(candidate));
        used.insert(candidate);
        header = candidate;
    }
}

bool uniqueTextColumn(const std::vector<QStringList>& rows, int column)
{
    QSet<QString> seen;
    for (std::size_t row = 1; row < rows.size(); ++row) {
        const auto& text = rows[row].at(column);
        float value;
        if (text.trimmed().isEmpty() || parseNumber(text, value) || seen.contains(text))
            return false;
        seen.insert(text);
    }
    return true;
}
}

QJsonObject convertJsonArray(QJsonObject& jsonObject, int& id) {
    QJsonObject newObject;

    if (jsonObject.contains("name")) {
        newObject["name"] = jsonObject["name"].toString();
        newObject["branchLength"] = jsonObject.contains("branchLength") ? jsonObject["branchLength"].toDouble() : 1.0;
        newObject["cellCounts"] = jsonObject.contains("cellCounts") ? jsonObject["cellCounts"].toDouble() : 0.0;
        newObject["mean"] = jsonObject.contains("mean") ? jsonObject["mean"].toDouble() : 0.0;
        newObject["differential"] = jsonObject.contains("differential") ? jsonObject["differential"].toDouble() : 0.0;
        newObject["abundanceTop"] = jsonObject.contains("abundanceTop") ? jsonObject["abundanceTop"].toDouble() : 0.0;
        newObject["abundanceMiddle"] = jsonObject.contains("abundanceMiddle") ? jsonObject["abundanceMiddle"].toDouble() : 0.0;
        newObject["rank"] = jsonObject.contains("rank") ? jsonObject["rank"].toInt() : 0;
        newObject["gene"] = jsonObject.contains("gene") ? jsonObject["gene"].toString() : " ";
        newObject["clusterName"] = jsonObject.contains("clusterName") ? jsonObject["clusterName"].toString() : " ";
        newObject["middleAbundanceClusterName"] = jsonObject.contains("middleAbundanceClusterName") ? jsonObject["middleAbundanceClusterName"].toString() : " ";
        newObject["color"] = jsonObject.contains("color") ? jsonObject["color"].toString() : "#000000";
        newObject["hastrait"] = jsonObject.contains("hastrait") ? jsonObject["hastrait"].toBool() : true;
        newObject["iscollapsed"] = jsonObject.contains("iscollapsed") ? jsonObject["iscollapsed"].toBool() : true;
    }

    if (jsonObject.contains("children")) {
        QJsonArray childrenArray = jsonObject["children"].toArray();
        QJsonArray newChildrenArray;

        for (int i = 0; i < childrenArray.size(); i++) {
            QJsonObject childObject = childrenArray[i].toObject();
            newChildrenArray.append(convertJsonArray(childObject, id));
        }

        newObject["children"] = newChildrenArray;

        // If the object has a "name" field, it's a leaf node and should not have "id", "score", and "width" fields
        if (!jsonObject.contains("name")) {
            newObject["id"] = id++;
            newObject["branchLength"] = jsonObject.contains("branchLength") ? jsonObject["branchLength"].toDouble() : 1.0;
            newObject["score"] = jsonObject.contains("score") ? jsonObject["score"].toDouble() : 1.0;
            newObject["width"] = jsonObject.contains("width") ? jsonObject["width"].toDouble() : 1.0;
        }
    }

    return newObject;
}




void XSCLoaderPlugin::loadData()
{

    QString fileName = QFileDialog::getOpenFileName(
        nullptr,
        "Open File",
        "",
        "JSON and CSV Files (*.json *.csv)"
    );
    std::string checkTypeValue = "None";
    if (fileName.isEmpty())
    {
        return;
    }
    if (fileName.endsWith(".csv", Qt::CaseInsensitive) || fileName.endsWith(".json", Qt::CaseInsensitive))
    {
        QFile file(fileName);

        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            throw DataLoadException(fileName, "File was not found at location.");

        if (fileName.endsWith(".csv", Qt::CaseInsensitive)) {
            _loadedData.clear();
            qDebug() << "Loading CSV file: " << fileName;


            QTextStream in(&file);

            while (!in.atEnd()) {
                auto row = readCsvRow(in, fileName);
                if (row.isEmpty())
                    continue;
                if (!_loadedData.empty()) {
                    const auto width = _loadedData.front().size();
                    while (row.size() > width && row.last().isEmpty())
                        row.removeLast();
                    if (row.size() > width)
                        throw DataLoadException(fileName, "CSV row has more fields than the header.");
                    row.resize(width);
                }
                _loadedData.push_back(std::move(row));
            }
            if (_loadedData.size() < 2)
                throw DataLoadException(fileName, "CSV requires a header and at least one data row.");

            auto& headers = _loadedData.front();
            makeHeadersUnique(headers);
            QStringList uniqueStringColumns;
            for (int col = 0; col < headers.size(); ++col) {
                if (uniqueTextColumn(_loadedData, col))
                    uniqueStringColumns.append(headers.at(col));
            }
            const bool hasNumbers = !getColumnIndexes().second.empty();
            if (!uniqueStringColumns.isEmpty())
                checkTypeValue = hasNumbers ? "AllData" : "MetaData";
            else if (hasNumbers)
                checkTypeValue = "NormalData";

            // Gather some knowledge about the data from the user
            auto fileNameString = fileName.toStdString();
            InputDialogCSV inputDialog(nullptr, fileNameString, checkTypeValue, uniqueStringColumns);
            inputDialog.setModal(true);

            connect(&inputDialog, &InputDialogCSV::closeDialogCSV, this, &XSCLoaderPlugin::dialogClosedCSV);


            inputDialog.exec();


        }
        else if (fileName.endsWith(".json", Qt::CaseInsensitive)) {
            _treeData = QJsonObject{};
            qDebug() << "Loading JSON file: " << fileName;

            QString message = "";

            QByteArray jsonData = file.readAll();
            file.close();

            QJsonDocument doc = QJsonDocument::fromJson(jsonData);

            if (!doc.isNull()) {
                if (doc.isObject()) {
                    QJsonObject jsonObject = doc.object();

                    int id = 1;
                    _treeData = convertJsonArray(jsonObject, id);


                    message = "Processed";
                }
                else {
                    throw DataLoadException(fileName, "Expected a JSON object.");
                }
            }
            else {
                throw DataLoadException(fileName, "Invalid JSON.");
            }

            // Gather some knowledge about the data from the user
            auto fileNameString = fileName.toStdString();
            InputDialogJSON inputDialog(nullptr, fileNameString, message);
            inputDialog.setModal(true);

            connect(&inputDialog, &InputDialogJSON::closeDialogJSON, this, &XSCLoaderPlugin::dialogClosedJSON);


            inputDialog.exec();
        }
    }

}

void XSCLoaderPlugin::dialogClosedJSON(QString dataSetName, QString)
{
    Dataset<XSCTree> treeDataset = mv::data().createDataset("XSCTree", dataSetName + "_Tree");
    events().notifyDatasetAdded(treeDataset);
    treeDataset->setTreeData(_treeData);
    events().notifyDatasetDataChanged(treeDataset);
}

void XSCLoaderPlugin::dialogClosedCSCBIN(QString dataSetName, QString)
{
    const auto validShape = [](const auto& data) {
        return data.rows > 0 && data.columns > 0 &&
               data.values.size() == static_cast<std::size_t>(data.rows) * data.columns;
    };
    auto& mainData = _binSetRead.dataMain;
    if (!validShape(mainData))
        return;

    const auto populate = [](Dataset<Points> dataset, auto& data) {
        std::vector<QString> names;
        names.reserve(data.dimensionNames.size());
        for (const auto& name : data.dimensionNames)
            names.push_back(QString::fromStdString(name));
        events().notifyDatasetAdded(dataset);
        dataset->setData(data.values.data(), data.rows, data.columns);
        dataset->setDimensionNames(names);
        events().notifyDatasetDataChanged(dataset);
    };

    Dataset<Points> points = mv::data().createDataset("Points", dataSetName);
    populate(points, mainData);
    for (auto& data : _binSetRead.dataPointsDerived) {
        if (!validShape(data))
            continue;
        const auto name = data.derivedpointdatasetName.empty() ? QStringLiteral("Blank")
                                                              : QString::fromStdString(data.derivedpointdatasetName);
        Dataset<Points> child = mv::data().createDataset("Points", name, points);
        populate(child, data);
    }

    for (const auto& data : _binSetRead.dataClustersDerived) {
        Dataset<Clusters> clusters = mv::data().createDataset("Cluster", QString::fromStdString(data.derivedclusterdatasetName), points);
        events().notifyDatasetAdded(clusters);
        for (const auto& details : data.clusterValues) {
            Cluster cluster;
            cluster.setName(QString::fromStdString(details.clusterName));
            std::vector<uint32_t> indices;
            indices.reserve(details.clusterIndices.size());
            for (int index : details.clusterIndices)
                if (index >= 0 && index < mainData.rows)
                    indices.push_back(static_cast<uint32_t>(index));
            cluster.setIndices(indices);
            cluster.setColor(QColor(QString::fromStdString(details.clusterColor)));
            clusters->addCluster(cluster);
        }
        events().notifyDatasetDataChanged(clusters);
    }
}

std::vector<QString> XSCLoaderPlugin::extractStringColumnValues(int columnIndex) {
    std::vector<QString> columnValues;

    // Check if the column index is valid
    if (_loadedData.empty() || columnIndex < 0 || columnIndex >= _loadedData.front().size()) {
        qWarning() << "Invalid column index: " << columnIndex;
        return columnValues;
    }

    columnValues.reserve(_loadedData.size() - 1);
    for (int row = 1; row < _loadedData.size(); ++row) {  // Start from 1 to skip the header row
        columnValues.push_back(_loadedData[row][columnIndex]);
    }

    return columnValues;
}

std::vector<float> XSCLoaderPlugin::extractNumericColumnValues(int columnIndex) {
    std::vector<float> columnValues;

    // Check if the column index is valid
    if (_loadedData.empty() || columnIndex < 0 || columnIndex >= _loadedData.front().size()) {
        qWarning() << "Invalid column index: " << columnIndex;
        return columnValues;
    }

    columnValues.reserve(_loadedData.size() - 1);
    for (int row = 1; row < _loadedData.size(); ++row) {  // Start from 1 to skip the header row
        float value;
        if (!parseNumber(_loadedData[row].at(columnIndex), value))
            return {};
        columnValues.push_back(value);
    }

    return columnValues;
}

std::pair<std::vector<int>, std::vector<int>> XSCLoaderPlugin::getColumnIndexes() {
    std::vector<int> stringColumnIndexes;
    std::vector<int> numericColumnIndexes;

    if (_loadedData.size() < 2)
        return {};
    for (int col = 0; col < _loadedData.front().size(); ++col) {
        const bool numeric = std::all_of(_loadedData.cbegin() + 1, _loadedData.cend(), [col](const auto& row) {
            float value;
            return parseNumber(row.at(col), value);
        });
        (numeric ? numericColumnIndexes : stringColumnIndexes).push_back(col);
    }
    return {std::move(stringColumnIndexes), std::move(numericColumnIndexes)};
}

std::tuple<std::vector<int>, std::vector<int>, std::vector<int>> XSCLoaderPlugin::getValueIndexes()
{
    auto [strings, numbers] = getColumnIndexes();
    std::vector<int> colors;
    const QRegularExpression colorRegex("^#([A-Fa-f0-9]{6}|[A-Fa-f0-9]{3})$");
    const auto isColor = [&](int col) {
        return std::any_of(_loadedData.cbegin() + 1, _loadedData.cend(), [&](const auto& row) {
            return colorRegex.match(row.at(col)).hasMatch();
        });
    };
    const auto firstColor = std::stable_partition(strings.begin(), strings.end(), [&](int col) { return !isColor(col); });
    colors.assign(firstColor, strings.end());
    strings.erase(firstColor, strings.end());
    return {std::move(strings), std::move(numbers), std::move(colors)};
}

void XSCLoaderPlugin::dialogClosedCSV(QString dataSetName, QString typeName, QString leafColumn)
{
    if (_loadedData.size() < 2)
        return;
    const auto& headers = _loadedData.front();
    if (typeName == "Normal") {
        const auto [strings, numbers] = getColumnIndexes();
        if (numbers.empty())
            return;

        std::vector<QString> dimensionNames;
        for (int col : numbers)
            dimensionNames.push_back(headers.at(col));

        // PointData expects consecutive dimensions for each row.
        std::vector<float> pointData;
        pointData.reserve((_loadedData.size() - 1) * numbers.size());
        for (std::size_t row = 1; row < _loadedData.size(); ++row) {
            for (int col : numbers) {
                float value;
                if (!parseNumber(_loadedData[row].at(col), value))
                    return;
                pointData.push_back(value);
            }
        }

        Dataset<Points> points = mv::data().createDataset("Points", dataSetName);
        events().notifyDatasetAdded(points);
        points->setData(std::move(pointData), dimensionNames.size());
        points->setDimensionNames(dimensionNames);
        events().notifyDatasetDataChanged(points);

        for (int col : strings) {
            std::map<QString, std::vector<unsigned>> groups;
            for (std::size_t row = 1; row < _loadedData.size(); ++row)
                groups[_loadedData[row].at(col)].push_back(static_cast<unsigned>(row - 1));

            Dataset<Clusters> clusters = mv::data().createDataset("Cluster", headers.at(col), points);
            events().notifyDatasetAdded(clusters);
            for (const auto& [name, indices] : groups) {
                Cluster cluster;
                cluster.setName(name);
                cluster.setIndices(indices);
                cluster.setColor(QColor(Qt::gray));
                clusters->addCluster(cluster);
            }
            events().notifyDatasetDataChanged(clusters);
        }
    } else if (typeName == "Meta") {
        const auto key = headers.indexOf(leafColumn);
        if (key < 0)
            return;
        const auto [strings, numbers, colors] = getValueIndexes();
        QJsonObject metadata;
        for (std::size_t row = 1; row < _loadedData.size(); ++row) {
            const auto& values = _loadedData[row];
            QJsonObject traits;
            const auto addTraits = [&](const QString& name, const std::vector<int>& columns) {
                if (columns.empty())
                    return;
                QJsonObject properties;
                for (int col : columns)
                    properties.insert(headers.at(col), values.at(col));
                traits.insert(name, properties);
            };
            addTraits("String", strings);
            addTraits("Color", colors);
            addTraits("Numeric", numbers);
            metadata.insert(values.at(key), traits);
        }
        Dataset<XSCTreeMeta> dataset = mv::data().createDataset("XSCTreeMeta", dataSetName);
        events().notifyDatasetAdded(dataset);
        dataset->setTreeMetaData(metadata);
        events().notifyDatasetDataChanged(dataset);
    }
}

XSCLoaderPluginFactory::XSCLoaderPluginFactory()
{
    setIconByName("file-import");
}

XSCLoaderPlugin* XSCLoaderPluginFactory::produce()
{
    return new XSCLoaderPlugin(this);
}

mv::DataTypes XSCLoaderPluginFactory::supportedDataTypes() const
{
    DataTypes supportedTypes;
    supportedTypes.append(PointType);
    supportedTypes.append(ClusterType);
    return supportedTypes;
}
