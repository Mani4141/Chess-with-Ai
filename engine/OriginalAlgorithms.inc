namespace {
    inline bool isWhitePieceChar(char c) {
        return (c == 'P' || c == 'N' || c == 'B' ||
                c == 'R' || c == 'Q' || c == 'K');
    }

    inline bool isBlackPieceChar(char c) {
        return (c == 'p' || c == 'n' || c == 'b' ||
                c == 'r' || c == 'q' || c == 'k');
    }

    const int WHITE       =  1;
    const int BLACK       = -1;
    const int negInfinite = -10000000;
    const int posInfinite =  10000000;
}


std::vector<BitMove> Chess::generateAllMoves(const std::string& state, int playerColor)
{
    std::vector<BitMove> moves;
    moves.reserve(32);

    // Build occupancy and "own" bitboard from the state string
    uint64_t occ = 0ULL;
    uint64_t own = 0ULL;

    for (int sq = 0; sq < 64; ++sq) {
        char c = state[sq];
        if (c == '0') continue;

        uint64_t mask = 1ULL << sq;
        occ |= mask;

        bool isWhite = isWhitePieceChar(c);
        if ((playerColor == WHITE && isWhite) ||
            (playerColor == BLACK && !isWhite)) {
            own |= mask;
        }
    }

    // Now generate moves by scanning the board and using magic bitboards
    for (int sq = 0; sq < 64; ++sq) {
        char c = state[sq];
        if (c == '0') continue;

        bool isWhite = isWhitePieceChar(c);
        // Skip enemy pieces
        if ((playerColor == WHITE && !isWhite) ||
            (playerColor == BLACK && isWhite)) {
            continue;
        }

        char piece = (char)std::toupper((unsigned char)c);
        int file = sq % 8;
        int rank = sq / 8;

        // -------------------------------------------
        // PAWNS
        // -------------------------------------------
        if (piece == 'P') {
            if (playerColor == WHITE) {
                // One step forward
                int one = sq + 8;
                if (one < 64 && state[one] == '0') {
                    moves.emplace_back(sq, one, Pawn);

                    // Two steps from rank 2 (rank == 1)
                    if (rank == 1) {
                        int two = sq + 16;
                        if (two < 64 && state[two] == '0') {
                            moves.emplace_back(sq, two, Pawn);
                        }
                    }
                }

                // Captures
                if (file > 0) {
                    int cap = sq + 7;
                    if (cap < 64 && isBlackPieceChar(state[cap])) {
                        moves.emplace_back(sq, cap, Pawn);
                    }
                }
                if (file < 7) {
                    int cap = sq + 9;
                    if (cap < 64 && isBlackPieceChar(state[cap])) {
                        moves.emplace_back(sq, cap, Pawn);
                    }
                }
            }
            else { // BLACK
                // One step forward
                int one = sq - 8;
                if (one >= 0 && state[one] == '0') {
                    moves.emplace_back(sq, one, Pawn);

                    // Two steps from rank 7 (rank == 6)
                    if (rank == 6) {
                        int two = sq - 16;
                        if (two >= 0 && state[two] == '0') {
                            moves.emplace_back(sq, two, Pawn);
                        }
                    }
                }

                // Captures
                if (file > 0) {
                    int cap = sq - 9;
                    if (cap >= 0 && isWhitePieceChar(state[cap])) {
                        moves.emplace_back(sq, cap, Pawn);
                    }
                }
                if (file < 7) {
                    int cap = sq - 7;
                    if (cap >= 0 && isWhitePieceChar(state[cap])) {
                        moves.emplace_back(sq, cap, Pawn);
                    }
                }
            }

            continue; // done with pawn
        }

        // -------------------------------------------
        // KNIGHTS
        // -------------------------------------------
        if (piece == 'N') {
            uint64_t attacks = KnightAttacks[sq] & ~own;

            BitboardElement bb(attacks);
            bb.forEachBit([&](int to) {
                moves.emplace_back(sq, to, Knight);
            });
            continue;
        }

        // -------------------------------------------
        // KING
        // -------------------------------------------
        if (piece == 'K') {
            uint64_t attacks = KingAttacks[sq] & ~own;

            BitboardElement bb(attacks);
            bb.forEachBit([&](int to) {
                moves.emplace_back(sq, to, King);
            });
            continue;
        }

        // -------------------------------------------
        // BISHOP
        // -------------------------------------------
        if (piece == 'B') {
            uint64_t attacks = getBishopAttacks(sq, occ) & ~own;

            BitboardElement bb(attacks);
            bb.forEachBit([&](int to) {
                moves.emplace_back(sq, to, Bishop);
            });
            continue;
        }

        // -------------------------------------------
        // ROOK
        // -------------------------------------------
        if (piece == 'R') {
            uint64_t attacks = getRookAttacks(sq, occ) & ~own;

            BitboardElement bb(attacks);
            bb.forEachBit([&](int to) {
                moves.emplace_back(sq, to, Rook);
            });
            continue;
        }

        // -------------------------------------------
        // QUEEN
        // -------------------------------------------
        if (piece == 'Q') {
            uint64_t attacks = getQueenAttacks(sq, occ) & ~own;

            BitboardElement bb(attacks);
            bb.forEachBit([&](int to) {
                moves.emplace_back(sq, to, Queen);
            });
            continue;
        }
    }

    return moves;
}


