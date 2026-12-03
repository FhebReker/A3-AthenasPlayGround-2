#pragma once
#include <QMainWindow>
#include <vector>
#include "../core/GameEngine.h"

class BoardView;
class QtGameObserver;
class QLabel;
class QPushButton;
class QStackedWidget;

/**
 * @brief Main window with two pages: a minimal main menu and the battlefield.
 *        Talks to core/ only through GameEngine's public API.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT // Enable signals

    private:
        // Private Variables
        GameEngine& m_engine;

        // Pages
        QStackedWidget* m_stack;
        QWidget* m_menuPage;
        QWidget* m_battlePage;

        // Battlefield widgets
        BoardView* m_board;
        QLabel* m_turnLabel;
        QLabel* m_unitLabel;
        QPushButton* m_endBtn;

        // Selection state
        Unit* m_selected = nullptr;
        std::vector<Position> m_moveTiles;
        std::vector<Unit*> m_attackTargets;


        // Private Methods
        QWidget* buildMenuPage();
        QWidget* buildBattlePage();
        void showMenu();
        void showBattlefield();

        bool matchOver() const;
        bool isSelectedValid() const;
        void clearSelection();
        void refreshSelection();
        void refresh();

    public:
        MainWindow(GameEngine& engine, QtGameObserver* observer, QWidget* parent = nullptr);

    private slots:
        void onNewGame();
        void onEndTurn();
        void onSave();
        void onLoad();
        void onTileClicked(int row, int col);
        void onMatchEnded(int result);
};