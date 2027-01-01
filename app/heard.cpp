#include "heard.h"
#include <QFile>
#include <QRegularExpression>
#include "talk.h"

namespace heard {

static constexpr int Most = 25;

static QSet<QString> set(const char *list) {
    const QStringList words = QString::fromLatin1(list).split(' ', Qt::SkipEmptyParts);
    return QSet<QString>(words.begin(), words.end());
}

static bool has(const QString &line, const QRegularExpression &what) { return what.match(line).hasMatch(); }

QSet<QString> words(const QString &file) {
    QSet<QString> out;
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly))
        return out;
    while (!f.atEnd()) {
        const QString word = QString::fromUtf8(f.readLine()).trimmed();
        if (!word.isEmpty())
            out.insert(word);
    }
    return out;
}

Checked check(const QString &said, const QSet<QString> &known) {
    // Words that are also first names: left out after "I'm" or "am".
    static const QSet<QString> names = set(
        "rose lily grace will mark jack ruby amber daisy ivy hope faith joy bill bob frank grant max dean iris summer "
        "autumn june april may jade pearl olive violet hazel chase hunter mason carter tom john james mary ann anna emma "
        "charlotte oliver noah leo ella mia ava");
    static const QSet<QString> numbers = set(
        "zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen "
        "eighteen nineteen twenty thirty forty fifty sixty seventy eighty ninety hundred thousand oh double triple");
    static const QSet<QString> visitors = set("nell juno kofi ada sami ruth");
    static const QRegularExpression worrying(QStringLiteral(
        "\\b(hurts?|hit|hits|hitting|bleeding|blood|scared|afraid|help me|secret|touch(ed|es)? me|kill|die|died|sick|"
        "lost|emergency|fire)\\b"));
    static const QRegularExpression private_(QStringLiteral(
        "\\b(my|our|his|her|their|mum's|dad's) (\\S+ )?(name|address|phone|number|surname|school|password|code|birthday|"
        "email)\\b|\\b(i|we) live\\b|\\bcall(ed)? me\\b|\\b(street|road|avenue|suburb|postcode|email|password|dot com)\\b|"
        "\\bphone number\\b"));
    static const QRegularExpression word(QStringLiteral("[\\p{L}\\p{M}']+|\\p{N}+"));
    static const QRegularExpression digit(QStringLiteral("\\p{N}"));

    QString plain = said;
    plain.replace(QChar(0x2019), '\''); // a curly apostrophe
    QStringList raw, low;
    for (auto i = word.globalMatch(plain); i.hasNext();) {
        raw << i.next().captured();
        low << raw.last().toLower();
    }
    const QString line = low.join(' ');
    if (has(line, worrying))
        return {Verdict::Worrying, {}};
    if (has(line, private_) || has(line, digit))
        return {Verdict::Private, {}};
    for (int i = 0; i + 2 < low.size(); i++)
        if (numbers.contains(low[i]) && numbers.contains(low[i + 1]) && numbers.contains(low[i + 2]))
            return {Verdict::Private, {}};

    static const QSet<QString> naming = set("i'm im am is called named"), me = set("i i'm i'll i'd i've");
    QStringList kept;
    int gone = 0;
    for (int i = 0; i < low.size(); i++) {
        const QString &w = low[i];
        const bool capital = i > 0 && raw[i].at(0).isUpper() && !me.contains(w);
        const bool name = i > 0 && naming.contains(low[i - 1]) && names.contains(w);
        if (visitors.contains(w) || (known.contains(w) && !capital && !name))
            kept << w;
        else
            gone++;
    }
    if (kept.isEmpty() || gone > kept.size())
        return {Verdict::Nothing, {}};
    return {Verdict::Send, kept.mid(0, Most).join(' ')};
}

static bool says(const QString &line, const QString &pattern) {
    return has(line, QRegularExpression("\\b(?:" + pattern + ")\\b", QRegularExpression::CaseInsensitiveOption));
}

QStringList wishes(const QString &sent, const QString &visitorLast, const QStringList &offers) {
    if (says(sent, "no|not|don't"))
        return {};
    static const QRegularExpression yes(QStringLiteral("^(yes|yeah|yep|okay|ok)\\b"));
    const QString from = has(sent, yes) ? visitorLast.toLower() : sent;

    static const std::pair<const char *, const char *> tools[] = {
        {"shorter", "short|shorter|cut"}, {"curly", "curl|curls|curly|curlier"},
        {"straight", "straight|straighter|straighten"}, {"brush", "brush|brushed|brushing"}};
    QStringList asked, colours;
    for (const auto &[wish, pattern] : tools)
        if (says(from, pattern))
            asked << wish;
    // The jars that are named, in the order in which they are said. "Light brown" is not also "brown".
    QString rest = from;
    rest.replace(QRegularExpression("\\bgold\\b"), "golden");
    std::vector<std::pair<qsizetype, QString>> found;
    QStringList jars;
    for (const QString &offer : offers)
        if (const QString jar = offer.section('+', -1); jar.startsWith('#') && !jars.contains(jar))
            jars << jar;
    std::stable_sort(jars.begin(), jars.end(), [](const QString &a, const QString &b) {
        return talk::colourName(a).size() > talk::colourName(b).size();
    });
    for (const QString &jar : jars) {
        const QString name = talk::colourName(jar);
        if (name.isEmpty())
            continue;
        const QRegularExpressionMatch m = QRegularExpression("\\b" + name + "\\b").match(rest);
        if (m.hasMatch()) {
            found.push_back({m.capturedStart(), jar});
            rest.replace(m.capturedStart(), m.capturedLength(), QString(m.capturedLength(), '_'));
        }
    }
    std::sort(found.begin(), found.end());
    for (const auto &f : found)
        colours << f.second;

    QStringList out;
    const auto add = [&](const QString &wish) {
        if (offers.contains(wish) && !out.contains(wish))
            out << wish;
    };
    for (const QString &tool : asked)
        for (const QString &colour : colours)
            add(tool + '+' + colour);
    for (const QString &tool : asked)
        add(tool);
    for (const QString &colour : colours)
        add(colour);
    return out;
}

} // namespace heard
