/**
 *  MIT License
 *  See accompanying LICENSE file
 *
 *  The voice key, in an application: a focused field, the keyboard, the key pressed by the mouse, words given
 *  as the application hears them (preedit while heard, then committed). tst_voice FIELD.qml [PICTURE.png]
 */
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QQuickItem>
#include <QTest>
#include <QSignalSpy>
#include <QList>
#include <QTimer>
#include <cstdio>
static QQuickItem* find(QQuickItem* i, const QString& name) {
    if (i->objectName() == name) return i;
    for (auto* c : i->childItems()) if (auto* f = find(c, name)) return f;
    return nullptr;
}
static int bad = 0;
static void check(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what); std::fflush(stdout); if (!ok) bad++; }
int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine e(QUrl::fromLocalFile(argv[1]));
    auto* w = qobject_cast<QQuickWindow*>(e.rootObjects().value(0));
    QTimer::singleShot(2000, [&] {
        auto* field = find(w->contentItem(), "field");
        auto* ovk = qApp->property("openVirtualKeyboard").value<QObject*>();
        auto* key = find(w->contentItem(), "ovk-voice-key");
        check(field && ovk && key, "the field, the keyboard and its voice key are there");
        if (!(field && ovk && key)) { app.exit(2); return; }
        QSignalSpy asks(ovk, SIGNAL(voiceRequested(bool)));
        QPointF at = key->mapToScene(QPointF(key->width() / 2, key->height() / 2));
        QTest::mouseClick(w, Qt::LeftButton, {}, at.toPoint());
        bool asked = ovk->property("voiceOn").toBool();
        check(asked, "pressed, the voice key is on");
        check(asks.count() == 1 && asks.at(0).at(0).toBool(), "and the application is asked to hear");
        QTest::qWait(50);
        auto* heard = find(w->contentItem(), "ovk-heard"); // what the person sees on the space bar, not only the property
        check(heard && heard->isVisible() && heard->property("text").toString() == QString::fromUtf8("listening…"),
              "the space bar shows 'listening…' until words come");
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, "buy milk and"), Q_ARG(bool, false));
        check(field->property("text").toString().isEmpty(), "words being heard are not yet the field's text");
        check(ovk->property("heard").toString() == "buy milk and" && field->property("preeditText").toString().isEmpty(),
              "they are shown on the keyboard, and not put into the field (not even as preedit)");
        QTest::qWait(50);
        check(heard && heard->isVisible() && heard->property("text").toString() == "buy milk and", "and seen on the space bar");
        if (argc > 2) w->grabWindow().save(QString(argv[2]));
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, "buy milk and bread."), Q_ARG(bool, true));
        check(field->property("text").toString() == "buy milk and bread.", "final words are committed to the field");
        check(ovk->property("heard").toString().isEmpty() && field->property("preeditText").toString().isEmpty(), "and nothing is left being heard");
        QTest::mouseClick(w, Qt::LeftButton, {}, at.toPoint());
        check(!ovk->property("voiceOn").toBool(), "pressed again, it is off");
        check(asks.count() == 2 && !asks.at(1).at(0).toBool(), "and the application is told to stop");
        QTest::qWait(50);
        check(heard && !heard->isVisible(), "off, the space bar no longer shows what is heard");

        // Off, words that still come are not the field's.
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, " late"), Q_ARG(bool, true));
        check(field->property("text").toString() == "buy milk and bread.", "while off, words that still come are not written");

        // A letter typed: whoever types does not speak, and what was half heard goes.
        QTest::mouseClick(w, Qt::LeftButton, {}, at.toPoint());
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, "half hea"), Q_ARG(bool, false));
        QQuickItem* letter = nullptr;
        QList<QQuickItem*> stack{w->contentItem()};
        while (!stack.isEmpty() && !letter) {
            auto* i = stack.takeLast();
            if (QString(i->metaObject()->className()).startsWith("Key") && i->property("text").toString() == "q") letter = i;
            stack << i->childItems();
        }
        check(letter, "the letter q is a key");
        if (letter) QTest::mouseClick(w, Qt::LeftButton, {}, letter->mapToScene(QPointF(letter->width() / 2, letter->height() / 2)).toPoint());
        check(!ovk->property("voiceOn").toBool() && asks.count() == 4 && !asks.last().at(0).toBool(), "a letter typed turns the voice key off and says so");
        check(ovk->property("heard").toString().isEmpty() && field->property("text").toString() == "buy milk and bread.q",
              "what was half heard is dropped, the letter is written");

        // The field left: the voice key goes off.
        QTest::mouseClick(w, Qt::LeftButton, {}, at.toPoint());
        check(ovk->property("voiceOn").toBool(), "on again for the first field");

        // The field moved (the keyboard lifts the window, a list scrolls): that is not another field, the key stays on.
        field->setY(field->y() + 30);
        QTest::qWait(700);
        check(ovk->property("voiceOn").toBool(), "the field moved, not left: the key stays on");
        field->setY(field->y() - 30);
        QTest::qWait(700);
        auto* other = find(w->contentItem(), "field2");
        other->forceActiveFocus();
        QTest::qWait(100);
        check(!ovk->property("voiceOn").toBool() && !asks.last().at(0).toBool(), "the field left, the voice key is off and says so");

        // A field that hides what is typed has no voice key.
        auto* secret = find(w->contentItem(), "secret");
        secret->forceActiveFocus();
        QGuiApplication::inputMethod()->show();
        QTest::qWait(700);
        check(!ovk->property("voiceEnabled").toBool(), "a password field: no voice key");
        auto* key2 = find(w->contentItem(), "ovk-voice-key");
        if (key2) QTest::mouseClick(w, Qt::LeftButton, {}, key2->mapToScene(QPointF(key2->width() / 2, key2->height() / 2)).toPoint());
        check(!ovk->property("voiceOn").toBool(), "pressed there, it stays off");
        // Why nobody hears, by the application: on the space bar for a moment.
        ovk->setProperty("notice", "the microphone is off");
        auto* bar = find(w->contentItem(), "ovk-heard");
        check(bar && bar->isVisible() && bar->property("text").toString() == "the microphone is off", "a notice stands on the space bar");
        QTest::qWait(3300);
        check(bar && !bar->isVisible() && ovk->property("notice").toString().isEmpty(), "and goes after 3 s");

        // Sentence after sentence: one space between them, none before a mark, none doubled (seen in the car:
        // 'on the way home.and some cheese').
        auto* second = find(w->contentItem(), "field2");
        second->forceActiveFocus();
        QGuiApplication::inputMethod()->show();
        QTest::qWait(700);
        ovk->setProperty("voiceOn", true);
        const auto say = [&](const char* words) {
            QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, QString(words)), Q_ARG(bool, true)); QTest::qWait(50); };
        say("Buy milk.");
        check(second->property("text").toString() == "Buy milk.", "the first sentence, no space before it");
        say("and some cheese.");
        check(second->property("text").toString() == "Buy milk. and some cheese.", "the next sentence after one space");
        say(", please");
        check(second->property("text").toString() == "Buy milk. and some cheese., please", "no space before a mark");
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, QString(" Thanks.")), Q_ARG(bool, true));
        QTest::qWait(50);
        check(second->property("text").toString() == "Buy milk. and some cheese., please Thanks.", "words with their own space get no second");
        app.exit(bad ? 1 : 0);
    });
    return app.exec();
}
