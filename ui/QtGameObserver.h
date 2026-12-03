#pragma once
#include <QObject>
#include <QString>
#include "../core/GameEngine.h"   // brings in IGameObserver + MatchState

/**
 * @brief Implements core's IGameObserver and re-emits 
 * engine events as Qt signals, so core/ never has to 
 * include a Qt header.
 */
class QtGameObserver : public QObject, public IGameObserver {
    Q_OBJECT // Enable signals
    public:
        // Constructor
        explicit QtGameObserver(QObject* parent = nullptr);

        // Connections to Core
        void onGameSaved(const std::string& destination) override;
        void onGameLoaded(const std::string& source) override;
        void onGameStateChanged() override;
        void onMatchEnded(MatchState result) override;

    // Qt Signals
    signals:
        void gameSaved(const QString& destination);
        void gameLoaded(const QString& source);
        void gameStateChanged();
        void matchEnded(int result);
};