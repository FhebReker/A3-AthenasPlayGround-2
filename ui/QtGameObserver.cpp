#include "QtGameObserver.h"

// Constructor
QtGameObserver::QtGameObserver(QObject* parent) : QObject(parent) {}

// Methods
void QtGameObserver::onGameSaved(const std::string& destination) { emit gameSaved(QString::fromStdString(destination)); }
void QtGameObserver::onGameLoaded(const std::string& source) { emit gameLoaded(QString::fromStdString(source)); }
void QtGameObserver::onGameStateChanged() { emit gameStateChanged(); }
void QtGameObserver::onMatchEnded(MatchState result) { emit matchEnded(static_cast<int>(result)); }