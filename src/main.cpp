/*#include <QApplication>

#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    MainWindow mw;
    mw.show();
    return app.exec();
}
*/


#include <iostream>
#include "LLMClient.h"

int main() {

    try {
        // Ollama
        LLMClient ollama(
            LLMClient::Provider::Ollama,
            "qwen3:4b"
        );

        std::cout << ollama.chat("你好！下面有一个英语句子，请找到所有的语法错误和逻辑错误：Although many people believes that technology have made our lives more convenient, its influence on society are not always positive. Last year, my teacher suggested me to participate in a research project, which I was very interested. Despite of having little experience, I decided to join it because I wanted to improving my academic skills. However, the project was extremely difficult, and I finished it successfully before I had even started working on it. If I would have more time, I could have explored more interesting ideas. These experiences has taught me that success requires patience, determination, and continuous effort in every situation.") << std::endl;
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }

    return 0;
}
