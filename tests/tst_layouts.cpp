/**
 *  MIT License
 *  See accompanying LICENSE file
 *
 *  Every language's layout: the keyboard offers it, and chosen, its letters are its keys, its voice key is there,
 *  and no key offers another key's letter. tst_layouts FIELD.qml REPOSITORY
 */
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QQuickItem>
#include <QTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDir>
#include <QSet>
#include <QTest>
#include <cstdio>
static void items(QQuickItem* i, QList<QQuickItem*>& out) { out << i; for (auto* c : i->childItems()) items(c, out); }
static int bad = 0;
static void check(bool ok, const QString& what) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", qPrintable(what)); if (!ok) bad++; }
static QJsonArray rowsOf(const QString& file) {
    QFile f(file); f.open(QIODevice::ReadOnly); return QJsonDocument::fromJson(f.readAll()).array().at(0).toArray();
}
int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine e(QUrl::fromLocalFile(argv[1]));
    const QString repo = argv[2];
    auto* w = qobject_cast<QQuickWindow*>(e.rootObjects().value(0));
    QTimer::singleShot(2000, [&] {
        auto* ovk = qApp->property("openVirtualKeyboard").value<QObject*>();
        auto* lp = ovk ? ovk->property("layoutProvider").value<QObject*>() : nullptr;
        if (!lp) { check(false, "the keyboard and its layouts"); app.exit(2); return; }
        const QStringList offered = lp->property("layoutsList").toStringList();
        QStringList langs = QDir(repo + "/layouts").entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        langs.prepend("en_US");
        for (const auto& lang : langs) {
            check(offered.contains(lang), lang + ": offered");
            lp->setProperty("selectedLayoutIndex", offered.indexOf(lang));
            QTest::qWait(400);
            const QString file = lang == "en_US" ? repo + "/OpenVirtualKeyboard/qml/layouts/alphabet.json"
                                                 : repo + "/layouts/" + lang + "/alphabet.json";
            QSet<QString> want, shown; bool voice = false, foreign = false;
            for (const auto& row : rowsOf(file))
                for (const auto& k : row.toArray()) {
                    const auto o = k.toObject();
                    if (o["type"].toString() != "key" || o["text"].toString().size() != 1) continue;
                    want << o["text"].toString();
                }
            for (const auto& row : rowsOf(file))
                for (const auto& k : row.toArray()) { // an alternative is the key's own: accents, not another key
                    const auto o = k.toObject();
                    if (o["text"].toString().size() == 1 && o["alternatives"].isString())
                        for (const QChar c : o["alternatives"].toString()) {
                            // another key's letter, in either case, and not an accented form of this key
                            const QString low = QString(c).toLower();
                            const QString base = low.normalized(QString::NormalizationForm_D).left(1);
                            if (want.contains(low) && low != o["text"].toString() && base != o["text"].toString()) {
                                foreign = true;
                                std::printf("     %s offers %s\n", qPrintable(o["text"].toString()), qPrintable(QString(c)));
                            }
                        }
                }
            QList<QQuickItem*> all; items(w->contentItem(), all);
            for (auto* i : all) {
                if (QString(i->metaObject()->className()).startsWith("Key") && i->property("type").isValid()) {
                    shown << i->property("text").toString().toLower();
                    if (i->objectName() == "ovk-voice-key") voice = true;
                }
            }
            check((want - shown).isEmpty(), lang + ": its letters are keys" +
                  ((want - shown).isEmpty() ? QString() : " (missing " + QStringList((want - shown).values()).join("") + ")"));
            check(voice, lang + ": its voice key is there");
            check(!foreign, lang + ": no key offers another key's letter");
        }
        app.exit(bad ? 1 : 0);
    });
    return app.exec();
}
