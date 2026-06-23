#include "core/TextSearch.h"

#include <QString>
#include <QChar>

#include <algorithm>

using namespace std;

namespace TextSearch {

string normalize(const string& utf8) {
    QString s = QString::fromUtf8(utf8.c_str());
    s = s.normalized(QString::NormalizationForm_D);

    QString out;
    out.reserve(s.size());
    for (QChar ch : s) {
        auto cat = ch.category();
        bool isMark = (cat == QChar::Mark_NonSpacing) ||
                      (cat == QChar::Mark_SpacingCombining) ||
                      (cat == QChar::Mark_Enclosing);
        if (!isMark) out.append(ch);
    }

    out = out.toLower();

    // Replace Vietnamese 'đ' and 'Đ'
    out.replace(QChar(0x0111), QChar('d'));
    out.replace(QChar(0x0110), QChar('d'));

    return out.toUtf8().toStdString();
}

bool containsNormalized(const string& haystackUtf8, const string& needleUtf8) {
    string h = normalize(haystackUtf8);
    string n = normalize(needleUtf8);

    if (n.empty()) return true;
    return h.find(n) != string::npos;
}

string join(const vector<string>& parts, const string& sep) {
    string out;
    for (size_t i = 0; i < parts.size(); i++) {
        out += parts[i];
        if (i + 1 < parts.size()) out += sep;
    }
    return out;
}

} // namespace TextSearch
