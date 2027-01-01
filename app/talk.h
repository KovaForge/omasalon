#pragma once
// A visitor's own words: what is told to the voice service, what is taken back from it, and what is kept on the
// device. No network and no window here. docs/VOICES.md says the same in words.
#include <QByteArray>
#include <QDate>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <optional>
#include <vector>

namespace talk {

inline constexpr int MaxWords = 15, DefaultLimit = 30, MostLimit = 200;

// What the service is asked for one sentence. These facts of the game and nothing else.
struct Facts {
    QString name, sex, age; // of the visitor in the game, from their data file
    QString moment;         // "greet", "nearly" or "done"
    QStringList wishes;     // what the visitor may ask for: all offers to greet, otherwise the one wish
    int brushed = 0, shorter = 0, curlier = 0, colour = 0; // how far each has come, in per cent
};

struct Line {
    QString wish; // as the window names it: "brush+#efcf6a"
    QString text;
};

// "brush+#efcf6a" as it is said: "brush+yellow". And back, among the wishes that were offered.
QString spoken(const QString &wish);
// The colour of a jar as it is said, or nothing for a colour that the salon does not have.
QString colourName(const QString &colour);

QByteArray chatRequest(const Facts &facts);
// The sentence out of the service's answer, if it is one that may be said: a wish that was offered, no other
// colour, at most 15 words, plain and kind, and said by the visitor.
std::optional<Line> chatAnswer(const QByteArray &body, const Facts &facts);
bool kind(const QString &text, const QString &wish);
// The visitor says it, not the hairdresser. A greeting also has to name every part of the wish.
bool fromTheChair(const QString &text, const QString &moment, const QString &wish);
// Our own sentence, for when the service has none.
QString ownSentence(const QString &moment, const QString &wish);

QByteArray speechRequest(const QString &text, const QString &voiceId);
// The sound of the sentence at 48 kHz, mono, 16 bit. Empty if the answer is not a sound.
std::vector<qint16> speechAnswer(const QByteArray &body);

// The voice in a visitor's file, if it is one that the salon knows and it fits what the file says of the person.
// `known` is data/voices.json. A man never gets a woman's voice, and a child no grown-up's.
std::optional<QString> voiceFor(const QVariantMap &visitor, const QVariantMap &known);

// The key, in a file that only this user can read. It is never shown and never logged.
class Key {
public:
    explicit Key(QString path) : path_(std::move(path)) {}
    static bool plausible(const QString &key);
    bool save(const QString &key) const;
    QString read() const; // empty without a key
    bool remove() const;
    QString path() const { return path_; }

private:
    QString path_;
};

// How many sentences may be paid for in a day, and how many were. Kept in one small file.
class Ledger {
public:
    explicit Ledger(QString path);
    int limit() const { return limit_; }
    void setLimit(int limit);
    int used(const QDate &today) const { return day_ == today ? used_ : 0; }
    // Counts one more, or says that the day's sentences are used up.
    bool take(const QDate &today);
    // One that never left this computer does not count.
    void giveBack(const QDate &today);

private:
    void save() const;
    QString path_;
    QDate day_;
    int used_ = 0, limit_ = DefaultLimit;
};

// Sentences that were spoken once, with their sound, so that the same ones are not paid for twice.
struct Kept {
    Line line;
    std::vector<qint16> sound;
};
class Shelf {
public:
    explicit Shelf(QString folder) : folder_(std::move(folder)) {}
    // Every kept sentence of one visitor at one moment; with a wish named, only those of that wish.
    std::vector<Line> lines(const QString &visitor, const QString &moment, const QString &wish = {}) const;
    std::optional<Kept> take(const QString &visitor, const QString &moment, const Line &line) const;
    bool put(const QString &visitor, const QString &moment, const Kept &kept) const;

private:
    QString file(const QString &visitor, const QString &moment, const Line &line) const;
    QString folder_;
};

} // namespace talk
