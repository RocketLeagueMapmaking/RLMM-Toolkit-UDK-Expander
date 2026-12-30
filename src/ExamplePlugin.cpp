#include "ExamplePlugin.hpp"

#include "ExamplePluginWidget.hpp"
#include "PluginManifest.hpp"

ExamplePlugin::ExamplePlugin() = default;
ExamplePlugin::~ExamplePlugin() = default;

// Edit PluginManifest.hpp instead of this
QVariantMap ExamplePlugin::manifest() const {
    return {
        { "id", PluginManifest::ID },
        { "title", PluginManifest::TITLE },
        { "author", PluginManifest::AUTHOR },
        { "version", PluginManifest::VERSION },
        { "description", PluginManifest::DESCRIPTION },
        { "website", PluginManifest::WEBSITE },
        { "toolkitVersionMin", PluginManifest::TOOLKIT_VERSION_MIN },
        { "icon", PluginManifest::ICON },
    };
}

QWidget* ExamplePlugin::start() {
    mWidget = std::make_unique<ExamplePluginWidget>();
    return mWidget.get();
}

void ExamplePlugin::tabOpened() {
    mWidget->updateRocketLeaguePath();
}

void ExamplePlugin::stop() {
    mWidget.reset();
}
