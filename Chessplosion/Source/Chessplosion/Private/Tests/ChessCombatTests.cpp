// Chess-Plosion combat rules tests (pure FChessPosition data, no world needed).
// Run in the editor: Session Frontend > Automation > Chessplosion.Rules.Combat
// Also compiled off-engine by Tools/RulesTestHarness/run_tests.sh.
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Core/ChessTypes.h"
#include "Rules/ChessRulesEngine.h"
#include "Rules/ChessCombatResolver.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChessCombatRulesTest, "Chessplosion.Rules.Combat",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

#define CP_CHECK(c) TestTrue(TEXT(#c), static_cast<bool>(c))

namespace ChessCombatTestsPrivate
{

struct Builder {
  FChessPosition P; int32 NextID = 1;
  Builder(EChessRuleset R = EChessRuleset::Chessplosion, EPlayerColor Active = EPlayerColor::White){ P.Ruleset = R; P.ActivePlayer = Active; }
  int32 Add(EPieceType T, EPlayerColor C, int32 X, int32 Y, int32 Expl = 0){
    FChessPieceState S; S.PieceID = NextID++; S.PieceType = T; S.PlayerColor = C; S.Coordinate = FBoardCoordinate(X,Y);
    switch(T){ case EPieceType::Pawn: S.CurrentHealth=1; S.BaseAttackDamage=1; break;
      case EPieceType::Queen: S.CurrentHealth=5; S.BaseAttackDamage=3; break;
      case EPieceType::King: S.CurrentHealth=1; S.BaseAttackDamage=0; break;
      default: S.CurrentHealth=4; S.BaseAttackDamage=2; }
    S.ExplosionDamage = Expl; S.bHasMoved = true;
    P.Pieces.Add(S); P.OccupancyBySquare[FBoardCoordinate(X,Y).ToSquareIndex()] = S.PieceID; return S.PieceID; }
  FChessPieceState& Get(int32 ID){ return *P.Pieces.FindByPredicate([ID](const FChessPieceState& S){return S.PieceID==ID;}); }
};

static const FChessPieceState* Find(const FChessPosition& P, int32 ID){ return P.FindPieceByID(ID); }

static FChessMove AttackMove(const FChessPosition& P, int32 Mover, int32 Target){
  const FChessPieceState* M = P.FindPieceByID(Mover); const FChessPieceState* T = P.FindPieceByID(Target);
  FChessMove Mv; Mv.MoveType = EChessMoveType::Attack; Mv.From = M->Coordinate; Mv.To = T->Coordinate; Mv.MovingPieceID = Mover; Mv.TargetPieceID = Target; return Mv; }

static int CountMovesTo(const TArray<FChessMove>& Moves, FBoardCoordinate To){ int n=0; for(auto& m:Moves) if(m.To==To) ++n; return n; }

}

using namespace ChessCombatTestsPrivate;

