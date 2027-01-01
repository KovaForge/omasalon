#include "talk.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMap>
#include <QRegularExpression>
#include <QSaveFile>
#include <algorithm>

namespace talk {

// The jars of the shelf, as data/looks/*/look.json colours them.
static const QMap<QString, QString> &jars() {
    static const QMap<QString, QString> names{
        {"#2b2d42", "dark blue"}, {"#6e3b24", "brown"}, {"#8c5a3c", "light brown"}, {"#b8643a", "orange"},
        {"#dc9a30", "golden"}, {"#efcf6a", "yellow"}, {"#6e8f4a", "green"}, {"#2f8f86", "turquoise"},
        {"#4f9fd6", "blue"}, {"#7d4f8c", "purple"}, {"#e27d93", "pink"}, {"#e5705f", "red"}};
    return names;
}

QString colourName(const QString &colour) { return jars().value(colour.toLower()); }

QString spoken(const QString &wish) {
    QStringList out;
    for (const QString &part : wish.split('+'))
        out << (part.startsWith('#') ? colourName(part) : part);
    return out.join('+');
}

static const char *const Rules =
    "You are a visitor sitting in the chair of a calm hair salon, in a game for young children. The player is a "
    "child, and the child is the hairdresser. You are never the hairdresser. Speak as the visitor, about your own "
    "hair: \"I\", \"me\" and \"my hair\". Never say \"your hair\", and never ask what somebody would like. Answer with "
    "JSON only: {\"wish\": \"...\", \"say\": \"...\"}. \"wish\" is exactly one of the wishes in the message. \"say\" is one "
    "short English sentence, at most 15 words, with simple words a child of four knows. It is always warm and kind: "
    "never sad, never disappointed, never about looks being bad. Name no colour other than the one in the wish. "
    "At \"greet\" you ask the hairdresser for every part of the wish, in words like: \"Hello! Could you cut my hair "
    "shorter, please?\" At \"nearly\" you cheer the hairdresser on, like: \"Ooh, I love it, just a little more!\" At "
    "\"done\" you are happy and say thank you, like: \"Thank you, I love my new hair!\" Use your own words, not always "
    "these. Use no name, no emoji and no numbers.";

QByteArray chatRequest(const Facts &f) {
    QStringList wishes;
    for (const QString &w : f.wishes)
        wishes << spoken(w);
    const QJsonObject facts{
        {"visitor", QJsonObject{{"name", f.name}, {"sex", f.sex}, {"age", f.age}}},
        {"moment", f.moment},
        {"wishes", QJsonArray::fromStringList(wishes)},
        {"hair", QJsonObject{{"brushed", f.brushed}, {"shorter", f.shorter}, {"curlier", f.curlier}, {"colour", f.colour}}}};
    const QJsonObject body{
        {"model", "MiniMax-M3.1-Flash"},
        {"thinking", QJsonObject{{"type", "adaptive"}}},
        {"max_completion_tokens", 1000},
        {"messages", QJsonArray{
            QJsonObject{{"role", "system"}, {"content", Rules}},
            QJsonObject{{"role", "user"}, {"content", QString::fromUtf8(QJsonDocument(facts).toJson(QJsonDocument::Compact))}}}}};
    return QJsonDocument(body).toJson(QJsonDocument::Compact);
}

bool kind(const QString &text, const QString &wish) {
    // Letters, spaces and the marks of an ordinary sentence: no digits, links or signs.
    static const QRegularExpression plain(QStringLiteral("^[A-Za-z][A-Za-z ,.!?'-]*$"));
    static const QRegularExpression address(QStringLiteral("[A-Za-z]\\.[A-Za-z]")); // "example.com"
    if (text.size() > 100 || !plain.match(text).hasMatch() || address.match(text).hasMatch())
        return false;
    const QStringList words = text.toLower().split(QRegularExpression("[^a-z']+"), Qt::SkipEmptyParts);
    if (words.isEmpty() || words.size() > MaxWords)
        return false;
    static const QStringList unkind{
        "ugly", "hate", "stupid", "dumb", "bad", "awful", "horrible", "terrible", "yucky", "gross", "hurt", "hurts",
        "pain", "cry", "crying", "sad", "angry", "mad", "upset", "disappointed", "wrong", "worst", "fat", "kill",
        "die", "dead", "blood", "scary", "scared", "shut", "idiot", "not", "never", "don't", "can't", "won't"};
    for (const QString &w : words)
        if (unkind.contains(w))
            return false;
    // A colour in the sentence is the wished one.
    static const QStringList colours{"blue", "brown", "orange", "golden", "gold", "yellow", "green", "turquoise",
        "purple", "pink", "red", "black", "white", "grey", "gray", "silver", "violet"};
    QStringList wished = spoken(wish).split(QRegularExpression("[+ ]"));
    if (wished.contains("golden"))
        wished << "gold";
    for (const QString &w : words)
        if (colours.contains(w) && !wished.contains(w))
            return false;
    return true;
}

bool fromTheChair(const QString &text, const QString &moment, const QString &wish) {
    const QString said = text.toLower();
    // What a hairdresser says: about somebody else's hair, asking what they want, or offering to do the work.
    static const QRegularExpression hairdresser(QStringLiteral(
        "\\byours?\\b|\\byou(?:'d| would)? (?:like|want|wish)\\b|"
        "\\b(?:i'll|i will|i can|can i|may i|shall i|let me|let's|shall we) (?:\\w+ )?"
        "(?:cut|trim|brush|curl|straighten|colour|color|make|give|help|do|style)\\b"));
    if (hairdresser.match(said).hasMatch())
        return false;
    if (moment != "greet")
        return true;
    // Whoever asks for something says what it is: the same as the picture in the bubble.
    for (const QString &part : wish.split('+')) {
        const QStringList names = part == "shorter" ? QStringList{"short", "cut", "trim"}
            : part == "curly" ? QStringList{"curl"}
            : QStringList{spoken(part).section(' ', -1)}; // "light brown": brown will do
        if (std::none_of(names.begin(), names.end(), [&](const QString &n) { return said.contains(n); }))
            return false;
    }
    return true;
}

std::optional<Line> chatAnswer(const QByteArray &body, const Facts &facts) {
    const QJsonObject top = QJsonDocument::fromJson(body).object();
    QString content = top.value("choices").toArray().at(0).toObject().value("message").toObject().value("content").toString();
    // Thinking that comes along with the answer is not part of it.
    static const QRegularExpression think(QStringLiteral("<think>.*?</think>"), QRegularExpression::DotMatchesEverythingOption);
    content.remove(think);
    const qsizetype from = content.indexOf('{'), to = content.lastIndexOf('}');
    if (from < 0 || to < from)
        return std::nullopt;
    const QJsonObject said = QJsonDocument::fromJson(content.mid(from, to - from + 1).toUtf8()).object();
    const QString wish = said.value("wish").toString(), text = said.value("say").toString().simplified();
    for (const QString &offered : facts.wishes)
        if (spoken(offered) == wish)
            return kind(text, offered) && fromTheChair(text, facts.moment, offered) ? std::optional<Line>({offered, text}) : std::nullopt;
    return std::nullopt;
}

QString ownSentence(const QString &moment, const QString &wish) {
    if (moment == "nearly")
        return QStringLiteral("Ooh, just a little more!");
    if (moment == "done")
        return QStringLiteral("I love it! Thank you!");
    QStringList asks;
    for (const QString &part : wish.split('+')) {
        if (part == "brush") asks << "brush my hair";
        else if (part == "shorter") asks << "cut my hair shorter";
        else if (part == "curly") asks << "give me curls";
        else if (part == "straight") asks << "make my hair straight";
        else if (!colourName(part).isEmpty()) asks << "make it " + colourName(part);
    }
    return "Could you " + asks.join(" and ") + ", please?";
}

QByteArray speechRequest(const QString &text, const QString &voiceId) {
    const QJsonObject body{
        {"model", "speech-2.8-turbo"},
        {"text", text},
        {"stream", false},
        {"language_boost", "English"},
        {"output_format", "hex"},
        {"voice_setting", QJsonObject{{"voice_id", voiceId}}},
        {"audio_setting", QJsonObject{{"format", "pcm"}, {"sample_rate", 24000}, {"channel", 1}}}};
    return QJsonDocument(body).toJson(QJsonDocument::Compact);
}

std::vector<qint16> speechAnswer(const QByteArray &body) {
    const QJsonObject top = QJsonDocument::fromJson(body).object();
    if (top.value("base_resp").toObject().value("status_code").toInt(-1) != 0)
        return {};
    const QByteArray bytes = QByteArray::fromHex(top.value("data").toObject().value("audio").toString().toLatin1());
    const size_t n = size_t(bytes.size()) / 2;
    if (n == 0 || n > 24000 * 20) // a short sentence, not a story
        return {};
    auto at = [&](size_t i) { return qint16(quint8(bytes[qsizetype(2 * i)]) | (quint8(bytes[qsizetype(2 * i + 1)]) << 8)); };
    // From 24 kHz to the mixer's 48 kHz: one sample between every two.
    std::vector<qint16> out(2 * n);
    for (size_t i = 0; i < n; i++) {
        out[2 * i] = at(i);
        out[2 * i + 1] = qint16((int(at(i)) + int(at(std::min(i + 1, n - 1)))) / 2);
    }
    return out;
}

std::optional<QString> voiceFor(const QVariantMap &visitor, const QVariantMap &known) {
    const QVariantMap voice = visitor.value("voice").toMap();
    const QString id = voice.value("id").toString(), sex = voice.value("sex").toString(), age = voice.value("age").toString();
    const QVariantMap is = known.value(id).toMap();
    const int years = visitor.value("age").toInt();
    const QString fits = years < 13 ? "child" : years < 65 ? "adult" : "grandparent";
    if (is.isEmpty() || is.value("sex").toString() != sex || is.value("age").toString() != age || age != fits)
        return std::nullopt;
    return id;
}

bool Key::plausible(const QString &key) {
    // No ':' : a web address or a Wi-Fi code held to the camera by mistake is not a key.
    return key.size() >= 20 && key.size() <= 2048 && !key.contains(':')
        && std::all_of(key.begin(), key.end(), [](QChar c) { return c.unicode() > 0x20 && c.unicode() < 0x7f; });
}

// A file of its own, made before anything is written into it, and readable by its owner only.
static bool keep(const QString &path, const QByteArray &bytes) {
    const QString folder = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(folder))
        return false;
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly) || !f.setPermissions(QFile::ReadOwner | QFile::WriteOwner))
        return false;
    return f.write(bytes) == bytes.size() && f.commit();
}

