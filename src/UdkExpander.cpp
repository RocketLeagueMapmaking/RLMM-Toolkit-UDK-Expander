#include "UdkExpander.hpp"

#include "UdkExpanderWidget.hpp"
#include "PluginManifest.hpp"

UdkExpander::UdkExpander() = default;
UdkExpander::~UdkExpander() = default;

// Edit PluginManifest.hpp instead of this
QVariantMap UdkExpander::manifest() const {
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

QWidget* UdkExpander::start() {
    mWidget = std::make_unique<UdkExpanderWidget>();
    return mWidget.get();
}

void UdkExpander::tabOpened() {
    mWidget->refresh();
    mWidget->updateRepositoryOnce();
}

void UdkExpander::stop() {
    mWidget.reset();
}