bool FChessCombatRulesTest::RunTest(const FString&)
{
  // 1. Bishop nonlethal attack ricochets to the square before the target.
  { Builder B; B.Add(EPieceType::King,EPlayerColor::White,7,7); B.Add(EPieceType::King,EPlayerColor::Black,0,7);
    int32 Bi=B.Add(EPieceType::Bishop,EPlayerColor::White,2,4); int32 Kn=B.Add(EPieceType::Knight,EPlayerColor::Black,5,1);
    FChessPosition Out; FCombatResult R;
    CP_CHECK(FChessCombatResolver::ResolveAction(B.P, AttackMove(B.P,Bi,Kn), Out, R));
    CP_CHECK(Find(Out,Kn) && Find(Out,Kn)->CurrentHealth==2);
    CP_CHECK(Find(Out,Bi)->Coordinate==FBoardCoordinate(4,2));
    CP_CHECK(R.bAttackerRicocheted && R.Explosions.Num()==0);
    CP_CHECK(Out.GetPieceIDAt(FBoardCoordinate(2,4))==INDEX_NONE && Out.GetPieceIDAt(FBoardCoordinate(4,2))==Bi); }

  // 2. Bishop lethal attack captures and the defender explodes (no neighbours hit).
  { Builder B; B.Add(EPieceType::King,EPlayerColor::White,7,7); B.Add(EPieceType::King,EPlayerColor::Black,0,7);
    int32 Bi=B.Add(EPieceType::Bishop,EPlayerColor::White,2,4); int32 Kn=B.Add(EPieceType::Knight,EPlayerColor::Black,5,1,2);
    B.Get(Kn).CurrentHealth=2;
    FChessPosition Out; FCombatResult R;
    CP_CHECK(FChessCombatResolver::ResolveAction(B.P, AttackMove(B.P,Bi,Kn), Out, R));
    CP_CHECK(Find(Out,Kn)==nullptr && Find(Out,Bi)->Coordinate==FBoardCoordinate(5,1));
    CP_CHECK(R.Explosions.Num()==1 && R.DefeatedPieceIDs.Num()==1 && !R.bAttackerRicocheted); }

  // 3. Rook capture pierces the piece behind; Kings behind are untouched.
  { Builder B; B.Add(EPieceType::King,EPlayerColor::White,0,7); int32 BK=B.Add(EPieceType::King,EPlayerColor::Black,0,0);
    int32 Ro=B.Add(EPieceType::Rook,EPlayerColor::White,6,7); int32 Pa=B.Add(EPieceType::Pawn,EPlayerColor::Black,6,2); int32 Kn=B.Add(EPieceType::Knight,EPlayerColor::Black,6,1);
    FChessPosition Out; FCombatResult R;
    CP_CHECK(FChessCombatResolver::ResolveAction(B.P, AttackMove(B.P,Ro,Pa), Out, R));
    CP_CHECK(Find(Out,Pa)==nullptr && Find(Out,Ro)->Coordinate==FBoardCoordinate(6,2));
    CP_CHECK(Find(Out,Kn)->CurrentHealth==2);
    CP_CHECK(R.Hits.Num()==2 && R.Hits[1].Source==ECombatHitSource::RookPierce);
    (void)BK; }
  { Builder B; B.Add(EPieceType::King,EPlayerColor::White,0,7); int32 BK=B.Add(EPieceType::King,EPlayerColor::Black,6,1);
    int32 Ro=B.Add(EPieceType::Rook,EPlayerColor::White,6,7); int32 Pa=B.Add(EPieceType::Pawn,EPlayerColor::Black,6,2);
    FChessPosition Out; FCombatResult R;
    CP_CHECK(FChessCombatResolver::ResolveAction(B.P, AttackMove(B.P,Ro,Pa), Out, R));
    CP_CHECK(Find(Out,BK)!=nullptr && R.Hits.Num()==1);
    CP_CHECK(FChessRulesEngine::IsKingInCheck(Out, EPlayerColor::Black)); }
  // Rook pierce skips friendly pieces unless friendly fire is on.
  { for(int ff=0; ff<2; ++ff){ Builder B; B.P.bFriendlyFire = ff==1; B.Add(EPieceType::King,EPlayerColor::White,0,7); B.Add(EPieceType::King,EPlayerColor::Black,0,0);
    int32 Ro=B.Add(EPieceType::Rook,EPlayerColor::White,6,7); int32 Pa=B.Add(EPieceType::Pawn,EPlayerColor::Black,6,2); int32 Fr=B.Add(EPieceType::Bishop,EPlayerColor::White,6,1);
    FChessPosition Out; FCombatResult R;
    CP_CHECK(FChessCombatResolver::ResolveAction(B.P, AttackMove(B.P,Ro,Pa), Out, R));
    CP_CHECK(Find(Out,Fr)->CurrentHealth == (ff ? 2 : 4)); } }

  // 4. Knight ricochet (Aaron's B6 -> A8 example): lands on the one-hit enemy pawn square.
  { Builder B(EChessRuleset::Chessplosion, EPlayerColor::Black);
    B.Add(EPieceType::King,EPlayerColor::White,7,7); B.Add(EPieceType::King,EPlayerColor::Black,7,4);
    int32 Kn=B.Add(EPieceType::Knight,EPlayerColor::Black,1,2); int32 Ro=B.Add(EPieceType::Rook,EPlayerColor::White,0,0); int32 Pa=B.Add(EPieceType::Pawn,EPlayerColor::White,2,1);
    TArray<FChessMove> Moves; CP_CHECK(FChessRulesEngine::GenerateLegalMovesForPiece(B.P, Kn, Moves));
    int found=0; FChessMove Chosen;
    for(auto& m:Moves) if(m.To==FBoardCoordinate(0,0)){ ++found; Chosen=m; }
    CP_CHECK(found==1 && Chosen.RicochetLanding==FBoardCoordinate(2,1));
    FChessPosition Out; FCombatResult R;
    CP_CHECK(FChessCombatResolver::ResolveAction(B.P, Chosen, Out, R));
    CP_CHECK(Find(Out,Ro)->CurrentHealth==2 && Find(Out,Pa)==nullptr && Find(Out,Kn)->Coordinate==FBoardCoordinate(2,1));
    CP_CHECK(R.Hits.Num()==2 && R.Hits[1].Source==ECombatHitSource::KnightLanding); }

  // 5. Knight with several empty landings: all offered (player chooses); origin is not.
  { Builder B; B.Add(EPieceType::King,EPlayerColor::White,7,7); B.Add(EPieceType::King,EPlayerColor::Black,0,0);
    int32 Kn=B.Add(EPieceType::Knight,EPlayerColor::White,3,5); int32 Ro=B.Add(EPieceType::Rook,EPlayerColor::Black,4,3);
    TArray<FChessMove> Moves; CP_CHECK(FChessRulesEngine::GenerateLegalMovesForPiece(B.P, Kn, Moves));
    int n = CountMovesTo(Moves, FBoardCoordinate(4,3));
    CP_CHECK(n == 7); // 8 L-squares from (4,3), minus the origin (3,5)
    for(auto& m:Moves) if(m.To==FBoardCoordinate(4,3)) CP_CHECK(m.RicochetLanding!=FBoardCoordinate(3,5) && m.RicochetTier==1);
    (void)Ro; }

  // 6. Pawn columns: forward attack damage scales, column armor protects.
  { Builder B; B.Add(EPieceType::King,EPlayerColor::White,7,7); B.Add(EPieceType::King,EPlayerColor::Black,0,0);
    int32 P1=B.Add(EPieceType::Pawn,EPlayerColor::White,3,5); B.Add(EPieceType::Pawn,EPlayerColor::White,3,6);
    int32 Kn=B.Add(EPieceType::Knight,EPlayerColor::Black,3,4);
    CP_CHECK(FChessCombatResolver::GetPawnColumnSize(B.P,P1)==2);
    TArray<FChessMove> Moves; CP_CHECK(FChessRulesEngine::GenerateLegalMovesForPiece(B.P, P1, Moves));
    CP_CHECK(CountMovesTo(Moves, FBoardCoordinate(3,4))==1);
    FChessPosition Out; FCombatResult R;
    CP_CHECK(FChessCombatResolver::ResolveAction(B.P, AttackMove(B.P,P1,Kn), Out, R));
    CP_CHECK(Find(Out,Kn)->CurrentHealth==2 && Find(Out,P1)->Coordinate==FBoardCoordinate(3,5)); }
  { // Knight vs pawn column of 2 (armor 0.5): 1.0 - 0.5 = 0.5 kills. Column of 3 (armor 1.0): no damage.
    for(int col=2; col<=3; ++col){ Builder B(EChessRuleset::Chessplosion, EPlayerColor::Black); B.Add(EPieceType::King,EPlayerColor::White,7,7); B.Add(EPieceType::King,EPlayerColor::Black,0,0);
      int32 Front=B.Add(EPieceType::Pawn,EPlayerColor::White,3,4); for(int i=1;i<col;++i) B.Add(EPieceType::Pawn,EPlayerColor::White,3,4+i);
      int32 Kn=B.Add(EPieceType::Knight,EPlayerColor::Black,1,3);
      CP_CHECK(FChessCombatResolver::WouldDefeatTarget(B.P, AttackMove(B.P,Kn,Front)) == (col==2)); } }
  { // Standard ruleset: no forward pawn attack.
    Builder B(EChessRuleset::Standard); B.Add(EPieceType::King,EPlayerColor::White,7,7); B.Add(EPieceType::King,EPlayerColor::Black,0,0);
    int32 P1=B.Add(EPieceType::Pawn,EPlayerColor::White,3,5); B.Add(EPieceType::Knight,EPlayerColor::Black,3,4);
    TArray<FChessMove> Moves; FChessRulesEngine::GenerateLegalMovesForPiece(B.P, P1, Moves);
    CP_CHECK(CountMovesTo(Moves, FBoardCoordinate(3,4))==0); }

  // 7. Queen always captures; diagonal pawn always captures.
  { Builder B; B.Add(EPieceType::King,EPlayerColor::White,7,7); B.Add(EPieceType::King,EPlayerColor::Black,0,0);
    int32 Q=B.Add(EPieceType::Queen,EPlayerColor::White,3,7); int32 BQ=B.Add(EPieceType::Queen,EPlayerColor::Black,3,2);
    CP_CHECK(FChessCombatResolver::WouldDefeatTarget(B.P, AttackMove(B.P,Q,BQ)));
    int32 P=B.Add(EPieceType::Pawn,EPlayerColor::White,5,5); int32 R=B.Add(EPieceType::Rook,EPlayerColor::Black,6,4);
    CP_CHECK(FChessCombatResolver::WouldDefeatTarget(B.P, AttackMove(B.P,P,R))); }

  // 8. Explosion chain reaction; acting player's pieces spared unless friendly fire.
  { for(int ff=0; ff<2; ++ff){ Builder B; B.P.bFriendlyFire = ff==1; B.Add(EPieceType::King,EPlayerColor::White,7,7); B.Add(EPieceType::King,EPlayerColor::Black,0,0);
    int32 Q=B.Add(EPieceType::Queen,EPlayerColor::White,4,7); int32 Pa=B.Add(EPieceType::Pawn,EPlayerColor::Black,4,4,2);
    int32 Kn=B.Add(EPieceType::Knight,EPlayerColor::Black,5,4,2); B.Get(Kn).CurrentHealth=2;
    int32 Bi=B.Add(EPieceType::Bishop,EPlayerColor::Black,6,4,0); B.Get(Bi).CurrentHealth=2;
    int32 WR=B.Add(EPieceType::Rook,EPlayerColor::White,3,4);
    FChessPosition Out; FCombatResult R;
    CP_CHECK(FChessCombatResolver::ResolveAction(B.P, AttackMove(B.P,Q,Pa), Out, R));
    CP_CHECK(Find(Out,Pa)==nullptr && Find(Out,Kn)==nullptr && Find(Out,Bi)==nullptr);
    CP_CHECK(R.Explosions.Num()==3 && R.Explosions[2].ChainDepth==2);
    CP_CHECK(Find(Out,WR)->CurrentHealth == (ff ? 2 : 4));
    // Center of the first blast is never hit; with friendly fire the Queen is
    // still caught by the Knight's chained explosion next to it.
    CP_CHECK(Find(Out,Q)->CurrentHealth == (ff ? 3 : 5));
  } }

  // 9. Legality: a nonlethal attack on the checking piece doesn't remove check.
  { for(int rs=0; rs<2; ++rs){ Builder B(rs ? EChessRuleset::Chessplosion : EChessRuleset::Standard);
    B.Add(EPieceType::King,EPlayerColor::White,4,7); B.Add(EPieceType::King,EPlayerColor::Black,7,0);
    int32 BR=B.Add(EPieceType::Rook,EPlayerColor::Black,4,0); int32 WR=B.Add(EPieceType::Rook,EPlayerColor::White,0,0);
    TArray<FChessMove> Moves; FChessRulesEngine::GenerateLegalMovesForPiece(B.P, WR, Moves);
    CP_CHECK(CountMovesTo(Moves, FBoardCoordinate(4,0)) == (rs ? 0 : 1)); (void)BR; } }

  // 10. Standard ruleset still resolves captures classically.
  { Builder B(EChessRuleset::Standard); B.Add(EPieceType::King,EPlayerColor::White,7,7); B.Add(EPieceType::King,EPlayerColor::Black,0,0);
    int32 Bi=B.Add(EPieceType::Bishop,EPlayerColor::White,2,4); int32 Kn=B.Add(EPieceType::Knight,EPlayerColor::Black,5,1);
    FChessPosition Out; CP_CHECK(FChessRulesEngine::SimulateMove(B.P, AttackMove(B.P,Bi,Kn), Out));
    CP_CHECK(Find(Out,Kn)==nullptr && Find(Out,Bi)->Coordinate==FBoardCoordinate(5,1)); }

  // 11. Kings capture in one hit and are never damaged by explosions.
  { Builder B; int32 WK=B.Add(EPieceType::King,EPlayerColor::White,4,7); B.Add(EPieceType::King,EPlayerColor::Black,0,0);
    int32 Ro=B.Add(EPieceType::Rook,EPlayerColor::Black,4,6,5); B.P.bFriendlyFire = true;
    FChessPosition Out; FCombatResult R;
    CP_CHECK(FChessCombatResolver::ResolveAction(B.P, AttackMove(B.P,WK,Ro), Out, R));
    CP_CHECK(Find(Out,Ro)==nullptr && Find(Out,WK)->Coordinate==FBoardCoordinate(4,6) && Find(Out,WK)->CurrentHealth==1); }

  // 12. Full starting position still yields 20 legal moves in both rulesets.
  for(int rs=0; rs<2; ++rs){ Builder B(rs ? EChessRuleset::Chessplosion : EChessRuleset::Standard);
    const EPieceType Back[8]={EPieceType::Rook,EPieceType::Knight,EPieceType::Bishop,EPieceType::King,EPieceType::Queen,EPieceType::Bishop,EPieceType::Knight,EPieceType::Rook};
    for(int x=0;x<8;++x){ B.Add(Back[x],EPlayerColor::Black,x,0); B.Add(EPieceType::Pawn,EPlayerColor::Black,x,1); B.Add(EPieceType::Pawn,EPlayerColor::White,x,6); B.Add(Back[x],EPlayerColor::White,x,7); }
    for(auto& p:B.P.Pieces) p.bHasMoved=false;
    TArray<FChessMove> All; FChessRulesEngine::GenerateAllLegalMovesForPlayer(B.P, EPlayerColor::White, All);
    CP_CHECK(All.Num()==20); }

  return true;
}

#undef CP_CHECK
#endif
