#pragma once

#include <QObject>
#include <QVariantMap>

#include <memory>

#include "RLMMInterface.hpp"

class ExamplePluginWidget;

// What RLMM Toolkit loads. RLMMInterface.hpp explains when it calls what.
class ExamplePlugin : public QObject, public RLMMInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID RLMMInterface_iid)
    Q_INTERFACES(RLMMInterface)

public:
    ExamplePlugin();
    ~ExamplePlugin();

    QVariantMap manifest() const override;
    QWidget* start() override;
    void tabOpened() override;
    void stop() override;

private:
    std::unique_ptr<ExamplePluginWidget> mWidget;    // Only exists between start() and stop()
};
