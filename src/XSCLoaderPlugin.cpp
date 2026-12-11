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
#include <QSet>
#include <set>
#include <iostream>
#include <string>
#include <map>
#include <limits.h>
#include <sstream>
#include <QFileDialog>
#include <QJsonObject>
#include <QJsonDocument>
#include <sstream>


Q_PLUGIN_METADATA(IID "nl.tudelft.XSCLoaderPlugin")

using namespace mv;

// =============================================================================
// View
// =============================================================================

XSCLoaderPlugin::XSCLoaderPlugin(const PluginFactory* factory):
    LoaderPlugin(factory),
    _dataSetName("")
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

/**
 * Mandatory override function. Gets called when someone selects the XSC Loader option
 * from the menu containing loader plugins. This function is responsible for opening the
 * file(s) the user wants to open, process them appropriately and pass the final data to the core.
 */

bool areAllStrings(const QStringList& list) {
    for (const QString& str : list) {
        bool numeric = false;
        str.toDouble(&numeric);
        if (numeric || str.trimmed().isEmpty()) {
            // If conversion to int is successful or the string is empty,
            // it's not a pure string value
            return false;
        }
    }
    return true;
}



bool areAllNumeric(const QStringList& list) {
    for (const QString& str : list) {
        bool numeric = false;
        str.toDouble(&numeric);
        if (!numeric) {
            return false;
        }
    }
    return true;
}

bool areAllValuesUnique(const QStringList& list) {
    QSet<QString> uniqueSet;

    for (const QString& str : list) {
        if (uniqueSet.contains(str)) {
            return false;  // Found a duplicate
        }
        uniqueSet.insert(str);
    }

    return true;  // All values are unique
}

bool areAllValuesNonEmpty(const QStringList& list) {
    // Check if all values are non-empty
    for (const QString& str : list) {
        if (str.isEmpty()) {
            return false;  // Found an empty string
        }
    }
    return true;  // All values are non-empty
}

bool areListsEqual(const QStringList& list1, const QStringList& list2) {
    if (list1.size() != list2.size()) {
        return false;  // Different sizes, can't be equal
    }

    for (int i = 0; i < list1.size(); ++i) {
        if (list1.at(i) != list2.at(i)) {
            return false;  // Different elements at the same position
        }
    }

    return true;  // Lists are equal
}

bool areAllValuesNumeric(const std::vector<QStringList>& data) {
    for (const auto& strList : data) {
        for (const QString& str : strList) {
            bool isNumeric;
            str.toDouble(&isNumeric);  // Try to convert to a double
            if (!isNumeric) {
                return false;  // Found a non-numeric value
            }
        }
    }
    return true;  // All values are numeric
}
bool areAllValuesZeroOrOne(const std::vector<QStringList>& data) {
    for (const auto& strList : data) {
        for (const QString& str : strList) {
            bool isNumeric;
            double numericValue = str.toDouble(&isNumeric);

            if (!isNumeric || (numericValue != 0.0 && numericValue != 1.0)) {
                return false;  // Found a non-0 or non-1 value
            }
        }
    }
    return true;  // All values are 0 or 1
}


