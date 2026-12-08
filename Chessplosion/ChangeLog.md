---
custom-width: 85
---
# Changelog - [[Chessplosion 0.2.1 - UE5.7]]

## [Unreleased]

# Tuesday 12.08.2026

### 🟢 Added
- Chess-Plosion ruleset (`EChessRuleset`), selectable on the GameMode; Standard chess is unchanged.
- Full combat resolution: direct damage, Bishop/Rook/Pawn ricochets, Knight landing choice by tier, Rook piercing, pawn-column attack and armor, capture explosions with chain reactions, friendly-fire toggle.
- Pawn forward attacks in Chess-Plosion mode.
- Combat-aware legal move filtering, check, checkmate, and stalemate.
- `ResolvingCombat` landing-choice step for Knights, with a Ricochet Landing tile highlight.
- `OnCombatResolved` event and `GetLastCombatResult()` for presentation.
- `ABoardManager::CommitResolvedPosition()` atomic board update.
- Runtime `ExplosionDamage` on piece state.
- `Chessplosion.Rules.Combat` automation test and an off-engine rules test harness.
- Computer opponent (`FChessAI`): Troop (1-ply, noisy), Leader (2-ply), General (3-ply alpha-beta). Uses the same legal moves and combat simulation as players.
- GameMode plays the side opposite the local player when a difficulty is selected (difficulty menu or `DefaultComputerDifficulty`); otherwise hot-seat as before.
- `Chessplosion.Rules.AI` automation test.

### ⚪ Tested
- Off-engine harness: 61 combat checks and 25 AI checks pass (rules engine, resolver and AI compiled with g++).
- Not yet built in Unreal; editor build and PIE verification pending.

# Friday 10.02.2026

### Added

- Added AChessNetworkState and FChessNetworkSnapshot for replicated logical board state, turn, match result, readiness, selection and available moves.
- Added owned PlayerController server RPCs for board interaction and resignation.
- Added deterministic network side assignment: listen host White, joining player Black; White opens.
- Added server-side roster, turn, coordinate and stale-revision validation.
- Added client board reconstruction, capture removal, piece/visual updates, shared selection highlights and development connection/turn status.
- Added an opt-in, non-Shipping two-process integration test using -ChessNetworkSmoke.
- Added [implementation notes](Docs/Multiplayer-Implementation-Notes.md) and [manual/integration test instructions](Docs/Multiplayer-First-Test.md).

### Changed

- Deferred match startup until level actors finish BeginPlay.
- Clients initialize board tiles but receive their piece position from the host.
- Network matches wait for both assigned players; an assigned player's disconnect freezes play and requires a new session.
- Standalone input and inspection retain their existing code paths.

### Verified

- UE 5.7 ChessplosionEditor Win64 Development build succeeded.
- Independent host/client game processes completed e2-e4, d7-d5, e4xd5 on localhost; both reported 31 pieces and successful board audits.
- Host rejected wrong-side, stale-revision and out-of-bounds requests. Both test processes exited successfully.
- The automated test used -nullrhi; visible board/input acceptance remains a separate manual check.

### Scope / Follow-up

- Internet service integration, invite codes, matchmaking, reconnect/rematch and packaged cross-household testing remain pending.
- Existing special-move outcomes are carried by snapshots but were not individually verified in the network smoke test.
- Existing checkmate/stalemate result reporting currently uses InternalError and needs a separate correction.
- No art assets or Blueprint/map edits were made for this networking checkpoint.

# Friday 08.28.2026
### 🟢 Added

