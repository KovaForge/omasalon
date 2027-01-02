#pragma once
// What the visitor in the chair would like, and when they show it in their bubble. The wish is only an idea:
// nothing else in the game waits for it. What has been done to the hair is measured by the core.
#include <QPointer>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <vector>
#include "chair.h"

class Wisher : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Chair *chair READ chair WRITE setChair NOTIFY chairChanged)
    Q_PROPERTY(QStringList colours MEMBER colours_ NOTIFY coloursChanged) // the jars that the salon has
    Q_PROPERTY(bool awake READ awake WRITE setAwake NOTIFY awakeChanged)  // the visitor sits and may be asked
    Q_PROPERTY(qreal pace MEMBER pace_ NOTIFY paceChanged)                // the tests are in a hurry
    Q_PROPERTY(QString showing READ showing NOTIFY showingChanged)        // "", "wish", "nearly" or "done"
    Q_PROPERTY(QString wish READ wish NOTIFY wishChanged)                 // "brush+#efcf6a"
    // Where the hair is uneven, as the core sees it: "", "long-left", "long-right", "long-lock", "bare-left",
    // "bare-right" or "bare-patch". Left and right are the player's.
    Q_PROPERTY(QString uneven READ uneven NOTIFY unevenChanged)
    Q_PROPERTY(QVariantList parts READ parts NOTIFY wishChanged)          // the pictures of it
public:
    explicit Wisher(QObject *parent = nullptr);

    Chair *chair() const { return chair_; }
    void setChair(Chair *chair);
    bool awake() const { return awake_; }
    void setAwake(bool awake);
    QString showing() const { return showing_; }
    QString wish() const { return wish_; }
    QString uneven() const { return uneven_; }
    QVariantList parts() const;

    // A wish by name, for the tests and for a picture of one: "brush", "shorter", "curly", "straight" and
    // "#rrggbb", one or two joined by "+". False, and nothing changes, if it is none of these.
    Q_INVOKABLE bool ask(const QString &wish);
    // Another wish in the middle of a visit, after talking: it is shown at once.
    void change(const QString &wish);
    // Every wish that makes sense for this hair as it arrived.
    QStringList offers() const;
    QStringList offersFor(const Chair &chair) const; // for somebody who has not sat down yet
    bool greeted() const { return greeted_; }
    QString before() const { return before_; } // what the last visitor asked for: not the same again
    // How far each part of the wish has come, in per cent, for the voice's facts.
    void progress(int &brushed, int &shorter, int &curlier, int &colour) const;

signals:
    void chairChanged();
    void coloursChanged();
    void awakeChanged();
    void paceChanged();
    void showingChanged();
    void wishChanged();
    void unevenChanged();
    void fulfilled(); // once for each visit

private:
    static std::vector<salon_Want> wants(const QString &wish);
    int judge(); // 0 not yet, 1 nearly, 2 just right; also looks where the hair is uneven
    void found(const QString &uneven);
    void forget();
    void greet();
    void worked();
    void remind();
    void show(const QString &what, int milliseconds);
    void hide() { show(QString(), 0); }
    int paced(int milliseconds) const { return int(milliseconds * pace_); }

    QPointer<Chair> chair_;
    QStringList colours_;
    QString wish_, showing_, before_, uneven_; // before_: what the last visitor asked for
    bool awake_ = false, greeted_ = false, told_ = false;
    qreal pace_ = 1;
    QTimer greeting_, pause_, gone_, quiet_; // quiet_: no bubble again before this has run out
};
