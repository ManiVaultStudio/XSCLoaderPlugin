#include "XSCLoaderPlugin.h"

#include "InputDialogCSV.h"
#include "InputDialogJSON.h"

#include "ClusterData/ClusterData.h"
#include "PointData/PointData.h"
#include "XSCTreeData/XSCTreeData.h"
#include "XSCTreeMetaData/XSCTreeMetaData.h"

#include <QColor>
#include <QDebug>
#include <QFile>
#include <QFileDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>

#include <algorithm>
#include <cstddef>
#include <map>
#include <string>
#include <tuple>
#include <vector>

using namespace mv;

XSCLoaderPlugin::XSCLoaderPlugin(const PluginFactory* factory) : LoaderPlugin(factory) {}

/** Called when ManiVault creates the loader instance. */
void XSCLoaderPlugin::init() {}

namespace {

/** A column is categorical when every value is non-empty and non-numeric. */
bool areAllStrings(const QStringList& list) {
    for (const QString& str : list) {
        bool numeric = false;
        str.toDouble(&numeric);
        if (numeric || str.trimmed().isEmpty()) {
            // Numeric and empty values do not identify a categorical string column.
            return false;
        }
    }
    return true;
}

/** Returns whether the column has no duplicate values. */
bool areAllValuesUnique(const QStringList& list) {
    QSet<QString> uniqueSet;

    for (const QString& str : list) {
        if (uniqueSet.contains(str)) {
            return false; // Found a duplicate
        }
        uniqueSet.insert(str);
    }

    return true; // All values are unique
}

/** Numeric classification accepts values containing grouping commas. */
bool isNumeric(const QString& str) {
    bool ok = false;
    QString copy = str;
    copy.remove(',');
    copy.toDouble(&ok);
    return ok;
}

/** Reports whether the table has at least one column containing only numeric data values. */
bool containsNumericColumn(const std::vector<QStringList>& loadedData) {
    if (loadedData.size() < 2 || loadedData.front().isEmpty()) {
        return false;
    }

    for (int columnIndex = 0; columnIndex < loadedData.front().size(); ++columnIndex) {
        bool allValuesNumeric = true;
        for (std::size_t rowIndex = 1; rowIndex < loadedData.size(); ++rowIndex) {
            if (!isNumeric(loadedData[rowIndex][columnIndex])) {
                allValuesNumeric = false;
                break;
            }
        }

        if (allValuesNumeric) {
            return true;
        }
    }

    return false;
}

/** Normalizes one reference-tree node, applying defaults and assigning internal-node IDs. */
QJsonObject normalizeTreeNode(const QJsonObject& jsonObject, int& id) {
    QJsonObject newObject;

    if (jsonObject.contains("name")) {
        newObject["name"] = jsonObject["name"].toString();
        newObject["branchLength"] = jsonObject.contains("branchLength") ? jsonObject["branchLength"].toDouble() : 1.0;
        newObject["cellCounts"] = jsonObject.contains("cellCounts") ? jsonObject["cellCounts"].toDouble() : 0.0;
        newObject["mean"] = jsonObject.contains("mean") ? jsonObject["mean"].toDouble() : 0.0;
        newObject["differential"] = jsonObject.contains("differential") ? jsonObject["differential"].toDouble() : 0.0;
        newObject["abundanceTop"] = jsonObject.contains("abundanceTop") ? jsonObject["abundanceTop"].toDouble() : 0.0;
        newObject["abundanceMiddle"] =
            jsonObject.contains("abundanceMiddle") ? jsonObject["abundanceMiddle"].toDouble() : 0.0;
        newObject["rank"] = jsonObject.contains("rank") ? jsonObject["rank"].toInt() : 0;
        newObject["gene"] = jsonObject.contains("gene") ? jsonObject["gene"].toString() : " ";
        newObject["clusterName"] = jsonObject.contains("clusterName") ? jsonObject["clusterName"].toString() : " ";
        newObject["middleAbundanceClusterName"] = jsonObject.contains("middleAbundanceClusterName")
                                                      ? jsonObject["middleAbundanceClusterName"].toString()
                                                      : " ";
        newObject["color"] = jsonObject.contains("color") ? jsonObject["color"].toString() : "#000000";
        newObject["hastrait"] = jsonObject.contains("hastrait") ? jsonObject["hastrait"].toBool() : true;
        newObject["iscollapsed"] = jsonObject.contains("iscollapsed") ? jsonObject["iscollapsed"].toBool() : true;
    }

    if (jsonObject.contains("children")) {
        QJsonArray childrenArray = jsonObject["children"].toArray();
        QJsonArray newChildrenArray;

        for (int i = 0; i < childrenArray.size(); i++) {
            QJsonObject childObject = childrenArray[i].toObject();
            newChildrenArray.append(normalizeTreeNode(childObject, id));
        }

        newObject["children"] = newChildrenArray;

        // If the object has a "name" field, it's a leaf node and should not have "id", "score", and "width" fields
        if (!jsonObject.contains("name")) {
            newObject["id"] = id++;
            newObject["branchLength"] =
                jsonObject.contains("branchLength") ? jsonObject["branchLength"].toDouble() : 1.0;
            newObject["score"] = jsonObject.contains("score") ? jsonObject["score"].toDouble() : 1.0;
            newObject["width"] = jsonObject.contains("width") ? jsonObject["width"].toDouble() : 1.0;
        }
    }

    return newObject;
}

} // namespace