- Added runtime click-to-select and click-to-move interaction through `AChessPlayerController`.
- Added mouse cursor setup, click input binding, board-tile hit detection, and coordinate routing from player input into `AChessGameMode`.
- Added `AChessGameMode` match-flow coordination for active player state, selected piece state, generated move storage, move request handling, and turn switching.
- Added `RequestTileInteraction()`, `RequestSelectTile()`, and `RequestMoveToTile()` as the main gameplay-facing tile interaction pipeline.
- Added standard pseudo-legal movement support for Pawns, Bishops, Rooks, Queens, Kings, and retained Knight movement support.
- Added shared movement helpers in the rules engine for quiet moves, attack moves, enemy detection, pawn direction, and sliding-piece movement.
- Added `ABoardManager::ApplyValidatedMove()` as the public dispatcher for approved move execution.
- Added `ABoardManager::CommitStandardChessMove()` for ordinary move and capture resolution using standard chess behavior.
- Added temporary `RunApplyValidatedMoveSmokeTest()` coverage for board-level movement/capture transactions.

### 🟡 Changed / Optimized

- Shifted runtime gameplay flow away from Level Blueprint testing and into the intended PlayerController → GameMode → RulesEngine → BoardManager pipeline.
- Updated `AChessGameMode` to own turn sequencing, selection state, available move lists, and move-request orchestration.
- Updated `AChessPlayerController` to own input concerns only, keeping game rules and board mutation out of the controller.
- Updated `MovePieceByID()` documentation to clarify that it is a low-level empty-tile relocation helper and not the preferred path for rules-approved moves.
- Preserved `BoardManager` as the authoritative board-state mutation layer while moving selection and turn logic into `ChessGameMode`.
- Consolidated standard move execution so generated `FChessMove` objects now route through `ApplyValidatedMove()` and `CommitStandardChessMove()`.

### ⚪ Tested

- Confirmed PIE startup with `BP_ChessGameMode_C` and `ChessPlayerController` active.
- Confirmed board tile cursor tracing resolves clicked `BP_BoardTileActor` instances.
- Confirmed selected tiles correctly resolve to logical board coordinates.
- Confirmed active-player piece selection succeeds and inactive-player selection is rejected.
- Confirmed generated move counts appear for selectable pieces.
- Confirmed Knights move through the full click pipeline and can capture enemy Knights.
- Confirmed captured pieces are removed visually and no longer occupy their captured square.
- Confirmed Pawns can move one square, move two squares from their starting rank, reject invalid forward movement, and perform diagonal captures.
- Confirmed Bishops, Rooks, Queens, and Kings can generate and apply pseudo-legal moves through the click pipeline.
- Confirmed invalid target clicks are rejected without moving the selected piece.
- Confirmed turn switching occurs after successful moves.
- Confirmed the previous Knight rules smoke test still passes at PIE startup.
- Confirmed `RunApplyValidatedMoveSmokeTest()` passes for empty moves, captures, friendly-capture rejection, occupied-target rejection, malformed-source rejection, and board audit preservation.

### 🔴 Fixed

- Fixed the gameplay path gap where pieces could spawn visually but could not yet be selected and moved through normal player input.
- Fixed standard move execution so captures now remove captured piece state, actor references, and definition references through the approved move path.
- Fixed rules generation coverage so standard gameplay is no longer limited to Knights only.
- Fixed selection routing so clicking a second active-player piece changes selection instead of forcing a move attempt.
- Fixed move routing so clicking an invalid destination rejects the move instead of mutating board state.

### ⚪ Removed / Deprecated

- Deprecated Level Blueprint key-based movement testing as the primary runtime workflow.
- Kept `RunApplyValidatedMoveSmokeTest()` as a temporary debug utility, but it is no longer the main way to verify movement.
- Left full formal automated rules tests deferred until standard runtime gameplay is more complete.

# Sunday 08.16.2026

### 🟢 Added
- Added the stateless `FChessRulesEngine` foundation.
- Added the `GeneratePseudoLegalMovesForPiece()` movement-query interface.
- Added lightweight validation for queried pieces and their recorded occupancy.
- Added all eight Knight movement offsets.
- Added Knight candidate generation for empty destinations and enemy attacks.
- Added rejection of off-board destinations, friendly-occupied squares, and King-capture moves.

### 🟡 Changed / Optimized
- Removed incomplete structural-validation code that was not required for the current movement checkpoint.
- Removed unfinished automation-test scaffolding until functional rule behavior is ready for dedicated tests.

