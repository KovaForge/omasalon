#pragma once
// A visitor's own words: what is told to the voice service, what is taken back from it, and what is kept on the
// device. No network and no window here. docs/VOICES.md says the same in words.
#include <QByteArray>
#include <QDate>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <algorithm>
#include <optional>
#include <vector>

namespace talk {

inline constexpr int MaxWords = 15, DefaultLimit = 30, MostLimit = 200;
// With fewer sentences left for the day than this, only hello, done and goodbye are paid for.
inline constexpr int Reserve = 10;
// So many sentences are kept for one moment of a visitor, for when there is no new one. The oldest goes first.
inline constexpr size_t KeptAtMost = 4;

// What the service is asked for one sentence. These facts of the game and nothing else.
struct Facts {
    QString name, sex, age; // of the visitor in the game, from their data file
    QString moment;         // "greet", "react", "ask", "compliment", "nearly", "done", "mirror", "bye" or "answer"
    QStringList wishes;     // what the visitor may ask for: all offers to greet, otherwise the one wish
    int brushed = 0, shorter = 0, curlier = 0, colour = 0; // how far each has come, in per cent
    QString character;      // the visitor's, from their data file
    // What the child did in the game, oldest first. Each entry is an object, so that another kind can be added.
    QJsonArray happened;
    // Where the hair is uneven, as the window names it ("long-left"), or empty when it is even.
    QString uneven;
    QString news;           // for "react": "colour green", "cut", "curls" or "undo"
    QStringList said;       // the last sentences of this visitor, not to be said again
    // Only for the moment "answer", to what the hairdresser said: the checked text, and the last two exchanges,
    // each {"hairdresser": checked text, "visitor": sentence}.
    QString heard;
    QJsonArray talk;
    // Where sentences of this moment are kept.
    QString shelf() const;
};

// Where sentences of a moment are kept. Words about uneven hair are kept apart from the others, so that one is
// never said for the other.
QString shelfOf(const QString &moment, const QString &news, const QString &uneven);
// The same place as it is told to the service: "even", "longer on the left", "colour missing in a patch".
QString unevenness(const QString &uneven);

struct Line {
    QString wish; // as the window names it: "brush+#efcf6a"
    QString text;
};

// "brush+#efcf6a" as it is said: "brush+yellow". And back, among the wishes that were offered.
QString spoken(const QString &wish);
// The colour of a jar as it is said, or nothing for a colour that the salon does not have.
QString colourName(const QString &colour);

QByteArray chatRequest(const Facts &facts);
// The sentence out of the service's answer, if it is one that may be said: a wish that was offered, no colour that
// is neither wished nor on the hair, at most 15 words, plain and kind, said by the visitor and not said just now.
std::optional<Line> chatAnswer(const QByteArray &body, const Facts &facts);
// `also` are colours that may be named besides the wished one.
bool kind(const QString &text, const QString &wish, const QStringList &also = {});
// The visitor says it, not the hairdresser. A greeting also has to name every part of the wish.
bool fromTheChair(const QString &text, const QString &moment, const QString &wish);
// Whether a sentence may be said for these facts and this wish.
bool fits(const QString &text, const Facts &facts, const QString &wish);
// Hello, done and goodbye come first when the day's sentences run low.
bool comesFirst(const QString &moment);
// Our own sentence, for when the service has none. Empty for a moment that can pass in silence.
QString ownSentence(const QString &moment, const QString &wish, const QString &uneven = {});

// The sentences that are the same for everybody, spoken once for a visitor and then kept.
enum class Fixed { Think, Pardon, TellGrownUp, LoveTalking, LikeItHere };
QString fixedSentence(Fixed which);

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
    int left(const QDate &today) const { return std::max(limit_ - used(today), 0); }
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

// A few sentences that were spoken, with their sound, for when there is no new one.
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
