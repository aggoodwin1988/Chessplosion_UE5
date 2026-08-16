---
custom-width: 85
---
# Changelog - [[Chessplosion 0.2.1 - UE5.7]]

## [Unreleased]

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
