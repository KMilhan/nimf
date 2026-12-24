/* A Qt6 entry that logs what an input method does to it. */
#include <QApplication>
#include <QInputMethodEvent>
#include <QLineEdit>
#include <cstdio>

class Entry : public QLineEdit
{
protected:
    void inputMethodEvent(QInputMethodEvent *event) override
    {
        QLineEdit::inputMethodEvent(event);
        std::printf("preedit %s\n", qPrintable(event->preeditString()));
    }

    void focusInEvent(QFocusEvent *event) override
    {
        QLineEdit::focusInEvent(event);
        std::printf("focus entry\n");
    }
};

int main(int argc, char **argv)
{
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    QApplication app(argc, argv);
    Entry entry;

    QObject::connect(&entry, &QLineEdit::textChanged, [](const QString &text) {
        std::printf("text %s\n", qPrintable(text));
    });
    entry.setWindowTitle("nimfx-entry-probe");
    entry.resize(400, 100);
    entry.show();
    return app.exec();
}
