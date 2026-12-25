/* A Qt entry that logs what an input method does to it.
 *
 * With PROBE_PASSWORD set, the entry takes a password and a plain entry follows
 * it. F2 shows the password. */
#include <QApplication>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QVBoxLayout>
#include <cstdio>

class Entry : public QLineEdit
{
public:
    Entry()
    {
        QObject::connect(this, &QLineEdit::textChanged, [](const QString &text) {
            std::printf("text %s\n", qPrintable(text));
        });
    }

protected:
    void inputMethodEvent(QInputMethodEvent *event) override
    {
        QLineEdit::inputMethodEvent(event);
        std::printf("preedit %s\n", qPrintable(event->preeditString()));
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->key() == Qt::Key_F2)
            setEchoMode(QLineEdit::Normal);
        QLineEdit::keyPressEvent(event);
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
    QWidget window;
    QVBoxLayout layout(&window);
    Entry entry;
    Entry plain;

    layout.addWidget(&entry);
    if (qEnvironmentVariableIsSet("PROBE_PASSWORD")) {
        entry.setEchoMode(QLineEdit::Password);
        layout.addWidget(&plain);
    }
    window.setWindowTitle("nimfx-entry-probe");
    window.resize(400, 100);
    window.show();
    entry.setFocus();
    return app.exec();
}
