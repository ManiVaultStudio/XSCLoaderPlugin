#pragma once

#include <LoaderPlugin.h>
#include "InputDialogCSV.h"
#include "InputDialogJSON.h"
#include "InputDialogCSCBIN.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include "XSCTreeData/XSCTreeData.h"
#include "XSCTreeMetaData/XSCTreeMetaData.h"

#include <QRandomGenerator>
#include <QtMath>
#include <fstream>
#include <iostream>
#include <set>
using namespace mv::plugin;
struct DataMain
{
    int rows;
    int columns;
    std::vector<float> values;
    std::vector<std::string> dimensionNames;
    std::string  mainDatasetName;
};

struct SingleClusterContainer
{
    std::string clusterName;
    std::string clusterColor;
    std::vector<int> clusterIndices;
};

struct DataClusterForADataset
{
    std::vector<SingleClusterContainer> clusterValues;
    std::string                         derivedclusterdatasetName;
};

struct DataPointsDerived
{
    int rows;
    int columns;
    std::vector<float> values;
    std::vector<std::string> dimensionNames;
    std::string derivedpointdatasetName;
};

struct BinSet
{
    DataMain dataMain;
    std::vector<DataClusterForADataset> dataClustersDerived;
    std::vector<DataPointsDerived> dataPointsDerived;
};

// =============================================================================
// Loader
// =============================================================================
class XSCLoaderPlugin : public LoaderPlugin
{
    Q_OBJECT
public:
    XSCLoaderPlugin(const PluginFactory* factory);
    ~XSCLoaderPlugin(void) override;
    
    void init() override;

    void loadData() Q_DECL_OVERRIDE;

public slots:
    void dialogClosedCSV(QString dataSetName, QString TypeName, QString leafColumn);
    void dialogClosedJSON(QString dataSetName, QString TypeName);
    void dialogClosedCSCBIN(QString dataSetName, QString TypeName);
    std::pair<std::vector<int>, std::vector<int>> getColumnIndexes();
    std::tuple<std::vector<int>, std::vector<int>, std::vector<int>> getValueIndexes();
    std::vector<QString> extractStringColumnValues(int columnIndex);
    std::vector<float> extractNumericColumnValues(int columnIndex);

private:
    std::vector<QStringList> _loadedData;
    QJsonObject _treeData;  
    BinSet _binSetRead{};
};


// =============================================================================
// Factory
// =============================================================================

class XSCLoaderPluginFactory : public LoaderPluginFactory
{
    Q_INTERFACES(mv::plugin::LoaderPluginFactory mv::plugin::PluginFactory)
    Q_OBJECT
    Q_PLUGIN_METADATA(IID   "nl.tudelft.XSCLoaderPlugin"
                      FILE  "XSCLoaderPlugin.json")
    
public:
    XSCLoaderPluginFactory(void);
    ~XSCLoaderPluginFactory(void) override {}
    XSCLoaderPlugin* produce() override;

    mv::DataTypes supportedDataTypes() const override;
};
