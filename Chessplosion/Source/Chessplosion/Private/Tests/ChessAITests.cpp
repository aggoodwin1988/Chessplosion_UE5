// Computer opponent tests (pure FChessPosition data, no world needed).
// Run in the editor: Session Frontend > Automation > Chessplosion.Rules.AI
// Also compiled off-engine by Tools/RulesTestHarness/run_tests.sh.
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Core/ChessTypes.h"
#include "Rules/ChessRulesEngine.h"
#include "AI/ChessAI.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChessAIRulesTest, "Chessplosion.Rules.AI",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

#define CP_CHECK(c) TestTrue(TEXT(#c), static_cast<bool>(c))

namespace ChessAITestsPrivate
{
	struct FAIPositionBuilder
	{
		FChessPosition P;
		int32 NextID = 1;

		FAIPositionBuilder(const EChessRuleset Ruleset, const EPlayerColor Active)
		{
			P.Ruleset = Ruleset;
			P.ActivePlayer = Active;
		}

		int32 Add(const EPieceType Type, const EPlayerColor Color, const int32 X, const int32 Y, const bool bMoved = true)
		{
			FChessPieceState S;
			S.PieceID = NextID++;
			S.PieceType = Type;
			S.PlayerColor = Color;
			S.Coordinate = FBoardCoordinate(X, Y);
			S.CurrentHealth = Type == EPieceType::Pawn ? 1 : (Type == EPieceType::Queen ? 5 : (Type == EPieceType::King ? 1 : 4));
			S.BaseAttackDamage = Type == EPieceType::Pawn ? 1 : (Type == EPieceType::Queen ? 3 : (Type == EPieceType::King ? 0 : 2));
			S.ExplosionDamage = 2;
			S.bHasMoved = bMoved;
			P.Pieces.Add(S);
			P.OccupancyBySquare[S.Coordinate.ToSquareIndex()] = S.PieceID;
			return S.PieceID;
		}
	};
}

using namespace ChessAITestsPrivate;

bool FChessAIRulesTest::RunTest(const FString&)
{
	const EDifficultyLevel Levels[] = { EDifficultyLevel::Troop, EDifficultyLevel::Leader, EDifficultyLevel::General };

	// Back-rank mate in one: Leader and General must find Ra1-a8 (here (0,7) -> (0,0)).
	for (int32 Ruleset = 0; Ruleset < 2; ++Ruleset)
	{
		FAIPositionBuilder B(Ruleset ? EChessRuleset::Chessplosion : EChessRuleset::Standard, EPlayerColor::White);
		B.Add(EPieceType::King, EPlayerColor::Black, 4, 0);
		B.Add(EPieceType::Pawn, EPlayerColor::Black, 3, 1);
		B.Add(EPieceType::Pawn, EPlayerColor::Black, 4, 1);
		B.Add(EPieceType::Pawn, EPlayerColor::Black, 5, 1);
		B.Add(EPieceType::King, EPlayerColor::White, 4, 7);
		B.Add(EPieceType::Rook, EPlayerColor::White, 0, 7);

		for (const EDifficultyLevel Level : { EDifficultyLevel::Leader, EDifficultyLevel::General })
		{
			FChessMove Move;
			CP_CHECK(FChessAI::ChooseMove(B.P, Level, 7, Move));
			CP_CHECK(Move.To == FBoardCoordinate(0, 0));
		}
	}

	// Free Queen: General and Leader take it.
	{
		FAIPositionBuilder B(EChessRuleset::Standard, EPlayerColor::White);
		B.Add(EPieceType::King, EPlayerColor::Black, 0, 0);
		B.Add(EPieceType::King, EPlayerColor::White, 7, 7);
		B.Add(EPieceType::Bishop, EPlayerColor::White, 2, 5);
		const int32 Queen = B.Add(EPieceType::Queen, EPlayerColor::Black, 5, 2);

		for (const EDifficultyLevel Level : { EDifficultyLevel::Leader, EDifficultyLevel::General })
		{
			FChessMove Move;
			CP_CHECK(FChessAI::ChooseMove(B.P, Level, 3, Move));
			CP_CHECK(Move.TargetPieceID == Queen);
		}
	}

	// Every difficulty returns a legal move from the starting position, both rulesets.
	for (int32 Ruleset = 0; Ruleset < 2; ++Ruleset)
	{
		FAIPositionBuilder B(Ruleset ? EChessRuleset::Chessplosion : EChessRuleset::Standard, EPlayerColor::White);
		const EPieceType Back[8] = { EPieceType::Rook, EPieceType::Knight, EPieceType::Bishop, EPieceType::King,
			EPieceType::Queen, EPieceType::Bishop, EPieceType::Knight, EPieceType::Rook };

		for (int32 X = 0; X < 8; ++X)
		{
			B.Add(Back[X], EPlayerColor::Black, X, 0, false);
			B.Add(EPieceType::Pawn, EPlayerColor::Black, X, 1, false);
			B.Add(EPieceType::Pawn, EPlayerColor::White, X, 6, false);
			B.Add(Back[X], EPlayerColor::White, X, 7, false);
		}

		TArray<FChessMove> Legal;
		FChessRulesEngine::GenerateAllLegalMovesForPlayer(B.P, EPlayerColor::White, Legal);

		for (const EDifficultyLevel Level : Levels)
		{
			FChessMove Move;
			CP_CHECK(FChessAI::ChooseMove(B.P, Level, 11, Move));
			CP_CHECK(Legal.FindByPredicate([&Move](const FChessMove& L) { return L.MovingPieceID == Move.MovingPieceID && L.To == Move.To; }) != nullptr);
		}
	}

	// No legal moves (checkmated side) -> no move.
	{
		FAIPositionBuilder B(EChessRuleset::Standard, EPlayerColor::Black);
		B.Add(EPieceType::King, EPlayerColor::Black, 4, 0);
		B.Add(EPieceType::Pawn, EPlayerColor::Black, 3, 1);
		B.Add(EPieceType::Pawn, EPlayerColor::Black, 4, 1);
		B.Add(EPieceType::Pawn, EPlayerColor::Black, 5, 1);
		B.Add(EPieceType::King, EPlayerColor::White, 4, 7);
		B.Add(EPieceType::Rook, EPlayerColor::White, 0, 0);

		FChessMove Move;
		CP_CHECK(!FChessAI::ChooseMove(B.P, EDifficultyLevel::General, 1, Move));
	}

	return true;
}

#undef CP_CHECK
#endif
