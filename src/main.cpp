#include <QApplication>

#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    LLMClient ollama(
        LLMClient::Provider::Ollama,
        "qwen3:4b"
    );
    MainWindow mw(nullptr, ollama);
    mw.show();
    return app.exec();
}
