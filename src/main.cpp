#include <QApplication>

#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    LLMClient deepseek(
        LLMClient::Provider::Ollama,
        "gemma3:4b"
    );
    MainWindow mw(nullptr, deepseek);
    mw.show();
    return app.exec();
}
