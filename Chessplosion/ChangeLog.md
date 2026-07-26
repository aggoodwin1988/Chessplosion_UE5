---
custom-width: 85
---
# Changelog - [[Chessplosion 0.2.0 - UE5.7]]

## [Unreleased]

# Saturday, 6.27.2026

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
