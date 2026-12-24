/**
 *  MIT License
 *  See accompanying LICENSE file
 *
 *  The voice key in a web page (Qt WebEngine): a page is one focus object with many fields, and it writes what
 *  stands in preedit into a field when its focus moves. In one page: a field, then a password field, while the key
 *  is on: off at once, nothing written into either; a final written, then words being heard and the next field:
 *  off at once, said so, nothing half-written, nothing into the second, and what still comes is not written. A page
 *  that scrolls says what it says for another field: the key goes off then too.
 *  tst_web PAGE.qml
 */
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QQuickItem>
#include <QSignalSpy>
#include <QTest>
#include <QTimer>
#include <QtWebEngineQuick/qtwebenginequickglobal.h>
#include <cstdio>
static QQuickItem* find(QQuickItem* i, const QString& n) { if (i->objectName() == n) return i; for (auto* c : i->childItems()) if (auto* f = find(c, n)) return f; return nullptr; }
static int bad = 0;
static void check(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what); std::fflush(stdout); if (!ok) bad++; }
int main(int argc, char** argv) {
    QtWebEngineQuick::initialize();
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine e(QUrl::fromLocalFile(argv[1]));
    auto* w = qobject_cast<QQuickWindow*>(e.rootObjects().value(0));
    auto* web = find(w->contentItem(), "web");
    const auto js = [&](const QString& code) { QMetaObject::invokeMethod(web, "runJavaScript", Q_ARG(QString, code)); };
    const auto values = [&] { // the page's three fields, read back through its title
        js("document.title = [a.value, b.value, p.value].join('|')");
        QTest::qWait(400);
        return web->property("title").toString();
    };
    const auto focus = [&](const char* id) { js(QString("document.getElementById('%1').focus()").arg(id)); QTest::qWait(900); };
    QTimer::singleShot(3000, [&] {
        web->forceActiveFocus();
        focus("a");
        QGuiApplication::inputMethod()->show();
        QTest::qWait(800);
        auto* ovk = qApp->property("openVirtualKeyboard").value<QObject*>();
        check(ovk && QGuiApplication::inputMethod()->isVisible(), "the keyboard comes for a field of the page");
        if (!ovk) { app.exit(2); return; }
        QSignalSpy asks(ovk, SIGNAL(voiceRequested(bool)));

        ovk->setProperty("voiceOn", true);
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, "half hea"), Q_ARG(bool, false));
        QTest::qWait(300);
        check(values() == "||", "words being heard are not in the page");
        focus("p");
        check(!ovk->property("voiceOn").toBool() && ovk->property("secret").toBool(), "the password field of the same page: off at once, and it is secret");
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, "sesame"), Q_ARG(bool, true));
        check(values() == "||", "nothing was written into either field");

        focus("a");
        ovk->setProperty("voiceOn", true);
        check(ovk->property("voiceOn").toBool(), "on again in the first field");
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, "first words."), Q_ARG(bool, true));
        QTest::qWait(700);
        check(values() == "first words.||" && ovk->property("voiceOn").toBool(), "a final is written, and its own echo leaves the key on");
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, "and more."), Q_ARG(bool, true));
        QTest::qWait(700);
        check(values() == "first words. and more.||" && ovk->property("voiceOn").toBool(), "the next sentence after one space, in a page too");
        js("document.body.style.paddingTop = '40px'; window.scrollBy(0, 10)"); // the page moves its field
        QTest::qWait(700);
        // A page that scrolls tells it as it tells another field (the same queries, its hints): the keyboard cannot
        // tell them apart, so the key goes off here too; pressed again, it is on.
        check(!ovk->property("voiceOn").toBool(), "the page scrolled: off too (it cannot be told from another field)");
        ovk->setProperty("voiceOn", true);
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, "and then"), Q_ARG(bool, false));
        QTest::qWait(200);
        const int before = asks.count();
        focus("b");
        check(!ovk->property("voiceOn").toBool() && asks.count() > before && !asks.last().at(0).toBool(),
              "another field of the same page: off at once, and it says so");
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, "and then some"), Q_ARG(bool, true));
        check(values() == "first words. and more.||", "nothing half-written into the first, nothing into the second, what still came not written");
        app.exit(bad ? 1 : 0);
    });
    return app.exec();
}