bool areAllValuesNonEmpty(const std::vector<QStringList>& loadedData) {
    for (const auto& tokens : loadedData) {
        for (const QString& value : tokens) {
            if (value.isEmpty()) {
                return false; // At least one value is empty
            }
        }
    }
    return true; // All values are non-empty
}
bool isNumeric(const QString& str)
{
    bool ok;
    QString copy = str;
    copy.remove(',');
    copy.toDouble(&ok);
    return ok;
}
bool hasNumericColumn(const std::vector<QStringList>& loadedData)
{
    for (const auto& row : loadedData)
    {
        for (const QString& element : row)
        {
            if (isNumeric(element))
            {
                return true; // At least one column is numeric
            }
        }
    }
    return false; // No numeric column found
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
    checkTypeValue = "None";
    if (fileName.isEmpty())
    {
        return;
    }
    if (fileName.endsWith(".csv") || fileName.endsWith(".json"))
    {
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
                    QRegularExpression regex("\"([0-9]+),([0-9]+)\"");
                    line.replace(regex, "\\1\\2");
                    line.replace("\"", "");
                    QStringList tokens = line.split(",");
                    _loadedData.push_back(tokens);
                }
            }
            else
            {
                throw DataLoadException(fileName, "File is empty.");
            }
            // Remove last empty rows
            while (!_loadedData.empty() && _loadedData.back().isEmpty())
            {
                _loadedData.pop_back();
            }

            // Remove last empty columns
            if (!_loadedData.empty())
            {
                int maxColumns = _loadedData[0].size();

                for (int i = _loadedData.size() - 1; i >= 0; --i)
                {
                    QStringList& row = _loadedData[i];

                    while (!row.isEmpty() && row.back().isEmpty())
                    {
                        row.pop_back();
                    }

                    if (row.size() < maxColumns)
                    {
                        // Add empty strings to make the row size equal to maxColumns
                        row += QStringList(maxColumns - row.size(), "");
                    }
                }
            }
            if (_loadedData.size() < 2 || _loadedData.front().isEmpty())
                throw DataLoadException(fileName, "CSV requires a header and at least one data row.");
            //  Extract header row
            QStringList headerRow = _loadedData[0];
            std::map<QString, int> headerCount;
            for (int i = 0; i < headerRow.size(); ++i) {
                QString& header = headerRow[i];
                if (headerCount.count(header) > 0) {
                    // If the header is already in the map, increment its count and append the count to the header
                    header = header + "_" + QString::number(++headerCount[header]);
                }
                else {
                    // If the header is not in the map, add it with a count of 1
                    headerCount[header] = 1;
                }
            }

            // Update the header row in the loaded data
            _loadedData[0] = headerRow;
            QStringList uniqueStringColumns;
            if (!_loadedData.empty())
            {


                // Create a list to store the names of columns that only contain unique string values


                // Iterate over each column
                for (int col = 0; col < headerRow.size(); ++col) {
                    QStringList columnData;

                    // Gather the data for this column
                    for (int row = 1; row < _loadedData.size(); ++row) {  // Start from 1 to skip the header row
                        columnData.push_back(_loadedData[row][col]);
                    }

                    // Check if all values in the column are strings and unique
                    if (areAllStrings(columnData) && areAllValuesUnique(columnData)) {
                        uniqueStringColumns.push_back(headerRow[col]);
                    }
                }
                bool checkNumeric = hasNumericColumn(_loadedData);

                if (uniqueStringColumns.count() > 0 && checkNumeric)
                {
                    checkTypeValue = "AllData";
                }

                else if (uniqueStringColumns.count() > 0)
                {
                    checkTypeValue = "MetaData";
                }

                else if (hasNumericColumn(_loadedData))
                {
                    checkTypeValue = "NormalData";
                }


            }


            // Gather some knowledge about the data from the user
            auto fileNameString = fileName.toStdString();
            InputDialogCSV inputDialog(nullptr, fileNameString, checkTypeValue, uniqueStringColumns);
            inputDialog.setModal(true);

            connect(&inputDialog, &InputDialogCSV::closeDialogCSV, this, &XSCLoaderPlugin::dialogClosedCSV);


            int inputOk = inputDialog.exec();


        }
        else if (fileName.endsWith(".json")) {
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


            int inputOk = inputDialog.exec();
        }
    }

}

// Function to generate a distance matrix
std::vector<std::vector<float>> generateDistanceMatrix(const std::vector<ClusterInput>& clusterOrder, std::vector<QString> species) {
    // Sort species in alphabetical order

    int numSpecies = species.size();

    // Initialize distance matrix with 0
    std::vector<std::vector<float>> distanceMatrix(numSpecies, std::vector<float>(numSpecies, 0));

    // Create a map to store the desired order of clustering
    std::map<std::string, int> orderMap;
    int order = 0;
    for (const auto& input : clusterOrder) {
        if (orderMap.count(input.value1) == 0) {
            orderMap[input.value1] = order++;
        }
        if (orderMap.count(input.value2) == 0) {
            orderMap[input.value2] = order++;
        }
    }

    // Set distances based on desired clustering
    for (int i = 0; i < numSpecies; ++i) {
        for (int j = i + 1; j < numSpecies; ++j) {
            // Set distance based on the order in which clusters should be merged
            int order_i = (orderMap.count(species[i].toStdString()) > 0) ? orderMap[species[i].toStdString()] : INT_MAX;
            int order_j = (orderMap.count(species[j].toStdString()) > 0) ? orderMap[species[j].toStdString()] : INT_MAX;
            distanceMatrix[i][j] = distanceMatrix[j][i] = std::max(order_i, order_j);
        }
    }

    return distanceMatrix;
}