// ===========================================================
// Negamax with alpha-beta
// ===========================================================

int Chess::negamax(std::string& state, int depth, int alpha, int beta, int playerColor)
{
    _countMoves++;

    // Base case: evaluate from side-to-move POV
    if (depth == 0) {
        // evaluateBoard is White-positive; multiply by playerColor
        return playerColor * evaluateBoard(state);
    }

    auto moves = generateAllMoves(state, playerColor);

    // Simple terminal handling: no legal moves -> treat as 0 (drawish)
    if (moves.empty()) {
        return 0;
    }

    int bestVal = negInfinite;

    for (auto move : moves) {
        // Save board
        char boardSave   = state[move.to];
        char pieceMoving = state[move.from];

        // Make move
        state[move.to]   = pieceMoving;
        state[move.from] = '0';

        // Recurse: other side to move, flip color, window, and sign
        int val = -negamax(state, depth - 1, -beta, -alpha, -playerColor);

        // Undo move
        state[move.from] = pieceMoving;
        state[move.to]   = boardSave;

        if (val > bestVal) {
            bestVal = val;
        }

        if (val > alpha) {
            alpha = val;
        }

        if (alpha >= beta) {
            break; // beta cutoff
        }
    }

    return bestVal;
}



// ===========================================================
// updateAI – root search + execute best move
// ===========================================================

int Chess::evaluateBoard(const std::string& state)
{
    // White pieces positive, black pieces negative (White POV)
    static const std::map<char, int> baseScores = {
        {'P', 100},  {'p', -100},
        {'N', 200},  {'n', -200},
        {'B', 230},  {'b', -230},
        {'R', 400},  {'r', -400},
        {'Q', 900},  {'q', -900},
        {'K', 2000}, {'k', -2000},
        {'0', 0}
    };

    auto pieceValue = [&](char ch) -> int {
        auto it = baseScores.find(ch);
        if (it != baseScores.end()) return it->second;
        return 0;
    };

    // Small centralization bonus for knights and bishops
    auto centralBonus = [](char ch, int sq) -> int {
        if (ch == '0') return 0;

        char u = (char)std::toupper((unsigned char)ch);
        if (u != 'N' && u != 'B') {
            return 0; // only knights and bishops get this
        }

        int file = sq % 8;    // 0..7
        int rank = sq / 8;    // 0..7

        // Distance from the "center files" (3 and 4) and "center ranks" (3 and 4)
        int df = std::min(std::abs(file - 3), std::abs(file - 4));
        int dr = std::min(std::abs(rank - 3), std::abs(rank - 4));

        int d = df + dr;          // 0 in very center, up to 6 in corners
        int base = std::max(0, 6 - d); // 0..6, never negative
        int bonus = base * 2;     // 0..12

        // White piece: positive bonus; Black piece: negative bonus (still White POV)
        if (std::isupper((unsigned char)ch)) {
            return bonus;
        } else {
            return -bonus;
        }
    };

    int value = 0;

    for (int sq = 0; sq < 64; ++sq) {
        char ch = state[sq];

        // Base material
        value += pieceValue(ch);

        // Positional tweak for knights/bishops
        value += centralBonus(ch, sq);
    }

    // >0 means White is better, <0 means Black is better
    return value;
}



// ===========================================================
// Game end check
// ===========================================================