bool Key::save(const QString &key) const { return plausible(key) && keep(path_, key.toLatin1()); }

QString Key::read() const {
    QFile f(path_);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    const QString key = QString::fromLatin1(f.read(4096)).trimmed();
    return plausible(key) ? key : QString();
}

bool Key::remove() const { return !QFile::exists(path_) || QFile::remove(path_); }

Ledger::Ledger(QString path) : path_(std::move(path)) {
    QFile f(path_);
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonObject o = QJsonDocument::fromJson(f.read(4096)).object();
    day_ = QDate::fromString(o.value("day").toString(), Qt::ISODate);
    used_ = std::max(o.value("used").toInt(), 0);
    limit_ = std::clamp(o.value("limit").toInt(DefaultLimit), 0, MostLimit);
}

void Ledger::save() const {
    keep(path_, QJsonDocument(QJsonObject{{"day", day_.toString(Qt::ISODate)}, {"used", used_}, {"limit", limit_}}).toJson());
}

void Ledger::setLimit(int limit) {
    limit_ = std::clamp(limit, 0, MostLimit);
    save();
}

bool Ledger::take(const QDate &today) {
    if (day_ != today) {
        day_ = today;
        used_ = 0;
    }
    if (used_ >= limit_)
        return false;
    used_++;
    save();
    return true;
}

