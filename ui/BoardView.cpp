#include "BoardView.h"
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>

// Using namespace for ease of access when redrawing the board
namespace {
// Return each tile's terrain as a colour for visuals
QColor terrainColor(TerrainType t) {
    switch (t) {
        case TerrainType::PLAINS:     return QColor(96, 150, 84);
        case TerrainType::DESERT:     return QColor(205, 180, 110);
        case TerrainType::MOUNTAIN:   return QColor(120, 118, 125);
        case TerrainType::SEA:        return QColor(60, 105, 170);
        case TerrainType::IMPASSABLE: return QColor(45, 40, 45);
    }
    return Qt::magenta;
}

// Return each unit type as a letter for visuals
// TODO: If possible, it'd be great to use images and manipulate those instead of using characters
QString unitLetter(UnitType t) {
    switch (t) {
        case UnitType::SWORDSMAN:    return "S";
        case UnitType::HORSE_KNIGHT: return "H";
        case UnitType::AXE_WARRIOR:  return "A";
    }
    return "?";
}
}

/**
 * @brief Construct a new Board View using a GameEngine reference
 * 
 * @param engine The game engine being used
 * @param parent The parent window (?)
 */
BoardView::BoardView(GameEngine& engine, QWidget* parent) : 
    QWidget(parent), m_engine(engine) {setMouseTracking(false);}

/**
 * @brief Selects the unit, then shows possible moves it can make and targets it can hit, then updates visuals
 * 
 * @param selected The unit selected to check moves/attacks from
 * @param moves The vector of positions the unit can possibly move to
 * @param targets The vector of units the unit can possibly attack
 */
void BoardView::setSelection(Unit* selected, const std::vector<Position>& moves, const std::vector<Unit*>& targets) {
    m_selected = selected;
    m_moves = moves;
    m_targets = targets;
    update();
}

/**
 * @brief Sets the size to draw each tile with
 * 
 * @return double The length/width needed to draw each tile, whichever fits smaller
 */
double BoardView::tileSize() const {
    Board& board = m_engine.getBoard();
    return std::min(width() / static_cast<double>(board.getCols()), height() / static_cast<double>(board.getRows()));
}


/**
 * @brief Draws the current board state, with terrains, unit positions, and possible moves/attacks if a unit is selected
 * 
 */
void BoardView::paintEvent(QPaintEvent*) {
    // Initialize painter to draw on the board
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor(28, 30, 38));

    // Initialize board and tile size
    Board& board = m_engine.getBoard();
    const double size = tileSize();

    // Loop through each tile, then draw the tile based on its terrain
    for (int r = 0; r < board.getRows(); r++) {
        for (int c = 0; c < board.getCols(); c++) {
            // Draw terrain
            QRectF cell(c * size, r * size, size, size);
            p.fillRect(cell, terrainColor(board.getTile({r, c}).getTerrain()));
            
            // Draw outline
            p.setPen(QColor(0, 0, 0, 80));
            p.drawRect(cell);
        }
    }

    // Highlight any possible moves
    for (const Position& m : m_moves) {
        p.fillRect(QRectF(m.y * size, m.x * size, size, size), QColor(80, 150, 255, 120));
    }
    // Highlight any possible attacks
    for (const Unit* target : m_targets) {
        Position pos = target->getPosition();
        p.fillRect(QRectF(pos.y * size, pos.x * size, size, size), QColor(255, 60, 60, 110));
    }

    // Loop through each tile, then draw the unit on the tile
    for (const auto& unit_pointer : m_engine.getUnits()) {
        // Initialize unit, position, and cell
        Unit* unit = unit_pointer.get();
        Position pos = unit->getPosition();
        QRectF cell(pos.y * size, pos.x * size, size, size);

        // Use either blue or red based on faction, and dim units not currently active
        // TODO: Dim might not show properly, maybe increase the dimness?
        QColor fill = (unit->getOwner() == Faction::PLAYER) ? QColor(70, 130, 220) : QColor(210, 70, 70);
        if (unit->getOwner() == m_engine.getCurrentTurn() && !unit->canAct()) fill = fill.darker(180);

        // Draw the circle representing the unit's faction, allowing space for HP display
        p.setPen(QPen(Qt::black, 2));
        p.setBrush(fill);
        p.drawEllipse(cell.adjusted(size * 0.15, size * 0.1, -size * 0.15, -size * 0.3));

        // Add the unit's type
        p.setPen(Qt::white);
        QFont f = font();
        f.setBold(true);
        f.setPixelSize(static_cast<int>(size * 0.32));
        p.setFont(f);
        p.drawText(cell.adjusted(0, size * 0.1, 0, -size * 0.3), Qt::AlignCenter, unitLetter(unit->getUnitClass()));

        // Add the HP label for the unit
        f.setPixelSize(static_cast<int>(size * 0.18));
        p.setFont(f);
        p.drawText(cell.adjusted(0, 0, 0, -size * 0.04), Qt::AlignHCenter | Qt::AlignBottom, QString("HP %1").arg(unit->getHealth()));
    }

    // Add yellow outline if a unit is currently selected
    if (m_selected) {
        Position pos = m_selected->getPosition();
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(255, 220, 60), 3));
        p.drawRect(QRectF(pos.y * size + 1.5, pos.x * size + 1.5, size - 3, size - 3));
    }
}

/**
 * @brief Sends information based on the mouse click, should be a tile click
 * 
 * @param event The mouse click
 */
void BoardView::mousePressEvent(QMouseEvent* event) {
    // Need a left click to update the board
    if (event->button() != Qt::LeftButton) return;

    // Initialize tile size, column, and row of clicked tile
    const double size = tileSize();
    int col = static_cast<int>(event->position().x() / size);
    int row = static_cast<int>(event->position().y() / size);

    // Emit signal for the tile if we clicked on a valid tile
    if (m_engine.getBoard().isValidTile({row, col})) emit tileClicked(row, col);
}