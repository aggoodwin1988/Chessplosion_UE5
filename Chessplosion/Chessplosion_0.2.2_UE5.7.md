---
custom-width: 80
---

| Title        | Version | Date      | Engine       | Platform |
| ------------ | ------- | --------- | ------------ | -------- |
| Chessplosion | 0.2.2   | 8/10/2026 | UE 5.7 / C++ | Android  |

###### Revision Log

| Version | Date      | Description                           |
| ------- | --------- | ------------------------------------- |
| 0.1.0   | 3/30/2026 | Document started in Obsidian          |
| 0.1.1   | 4/24/2026 | Document exported to PDF for Review   |
| 0.2.0   | 5/11/2026 | Unity -> Unreal Engine 5.7 Conversion |
| 0.2.1   | 5/18/2026 | Unreal Engine 5.7                     |
| 0.2.2   | 8/10/2026 | Primary chess mechanics architecture, ownership contracts, coordinate convention, and milestone alignment |
| 0.2.2 addendum | 10/02/2026 | Host/client multiplayer foundation, verification status, and revised connectivity priority |

---
```toc
```

---
# Game Overview

1. ==Concept==
> Traditional chess in which the planning and execution of moves are complicated by a health system and pieces exploding upon capture, causing AOE damage.

2. ==Platform==
	- Android: Mobile/Tablet
3. ==Pillars==
	- *Familiarity*: Chess, the oldest game in history, serves as the foundation of Chess-Plosion
	- *Progression*: Easy-to-Learn, Hard-to-Master, provides a sense of progression
	- *Fun*: Unique spin on strategy and fun sprite animations make the game challenging and enjoyable
4. ==Target Audience==
	- Ages 14+ (young adults/adults)
	- Mobile users
	- Chess/boardgame enthusiasts
	- Strategy gamers
5. ==Art Direction Summary==
	- Sprite animations reminiscent of early-90's GameBoy games
	- Variable color palettes give a unique style and sense of customizability for the player

---
# Gameplay Systems

1. ==Core Loop
	- Plan your strategy
	- Set up for breakthrough & chained damage/captures
	- Adapt along the way
2. ==Controls
	- Touch screen / stylus
3. ==Mechanics
	- Base Chess movement
	- Health for pieces
	- Damage for pieces
	- Scorekeeping
	- Rating
	- VFX
	- SFX
## Features Tracker (Table)
Purpose: To track a list of ideas to implement in Chessplosion.

| **Feature Name**               | **Feature Focus**    | **Description**                                                                                                                                                     | **Status**    | **Rationale**                                                                                                                 |
| ------------------------------ | -------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------- | ----------------------------------------------------------------------------------------------------------------------------- |
| Ricochet                       | Core - Combat        | On attack-no-capture, attacker piece ricochets, returning to origin or other tile. Could be useful for chaining.                                                    | **Implement** | It is necessary to address the case in which an attacking piece cannot occupy its target pieces' tile, as with a capture move |
| Knock-Back                     | Core - Combat        | When attacked, surviving pieces are "knocked back" in accordance their type's legal moves; i.e. a bishop moves away from attack direction along its color tile path | **Proposed**  | Possibly a less complicated solution for attack-no-capture problem                                                            |
| Friendly-Fire                  | Core - Combat        | Players can attack their own pieces to pull special maneuvers, cause damage, trigger explosions                                                                     | **Proposed**  | May be difficult to control                                                                                                   |
| AI Game Analyst                | Player Support/AI    | Online-connected AI assistance to review matches and identify key considerations for players                                                                        | **Revisit**   | **Cost-Benefit**: Task requires large development attention                                                                   |
| AI Deep Reinforcement Learning | AI Design Strategies | Neural network used for AI analysis in PvAI play without relying on human-coded heuristics.                                                                         | **Cut**       | **Cost-Benefit**: Too big a task for our team size/experience level                                                           |
|                                |                      |                                                                                                                                                                     |               |                                                                                                                               |
###### Feature Status
- **Proposed**
	- Suggested, but not yet discussed
- **Implement** as
	- Core Feature
	- Ancillary Feature
- **Revisit**
	- Discussed but no conclusion reached yet
- **Cut**
	- Discussed and concluded it should not be implemented at all
- **Reserved**
	- Future feature for Chessplosion
	- Future feature for *another* project/game

# Boundary Conditions
Purpose: Defines the limits of the playable area, dictating how objects interact with edges to restrict player movement, prevent objects from leaving the screen and handling collision detection to prevent breaking the game's simulation.

###### General
1. ==Movement
	- Availability is turn-based

2. ==Health
	- Health reduced on damage taken
	- Capture upon health reduced to 0%
3. ==Damage
	- Damage calculated on opposing pieces occupying the same tile
	- Damage calculated on adjacent tiles upon capture (AOE)
4. ==Rating
	- Rating improvement/reduction on win/loss based on rating disparity
	- Higher rated player A losing to lower rated player B results in greater rating loss for player A (vice-versa)
## VFX
1. ==Animations
	- Idle
	- Moving
	- Taking
	- Capture
2. ==Visuals
	- Highlight selected piece
	- Highlight legal moves
	- Capture AOE Explosion
3. ==SFX
	- Background music
	- Moving piece
	- Damage calculated
	- Captured piece
	- Explosion

## Interaction Constraints

## Win/Fail Conditions

## Balancing Constants

## Exception Cases

## Edge Cases & Overrides

# Systems Diagrams

# Art Design

## Visual Style

