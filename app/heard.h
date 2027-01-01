#pragma once
// What the hairdresser said, checked before any of it leaves the device, and read for wishes. The check works the
// other way round from a list of bad words, which would miss names: only words on a list of common words are sent.
// docs/VOICES.md says the same in words. No network, no files but the word list.
#include <QSet>
#include <QString>
#include <QStringList>

namespace heard {

enum class Verdict {
    Send,     // `text` may be sent
    Worrying, // something a grown-up should hear about: nothing is sent
    Private,  // a name, a place or a number: nothing is sent
    Nothing,  // not understood
};

struct Checked {
    Verdict verdict = Verdict::Nothing;
    QString text; // at most 25 words, small letters, no punctuation; only with Send
};

// data/words.txt: one word a line, in small letters. Without it no word is known, and nothing is ever sent.
QSet<QString> words(const QString &file);

Checked check(const QString &said, const QSet<QString> &known);

// The wishes in what was said, among those that can be offered ("brush", "shorter+#e27d93"). After a "yes"
// that names none, the visitor's last sentence is read. "No", "not" or "don't" gives none.
QStringList wishes(const QString &sent, const QString &visitorLast, const QStringList &offers);

} // namespace heard
