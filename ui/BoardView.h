#pragma once
#include <QWidget>
#include <vector>
#include "../core/GameEngine.h"

/**
 * @brief Draws the grid, terrain, units and highlights. 
 *        Holds no game rules as it only reports which tile was clicked.
 */
class BoardView : public QWidget {
    Q_OBJECT // Enable signals
    
    private:
        // Private variables
        GameEngine& m_engine;
        Unit* m_selected = nullptr;
        std::vector<Position> m_moves;
        std::vector<Unit*> m_targets;

        // Private Function
        double tileSize() const;

    public:
        // Constructor
        explicit BoardView(GameEngine& engine, QWidget* parent = nullptr);

        // Public Functions
        void setSelection(Unit* selected, const std::vector<Position>& moves, const std::vector<Unit*>& targets);
        QSize sizeHint() const override { return QSize(640, 640); } // Sets preferred widget dimensions

    // Inherited from QtWidget
    protected:
        void paintEvent(QPaintEvent* event) override;
        void mousePressEvent(QMouseEvent* event) override;

    // Qt Signals
    signals:
        void tileClicked(int row, int col);
};