void XSCLoaderPlugin::loadData() {
    // Keep the accepted formats explicit so unsupported files cannot be mistaken for data.
    QString fileName = QFileDialog::getOpenFileName(nullptr, "Open File", "", "JSON and CSV Files (*.json *.csv)");
    _checkTypeValue = "None";
    if (fileName.isEmpty()) {
        return;
    }
    if (fileName.endsWith(".csv") || fileName.endsWith(".json")) {
        QFile file(fileName);

        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            throw DataLoadException(fileName, "File was not found at location.");

        if (fileName.endsWith(".csv")) {
            _loadedData.clear();
            qDebug() << "Loading CSV file: " << fileName;

            QTextStream in(&file);

            if (!file.atEnd()) {
                // Read data from the file
                while (!in.atEnd()) {
                    QString line = in.readLine();
                    if (line.trimmed().isEmpty())
                        continue;
                    // Retain the legacy handling of quoted comma-separated integer pairs.
                    QRegularExpression regex("\"([0-9]+),([0-9]+)\"");
                    line.replace(regex, "\\1\\2");
                    line.replace("\"", "");
                    QStringList tokens = line.split(",");
                    _loadedData.push_back(tokens);
                }
            } else {
                throw DataLoadException(fileName, "File is empty.");
            }
            // Drop blank trailing rows and normalize ragged rows to the header width.
            while (!_loadedData.empty() && _loadedData.back().isEmpty()) {
                _loadedData.pop_back();
            }

            if (!_loadedData.empty()) {
                const int maxColumns = _loadedData[0].size();
                for (int i = _loadedData.size() - 1; i >= 0; --i) {
                    QStringList& row = _loadedData[i];

                    while (!row.isEmpty() && row.back().isEmpty())
                        row.pop_back();

                    if (row.size() < maxColumns)
                        row += QStringList(maxColumns - row.size(), "");
                }
            }

            if (_loadedData.size() < 2 || _loadedData.front().isEmpty())
                throw DataLoadException(fileName, "CSV requires a header and at least one data row.");

            // Suffix duplicate labels so every imported dimension has a unique name.
            QStringList headerRow = _loadedData[0];
            std::map<QString, int> headerCount;
            for (int i = 0; i < headerRow.size(); ++i) {
                QString& header = headerRow[i];
                if (headerCount.count(header) > 0) {
                    // If the header is already in the map, increment its count and append the count to the header
                    header = header + "_" + QString::number(++headerCount[header]);
                } else {
                    // If the header is not in the map, add it with a count of 1
                    headerCount[header] = 1;
                }
            }

            _loadedData[0] = headerRow;
            QStringList uniqueStringColumns;
            // Unique, non-numeric string columns are candidates for species keys.
            for (int col = 0; col < headerRow.size(); ++col) {
                QStringList columnData;
                for (int row = 1; row < _loadedData.size(); ++row) {
                    columnData.push_back(_loadedData[row][col]);
                }

                if (areAllStrings(columnData) && areAllValuesUnique(columnData))
                    uniqueStringColumns.push_back(headerRow[col]);
            }

            const bool hasNumericColumn = containsNumericColumn(_loadedData);
            if (!uniqueStringColumns.isEmpty() && hasNumericColumn) {
                _checkTypeValue = "AllData";
            } else if (!uniqueStringColumns.isEmpty()) {
                _checkTypeValue = "MetaData";
            } else if (hasNumericColumn) {
                _checkTypeValue = "NormalData";
            }

            // Gather some knowledge about the data from the user
            auto fileNameString = fileName.toStdString();
            InputDialogCSV inputDialog(nullptr, fileNameString, _checkTypeValue, uniqueStringColumns);
            inputDialog.setModal(true);

            connect(&inputDialog, &InputDialogCSV::closeDialogCSV, this, &XSCLoaderPlugin::dialogClosedCSV);

            inputDialog.exec();

        } else if (fileName.endsWith(".json")) {
            _treeData = QJsonObject{};
            qDebug() << "Loading JSON file: " << fileName;
            QString message = "";
            QFile file(fileName);
            if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
                throw DataLoadException(fileName, "File was not found at location.");

            QByteArray jsonData = file.readAll();
            file.close();

            QJsonDocument doc = QJsonDocument::fromJson(jsonData);

            if (!doc.isNull()) {
                if (doc.isObject()) {
                    QJsonObject jsonObject = doc.object();

                    int id = 1;
                    _treeData = normalizeTreeNode(jsonObject, id);

                    message = "Processed";
                } else {
                    throw DataLoadException(fileName, "Expected a JSON object.");
                }
            } else {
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

void XSCLoaderPlugin::dialogClosedJSON(QString dataSetName, QString /*typeName*/) {
    // The converted tree is registered only after its complete structure is set.
    Dataset<XSCTree> treeDataset = mv::data().createDataset("XSCTree", dataSetName + "_Tree");
    events().notifyDatasetAdded(treeDataset);
    treeDataset->setTreeData(_treeData);
    events().notifyDatasetDataChanged(treeDataset);
}

std::vector<QString> XSCLoaderPlugin::extractStringColumnValues(int columnIndex) const {
    std::vector<QString> columnValues;

    // Check if the column index is valid
    if (_loadedData.empty() || columnIndex < 0 || columnIndex >= _loadedData.front().size()) {
        qWarning() << "Invalid column index: " << columnIndex;
        return columnValues;
    }

    // Gather the data for this column
    for (int row = 1; row < _loadedData.size(); ++row) { // Start from 1 to skip the header row
        columnValues.push_back(_loadedData[row][columnIndex]);
    }

    return columnValues;
}

std::vector<float> XSCLoaderPlugin::extractNumericColumnValues(int columnIndex) const {
    std::vector<float> columnValues;

    // Check if the column index is valid
    if (_loadedData.empty() || columnIndex < 0 || columnIndex >= _loadedData.front().size()) {
        qWarning() << "Invalid column index: " << columnIndex;
        return columnValues;
    }

    // Gather the data for this column
    for (int row = 1; row < _loadedData.size(); ++row) { // Start from 1 to skip the header row
        bool isNumeric;
        float value = _loadedData[row][columnIndex].toFloat(&isNumeric);
        if (isNumeric) {
            columnValues.push_back(value);
        } else {
            qWarning() << "Non-numeric value in numeric column: " << _loadedData[row][columnIndex];
        }
    }

    return columnValues;
}

/** Classifies CSV columns for the point-and-cluster import mode. */
std::pair<std::vector<int>, std::vector<int>> XSCLoaderPlugin::getColumnIndexes() const {
    std::vector<int> stringColumnIndexes;
    std::vector<int> numericColumnIndexes;

    // Get the column names
    QStringList columnNames = _loadedData[0];

    // Iterate over each column
    for (int col = 0; col < columnNames.size(); ++col) {
        QStringList columnData;

        // Gather the data for this column
        for (int row = 1; row < _loadedData.size(); ++row) { // Start from 1 to skip the header row
            columnData.push_back(_loadedData[row][col]);
        }

        // Check if any values in the column are strings
        if (std::any_of(columnData.begin(), columnData.end(), [](const QString& str) { return !isNumeric(str); })) {
            stringColumnIndexes.push_back(col);
        }

        // Check if any values in the column are numeric
        else if (std::any_of(columnData.begin(), columnData.end(), [](const QString& str) { return isNumeric(str); })) {
            numericColumnIndexes.push_back(col);
        }
    }

    return std::make_pair(stringColumnIndexes, numericColumnIndexes);
}

/** Classifies metadata columns as strings, numeric values, or hexadecimal colors. */
std::tuple<std::vector<int>, std::vector<int>, std::vector<int>> XSCLoaderPlugin::getValueIndexes() const {
    std::vector<int> stringColumnIndexes;
    std::vector<int> numericColumnIndexes;
    std::vector<int> colorColumnIndexes;

    // Get the column names
    QStringList columnNames = _loadedData[0];

    // Regular expression for hexadecimal color code
    QRegularExpression colorRegex("^#([A-Fa-f0-9]{6}|[A-Fa-f0-9]{3})$");

    // Iterate over each column
    for (int col = 0; col < columnNames.size(); ++col) {
        QStringList columnData;

        // Gather the data for this column
        for (int row = 1; row < _loadedData.size(); ++row) { // Start from 1 to skip the header row
            columnData.push_back(_loadedData[row][col]);
        }

        // Check if any values in the column are strings
        if (std::any_of(columnData.begin(), columnData.end(), [](const QString& str) { return !isNumeric(str); })) {
            // Check if any values in the column are colors
            if (std::any_of(columnData.begin(), columnData.end(),
                            [&colorRegex](const QString& str) { return colorRegex.match(str).hasMatch(); })) {
                colorColumnIndexes.push_back(col);
            } else {
                stringColumnIndexes.push_back(col);
            }
        } else { // If all values are numeric
            numericColumnIndexes.push_back(col);
        }
    }

    return std::make_tuple(stringColumnIndexes, numericColumnIndexes, colorColumnIndexes);
}

namespace {

using MetadataFields = std::map<QString, std::map<QString, std::map<QString, QString>>>;

/** Converts metadata grouped by leaf and field type to the tree metadata JSON shape. */
QJsonObject mapToJson(const MetadataFields& metadata) {
    QJsonObject obj;
    for (const auto& pair : metadata) {
        QJsonObject innerObj;
        for (const auto& innerPair : pair.second) {
            QJsonObject innerInnerObj;
            for (const auto& innerInnerPair : innerPair.second) {
                innerInnerObj[innerInnerPair.first] = innerInnerPair.second;
            }
            innerObj[innerPair.first] = innerInnerObj;
        }
        obj[pair.first] = innerObj;
    }
    return obj;
}

QString mapToJsonString(const MetadataFields& metadata) {
    QJsonObject obj = mapToJson(metadata);
    QJsonDocument doc(obj);
    return doc.toJson(QJsonDocument::Compact);
}

} // namespace

void XSCLoaderPlugin::dialogClosedCSV(QString dataSetName, QString typeName, QString leafColumn) {
    if (_checkTypeValue != "AllData" && _checkTypeValue != "MetaData" && _checkTypeValue != "NormalData")
        return;

    const QStringList headerColumnNames = _loadedData[0];

    // Point and cluster imports use numeric columns as dimensions and string columns as groups.
    if (typeName == "Normal") {
        const auto columnIndexes = getColumnIndexes();
        const std::vector<int>& stringColumnIndexes = columnIndexes.first;
        const std::vector<int>& numericColumnIndexes = columnIndexes.second;

        // Keep the flattened point buffer layout without truncating fractional values.
        std::vector<float> pointData;
        std::vector<QString> dimensionNames;
        for (int columnIndex : numericColumnIndexes) {
            const std::vector<float> numericValues = extractNumericColumnValues(columnIndex);
            for (float value : numericValues)
                pointData.push_back(value);
            dimensionNames.push_back(headerColumnNames[columnIndex]);
        }

        // Avoid creating a dataset with zero dimensions if the input cannot provide numeric columns.
        if (dimensionNames.empty())
            return;

        Dataset<Points> pointValuesDataset = mv::data().createDataset("Points", dataSetName);
        events().notifyDatasetAdded(pointValuesDataset);
        pointValuesDataset->setData(pointData.data(), pointData.size() / dimensionNames.size(), dimensionNames.size());
        pointValuesDataset->setDimensionNames(dimensionNames);
        events().notifyDatasetDataChanged(pointValuesDataset);

        for (int columnIndex : stringColumnIndexes) {
            const QString clusterDatasetName = headerColumnNames[columnIndex];
            const std::vector<QString> stringValues = extractStringColumnValues(columnIndex);
            std::map<QString, std::vector<unsigned>> clusterDetails;
            for (unsigned rowIndex = 0; rowIndex < stringValues.size(); ++rowIndex)
                clusterDetails[stringValues[rowIndex]].push_back(rowIndex);

            Dataset<Clusters> clusterValuesDataset =
                mv::data().createDataset("Cluster", clusterDatasetName, pointValuesDataset);
            events().notifyDatasetAdded(clusterValuesDataset);
            for (const auto& [clusterName, indices] : clusterDetails) {
                Cluster cluster;
                cluster.setName(clusterName);
                cluster.setIndices(indices);
                cluster.setColor(QColor(Qt::gray));
                clusterValuesDataset->addCluster(cluster);
            }
            events().notifyDatasetDataChanged(clusterValuesDataset);
        }
        return;
    }

    if (typeName != "Meta")
        return;

    // The selected leaf column is the key used to attach each metadata record to a tree leaf.
    int leafColumnIndex = 0;
    for (int columnIndex = 0; columnIndex < headerColumnNames.size(); ++columnIndex) {
        if (headerColumnNames[columnIndex] == leafColumn) {
            leafColumnIndex = columnIndex;
            break;
        }
    }

    std::vector<int> stringColumnIndexes;
    std::vector<int> numericColumnIndexes;
    std::vector<int> colorColumnIndexes;
    std::tie(stringColumnIndexes, numericColumnIndexes, colorColumnIndexes) = getValueIndexes();
    const std::vector<QString> keyValues = extractStringColumnValues(leafColumnIndex);

    MetadataFields metadataByKey;
    for (int rowIndex = 0; rowIndex < keyValues.size(); ++rowIndex) {
        if (!stringColumnIndexes.empty()) {
            std::map<QString, QString> stringValues;
            for (int columnIndex : stringColumnIndexes)
                stringValues[headerColumnNames[columnIndex]] = _loadedData[rowIndex + 1][columnIndex];
            metadataByKey[keyValues[rowIndex]]["String"] = stringValues;
        }

        if (!colorColumnIndexes.empty()) {
            std::map<QString, QString> colorValues;
            for (int columnIndex : colorColumnIndexes)
                colorValues[headerColumnNames[columnIndex]] = _loadedData[rowIndex + 1][columnIndex];
            metadataByKey[keyValues[rowIndex]]["Color"] = colorValues;
        }

        if (!numericColumnIndexes.empty()) {
            std::map<QString, QString> numericValues;
            for (int columnIndex : numericColumnIndexes)
                numericValues[headerColumnNames[columnIndex]] = _loadedData[rowIndex + 1][columnIndex];
            metadataByKey[keyValues[rowIndex]]["Numeric"] = numericValues;
        }
    }

    const QString jsonString = mapToJsonString(metadataByKey);
    Dataset<XSCTreeMeta> metaValuesDataset = mv::data().createDataset("XSCTreeMeta", dataSetName);
    events().notifyDatasetAdded(metaValuesDataset);

    const QJsonDocument document = QJsonDocument::fromJson(jsonString.toUtf8());
    if (!document.isNull() && document.isObject()) {
        metaValuesDataset->setTreeMetaData(document.object());
        events().notifyDatasetDataChanged(metaValuesDataset);
    } else if (document.isNull()) {
        qDebug() << "Invalid JSON...";
    } else {
        qDebug() << "Document is not an object";
    }
}

XSCLoaderPluginFactory::XSCLoaderPluginFactory() { setIconByName("file-import"); }

XSCLoaderPlugin* XSCLoaderPluginFactory::produce() { return new XSCLoaderPlugin(this); }

mv::DataTypes XSCLoaderPluginFactory::supportedDataTypes() const {
    DataTypes supportedTypes;
    supportedTypes.append(PointType);
    supportedTypes.append(ClusterType);
    return supportedTypes;
}
