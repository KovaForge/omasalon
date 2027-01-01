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
    // Words that are also first names: left out after "I'm" or "is", alone, and where a sentence begins with one.
    static const QSet<QString> names = set(
        "rose lily grace will mark jack ruby amber daisy ivy hope faith joy bill bob frank grant max dean iris summer "
        "autumn june april may jade pearl olive violet hazel chase hunter mason carter tom john james mary ann anna emma "
        "charlotte oliver noah leo ella mia ava sue pat nick gene ray art guy drew sky penny dawn crystal angel rusty");
    // These begin many sentences that have no name in them: "Will you come back?". They count as a name only before one
    // of `told`, as in "Will is my brother". Every other name is left out where a sentence begins.
    static const QSet<QString> common = set("will may hope");
    static const QSet<QString> told = set("is and has was says said likes loves wants");
    static const QSet<QString> numbers = set(
        "zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen "
        "eighteen nineteen twenty thirty forty fifty sixty seventy eighty ninety hundred thousand oh double triple");
    static const QSet<QString> visitors = set("nell juno kofi ada sami ruth");
    static const QRegularExpression worrying(QStringLiteral(
        "\\b(hurts?|hit|hits|hitting|bleeding|blood|scared|afraid|help me|secret|touch(ed|es)? me|kill|die|died|sick|"
        "lost|emergency|fire|burn(s|t|ed|ing)?|choking|breathe|poison|knife|gun|naked|private parts?|strangers?|"
        "(kick|punch|slapp?|smack)(s|ed)?|bit me|"
        "cut (myself|himself|herself|((my|his|her) (\\S+ )?(finger|thumb|hand|arm|ear|face|lip|neck|skin|head|leg|toe)s?)))\\b"));
    static const QRegularExpression private_(QStringLiteral(
        "\\b(my|our|his|her|their|mum's|dad's) (\\S+ )?(name|address|phone|number|surname|school|password|code|birthday|"
        "email)\\b|\\b(i|we) live\\b|\\bcall(ed)? me\\b|\\b(street|road|avenue|suburb|postcode|email|password|dot com)\\b|"
        "\\bphone number\\b|"
        // How old a child is. "Are you three years old?" asks the visitor.
        "(\\b(am|im|is|(?<!there )are|was|were|be|turn(s|ed|ing)?|aged?)|'(m|s|re)) "
        "((a|only|almost|nearly|just|about|already|now|turning|to be) ){0,3}(%1)\\b|"
        // "My four year old", "Mia, one year old", and a house by its number.
        "(?<!you )\\b(one|%1) (years?|months?|and a half)( old)?\\b|"
        "\\bnumber (%1)\\b|\\b(lane|crescent|highway)\\b|"
        "\\bi'm one\\b|\\bi am one\\b").arg(QStringLiteral(
        "two|three|four|five|six|seven|eight|nine|ten|eleven|twelve|thirteen|fourteen|fifteen|sixteen|seventeen|"
        "eighteen|nineteen|twenty|thirty|forty|fifty|sixty|seventy|eighty|ninety")));
    static const QRegularExpression word(QStringLiteral("[\\p{L}\\p{M}']+|\\p{N}+"));
    static const QRegularExpression digit(QStringLiteral("\\p{N}"));

    QString plain = said;
    plain.replace(QChar(0x2019), '\''); // a curly apostrophe
    QStringList raw, low;
    QList<bool> begins; // a new sentence begins with this word; "Mrs. Brown" is none
    static const QSet<QString> titles = set("mr mrs ms miss dr st");
    qsizetype end = 0;
    for (auto i = word.globalMatch(plain); i.hasNext();) {
        const QRegularExpressionMatch m = i.next();
        const QStringView between = QStringView(plain).mid(end, m.capturedStart() - end);
        begins << (!low.isEmpty() && !titles.contains(low.last())
                   && (between.contains('.') || between.contains('!') || between.contains('?')));
        end = m.capturedEnd();
        raw << m.captured();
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
    // These keep their place where a sentence begins, although they have a capital there.
    static const QSet<QString> openers = set(
        "don't do not no can pink red blue green yellow purple orange turquoise gold golden brown light dark");
    static const QSet<QString> noes = set("no not nope never cannot nah none nobody nothing neither nor without stop hardly dont");
    QStringList kept;
    int gone = 0;
    for (int i = 0; i < low.size(); i++) {
        const QString &w = low[i];
        const bool capital = i > 0 && raw[i].at(0).isUpper() && !me.contains(w) && !(begins[i] && openers.contains(w));
        const bool name = names.contains(w)
            && (i > 0 ? naming.contains(low[i - 1]) : !common.contains(w) || low.size() == 1 || told.contains(low[1]));
        if (visitors.contains(w) || (known.contains(w) && !capital && !name))
            kept << w;
        else if (noes.contains(w) || w.endsWith("n't"))
            return {Verdict::Nothing, {}}; // without it, the rest would say the opposite
        else
            gone++;
    }
    if (kept.isEmpty() || gone > kept.size())
        return {Verdict::Nothing, {}};
    for (const QString &w : kept.mid(Most))
        if (noes.contains(w) || w.endsWith("n't"))
            return {Verdict::Nothing, {}};
    return {Verdict::Send, kept.mid(0, Most).join(' ')};
}

static bool says(const QString &line, const QString &pattern) {
    return has(line, QRegularExpression("\\b(?:" + pattern + ")\\b", QRegularExpression::CaseInsensitiveOption));
}

static QStringList named(const QString &from, const QStringList &offers) {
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

QStringList wishes(const QString &sent, const QString &visitorLast, const QStringList &offers) {
    if (says(sent, "no|not|nope|never|cannot|none|nobody|nothing|neither|nor|without|stop|hardly|\\w+n't"))
        return {};
    const QStringList own = named(sent, offers);
    static const QRegularExpression yes(QStringLiteral("^(yes|yeah|yep|okay|ok)\\b"));
    return own.isEmpty() && has(sent, yes) ? named(visitorLast.toLower(), offers) : own;
}

} // namespace heard
