#pragma once

#include <LoaderPlugin.h>

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <string>
#include <tuple>
#include <utility>
#include <vector>

/** Imports CSV point/cluster data and reference-tree JSON data into ManiVault. */
class XSCLoaderPlugin : public mv::plugin::LoaderPlugin {
    Q_OBJECT

public:
    explicit XSCLoaderPlugin(const mv::plugin::PluginFactory* factory);

    void init() override;
    void loadData() override;

public slots:
    void dialogClosedCSV(QString dataSetName, QString typeName, QString leafColumn);
    void dialogClosedJSON(QString dataSetName, QString typeName);

private:
    std::vector<QString> extractStringColumnValues(int columnIndex) const;
    std::vector<float> extractNumericColumnValues(int columnIndex) const;
    std::pair<std::vector<int>, std::vector<int>> getColumnIndexes() const;
    std::tuple<std::vector<int>, std::vector<int>, std::vector<int>> getValueIndexes() const;

    std::vector<QStringList> _loadedData;
    std::string _checkTypeValue = "None";
    QJsonObject _treeData;
};

/** Factory registered by ManiVault to create the loader plugin. */
class XSCLoaderPluginFactory : public mv::plugin::LoaderPluginFactory {
    Q_INTERFACES(mv::plugin::LoaderPluginFactory mv::plugin::PluginFactory)
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "nl.tudelft.XSCLoaderPlugin" FILE "XSCLoaderPlugin.json")

public:
    XSCLoaderPluginFactory();

    XSCLoaderPlugin* produce() override;
    mv::DataTypes supportedDataTypes() const override;
};
