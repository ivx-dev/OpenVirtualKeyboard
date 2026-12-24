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
#include <QTimer>
#include <cstdio>
static QQuickItem* find(QQuickItem* i, const QString& name) {
    if (i->objectName() == name) return i;
    for (auto* c : i->childItems()) if (auto* f = find(c, name)) return f;
    return nullptr;
}
static int bad = 0;
static void check(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) bad++; }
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
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, "buy milk and"), Q_ARG(bool, false));
        check(field->property("text").toString().isEmpty(), "words being heard are not yet the field's text");
        check(field->property("preeditText").toString() == "buy milk and", "they are shown in the field as preedit");
        if (argc > 2) w->grabWindow().save(QString(argv[2]));
        QMetaObject::invokeMethod(ovk, "voiceText", Q_ARG(QString, "buy milk and bread."), Q_ARG(bool, true));
        check(field->property("text").toString() == "buy milk and bread.", "final words are committed to the field");
        check(field->property("preeditText").toString().isEmpty(), "and nothing is left in preedit");
        QTest::mouseClick(w, Qt::LeftButton, {}, at.toPoint());
        check(!ovk->property("voiceOn").toBool(), "pressed again, it is off");
        check(asks.count() == 2 && !asks.at(1).at(0).toBool(), "and the application is told to stop");
        app.exit(bad ? 1 : 0);
    });
    return app.exec();
}