##### Related Documents
1. [[Art Direction.canvas|Art Direction Canvas]]
	- [[Art Direction.canvas#Mood Board|Mood Board]]
	- [[Art Direction.canvas#Persian Tiles|Persian Tiles]]
2. [[Persian_Tiles.pdf|Persian Tile PDF]]
###### Styles Tables

| **Influence**         | **Description**                                                       | **Why**                                                                                            |
| ----------------- | ----------------------------------------------------------------- | ---------------------------------------------------------------------------------------------- |
| Persian           | Chatranj - precursor to modern Chess                              | Speaks to origins & great proponents of chess (Ottomans/Islam)                                 |
| Greek             | Zatrikion - strategy board game                                   | Colorations of ancient art give a unique aesthetic that counters established view of Greek art |
| Spanish           | Ajedrez - Libro de los Juegos<br>"Book of Games"                  | Stems from Moorish conquest of Spain and Muslim influence on chess art                         |
| China             | Xianqi - strategy board game<br>Forgotten - From Where Winds Meet | Forgotten: Elephants, generals, rooks & cannons?                                               |
| Lord of the Rings | Brothers Rembrandt art                                            | Just love the look; imagine Aragorn, king of Gondor                                            |

| **Various Genres**               | **Description**                                                            | **Notes**                                                                                |
| -------------------------------- | -------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------- |
| Fantasy                          | Low v High Fantasy                                                         |                                                                                          |
| Sci-fi                           | Retro-futuristic                                                           |                                                                                          |
| Geopolitics                      | Using modern leaders                                                       | Remember the Ghadhafi & Hillary pixel art lol                                            |
| 90's Desert Storm era            | Desert camo, first major conflict post-Vietnam                             | Nostalgic, works well with Geopolitics aesthetic                                         |
| Art deco 1920's                  | Bold styles                                                                | Striking aesthetic, I think of Bioshock                                                  |
| WWI                              | European leaders of WWI                                                    | Striking aesthetic, works well with Art Deco of 1920's                                   |
| WWII Propoganda                  | Pixel art fashioned after it                                               | Do mock-ups with ChatGPT, see if it looks interesting                                    |
| Cold War USSR / USA Pop cultures | Pop icons clash; Bruce Springsteen v Russian Chess Champion So-And-So, etc | Sounds silly but fun, speaks to CIA promoting absurd fine art to out-culture the Soviets |

### Piece Visuals (Table)
#### Piece Visual Implementation Notes
- Each standard piece type uses its own piece-specific flipbook set.
- Flipbooks are organized by piece type and animation role: Idle, Move, Attack, and Death.
- Early implementation may use one-frame debug idle flipbooks until final animation sets are produced.
- Team ownership is represented through runtime tinting/material color rather than separate white/black piece flipbooks.
- Piece silhouettes should remain readable at gameplay camera distance and fit within the tile anchor bounds.

| **Piece** | **Asset Image** |
| --------- | --------------- |
| King      |                 |
| Queen     |                 |
| Bishop    |                 |
| Knight    |                 |
| Rook      |                 |
| Pawn      |                 |


### Board Visuals (Table)
## UI Style

## Palette / Material Guidelines

---
# Audio Design

## Music Direction

## SFX Palette

## Adaptive Audio Rules

## Implementation Notes (Audio Component & Event Bindings)

---
# Technical Design

## General Overview
### Unreal Architecture (Table)

|                   **Layer**                    |      **Ownership**      |
| :--------------------------------------------: | :---------------------: |
| Rules / Board State<br>Combat / AI / Save Data |           C++           |
|                       UI                       |        Blueprint        |
|               Animation Hookups                |        Blueprint        |
|                   VFX / SFX                    |        Blueprint        |
|                  Data Tuning                   | DataAssets / DataTables |
|                 Input Routing                  |      BP-C++ Hybrid      |
|                   Mobile UX                    |        Blueprint        |
|           Editor Iteration Workflows           |        Blueprint        |

### Architecture Philosophy
Chessplosion uses a data-driven gameplay architecture built around authoritative gameplay state.

Core gameplay systems must be capable of operating independently of:
- Visual presentation
- Flipbook animation
- Audio systems
- UI systems
- Runtime actor rendering

This allows:
- AI simulation
- Deterministic debugging
- Save/load serialization
- Automated testing
- Future multiplayer support
- Mobile performance optimization

Gameplay state is considered authoritative.
Visual actors, UI, audio, and VFX react to gameplay state changes.

### Core Gameplay Authority Model (Table)

| **System**           | **Responsibility**                           |
| -------------------- | -------------------------------------------- |
| `GameMode`           | Match flow & turn sequencing                 |
| `BoardManager`       | Board state & occupancy                      |
| `RuleSystem`         | Legal move generation & validation           |
| `CombatSystem`       | Damage, explosions & combat outcomes         |
| `Input System`       | Converts player input into gameplay requests |
| Presentation Systems | Visual / audio / UI feedback                 |
## Gameplay Data Model
### Runtime Gameplay Data
Runtime gameplay data stores mutable gameplay state. This data is authoritative and should remain independent from presentation assets, selected cosmetics, animation playback, audio, VFX, and live actor references.

Core Runtime Types:
- `FBoardCoordinate`
- `FBoardTileData`
- `FChessPieceState`
- `FChessPosition`
- `FChessMove`
- `FMoveResult`
- `FCombatResult`
- `FMatchStateData`

### Logical Position Snapshots
`FChessPosition` is a temporary, presentation-independent view of the current logical position used by the rules system, AI, save/load reconstruction, and deterministic simulation.

The release-oriented representation should provide:
- Piece runtime state without Actor, UObject, animation, audio, VFX, or UI references
- A fixed 64-square occupancy lookup for constant-time board queries
- The rule metadata required by the active rules profile, including active player and special-move state when implemented
- Cheap copying for move simulation without duplicating the authoritative live board permanently

`ABoardManager` remains authoritative during a live match. Building a position snapshot does not create a second persistent owner of board state.

### Move Intent and Resolved Outcome
`FChessMove` describes an approved action intent: origin, destination, moving piece, target piece when present, move type, and special-move metadata.

An attack and a capture are not universally equivalent:
- In Standard Chess, an attack on an enemy-occupied destination resolves as a capture.
- In Chessplosion, an attack initiates combat; the defender may survive, be defeated, explode, or cause additional board changes.

Defeat, capture, damage, explosion, ricochet, and final board mutations belong in `FMoveResult` and `FCombatResult`, not as assumed outcomes in the move request.

### Static Gameplay Data
Static gameplay data stores designer-authored gameplay tuning, configuration, and presentation package references.

Core Static Types:
- `UChessPieceDefinition` - piece gameplay definition data
- `UMatchConfiguration` - match setup, rules, and gameplay configuration
- `UChessPieceSkinDefinition` - piece visual skin/cosmetic package
- Audio Cue Definitions
- VFX Definitions

### Runtime Piece State
Runtime piece state stores mutable gameplay information for an active piece during a match:
- Piece ID
- Piece type
- Owning player color
- Current board coordinate
- Current health
- Has moved flag
- Alive/dead state
- Runtime modifiers or status effects

Runtime piece state should not store:
- Flipbook references
- Sprite references
- Cosmetic skin references
- Audio/VFX asset references
- Live actor-only presentation state
### Piece Definition Data
`UChessPieceDefinition` stores static gameplay data for a chess piece type and defines what the piece is and how it behaves in gameplay:
- Piece Type
- Max health
- Attack damage
- Explosion damage
- Movement profile
- Combat Tuning
- AI evaluation values

`UChessPieceDefinition` should not be duplicated by player color or cosmetic skin. For example, the project should use one `DA_Pawn` gameplay definition, not separate `DA_WhitePawn`, `DA_BlackPawn`, `DA_ClassicPawn`, or `DA_FantasyPawn` gameplay definitions.

### Piece Skin Definition Data

`UChessPieceVisualsDefinition` stores presentation references for a scalable piece visual set and defines how a piece should look and animate under a specific skin/cosmetic package.

A skin definition maps:
- Piece Type + Player Color + Animation Role -> `Presentation Asset`
Thus:
- Pawn + Black + Idle -> `FB_BPawn_Idle`

`UChessPieceVisualsDefinition`
- Skin ID
- Display Name
- Piece-type animation sets
- Color-specific animation sets
- Flipbooks
	- Idle
	- Attack
	- Moving
	- Death
- Optional material or palette references
- Optional cosmetic metadata

### Runtime Color vs. Visual Skin
`EPlayerColor` remains authoritative gameplay state. It identifies which player owns a piece and is used for turn logic, selection rules, move legality, capture rules, and team ownership.

`UChessPieceSkinDefinition` determines how that runtime color is presented visually. A skin may represent White and Black using:

- Separate white/black flipbooks
- A shared neutral flipbook with runtime tinting
- Material or palette swaps
- Any later cosmetic system that preserves the same gameplay ownership model

The piece actor should not decide ownership. It receives authoritative state from gameplay systems, then uses the active skin definition and mirrored `EPlayerColor` to select the correct visual presentation.

### Data Ownership Rule

- Gameplay identity and rules belong to `UChessPieceDefinition`.

- Visual identity and cosmetic variation belong to `UChessPieceSkinDefinition`.

- Runtime ownership and mutable match state belong to `FChessPieceState`.

The active board or match setup should provide the currently selected skin to spawned piece actors so visuals can be swapped without duplicating gameplay definitions or loading every possible cosmetic set.

Team/player ownership color is not stored as separate white/black flipbook sets. Team color is applied at runtime by the piece actor using the piece's authoritative `EPlayerColor`.

---
## Manager Relationship Contracts
#### Separation Rule
- `GameMode` controls match flow
- `BoardManager` owns board state and applies approved board changes
- `RuleSystem` determines moves legality
- `CombatSystem` determines combat outcomes
- Presentation systems react to gameplay results
#### `GameMode` -> `BoardManager`
`GameMode` may ask `BoardManager` to:
- Initialize or reset board
- Query board state
- Query piece positions
- Spawn starting layout
- Apply approved board changes
- Remove defeated pieces from occupancy
- Convert board coordinates to world positions
- Clear or request board-facing visual updates

#### `BoardManager` -> `GameMode`
`BoardManager` may report:
- Board initialization completion
- Move execution completion
- Piece lookup results
- Board-space utility results

#### `GameMode` -> `RuleSystem`
`GameMode` may ask the `RuleSystem` to:
- Generate legal moves
- Validate requested moves
- Evaluate special movement rules
- Evaluate king safety rules
- Detect terminal rule states

#### `GameMode` -> `CombatSystem`
`GameMode` may ask the `CombatSystem` to:
- Resolve direct attack damage
- Resolve capture outcomes
- Resolve explosion damage
- Resolve ricochet or knock-back rules
- Return structured combat results for board updates, VFX, audio, UI, and telemetry

## Match Flow & Dependent Systems

### Match Flow
![[Diagram_MatchFlow.drawio.png]]
### GameMode
Designated Unreal Type: `AGameModeBase`
Primary Role: Owns match flow, turn sequencing, and high-level match authority.
##### Responsibilities
- Start and end matches
- Own global match state machine
- Track active player
- Track selected piece and available moves
- Coordinate legal move validation
- Coordinate combat resolution
- Request approved board updates
- Trigger promotion flow
- Trigger turn transitions
- Trigger pause/game-over flow
- Broadcast gameplay events
###### `GameMode` should *not*:
- Store tile visuals
- Directly move piece visuals
- Own raw input
- Calculate movement legality internally
- Calculate combat formulas internally
- Own audio/VFX/UI presentation logic
#### State Machine (Table)

| **Match State**    | **Description**                                                                    |
| ------------------ | ---------------------------------------------------------------------------------- |
| Booting            | Initial manager startup and dependency hookup                                      |
| Setup              | Create board, spawn pieces, initialize match data                                  |
| WaitingForInput    | Current player may select a piece or interact with UI                              |
| PieceSelected      | A valid piece is selected and legal moves are displayed                            |
| ExecutingMove      | A move has been accepted and is being applied by the board                         |
| ResolvingCombat    | Damage, capture, AOE explosion, death, and post-hit results are processed          |
| ResolvingPromotion | Pawn reached final rank; waiting on promotion choice                               |
| CheckingEndState   | Evaluate for victory/draw (king death, checkmate, stalemate, draw, or resignation) |
| TurnTransition     | Clean up turn-local data and switch to the opposing side                           |
| Paused             | Match paused due to menu, app pause, or interruption                               |
| GameOver           | Match is complete; only post-game actions allowed                                  |

#### Turn Flow
1. Wait for player input
2. Select valid piece
3. Generate legal moves
4. Validate target tile
5. Execute approved move
6. Resolve combat
7. Remove defeated pieces
8. Evaluate match state
9. Transition turn


#### Candidate Runtime Data

| **Data**                    | **Purpose**                                 |
| --------------------------- | ------------------------------------------- |
| `CurrentMatchState`         | Tracks the current match phase              |
| `ActivePlayerColor`         | Tracks whose turn it is                     |
| `SelectedPieceId`           | Tracks currently selected piece             |
| `CurrentLegalMoves`         | Cached legal moves for selected piece       |
| `CurrentMatchConfiguration` | Active match settings                       |
| `TurnNumber`                | Tracks total turn progression               |
| `HalfMoveCount`             | Supports future draw rules                  |
| `FullMoveCount`             | Supports future chess notation / draw rules |
| `bIsGameOver`               | Prevents further match input                |
#### Candidate Public API

| **Methods**                                                        | **Purpose**                                                        |
| ------------------------------------------------------------------ | ------------------------------------------------------------------ |
| `StartMatch(UMatchConfiguration* Config)`                          | Starts a new match using match config data                         |
| `RequestBoardInteraction(const FBoardCoordinate& Coordinate)`      | Interprets one player-selected board coordinate                    |
| `RequestMove(const FChessMove& Move)`                              | Accepts a validated move request from player or AI control         |
| `RequestPromotion(EPieceType PromotionType)`                       | Resolves promotion selection                                       |
| `PauseMatch()`                                                     | Pauses match flow                                                   |
| `ResumeMatch()`                                                    | Resumes match flow                                                  |
| `RestartMatch()`                                                   | Restarts current match                                              |
| `Resign(EPlayerColor ResigningPlayer)`                             | Ends match by resignation                                           |

`AChessGameMode` should use one centralized `SetMatchState(EMatchState NewState)` path to validate state transitions and broadcast `OnMatchStateChanged`. Match input is accepted only in states that explicitly permit it.

### RuleSystem (Table)
Purpose: Central authority for gameplay legality and movement evaluation.

Implementation direction: a stateless plain C++ rules engine that operates on `FChessPosition`. It must not depend on live world Actors, visual tiles, or presentation state.
##### Responsibilities
- Validate legal movement
- Generate legal moves
- Enforce movement rules
- Enforce path blocking rules
- Evaluate special movement conditions
- Evaluate king safety rules
- Detect terminal rule states

|  **Rules Included**   |                                                                                  |
| :-------------------: | -------------------------------------------------------------------------------- |
| ***Standard Movement*** |                                                                                  |
|                       | Pawn, rook, knight, bishop, queen, king movement patterns                        |
|                       | Collision and path blocking rules where appropriate                              |
|                       | Capture permissions by target occupancy                                          |
|       ***Flags***       |                                                                                  |
|                       | Castling eligibility                                                             |
|                       | En passant elegibility                                                           |
|                       | Promotion eligibility                                                            |
|  ***End Conditions***   |                                                                                  |
|                       | Resignation -> immediate loss                                                    |
|                       | Check                                                                            |
|                       | Checkmate                                                                        |
|                       | Stalemate                                                                        |
|                       | 50-Move Rule                                                                     |
|                       | 3-Fold Repetition                                                                |
|                       | Draw By Agreement                                                                |

### CombatSystem
Purpose: Central authority for damage resolution and combat outcomes.

##### Responsibilities
- Resolve direct attack damage
- Resolve captures
- Resolve explosions
- Resolve AOE damage
- Resolve ricochet behavior
- Resolve knock-back behavior
- Apply friendly-fire rules
- Resolve chain reactions
- Generate structured combat results

#### Combat Flow
1. Validate legal attack
2. Apply direct damage
3. Evaluate defender survival
4. Trigger defeat handling if needed
5. Trigger explosion handling
6. Apply secondary damage
7. Generate combat result payload

## Board Systems

### BoardManager
Designated Unreal Type: `ABoardManager`
Primary Role: Owns the authoritative board model, coordinate mapping, occupancy tracking, and approved board-state changes.
##### Responsibilities
- Create and store logical board grid
- Spawn one `ABoardTileActor` per logical tile
- Maintain board coordinate conventions
- Convert board coordinates to world positions
- Convert world positions to board coordinates
- Track piece occupancy
- Assign dark/light tile state
- Spawn and remove piece actors
- Execute approved board changes
- Maintain piece registries
- Expose board query helpers
###### `BoardManager` should not:
- Determine move legality
- Resolve combat formulas
- Determine turn ownership
- Determine game-over states
- Own audio/VFX/UI systems
- Own save serialization policy

#### Visual Board Generation
`ABoardManager` may spawn tile actors during board setup


### Tile System
Designated Unreal Type: `ABoardTileActor`
Primary Role: Represents one visible board tile in the game world.
###### Responsibilities
- Display one board tile visually
- Store its assigned `FBoardCoordinate`
- Display dark/light tile appearance
- Display selection, legal move, attack, danger/check, & last-move highlight states
- Provide collision or trace target data for player input if required

#### Pseudocode `ABoardTileActor`
##### Variables:
- SpriteComponent
- FBoardCoordinate
- bIsDarkTile
- DarkTileColor
- LightColorTile
- SelectedColor
- LegalColor
- AttackColor
##### Functions:
- Constructor
	- Disable tick
	- Create sprite component
	- Set it as root
- InitializeTile(Coordinate, IsDarkTile)
	- Store coordinate
	- Store dark/light value
	- Apply normal visual color
- ApplyNormalVisual()
	- If DarkTile: set sprite color  dark
	- Else: set sprite color light
- SetSelectedHighlight()
	- Set sprite color to "selected" color
- SetLegalMoveHighlight()
	- Set sprite color to "legal" color
- SetAttackHightlight()
	- Set sprite color to "attack" color
- ClearHighlight()
	- Apply normal visual color
- GetBoardCoordinate()
	- Return FBoardCoordinate
#### Ownership
- `ABoardManager` spawns and positions tile actors
- `FBoardTileData` stores logical tile data
- `ABoardTileActor` displays visual tile state
- Input may hit tile actors, but gameplay requests are submitted to `AChessPlayerController`/`AChessGameMode`
#### Logical Tiles Data
- Board coordinate
- Occupying piece reference or ID
- Tile parity/color
- Gameplay flags if required
#### Visual Tile Data
- Selection highlights
- Legal move indicators
- Attack indicators
- Danger/check indicators
- Last-move indicators
#### Coordinate Convention
- `(0,0) = h8`, the bottom-left square from Black's perspective
- `X = 0...7` maps to files `h...a`
- `Y = 0...7` maps to ranks `8...1`
- Black begins at internal ranks `Y=0/1` and moves toward increasing `Y`.
- White begins at internal ranks `Y=7/6` and moves toward decreasing `Y`.
- Black King begins at `e8 = (3,0)`.
- Black Queen begins at `d8 = (4,0)`.
- Black takes the first turn by default.

Gameplay coordinates must remain independent from:
- Camera orientation
- Screen orientation
- World transforms

If a camera or board presentation requires the board to appear mirrored, the mirroring occurs only in coordinate-to-world presentation mapping. Rules, notation, AI, save data, and debugging continue to use canonical coordinates.

#### Piece Registry
Purpose: Tracks all active runtime pieces and supports fast lookup by:
- Coordinate
- Player color
- Piece type
- Piece ID
##### Responsibilities
- Maintain occupancy lookup data
- Maintain runtime piece states
- Maintain active visual piece actors
- Support AI and debugging queries

#### Move Executor
Purpose: Applies approved board-state changes.
##### Responsibilities
- Move pieces between coordinates
- Update occupancy
- Update runtime piece coordinates
- Mark moved pieces
- Remove defeated pieces
- Apply promotion replacement
- Synchronize visual actors with board state
###### Move Executor should **not**:
- Determine move legality
- Resolve combat formulas
- Resolve explosions
- Advance turns
- Determine victory conditions

### Piece System

#### Piece Actor
Designated Unreal Type: `AChessPieceActor`
##### Responsibilities
- Represent one runtime visual piece actor.
- Display flipbook animations selected from the active `UChessPieceVisualsDefinition`.
- Mirror authoritative piece state pushed by `BoardManager` or other gameplay authorities.
- Use mirrored `EPlayerColor` to choose correct player-color visual set from active skin.
- Display selection, damage, death, and other presentation feedback.

###### Note: Team Tinting
`AChessPieceActor` does not determine ownership, legal movement, combat outcomes, or match flow. It receives authoritative runtime state, including `PieceType` and `EPlayerColor`, then resolves presentation using the active skin definition.

##### Expected Lookup Pattern
- Active Skin + Piece Type + Player Color + Animation Role
Thus
- `DA_DefaultChessSkin` + `Pawn` + `Black` + `Idle` -> `FB_BPawn_Idle`
This allows player-selectable skins without duplicating gameplay data per color, faction, or cosmetic set.

##### Presentation Ownership
Piece actors may:
- Play animations
- Spawn VFX
- Trigger presentation hooks

Piece actors should **not**:
- Determine legal movement
- Determine combat outcomes
- Determine match flow


## Input & Presentation Systems
### Input System
Primary Ownership: `APlayerController`

##### Responsibilities
- Receive touch/mouse input
- Convert screen input into world interaction
- Resolve board hit results
- Convert a hit tile into `FBoardCoordinate`
- Submit coordinate-based interaction requests to `AChessGameMode`

The PlayerController must not decide whether an interaction means select, move, attack, or reject. That decision belongs to `AChessGameMode` using the current match state, active player, selected piece, and legal moves.

Tile Actor pointers are presentation details and should not cross the input/gameplay boundary. Board selection should use a dedicated query-only `BoardSelection` trace channel or collision profile so pieces, VFX, and environment geometry cannot accidentally block tile interaction.

### Tile Highlighting
Purpose: Present gameplay information visually without affecting gameplay legality.
#### Supported Feedback
- Selected piece
- Legal moves
- Attack targets
- Last move indicators
- Danger/check indicators

### UI System

##### Responsibilities
- HUD display
- Match information
- Menus
- Pause screens
- Promotion UI
- Mobile UX feedback

### Audio System

##### Responsibilities
- React to gameplay events
- Route music and SFX playback
- Handle mobile audio settings
- Manage audio categories and volume controls
### VFX System
##### Responsibilities
- Explosions
- Movement effects
- Damage indicators
- Highlight effects
- Promotion effects

## Persistence & Platform Systems

### Save / Persistence
Designated Unreal Type: `USaveGame`

#### Save Data Contents
- Match state
- Active player
- Piece positions
- Piece runtime state
- Match configuration
- Rule flags
- Turn counters

#### Serialization Philosophy
Save systems should serialize gameplay data only.

Save systems should avoid serializing:
- Live actor references
- Temporary presentation state
- Runtime visual-only objects

### Android / Mobile Lifecycle Handling

##### Responsibilities
- Handle pause/resume transitions
- Auto-save on backgrounding
- Restore active match safely
- Prevent duplicate input during lifecycle transitions
- Enforce intended screen orientation

## Multiplayer Systems — 2026-10-02 Addendum

### Immediate target

Multiplayer connectivity takes priority over AI implementation. The next product checkpoint is two packaged Windows builds connecting over the internet from separate households through an invite code and playing standard chess. Android remains the intended product platform. AI difficulty and Chessplosion combat extensions follow later; random matchmaking follows invite-code play.

### Implemented foundation

- Listen-server authority: the host controls White, the second player controls Black, and White moves first.
- GameMode owns match flow and server validation; BoardManager owns the authoritative live position.
- AChessNetworkState replicates a logical position snapshot, match result/state, readiness/disconnect flags, selection, available moves and revision.
- PlayerController routes coordinate requests through reliable server RPCs. GameMode checks the calling player's assigned side, turn, roster membership, readiness, coordinate bounds and expected revision.
- Clients create local visual boards and reconstruct pieces from authoritative snapshots. They do not independently resolve moves.
- Shared selection/destination highlights and development status feedback support the initial two-window test.
- The match waits for two assigned players. A player disconnect prevents further play; reconnect and host migration are not implemented.
- Standalone local controls remain available. Network opponent inspection and hover polish remain deferred.

### Verified boundary

The editor target builds successfully. Two independent game processes on localhost completed e2-e4, d7-d5, e4xd5 and agreed on the resulting 31-piece board with Black to move. Local board audits passed; wrong-side, stale and invalid-coordinate requests were rejected. These were headless tests, so visual/input acceptance is a separate checklist. Special moves and resignation use existing gameplay code but need dedicated network verification.

Internet discovery/transport integration, invite codes, random matchmaking, packaged cross-household testing, and production connection UI remain pending. Existing checkmate/stalemate detection incorrectly labels its result InternalError; fix result reporting before claiming complete standard-chess multiplayer.

Detailed inventory: [Multiplayer implementation notes](Docs/Multiplayer-Implementation-Notes.md). Test procedure: [Host/client checkpoint](Docs/Multiplayer-First-Test.md).

## AI Systems

##### Responsibilities
- Detect AI turns
- Evaluate board state
- Select moves
- Submit gameplay requests
- Scale difficulty behavior
#### Prototype AI Scope
##### Initial Implementation
- Weighted legal move selection
- Basic heuristics
- Lightweight mobile-friendly evaluation
##### Future Expansion
- Minimax
- Alpha-beta pruning
- Monte Carlo evaluation
- Advanced tactical analysis
## Gameplay Events
Purpose: Decouple gameplay logic from presentation systems.

#### Core Events

| **Core Events**        |
| ---------------------- |
| `OnMatchStarted`       |
| `OnMatchStateChanged`  |
| `OnTurnChanged`        |
| `OnPieceSelected`      |
| `OnPieceDeselected`    |
| `OnLegalMovesShown`    |
| `OnMoveRequested`      |
| `OnMoveExecuted`       |
| `OnDamageApplied`      |
| `OnPieceDefeated`      |
| `OnExplosionTriggered` |
| `OnPromotionStarted`   |
| `OnPromotionResolved`  |
| `OnCheckDetected`      |
| `OnGameOver`           |
| `OnMatchPaused`        |
| `OnMatchResumed`       |

#### Event Rules
- `AChessGameMode` owns match-flow event sequencing.
- Request events indicate that an intent was accepted for authoritative processing; they do not claim that a board mutation already occurred.
- Result and presentation events are emitted only after the corresponding authoritative state change succeeds.
- UI/audio/VFX systems react to events.
- Presentation systems must not determine gameplay legality.

## Debugging & Telemetry

### Debug Goals
- Board state visualization
- Move validation debugging
- Explosion radius visualization
- AI evaluation debugging
- Runtime event logging
### Telemetry Goals
- Match duration tracking
- Win/loss tracking
- Piece usage frequency
- Explosion effectiveness tracking
- Tutorial completion tracking

## Performance & Platform Constraints
Primary Platforms: 
- Android Mobile / Tablet
Secondary Platforms: 
- PC
- iOS
#### Performance Goals
- Stable 60 FPS target
- Low memory overhead
- Fast load times
- Minimal idle CPU usage
#### Rendering Constraints
- 2D/Paper2D rendering pipeline
- Flipbook-based animation
- Minimize overdraw
- Use sprite atlases where possible
- Mobile-conscious material complexity
#### Simulation Constraints
- Turn-based architecture
- Avoid unnecessary Tick usage
- Event-driven updates preferred
#### Memory Constraints
- Pool reusable VFX/audio objects
- Avoid unnecessary actor spawning
- Keep runtime board data lightweight
#### Battery Considerations
- Avoid constant polling
- Reduce unnecessary background processing
- Minimize heavy mobile shader usage

## Testing Strategy

The logical gameplay architecture is release architecture, not a test-only layer. Presentation-independent positions and deterministic rule/combat functions are required by shipped AI, save/load, mobile lifecycle restoration, replay/debug support, and any future multiplayer authority. Automated and manual tests validate those same production paths rather than introducing parallel gameplay implementations.

### Smoke Tests
During early board and piece implementation, testing will rely on lightweight smoke tests and debug harnesses to verify core systems such as board generation, piece spawning, movement, clearing, rebuilding, and visual synchronization.

### Formal Test Bench
A full formal test bench will be created after the project supports baseline standard chess gameplay. This includes full initial board setup, two-team piece spawning, legal movement for all standard chess pieces, captures, turn order, check/checkmate or equivalent win/loss handling, and board reset behavior.

### Advanced Test Bench
Once standard chess is stable, the test bench will be expanded to cover Chessplosion-specific mechanics, including explosions, combat resolution, damage, chain reactions, special abilities, altered win/loss conditions, and related visual/audio feedback.

#### Unit Testing
- Move validation
- Combat resolution
- Explosion propagation
- Turn sequencing
#### Integration Testing
- `GameMode` -> `BoardManager` flow
- `RuleSystem` -> `CombatSystem` flow
#### Simulation Testing
- AI vs AI matches
- Infinite loop detection
- Balance testing
#### Edge Case Testing
- Double king death
- Chain explosions
- No legal moves
- Simultaneous defeat conditions
#### Manual Testing
- UX clarity
- Touch responsiveness
- Visual feedback readability

## Accessibility
#### Visual Accessibility
- Colorblind-safe palettes
- High-contrast UI options
- Clear board-space feedback
#### Input Accessibility
- Larger tap targets
- Voice-Command controls
- Forgiving input timing
- Adjustable input sensitivity
#### Feedback Accessibility
- Visual + audio feedback pairing
- Clear damage indicators
- Distinct explosion readability
#### Future Accessibility Considerations
- Text scaling
- Haptic feedback
- Expanded UI readability options

# Progression & Economy
Purpose: Provide long-term player retention through rewards, customization, and progression systems.

## General
---
### Core Progression Loop
1. Play match
2. Win / Lose
3. Gain rating / rewards
4. Unlock cosmetics or features
5. Repeat

---
### Rating System
- ELO-style rating system (initial assumption)
- Rating changes based on opponent strength
- Used for:
  - Matchmaking (future)
  - Player progression feedback

---
### Reward System

#### Earned Rewards
- Wins grant currency or unlock tokens
- Streak bonuses (optional)

#### Cosmetic Unlocks
- Piece skins
- Board styles
- Explosion VFX variants

---
## Economy Model (Mobile-Focused)

### Free-to-Play Baseline
- Ads shown in menus only
- No gameplay interruption

### Optional Monetization (Future)
- Cosmetic purchases
- Ad removal

---
## Customization System
- Player selects:
  - Piece set
  - Board theme
  - Color palette

---
### Constraints
- No pay-to-win mechanics
- Gameplay remains skill-based

---
### Future Considerations
- Battle pass system
- Daily challenges
- Ranked seasons
# Production & Scope
---
## Milestones

### Current Implemented Foundation

- [x] Host/client logical-state replication and server-validated, side-restricted input (2026-10-02)
- [x] Two-process localhost movement/capture integration test
- [ ] Visible two-window acceptance and expanded network rules tests
- [ ] Internet invite-code sessions and packaged cross-household match

- [x] Persistent menu, settings, audio, brightness, and difficulty services
- [x] Gameplay map startup and Blueprint GameMode/PlayerController assignment
- [x] Authoritative logical 8×8 board
- [x] Coordinate/world mapping and 64 visual tiles
- [x] Complete standard starting-piece spawning
- [x] Piece IDs, runtime states, registries, and occupancy tracking
- [x] Piece definitions separated from visual definitions
- [x] Empty-destination board relocation and piece removal operations
- [x] Tile highlight presentation support

### v2A: Baseline Standard Chess
###### Goal
A player can complete a legal standard-chess match through the same production gameplay pipeline that later supports AI and Chessplosion combat.

#### Architecture Checklist
- [x] `BP_ChessGameMode` inherits from project C++ `AChessGameMode`.
- [x] `BP_ChessPlayerController` inherits from project C++ `AChessPlayerController`.
- [x] Logical coordinates use canonical `h8 = (0,0)` independent of presentation orientation.
- [x] `ABoardManager` can build a compact `FChessPosition` snapshot with constant-time square occupancy lookup.
- [ ] A stateless rules engine generates and validates standard-chess moves from `FChessPosition`.
- [ ] `FChessMove` represents move intent; results represent capture/combat outcomes.
- [ ] `AChessGameMode` centrally owns active player, selection, cached legal moves, match state, and turn transitions.
- [ ] Board operations remain atomic and are revalidated before commit.
- [ ] Board validation audits occupancy, state, actor, and definition registries bidirectionally.

#### Playable Loop Checklist
- [ ] Mouse and touch input resolve a tile through the dedicated `BoardSelection` query channel.
- [ ] The PlayerController submits only the selected `FBoardCoordinate` to GameMode.
- [ ] A player can select only a living piece belonging to the active player.
- [ ] Legal empty destinations and enemy targets display distinct highlights.
- [ ] A selected piece can move to a legal empty destination.
- [ ] A standard-chess attack removes the defender and relocates the attacker atomically.
- [ ] Selection and highlights clear after action resolution.
- [ ] Turn changes only after movement, end-state evaluation, and cleanup complete.
- [ ] Illegal, stale, duplicate, and out-of-state requests are rejected safely.

#### Standard Rule Completion Checklist
- [ ] Check detection and king-safety filtering
- [ ] Checkmate and stalemate
- [ ] Promotion
- [ ] Castling
- [ ] En passant
- [ ] Resignation and restart/reset behavior
- [ ] Formal standard-chess test bench

### v2B: Chessplosion Combat Foundation
###### Goal
Replace conventional capture resolution with Chessplosion attacks while preserving the proven input, legality, match-flow, and board-authority pipeline.

#### Required Checklist
- [ ] `CombatSystem` resolves direct attack damage from logical data.
- [ ] A surviving defender remains authoritative in its tile.
- [ ] Attack-without-defeat resolves the implemented ricochet behavior.
- [ ] Defeated pieces are removed from occupancy through approved BoardManager mutations.
- [ ] Defeat triggers the configured capture explosion.
- [ ] AOE damage and chain reactions resolve deterministically.
- [ ] Friendly-fire behavior follows the active match configuration.
- [ ] King defeat and mode-specific win/loss rules are finalized.
- [ ] Structured combat results drive animation, VFX, audio, UI, and telemetry.
- [ ] Advanced Chessplosion test bench covers damage, explosions, chains, and simultaneous outcomes.

### Deferred Beyond v2
- Active-match save/load and Android background restoration
- 50-move rule, threefold repetition, and draw by agreement
- AI opponent implementation and difficulty tuning
- Internet session service and invite codes (priority follow-up to the implemented localhost foundation)
- Random matchmaking, reconnect, and host migration
- Match timers
- Undo/review tools
- Advanced Android lifecycle handling beyond pause-save safety

## Team Roles (Table)

| **Team Member (Name)** |          **Role**           |                                    **Ownership**                                     |
| ---------------------- | :-------------------------: | :----------------------------------------------------------------------------------: |
| **Jesse Mercer**       | Support/XP Systems Engineer |                 - Audio Design<br>- UI/UI<br>- Settings/Persistence                  |
| **Aaron Goodwin**      |  Gameplay Systems Engineer  | - Core Gameplay<br>- AI Design<br>- Animation/Asset Creation<br>- Project Management |

## Project Management
#### Source Control
- GitHub
#### Task Tracking
- Trello
#### Team Communication
- Discord
- Cell Phone


## Communications
Purpose: Regular meetings & consistent communication will be maintained to track progress and provide support between developers.
### Meeting Schedule (Table)

| **Day** | **Time**         | **Via**      | **Purpose**                                          |
| ------- | ---------------- | ------------ | ---------------------------------------------------- |
| Monday  | 1300 \| 1400 hrs | Discord Call | - Upcoming Tasks<br>- Updates on Priors              |
| Friday  | 1300 \| 1400 hrs | Discord Call | - Updates on Weekly Tasks<br>- Future Tasks Planning |
### Ancillary Communications (CRITICAL)
- Chat continuously over text
- Throughout the day
- Randomly
- Support each other

## Risk Register

## Revenue Model

- Ad baseline: Menu only, not interrupting gameplay
- Unlimited solo play against AI
- Limited ad free matches PvP

# Appendix
Purpose: Reserved for reference and ancillary information related to development process on this project.
## Coding Conventions

### Unreal Editor

#### Naming Convention
Typically, files, assets, etc, should follow this general format:
`[PREFIX]_[OWNER]_[TYPE]_[INDEX]/[VARIANT]`
- Required:
	- `PREFIX`: Asset type
	- `OWNER`: Which object this belongs to; most will be `Piece`.
	- `TYPE`: What is this asset for; most will be sprites and flipbooks, so the relevant animation name, `Idle`, `Attack`, etc.
- Optional:
	- `INDEX`: If a sprite frame or item w/in a collection, which item is it?
	- `VARIANT`: If there are multiple version of this asset, specify which; i.e. `Attack_Slow` v. `Attack_Fast`

#### Prefixes (Table)

| **PREFIX** | **TYPE / USAGE**            | **NOTES / EXAMPLES**                                                                                      |
| ---------- | --------------------------- | --------------------------------------------------------------------------------------------------------- |
| **A**      | Actor                       | Any object that exists in the world (`AChessPieceActor`, `ABoardManager`)                                 |
| **U**      | UObject / Component / Asset | Non-Actor object, base class for data assets, subsystems, components (`UChessDataAsset`, `UAudioManager`) |
| **PH_**    | Place Holder Asset          | For testing purposes. Used to denote an asset is a placeholder only.                                      |
| **MAT_**   | Material                    | `MAT_BoardTile`, `MAT_ChessPieceIdle`                                                                     |
| **MI_**    | Material Instance           | `MI_BoardTile_Highlight`, `MI_ChessPieceRed`                                                              |
| **TX_**    | Texture                     | `TX_BoardPattern`, `TX_ChessPieceSpriteSheet`                                                             |
| **SP_**    | Sprite                      | `SP_[Piece]_[Action]_[Frame#]_[Variant]`:`SP_Pawn_Move_02`                                                |
| **TP_**    | Texture Parameter / Map     | `TP_BaseColor`, `TP_Normal`                                                                               |
| **FB_**    | Flipbook                    | `FB_[Piece]_[Action]_[Variant]`:`FB_Pawn_Attack_Debug` *("Variant" optional)*                             |
| **SC_**    | Sound Cue                   | `SC_Move`, `SC_Explosion`                                                                                 |
| **SS_**    | Sound Wave                  | `SSMoveFootstep`, `SSExplosionHit`                                                                        |
| **PS_**    | Particle Sys. / Niagara     | `PSExplosion`, `PSMoveTrail`                                                                              |
| **F**      | Struct / Plain Data         | Plain-old-data structures (`FBoardCoordinate`, `FPieceStats`)                                             |
| **E**      | Enum                        | `EPieceType`, `EPlayerColor`                                                                              |
| **I**      | Interface                   | `ISelectable`, `IMoveable`                                                                                |
| **T**      | Template / Container        | `TArray`, `TMap`, `TSet` (optional in variable names)                                                     |
| **S**      | Slate / Widget              | `SBoardTileWidget`                                                                                        |
| **W**      | UUserWidget                 | `WMainMenu`, `WMatchHUD`                                                                                  |
| **C**      | Controller                  | `CChessAIController`, `CPlayerController`                                                                 |
| **P**      | Pawn                        | `PPlayerPawn`                                                                                             |
| **V**      | Component / Subobject       | `VFlipbookComponent`, `VTileHighlighter`                                                                  |
| **M**      | Manager / System            | `MGameManager`, `MAudioManager`                                                                           |
| **R**      | Runtime / Temp. Object      | `RMoveResult`                                                                                             |
| **D**      | Debug / Tool                | `DDamageVisualizer`, `DMoveChecker`                                                                       |
| **b**      | Boolean Variable            | `bIsAttack`, `bIsCapture`                                                                                 |

#### Smoke Tests

---
### Comments
#### Vestigial Code
1. Mark It
2. Update Trello List "Code Check"
	- 
3. Follow-up
##### Marking
```
// **********************
// BEGIN: VESTIGIAL CODE?

...[code contents]...

// ENDOF: VESTIGIAL CODE?
// **********************
```

## Glossary

| **Chess**       |                             Glossary of chess-specific terminology                              |
| :-------------- | :---------------------------------------------------------------------------------------------: |
| *50 Move Rule*  |                      No pawn move / piece capture in 50 moves forces draw                       |
| *3-Fold Repeat* |                    Both players repeating the same move 3 times forces draw                     |
| *Castling*      |   Exchanges King with rook on either side so long as neither pieced has yet moved from origin   |
| *En passant*    | A 2-tile opening pawn landing adjacent to an enemy pawn can be diagonally captured in next move |
|                 |                                                                                                 |

| **General** | Glossary of general/team-specific terminology                         |
| ----------- | --------------------------------------------------------------------- |
| *PRN*       | "As Needed" - Medical term common to medication administration orders |
|             |                                                                       |

## Reference Links

## Prototype Notes
