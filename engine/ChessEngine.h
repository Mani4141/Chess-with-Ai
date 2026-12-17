#pragma once
#include <string>
#include <vector>

// Shared headless chess engine for the original desktop game and browser clients.
// a1=0, h8=63; board uses '0' for empty squares.
namespace ChessEngine {
void reset();
const std::string& board();
int side();
std::vector<std::string> legalMoves();
bool play(const std::string& uci);
bool ai(int maxDepth);
int status(); // 0 ongoing, 1 white wins, 2 black wins, 3..7 draw
bool inCheck();
bool canClaim();
bool claim();
void undo();
int nodes();
int completedDepth();
int score();
std::string snapshot();
// Non-mutating legal search; white-perspective score and UCI best move as JSON.
std::string analyzePosition(const std::string& fen,int side,int depth);
int originalEvaluation(const std::string& board);
int originalMoveCount(const std::string& board,int side);
int originalAnalyze(const std::string& board,int side,int depth);
int analysisNodes();
int analysisScore();
void runTests();
}
