#include "MainWindow.h"
#include "BoardView.h"
#include "QtGameObserver.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>
#include <algorithm>

// 
namespace {
const char* kSavePath = "savegame.json";

QString unitName(UnitType t) {
    switch (t) {
        case UnitType::SWORDSMAN:    return "Swordsman";
        case UnitType::HORSE_KNIGHT: return "Horse Knight";
        case UnitType::AXE_WARRIOR:  return "Axe Warrior";
    }
    return "Unit";
}
} // namespace

MainWindow::MainWindow(GameEngine& engine, QtGameObserver* observer, QWidget* parent)
    : QMainWindow(parent), m_engine(engine) {
    setWindowTitle("Athena's Playground");

    m_stack = new QStackedWidget(this);
    m_menuPage = buildMenuPage();
    m_battlePage = buildBattlePage();
    m_stack->addWidget(m_menuPage);
    m_stack->addWidget(m_battlePage);
    setCentralWidget(m_stack);

    // Engine -> UI notifications (via the Qt observer)
    connect(observer, &QtGameObserver::gameSaved, this, [this](const QString& p) { statusBar()->showMessage("Saved to " + p, 4000); });
    connect(observer, &QtGameObserver::gameLoaded, this, [this](const QString& p) { statusBar()->showMessage("Loaded " + p, 4000); });
    connect(observer, &QtGameObserver::gameStateChanged, this, &MainWindow::refresh);
    // Queued so the dialog doesn't open while the engine is still mid-action
    connect(observer, &QtGameObserver::matchEnded, this, &MainWindow::onMatchEnded, Qt::QueuedConnection);

    showMenu();
}

// ---- Page construction ----
QWidget* MainWindow::buildMenuPage() {
    auto* page = new QWidget(this);
    auto* title = new QLabel("Athena's Playground", page);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 28px; font-weight: bold;");

    auto* newBtn = new QPushButton("New Game", page);
    auto* loadBtn = new QPushButton("Load Game", page);
    auto* exitBtn = new QPushButton("Exit", page);
    for (auto* b : {newBtn, loadBtn, exitBtn}) b->setMinimumSize(200, 40);

    auto* layout = new QVBoxLayout(page);
    layout->addStretch();
    layout->addWidget(title);
    layout->addSpacing(20);
    for (auto* b : {newBtn, loadBtn, exitBtn}) layout->addWidget(b, 0, Qt::AlignHCenter);
    layout->addStretch();

    connect(newBtn, &QPushButton::clicked, this, &MainWindow::onNewGame);
    connect(loadBtn, &QPushButton::clicked, this, &MainWindow::onLoad);
    connect(exitBtn, &QPushButton::clicked, this, &QWidget::close);
    return page;
}

QWidget* MainWindow::buildBattlePage() {
    auto* page = new QWidget(this);

    m_board = new BoardView(m_engine, page);
    m_turnLabel = new QLabel(page);
    m_unitLabel = new QLabel(page);
    m_unitLabel->setWordWrap(true);
    m_unitLabel->setMinimumWidth(200);

    auto* newBtn = new QPushButton("New Game", page);
    m_endBtn = new QPushButton("End Turn", page);
    auto* saveBtn = new QPushButton("Save", page);
    auto* loadBtn = new QPushButton("Load", page);

    auto* side = new QVBoxLayout;
    side->addWidget(m_turnLabel);
    side->addWidget(m_unitLabel);
    side->addStretch();
    side->addWidget(newBtn);
    side->addWidget(m_endBtn);
    side->addWidget(saveBtn);
    side->addWidget(loadBtn);

    auto* layout = new QHBoxLayout(page);
    layout->addWidget(m_board, 1);
    layout->addLayout(side);

    connect(newBtn, &QPushButton::clicked, this, &MainWindow::onNewGame);
    connect(m_endBtn, &QPushButton::clicked, this, &MainWindow::onEndTurn);
    connect(saveBtn, &QPushButton::clicked, this, &MainWindow::onSave);
    connect(loadBtn, &QPushButton::clicked, this, &MainWindow::onLoad);
    connect(m_board, &BoardView::tileClicked, this, &MainWindow::onTileClicked);
    return page;
}

void MainWindow::showMenu() {
    clearSelection();
    m_stack->setCurrentWidget(m_menuPage);
}

void MainWindow::showBattlefield() {
    m_stack->setCurrentWidget(m_battlePage);
    refresh();
}

// ---- Buttons ----
void MainWindow::onNewGame() {
    clearSelection();
    m_engine.startNewGame();
    statusBar()->showMessage("New game started", 3000);
    showBattlefield();
}

void MainWindow::onEndTurn() {
    if (matchOver()) return;
    clearSelection();
    m_engine.endTurn();   // runs the whole AI turn, then returns control to the player
    refresh();
}

void MainWindow::onSave() {
    if (!m_engine.saveGame(kSavePath)) statusBar()->showMessage("Save failed", 4000);
}

void MainWindow::onLoad() {
    clearSelection();
    bool ok = false;
    try {
        ok = m_engine.loadGame(kSavePath);
    } catch (const std::exception&) {
        ok = false;   // corrupt save data
    }
    if (ok) showBattlefield();
    else statusBar()->showMessage("No valid save file found", 4000);
}

