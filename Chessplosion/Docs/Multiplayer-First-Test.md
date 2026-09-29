# First host/client test

This checkpoint tests networked movement and captures with the existing pseudo-legal rules. It does not yet implement internet discovery, invite codes, king safety, castling, en passant, promotion, or game completion.

## Build and editor setup

1. Save and close Unreal Editor. Build ChessplosionEditor Win64 Development, then reopen the project. These reflected C++ changes require a full rebuild.
2. Open `/Game/_Project/Maps/Main/LVL_GamePlay` directly for this test, bypassing startup and menu travel.
3. In World Settings, confirm the GameMode override inherits from `AChessGameMode` and uses a PlayerController derived from `AChessPlayerController`.
4. Confirm the placed BoardManager has Replicates enabled, standard starting pieces enabled, and its existing tile, piece, definition, and visuals assets assigned.
5. In Play settings choose 2 players, Play As Listen Server, and New Editor Window (PIE). The listen-server player is White; the joining client is Black. White starts in network games.

## Acceptance checks

- Both windows show exactly 32 pieces and one board, with the same positions.
- White can select and move only White pieces in the host window. The Black window cannot move either side during White's turn.
- Move White e2-e4, Black d7-d5, then White e4xd5. Both windows should agree after each action and show 31 pieces after the capture.
- After every move, only the player whose turn it is can act. Invalid destinations must not advance the turn.
- Rapid repeated clicks must not produce multiple moves in one turn. Requests from an earlier board revision are rejected by the host.
- A lone host cannot move before the second player joins.
- Disconnect the joining player. The remaining board freezes; no replacement player may resume that match. Restart the session for another test. Reconnect and disconnect UI are later work.
- Optionally try three players: the additional connection receives no side and cannot move pieces.
- Stop PIE, switch to Standalone, and verify the original one-screen alternating-side controls still work.

## What is synchronized

The host BoardManager publishes piece states, active side, readiness, and a revision after startup, joining/leaving, and committed moves. Clients reconstruct occupancy and update local piece visuals from that state. Clicks travel through the owning PlayerController to the host. The host checks connection ownership, assigned side, readiness, and board revision before using the existing rules pipeline.

Selection remains on the host. Selection highlights and polished network status UI are not part of this first test. Blueprint UI must use replicated BoardManager state on clients rather than fetching GameMode.

## Verification record

2026-09-29: ChessplosionEditor Win64 Development built successfully with Unreal Engine 5.7, including header processing, C++ compilation, and DLL linking. The two-window acceptance checks above remain pending; a successful build alone does not prove replication or Blueprint asset configuration.

