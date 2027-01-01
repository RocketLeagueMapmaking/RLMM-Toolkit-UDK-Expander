#include "IniText.hpp"

namespace {

const QByteArray UTF16_MARK = "\xFF\xFE";

// Usually one byte per character, but UDK also reads UTF-16
bool isWide(const QByteArray& ini) {
    return ini.startsWith(UTF16_MARK);
}

QString decode(const QByteArray& ini) {
    return isWide(ini) ? QString::fromUtf16(reinterpret_cast<const char16_t*>(ini.constData()), ini.size() / 2) : QString::fromLatin1(ini);
}

QString lineEnd(const QString& text) {
    return text.contains("\r\n") || !text.contains('\n') ? "\r\n" : "\n";
}

// Where a key is, as line numbers
struct KeyLine {
    int key = -1;         // -1 if there is no such key
    int insertAt = -1;    // Behind the last line of the section, or -1 if there is no such section
};

KeyLine findKey(const QStringList& lines, const QString& section, const QString& key) {
    const QString title = "[" + section + "]";

    KeyLine found;
    for (int i = 0; i < lines.size(); ++i) {
        const QString line = lines[i].trimmed();
        if (line.startsWith('[')) {
            if (found.insertAt >= 0) {
                break;
            }
            if (line.compare(title, Qt::CaseInsensitive) == 0) {
                found.insertAt = i + 1;
            }
        }
        else if (found.insertAt >= 0 && !line.isEmpty()) {
            if (line.section('=', 0, 0).trimmed().compare(key, Qt::CaseInsensitive) == 0 && line.contains('=')) {
                found.key = i;
                break;
            }
            found.insertAt = i + 1;
        }
    }
    return found;
}

}

QStringList IniText::lines(const QByteArray& ini) {
    const QString text = decode(ini);
    return text.split(lineEnd(text));
}

QByteArray IniText::edit(const QByteArray& ini, const std::function<void(QStringList&)>& change) {
    const QStringList before = lines(ini);
    QStringList after = before;
    change(after);
    if (after == before) {
        return ini;
    }
    const QString result = after.join(lineEnd(decode(ini)));
    // Qt has removed the mark
    return isWide(ini) ? UTF16_MARK + QByteArray(reinterpret_cast<const char*>(result.utf16()), result.size() * 2) : result.toLatin1();
}

QString IniText::value(const QByteArray& ini, const QString& section, const QString& key) {
    const QStringList text = lines(ini);
    const KeyLine found = findKey(text, section, key);
    return found.key >= 0 ? text[found.key].section('=', 1).trimmed() : QString();
}

QByteArray IniText::withValue(const QByteArray& ini, const QString& section, const QString& key, const QString& value) {
    return edit(ini, [&section, &key, &value](QStringList& lines) {
        const QString line = key + "=" + value;
        const KeyLine found = findKey(lines, section, key);
        if (found.key >= 0) {
            lines[found.key] = line;
        }
        else if (found.insertAt >= 0) {
            lines.insert(found.insertAt, line);
        }
        else {
            while (!lines.isEmpty() && lines.last().trimmed().isEmpty()) {
                lines.removeLast();
            }
            lines.append({ "", "[" + section + "]", line, "" });
        }
        });
}