void storeColumns(const std::vector<QStringList>& loadedData, std::map<int, std::vector<float>>& numericColumns, std::map<int, std::vector<std::string>>& stringColumns, std::map<int, std::string>& columnNames) {
    // Assuming headerRow is already initialized
    QStringList headerRow = loadedData[0];
    int numRows = loadedData.size() - 1; // Number of rows excluding the header

    for (int col = 0; col < headerRow.size(); ++col) {
        // Get column name
        std::string columnName = headerRow[col].toStdString();
        columnNames[col] = columnName;

        // Check if the column is numeric
        bool isNumericColumn = true;
        for (int row = 1; row < loadedData.size(); ++row) {
            bool isNumericValue;
            loadedData[row][col].toFloat(&isNumericValue);
            if (!isNumericValue) {
                isNumericColumn = false;
                break;
            }
        }

        // Store values based on whether the column is numeric or not
        if (isNumericColumn) {
            std::vector<float> numericValues;
            for (int row = 1; row <= numRows; ++row) {
                float value = -1.0; // Placeholder for missing numeric value
                if (row < loadedData.size()) {
                    bool isNumericValue;
                    value = loadedData[row][col].toFloat(&isNumericValue);
                    if (!isNumericValue) {
                        value = -1.0; // If the value is not numeric, use the placeholder
                    }
                }
                numericValues.push_back(value);
            }
            numericColumns[col] = numericValues;
        }
        else {
            std::vector<std::string> stringValues;
            for (int row = 1; row <= numRows; ++row) {
                std::string value = "None"; // Placeholder for missing non-numeric value
                if (row < loadedData.size()) {
                    value = loadedData[row][col].toStdString();
                }
                stringValues.push_back(value);
            }
            stringColumns[col] = stringValues;
        }
    }
}

void XSCLoaderPlugin::dialogClosedJSON(QString dataSetName, QString typeName)
{
    // Generate distance matrix
    std::vector<std::vector<float>> distanceMatrix = generateDistanceMatrix(_speciesOrder, _speciesNames);

    Dataset<XSCTree> treeDataset = mv::data().createDataset("XSCTree", dataSetName + "_Tree");
    events().notifyDatasetAdded(treeDataset);
    treeDataset->setTreeData(_treeData);
    QJsonDocument jsonDoc(_treeData);
    QString jsonString = jsonDoc.toJson();



    events().notifyDatasetDataChanged(treeDataset);



}

void XSCLoaderPlugin::dialogClosedCSCBIN(QString dataSetName, QString TypeName)
{





        DataMain mainData= _binSetRead.dataMain;
        std::vector<DataClusterForADataset> clusterDataContainer = _binSetRead.dataClustersDerived;
        std::vector<DataPointsDerived> derivedPointsDataContainer= _binSetRead.dataPointsDerived;


        //processMainData
        int NumberOfRows= mainData.rows;
        int mainDataNumOfDims = mainData.columns;
        std::vector<QString> mainDataDimensionNames;
        for (const auto& str : mainData.dimensionNames) {
            mainDataDimensionNames.push_back(QString::fromStdString(str));
        }

        Dataset<Points> pointValuesDataset = mv::data().createDataset("Points", dataSetName);
        events().notifyDatasetAdded(pointValuesDataset);
        pointValuesDataset->setData(mainData.values.data(), NumberOfRows, mainData.columns);
        pointValuesDataset->setDimensionNames(mainDataDimensionNames);
        events().notifyDatasetDataChanged(pointValuesDataset);

        //process Derived PointData
        for (auto derivedPointsData : derivedPointsDataContainer)
        {

            QString datasetName = "Blank";
                if (derivedPointsData.derivedpointdatasetName!="")
                {
                    datasetName = QString::fromStdString(derivedPointsData.derivedpointdatasetName);
                }
            Dataset<Points>  derivedPointsDataset = mv::data().createDataset("Points", datasetName, pointValuesDataset);
            events().notifyDatasetAdded(derivedPointsDataset);
            derivedPointsDataset->setData(derivedPointsData.values.data(), derivedPointsData.rows, derivedPointsData.columns);

            std::vector<QString> derivedDataDimensionNames;
            for (const auto& str : derivedPointsData.dimensionNames) {
                derivedDataDimensionNames.push_back(QString::fromStdString(str));
            }
            derivedPointsDataset->setDimensionNames(derivedDataDimensionNames);
            events().notifyDatasetDataChanged(derivedPointsDataset);
        }

        //processDerivedClusterData
        for (auto clusterDatasets : clusterDataContainer)
        {
            Dataset<Clusters>  clusterValuesDataset = mv::data().createDataset("Cluster", QString::fromStdString(clusterDatasets.derivedclusterdatasetName), pointValuesDataset);
            events().notifyDatasetAdded(clusterValuesDataset);

            for (auto clusterDetails : clusterDatasets.clusterValues)
            {
                Cluster cluster;
                cluster.setName(QString::fromStdString(clusterDetails.clusterName));
                std::vector<uint32_t> indices(clusterDetails.clusterIndices.begin(), clusterDetails.clusterIndices.end());
                cluster.setIndices(indices);
                cluster.setColor(QColor(QString::fromStdString(clusterDetails.clusterColor)));
                clusterValuesDataset->addCluster(cluster);
            }
            events().notifyDatasetDataChanged(clusterValuesDataset);

        }

}

