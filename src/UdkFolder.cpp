#include "UdkFolder.hpp"

namespace {

const char* const SOURCES = "Development/Src";
const char* const INI = "UDKGame/Config/DefaultEngine.ini";

}

UdkFolder::UdkFolder(const QString& path) :
    mDir(path)
{
}

QString UdkFolder::problem() const {
    if (mDir.path().isEmpty() || mDir.path() == "." || !mDir.exists()) {
        return "Select the UDK installation folder";
    }
    for (const char* const path : { SOURCES, INI }) {
        if (!mDir.exists(path)) {
            return "Invalid UDK folder. Not found: " + QDir::toNativeSeparators(path);
        }
    }
    return {};
}
