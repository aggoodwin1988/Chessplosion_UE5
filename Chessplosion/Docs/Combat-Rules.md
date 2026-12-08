---
title: Chess-Plosion combat rules (consolidated from ChatGPT chats, Nov 2026)
---
# Chess-Plosion combat rules

Source: ChatGPT chat "Update GDD Plan Work" (Nov 2026), Aaron's design messages and the decisions that followed. Not yet in the GDD.

## Units
- Integer half-points: 1 unit = 0.5 displayed. Values live in the `DA_*` piece definition assets, not code.

| Piece | MaxHealth (units) | AttackDamage (units) | Notes |
|---|---|---|---|
| Pawn | 1 (0.5) | 1 (0.5) | diagonal attack = instant capture |
| Bishop | 4 (2.0) | 2 (1.0) | |
| Knight | 4 (2.0) | 2 (1.0) | |
| Rook | 4 (2.0) | 2 (1.0) | |
| Queen | 5 (2.5) | 3 (1.5) | always captures standard pieces |
| King | 1 (asset) | 0 | no combat; standard check/mate only |

## Kings (permanent invariants)
- Kings are exempt from every special rule: no health/damage, no ricochet, no splash, no stacking.
- Attacks on a King are check; checkmate is the win/loss rule.
- A King captures any standard piece in one hit (legal destination, not attacked).
- Kings are referred to by name (name is per-match instance data).

## Direct attacks
- Guaranteed capture: King, Queen, and diagonal Pawn attacks (bypass pawn-column armor).
- Otherwise: defender loses attacker's damage. At 0 health -> captured, attacker takes the square.
- Nonlethal attack -> ricochet (below). Defender stays on its tile.

## Ricochet (nonlethal attack)
- Pawn (forward attack): returns to origin.
- Bishop: lands on the square diagonally just before the target (origin if adjacent).
- Rook: lands on the square orthogonally just before the target (origin if adjacent).
- Queen: no ricochet needed (always captures). No piercing.
- Knight: candidate L-moves from the attacked square, tiered: 1) empty squares, 2) squares with an enemy that dies in one hit (captured), 3) its origin. Friendly-occupied excluded. Player chooses among the highest non-empty tier; auto-pick if only one. Only King-safe candidates are offered.

## Rook piercing (lethal Rook attack)
- After capturing, the piece directly behind the target (same direction, one square) takes 1.0 damage (2 units). If it's a King: no damage, it's just check.
- Hits enemy pieces only by default (friendly-fire toggle, see below).

## Pawns
- Pawns may also attack straight forward at an enemy standard piece (never a King); nonlethal -> stays on origin; lethal -> moves in.
- Pawn column = contiguous same-colour pawns on the same file.
- Forward attack damage = 0.5 x column size.
- Formation armor = 0.5 x (column size - 1), reduces incoming ordinary damage; health stays 0.5. Column size measured at the start of the action, recalculated after.

## Legality
- King-safety filtering must simulate the real combat outcome (survivor stays, ricochet landing, knight landing choice, rook piercing), not assume a standard capture.

## Explosions (Aaron, Dec 8, "for now")
- A captured piece explodes, hitting all 8 surrounding squares.
- Chain reactions are allowed: a piece killed by a blast also explodes.
- Damage = the exploding piece's ExplosionDamage (asset value, half-point units). Kings are never damaged.

- Balance (Aaron, Dec 8): chains are controlled by asset values, not code. Suggested ExplosionDamage units: Pawn 0, Knight 1, Bishop 1, Rook 2, Queen 3, King 0. (Default 1 everywhere made one pawn capture chain across a whole rank.)

## Friendly fire (Aaron, Dec 8)
- A testing toggle covering every piece's effects, explosions included. Default: enemies only.

## Not yet designed
- En passant / promotion-attack behaviour under combat (currently standard).
- Knock-back (proposed only).

## Implementation (C_dev, Dec 2026)
- `FChessCombatResolver::ResolveAction` (Rules/ChessCombatResolver) resolves a whole attack on plain `FChessPosition` data and returns the final position plus an `FCombatResult` (hits, explosions, defeated IDs, attacker start/final square, ricochet/promotion flags).
- `FChessRulesEngine::SimulateMove` uses the resolver for attacks when `Position.Ruleset == Chessplosion`, so check/checkmate/stalemate and King-safety filtering see the real combat outcome.
- Knight nonlethal attacks are expanded into one move per landing square (`FChessMove::RicochetLanding`); only the best King-safe tier is offered.
- `AChessGameMode`: `MatchRuleset` (default Chess-Plosion) and `bFriendlyFire` (default off) are editable on `BP_ChessGameMode`, with Blueprint setters. When a Knight attack has several landings, the match enters `ResolvingCombat` and the next click picks the landing (any other square cancels). `OnCombatResolved` fires after each combat with the full result for VFX/audio/UI.
- `ABoardManager::CommitResolvedPosition` applies the resolved position atomically (removes defeated pieces, updates health/coordinates, applies promotion stats).
- Pieces now carry `ExplosionDamage` at runtime, copied from the piece definition at spawn and promotion.
- Tests: `Chessplosion.Rules.Combat` automation test; `Tools/RulesTestHarness/run_tests.sh` runs the same test off-engine with g++.
- Explosion targets: "enemies only" is read as the acting player's enemies, so a capture blast damages the captured piece's teammates. Friendly fire adds the acting player's own pieces.