std::vector<QString> XSCLoaderPlugin::extractStringColumnValues(int columnIndex) {
    std::vector<QString> columnValues;

    // Check if the column index is valid
    if (_loadedData.empty() || columnIndex < 0 || columnIndex >= _loadedData.front().size()) {
        qWarning() << "Invalid column index: " << columnIndex;
        return columnValues;
    }

    // Gather the data for this column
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

    // Gather the data for this column
    for (int row = 1; row < _loadedData.size(); ++row) {  // Start from 1 to skip the header row
        bool isNumeric;
        float value = _loadedData[row][columnIndex].toFloat(&isNumeric);
        if (isNumeric) {
            columnValues.push_back(value);
        }
        else {
            qWarning() << "Non-numeric value in numeric column: " << _loadedData[row][columnIndex];
        }
    }

    return columnValues;
}

std::pair<std::vector<int>, std::vector<int>> XSCLoaderPlugin::getColumnIndexes() {
    std::vector<int> stringColumnIndexes;
    std::vector<int> numericColumnIndexes;

    // Get the column names
    QStringList columnNames = _loadedData[0];

    // Iterate over each column
    for (int col = 0; col < columnNames.size(); ++col) {
        QStringList columnData;

        // Gather the data for this column
        for (int row = 1; row < _loadedData.size(); ++row) {  // Start from 1 to skip the header row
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


std::tuple<std::vector<int>, std::vector<int>, std::vector<int>> XSCLoaderPlugin::getValueIndexes() {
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
        for (int row = 1; row < _loadedData.size(); ++row) {  // Start from 1 to skip the header row
            columnData.push_back(_loadedData[row][col]);
        }

        // Check if any values in the column are strings
        if (std::any_of(columnData.begin(), columnData.end(), [](const QString& str) { return !isNumeric(str); })) {
            // Check if any values in the column are colors
            if (std::any_of(columnData.begin(), columnData.end(), [&colorRegex](const QString& str) { return colorRegex.match(str).hasMatch(); })) {
                colorColumnIndexes.push_back(col);
            }
            else {
                stringColumnIndexes.push_back(col);
            }
        }
        else {  // If all values are numeric
            numericColumnIndexes.push_back(col);
        }
    }

    return std::make_tuple(stringColumnIndexes, numericColumnIndexes, colorColumnIndexes);
}



QJsonObject mapToJson(const std::map<QString, std::map<QString, std::map<QString, QString>>>& map) {
    QJsonObject obj;
    for (const auto& pair : map) {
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

// Function to convert std::map to JSON formatted string
QString mapToJsonString(const std::map<QString, std::map<QString, std::map<QString, QString>>>& map) {
    QJsonObject obj = mapToJson(map);
    QJsonDocument doc(obj);
    return doc.toJson(QJsonDocument::Compact);
}
void XSCLoaderPlugin::dialogClosedCSV(QString dataSetName, QString typeName,QString leafColumn)
{


    if (checkTypeValue ==  "AllData" || checkTypeValue == "MetaData")
    {
        QStringList headerColumnNames = _loadedData[0];
        if (typeName == "Normal")
        {
            auto columnIndexes = getColumnIndexes();
            std::vector<int> stringColumnIndexes = columnIndexes.first;
            std::vector<int> numericColumnIndexes = columnIndexes.second;
            std::vector<int> pointData;
            std::vector<QString>   dimensionNames;
            for (int i = 0; i < numericColumnIndexes.size(); i++)
            {
                std::vector<float> numericValues = extractNumericColumnValues(numericColumnIndexes[i]);
                for (int j = 0; j < numericValues.size(); j++)
                {
                    pointData.push_back(numericValues[j]);
                }
                dimensionNames.push_back(headerColumnNames[numericColumnIndexes[i]]);
            }
            Dataset<Points> pointValuesDataset = mv::data().createDataset("Points", dataSetName);
            events().notifyDatasetAdded(pointValuesDataset);
            pointValuesDataset->setData(pointData.data(), pointData.size() / dimensionNames.size(), dimensionNames.size());
            pointValuesDataset->setDimensionNames(dimensionNames);
            events().notifyDatasetDataChanged(pointValuesDataset);


            for (int i = 0; i < stringColumnIndexes.size(); i++)
            {
                QString clusterDatasetName = headerColumnNames[stringColumnIndexes[i]];
                std::vector<QString> stringValues = extractStringColumnValues(stringColumnIndexes[i]);
                std::map<QString, std::vector<unsigned>> clusterDetailsContainer;
                for (unsigned j = 0; j < stringValues.size(); ++j) {
                    clusterDetailsContainer[stringValues[j]].push_back(j);
                }
                Dataset<Clusters> clusterValuesDataset = mv::data().createDataset("Cluster", clusterDatasetName, pointValuesDataset);
                events().notifyDatasetAdded(clusterValuesDataset);
                for (const auto& pair : clusterDetailsContainer) {
                    Cluster cluster;
                    cluster.setName(pair.first);
                    cluster.setIndices(pair.second);
                    cluster.setColor(QColor(Qt::gray));
                    clusterValuesDataset->addCluster(cluster);
                }
                events().notifyDatasetDataChanged(clusterValuesDataset);
            }

        }
        else if (typeName == "Meta")
        {
            int columnNIndex=0;
            std::map <QString, std::pair<QString, QString>> metaData;
            for (int i = 0; i < headerColumnNames.size(); i++)
            {
                if (headerColumnNames[i] == leafColumn)
                {
                    columnNIndex=i;
                    break;
                }

            }

            std::vector<int> stringColumnIndexes, numericColumnIndexes, colorColumnIndexes;
            std::tie(stringColumnIndexes, numericColumnIndexes, colorColumnIndexes) = getValueIndexes();
            std::vector<QString> keyValues= extractStringColumnValues(columnNIndex);



            std::map<QString, std::map<QString, std::map<QString,QString>>> metaDataMap;

            for (int i = 0; i < keyValues.size(); i++)
            {

                if (stringColumnIndexes.size() > 0) {
                    std::map<QString, QString> tempMapInnerString;

                    for (int j = 0; j < stringColumnIndexes.size(); j++)
                    {

                        tempMapInnerString[headerColumnNames[stringColumnIndexes[j]]] = _loadedData[i + 1][stringColumnIndexes[j]];
                    }
                    metaDataMap[keyValues[i]]["String"] = tempMapInnerString;
                }


                if (colorColumnIndexes.size() > 0) {
                    std::map<QString,QString> tempMapInnerColor;

                    for (int j = 0; j < colorColumnIndexes.size(); j++)
                    {

                        tempMapInnerColor[headerColumnNames[colorColumnIndexes[j]]] = _loadedData[i + 1][colorColumnIndexes[j]];
                    }
                    metaDataMap[keyValues[i]]["Color"] = tempMapInnerColor;
                }

                ;
                if (numericColumnIndexes.size() > 0) {
                    std::map<QString, QString> tempMapInnerNumeric;

                    for (int j = 0; j < numericColumnIndexes.size(); j++)
                    {

                        tempMapInnerNumeric[headerColumnNames[numericColumnIndexes[j]]] = _loadedData[i + 1][numericColumnIndexes[j]];
                    }
                    metaDataMap[keyValues[i]]["Numeric"] = tempMapInnerNumeric;

                }

            }


            QString jsonString = mapToJsonString(metaDataMap);
            Dataset<XSCTreeMeta> metaValuesDataset = mv::data().createDataset("XSCTreeMeta", dataSetName);
            events().notifyDatasetAdded(metaValuesDataset);


            QJsonDocument doc = QJsonDocument::fromJson(jsonString.toUtf8());

            if (!doc.isNull())
            {
                if (doc.isObject())
                {
                    QJsonObject jsonObj = doc.object();
                    metaValuesDataset->setTreeMetaData(jsonObj);
                    events().notifyDatasetDataChanged(metaValuesDataset);
                    // Now jsonObj holds your JSON object
                }
                else
                {
                    qDebug() << "Document is not an object";
                }
            }
            else
            {
                qDebug() << "Invalid JSON...\n";// << jsonString;
            }






        }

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
