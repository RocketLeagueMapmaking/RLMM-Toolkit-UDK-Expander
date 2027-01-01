#include "EngineIni.hpp"

#include <QList>
#include <QRegularExpression>
#include <QStringList>

#include "IniText.hpp"

namespace {

const char* const SECTION = "[UnrealEd.EditorEngine]";

// Where the packages are, as line numbers
struct PackageLines {
    int section = -1;      // The section's title, or -1 if there is no such section
    int insertAt = -1;     // Behind the last of the other packages
    QList<int> own;        // The package in question
};

PackageLines findPackage(const QStringList& lines, const QString& package) {
    static const QRegularExpression pattern("^\\s*[+.]?EditPackages\\s*=\\s*\"?(\\w+)", QRegularExpression::CaseInsensitiveOption);

    PackageLines found;
    for (int i = 0; i < lines.size(); ++i) {
        const QString line = lines[i].trimmed();
        if (line.startsWith('[')) {
            if (found.section >= 0) {
                break;
            }
            if (line.compare(SECTION, Qt::CaseInsensitive) == 0) {
                found.section = i;
                found.insertAt = i + 1;
            }
            continue;
        }
        const QRegularExpressionMatch match = pattern.match(line);
        if (found.section < 0 || !match.hasMatch()) {
            continue;
        }
        if (match.captured(1).compare(package, Qt::CaseInsensitive) == 0) {
            found.own.append(i);
        }
        else {
            found.insertAt = i + 1;
        }
    }
    return found;
}

void add(QStringList& lines, const QString& package) {
    PackageLines found = findPackage(lines, package);
    if (found.own.size() == 1 && found.own.first() >= found.insertAt) {
        return;
    }
    if (found.section < 0) {
        while (!lines.isEmpty() && lines.last().trimmed().isEmpty()) {
            lines.removeLast();
        }
        lines.append({ "", SECTION, "" });
        found.insertAt = int(lines.size()) - 1;
    }
    lines.insert(found.insertAt, "+EditPackages=" + package);
    for (int i = int(found.own.size()) - 1; i >= 0; --i) {
        lines.removeAt(found.own[i] < found.insertAt ? found.own[i] : found.own[i] + 1);
    }
}

void remove(QStringList& lines, const QString& package) {
    const PackageLines found = findPackage(lines, package);
    for (int i = int(found.own.size()) - 1; i >= 0; --i) {
        lines.removeAt(found.own[i]);
    }
}

}

bool EngineIni::hasPackage(const QByteArray& ini, const QString& package) {
    return !findPackage(IniText::lines(ini), package).own.isEmpty();
}

QByteArray EngineIni::withPackage(const QByteArray& ini, const QString& package) {
    return IniText::edit(ini, [&package](QStringList& lines) { add(lines, package); });
}

QByteArray EngineIni::withoutPackage(const QByteArray& ini, const QString& package) {
    return IniText::edit(ini, [&package](QStringList& lines) { remove(lines, package); });
}
