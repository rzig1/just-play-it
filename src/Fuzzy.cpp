#include "Fuzzy.h"
#include <QList>

namespace Fuzzy {

QString fold(const QString &s)
{
    bool ascii = true;
    for (QChar c : s) if (c.unicode() > 127) { ascii = false; break; }
    if (ascii) return s.toLower();
    QString out;
    for (QChar c : s.normalized(QString::NormalizationForm_KD))
        if (c.category() != QChar::Mark_NonSpacing) out += c.toLower();
    return out;
}

static bool boundary(QStringView hay, qsizetype i) { return i == 0 || !hay[i - 1].isLetterOrNumber(); }

static int scoreWord(QStringView word, QStringView hay)
{
    // Whole substring, preferably at the start of a word.
    int best = -1;
    for (qsizetype at = hay.indexOf(word); at >= 0; at = hay.indexOf(word, at + 1)) {
        best = qMax(best, 100 + int(word.size()) * 4 + (boundary(hay, at) ? 40 : 0) + (at == 0 ? 20 : 0));
        if (boundary(hay, at)) break;
    }
    if (best >= 0) return best;

    // Otherwise letters in order: reward word starts and runs, punish gaps.
    int total = 0;
    qsizetype pos = 0, last = -1;
    for (QChar c : word) {
        const qsizetype hit = hay.indexOf(c, pos);
        if (hit < 0) return -1;
        total += boundary(hay, hit) ? 12 : 2;
        if (last >= 0) total += hit == last + 1 ? 8 : -int(qMin<qsizetype>(hit - last, 10));
        last = hit;
        pos = hit + 1;
    }
    return total >= int(word.size()) * 3 ? qMin(total, 99) : -1; // scattered letters aren't a match
}

int score(QStringView needle, QStringView hay)
{
    int total = 0;
    for (QStringView word : needle.split(u' ', Qt::SkipEmptyParts)) {
        const int s = scoreWord(word, hay);
        if (s < 0) return -1;
        total += s;
    }
    return total * 4 - int(qMin<qsizetype>(hay.size(), 200)) / 4; // shorter names win ties
}
}
