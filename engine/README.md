# Shared legal chess engine

Original algorithms retained in classes/Chess.cpp and copied verbatim into OriginalAlgorithms.inc; verify_original.py checks original generator, Negamax, and evaluation bodies match. Magic tables and bitboard helper are the existing original files. Original pseudo-legal analysis is separate from gameplay, which uses the same original generator/evaluation and an adapted full-state Negamax. No third-party chess engine.

Desktop game now delegates legal move validation, AI, state, and terminal detection to the shared engine. Promotion choice is in Settings (default queen); board synchronization handles castling/en passant/promotion. Existing game classes and evaluation remain unchanged. Browser clients link engine/ChessEngine.cpp and use ChessEngine.h; no duplicated rules implementation in the client.

Build and test core:
`clang++ -std=c++17 -O2 -DNATIVE_TEST engine/ChessEngine.cpp engine/test.cpp -o chess-tests && ./chess-tests`

Limitations: current-position draw claims only; common insufficient-material positions supported, rare dead positions and intended-move claims not fully adjudicated. Depth eight maximum in the shared playable engine, 5 million nodes on both desktop and WebAssembly. Desktop still requests five plies by default. Evaluation, move generation and search recurrence unchanged. Native/desktop CI and actual desktop interaction review are required before merging. Original main remains unchanged.

Custom analysis API accepts validated six-field FEN and a requested side, reports White-perspective search score and best legal UCI move, and leaves live game state unchanged. Opposite-turn analysis is hypothetical, clears en passant and is rejected if it would leave the nonmoving king in check. FEN alone cannot reconstruct repetition history; full historical reachability is not verified.