// ---- Match end (10.8) ----
void MainWindow::onMatchEnded(int result) {
    if (!matchOver()) return;   // a new game was started before this queued signal ran
    refresh();                  // disables End Turn and clears highlights

    const bool victory = static_cast<MatchState>(result) == MatchState::PLAYER_VICTORY;

    QMessageBox box(this);
    box.setWindowTitle("Match over");
    box.setText(victory ? "Victory!" : "Defeat");
    box.setInformativeText(victory ? "All enemy units have been defeated."
                                   : "All of your units have fallen.");
    QPushButton* newBtn = box.addButton("New Game", QMessageBox::ActionRole);
    QPushButton* menuBtn = box.addButton("Main Menu", QMessageBox::ActionRole);
    box.setDefaultButton(newBtn);
    box.exec();

    if (box.clickedButton() == newBtn) onNewGame();
    else if (box.clickedButton() == menuBtn) showMenu();
    // If the dialog is dismissed otherwise, the controls stay disabled; New Game is still available.
}

// ---- Board interaction ----
void MainWindow::onTileClicked(int row, int col) {
    if (matchOver()) return;   // no further actions after the match ends

    Position tile{row, col};
    Unit* clicked = m_engine.getBoard().getTile(tile).getOccupant();

    if (isSelectedValid()) {
        // Attack a highlighted enemy
        if (clicked && std::find(m_attackTargets.begin(), m_attackTargets.end(), clicked) != m_attackTargets.end()) {
            Unit* attacker = m_selected;
            int defBefore = clicked->getHealth(), atkBefore = attacker->getHealth();
            if (m_engine.attackUnit(attacker, clicked)) {
                statusBar()->showMessage(QString("%1 attacked: dealt %2, took %3")
                    .arg(unitName(attacker->getUnitClass()))
                    .arg(defBefore - clicked->getHealth())
                    .arg(atkBefore - attacker->getHealth()), 5000);
            } else {
                statusBar()->showMessage("That attack isn't possible", 3000);
            }
            refresh();
            return;
        }
        // Move to a highlighted tile
        bool reachable = std::any_of(m_moveTiles.begin(), m_moveTiles.end(),
                                     [&](const Position& p) { return p.x == row && p.y == col; });
        if (!clicked && reachable) {
            if (!m_engine.moveUnit(m_selected, tile)) statusBar()->showMessage("Invalid movement", 3000);
            refresh();
            return;
        }
    }

    m_selected = clicked;   // may be nullptr (deselect)
    refresh();
}

// ---- Selection helpers ----
bool MainWindow::matchOver() const {
    return m_engine.getMatchState() != MatchState::IN_PROGRESS;
}

bool MainWindow::isSelectedValid() const {
    if (!m_selected) return false;
    for (const auto& u : m_engine.getUnits()) {
        if (u.get() == m_selected) return m_selected->getActionState() != UnitActionState::DEFEATED;
    }
    return false;   // removed by defeat / new game / load
}

void MainWindow::clearSelection() {
    m_selected = nullptr;
    m_moveTiles.clear();
    m_attackTargets.clear();
}

void MainWindow::refreshSelection() {
    m_moveTiles.clear();
    m_attackTargets.clear();
    if (!isSelectedValid()) { m_selected = nullptr; return; }

    bool playersTurn = m_engine.getCurrentTurn() == Faction::PLAYER && !matchOver();
    if (!playersTurn || m_selected->getOwner() != Faction::PLAYER) return;   // inspect-only

    Board& board = m_engine.getBoard();
    MoveValidator validator;
    m_moveTiles = validator.getValidMoves(board, m_selected);

    if (m_selected->canAct()) {
        for (Unit* other : board.getUnitsInRange(m_selected->getPosition(), m_selected->calculateAttackRange())) {
            if (other->getOwner() != m_selected->getOwner() && other->getActionState() != UnitActionState::DEFEATED)
                m_attackTargets.push_back(other);
        }
    }
}

void MainWindow::refresh() {
    refreshSelection();

    MatchState ms = m_engine.getMatchState();
    QString status = (ms == MatchState::PLAYER_VICTORY) ? "VICTORY"
                   : (ms == MatchState::AI_VICTORY)     ? "DEFEAT"
                   : (m_engine.getCurrentTurn() == Faction::PLAYER ? "Your turn" : "Enemy turn");
    m_turnLabel->setText(QString("Turn %1\n%2").arg(m_engine.getTurnCount()).arg(status));

    // End Turn is only usable while the match is running and it's the player's turn
    m_endBtn->setEnabled(!matchOver() && m_engine.getCurrentTurn() == Faction::PLAYER);

    if (m_selected) {
        m_unitLabel->setText(QString("%1 %2\nHP: %3\nMove: %4\nRange: %5")
            .arg(m_selected->getOwner() == Faction::PLAYER ? "Player" : "Enemy")
            .arg(unitName(m_selected->getUnitClass()))
            .arg(m_selected->getHealth())
            .arg(m_selected->getMaxMovement())
            .arg(m_selected->calculateAttackRange()));
    } else {
        m_unitLabel->setText("No unit selected");
    }

    m_board->setSelection(m_selected, m_moveTiles, m_attackTargets);
}