void Ledger::giveBack(const QDate &today) {
    if (day_ != today || used_ == 0)
        return;
    used_--;
    save();
}

QString Shelf::file(const QString &visitor, const QString &moment, const Line &line) const {
    const QByteArray name = QCryptographicHash::hash((line.wish + '\n' + line.text).toUtf8(), QCryptographicHash::Sha256).toHex().left(24);
    return folder_ + "/" + visitor + "/" + moment + "/" + name;
}

std::vector<Line> Shelf::lines(const QString &visitor, const QString &moment, const QString &wish) const {
    std::vector<Line> out;
    const QDir dir(folder_ + "/" + visitor + "/" + moment);
    for (const QString &name : dir.entryList({"*.json"}, QDir::Files, QDir::Name)) {
        QFile f(dir.filePath(name));
        if (!f.open(QIODevice::ReadOnly))
            continue;
        const QJsonObject o = QJsonDocument::fromJson(f.read(4096)).object();
        const Line line{o.value("wish").toString(), o.value("text").toString()};
        if (!line.text.isEmpty() && (wish.isEmpty() || line.wish == wish))
            out.push_back(line);
    }
    return out;
}

std::optional<Kept> Shelf::take(const QString &visitor, const QString &moment, const Line &line) const {
    QFile f(file(visitor, moment, line) + ".pcm");
    if (!f.open(QIODevice::ReadOnly) || f.size() < 2 || f.size() > 4 << 20)
        return std::nullopt;
    const QByteArray bytes = f.readAll();
    std::vector<qint16> sound(size_t(bytes.size()) / 2);
    memcpy(sound.data(), bytes.constData(), sound.size() * 2);
    return Kept{line, std::move(sound)};
}

bool Shelf::put(const QString &visitor, const QString &moment, const Kept &kept) const {
    const QString at = file(visitor, moment, kept.line);
    const QByteArray sound(reinterpret_cast<const char *>(kept.sound.data()), qsizetype(kept.sound.size() * 2));
    return keep(at + ".pcm", sound)
        && keep(at + ".json", QJsonDocument(QJsonObject{{"wish", kept.line.wish}, {"text", kept.line.text}}).toJson());
}

} // namespace talk