### ⚪ Tested
- Successfully compiled and reopened the Unreal Engine project.
- Generated moves for the Black Knight at `g8` in the standard starting position.
- Confirmed exactly two candidates were returned: `h6` and `f6`.
- Confirmed friendly occupancy and board boundaries correctly prevented invalid candidates.

### 🔴 Fixed
1) Pawn sprites
	- Bottom edge of some frames were jumping due to misalignment of sprite anchor & tile `PieceAnchor` transforms.
	- Set all sprites `PivotMode` -> `Bottom Center`
	- Set `BP_BoardTileActor` static mesh component `PieceAnchor` -> `Z = -0.9`


# Saturday 08.15.2026
### 🟢 Added

- Added native `AChessGameMode` and `AChessPlayerController` base classes and reparented their corresponding Blueprints.
    
- Added shared coordinate, piece-state, move, and position-snapshot contracts.
    
- Added `ABoardManager::BuildPositionSnapshot()` with tile, occupancy, piece-state, and deterministic-order validation.
    
### 🟡 Changed / Optimized

- Adopted a Black-oriented logical board convention with `h8 = (0,0)`.
    
- Updated standard piece placement so Black occupies `Y=0–1` and advances toward increasing `Y`.
    
- Updated the back-rank mapping so the Black King occupies `e8 = (3,0)` and the Black Queen occupies `d8 = (4,0)`.
    
- Confirmed a deterministic 32-piece starting snapshot with the Black King and Queen at their canonical logical coordinates.

# Monday 07.20.2026

### ⚪ Removed / Deprecated
1) Removed FVector2D from BoardManager.h
	- Tile anchoring is now handled by `BoardToWorld()`/`GetPieceAnchorWorldLocation()`, not offset math

# Monday, 07.06.2026

### 🟢 Added
- White Pawn Idle animation
### 🟡 Changed / Optimized
- 
### 🔴 Fixed
- 
### ⚪ Removed / Deprecated
- 


# Saturday, 06.27.2026

### 🟢 Added
- Black Knight Idle Chewing animation
### 🟡 Changed / Optimized
- 
### 🔴 Fixed
- 
### ⚪ Removed / Deprecated
- 

--- 

# Friday, 6.26.2026

### 🟢 Added
- Added new pawn idle animation using a squash/stretch frame sequence.
- Added imported pawn sprite sheet, extracted Paper2D sprites, and `FB_Pawn_Idle` flipbook.

### 🟡 Changed / Optimized
- Replaced oversized universal placeholder pawn visual with a properly scaled pawn flipbook.
- Adjusted sprite sizing through Paper2D Pixels Per Unreal Unit for better tile fit.

### 🔴 Fixed
- Fixed pawn visual scale so the piece now fits within board tile boundaries.

### ⚪ Removed / Deprecated
- Deprecated the oversized pawn placeholder visual for board testing.
---
# Monday, 6.22.2026
### 🟢 Added
- - Coded standard chess starting setup with all 32 pieces spawning on game start.
- Data assets for all standard chess piece types.
- Tile-based piece anchor support so pieces spawn at Blueprint-defined center points.
### 🟡 Changed / Optimized
- Updated piece placement to use `BP_BoardTileActor` anchor components instead of hardcoded board-coordinate offsets.
- Verified standard board setup includes correct piece type, color, tile placement, and unique IDs.
- Added temporary Level Blueprint smoke-test inputs for board setup operations.

### 🔴 Fixed
- - Fixed piece spawn alignment so pieces now appear centered on their tiles.
- Verified `ClearBoard()`, `RebuildBoard()`, and `InitializeStandardStartingPieces()` work during runtime testing.

### ⚪ Removed / Deprecated
- - Fixed piece spawn alignment so pieces now appear centered on their tiles.
- Verified `ClearBoard()`, `RebuildBoard()`, and `InitializeStandardStartingPieces()` work during runtime testing.
---
