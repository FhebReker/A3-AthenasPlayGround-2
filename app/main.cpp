#include <QApplication>
#include <memory>
#include "../core/GameEngine.h"
#include "../persistence/JsonFileSaveRepository.h"
#include "../ui/MainWindow.h"
#include "../ui/QtGameObserver.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    auto repository = std::make_shared<JsonFileSaveRepository>();   // injected into core (DP7)
    GameEngine engine(repository);

    auto observer = std::make_shared<QtGameObserver>();             // core -> Qt notifications (DP6)
    engine.addObserver(observer);

    MainWindow window(engine, observer.get());
    window.show();
    return app.exec();
}