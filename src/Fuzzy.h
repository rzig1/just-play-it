#pragma once
#include <QString>

namespace Fuzzy {
// Lower-case, accents removed, so "beyonce" finds "Beyoncé".
QString fold(const QString &s);
// Both arguments must be folded. Every space-separated word has to match; -1 means no match.
int score(QStringView needle, QStringView hay);
}
