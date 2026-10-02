// Opt-in, two-process integration test. Never active in shipping or normal play.
#include "Input/ChessPlayerController.h"
#if !UE_BUILD_SHIPPING
#include "Gameplay/ChessNetworkState.h"
#include "Gameplay/ChessGameMode.h"
#include "Board/BoardManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"

void TickChessNetworkSmoke(AChessPlayerController* Player, float DeltaTime)
{
 if (!FParse::Param(FCommandLine::Get(), TEXT("ChessNetworkSmoke"))) return;
 struct FProgress { float Elapsed = 0; float LastAction = 0; float PassedAt = 0; bool bRejected = false; };
 static TMap<TWeakObjectPtr<AChessPlayerController>, FProgress> Runs;
 FProgress& Run = Runs.FindOrAdd(Player);
 Run.Elapsed += DeltaTime;
 if (Run.PassedAt > 0)
 {
  if (Run.Elapsed - Run.PassedAt > (Player->HasAuthority() ? 5.f : 3.f)) FPlatformMisc::RequestExitWithStatus(false, 0);
  return;
 }
 if (Run.Elapsed > 45)
 {
  UE_LOG(LogTemp, Error, TEXT("CHESS_NET_SMOKE FAIL timeout"));
  FPlatformMisc::RequestExitWithStatus(false, 1);
  return;
 }
 const AChessNetworkState* State = Player->GetWorld()->GetGameState<AChessNetworkState>();
 if (!State || !State->Snapshot.bReady) return;
 const auto& Snapshot = State->Snapshot;
 const FChessPosition& Position = Snapshot.Position;
 const auto At = [&Position](int X, int Y) { return Position.FindPieceByID(Position.GetPieceIDAt(FBoardCoordinate(X,Y))); };
 const auto WhitePawn = [&At](int X, int Y) { const auto* P = At(X,Y); return P && P->PlayerColor == EPlayerColor::White && P->PieceType == EPieceType::Pawn; };
 // Host tests server-side rejection, including a remote player's forged request.
 if (Player->HasAuthority() && !Run.bRejected)
 {
  AChessGameMode* Mode = Cast<AChessGameMode>(UGameplayStatics::GetGameMode(Player));
  AChessPlayerController* Other = nullptr;
  for (auto It = Player->GetWorld()->GetPlayerControllerIterator(); It; ++It)
   if (It->Get() != Player) Other = Cast<AChessPlayerController>(It->Get());
  if (!Mode || !Other) return;
  const int32 Revision = Snapshot.Revision;
  const bool bRejected = !Mode->RequestNetworkInteraction(Other, FBoardCoordinate(3,6), Revision)
   && !Mode->RequestNetworkInteraction(Player, FBoardCoordinate(3,6), Revision - 1)
   && !Mode->RequestNetworkInteraction(Player, FBoardCoordinate(99,99), Revision);
  if (!bRejected)
  {
   UE_LOG(LogTemp, Error, TEXT("CHESS_NET_SMOKE FAIL unauthorized request accepted"));
   FPlatformMisc::RequestExitWithStatus(false, 1);
   return;
  }
  Run.bRejected = true;
  UE_LOG(LogTemp, Display, TEXT("CHESS_NET_SMOKE rejected wrong-side, stale and invalid requests"));
 }
 if (WhitePawn(4,3) && Position.Pieces.Num() == 31 && Position.ActivePlayer == EPlayerColor::Black)
 {
  ABoardManager* Board = Cast<ABoardManager>(UGameplayStatics::GetActorOfClass(Player, ABoardManager::StaticClass()));
  FChessPieceState Capturer;
  if (!Board || !Board->RunBoardStateAudit() || !Board->GetPieceStateAtCoordinate(FBoardCoordinate(4,3), Capturer) || Capturer.PlayerColor != EPlayerColor::White) return;
  if (Run.PassedAt == 0)
  {
   Run.PassedAt = Run.Elapsed;
   UE_LOG(LogTemp, Display, TEXT("CHESS_NET_SMOKE PASS role=%s pieces=31 e2-e4 d7-d5 e4xd5 local-board-audit=OK"), Player->HasAuthority() ? TEXT("host") : TEXT("client"));
  }
  if (Run.Elapsed - Run.PassedAt > (Player->HasAuthority() ? 5.f : 3.f)) FPlatformMisc::RequestExitWithStatus(false, 0);
  return;
 }
 if (Run.Elapsed < 3 || Run.Elapsed - Run.LastAction < 0.6f || Position.ActivePlayer != Player->GetAssignedPlayerColor()) return;
 FBoardCoordinate From, To;
 if (WhitePawn(3,6)) { From = FBoardCoordinate(3,6); To = FBoardCoordinate(3,4); }
 else if (Position.ActivePlayer == EPlayerColor::Black && At(4,1)) { From = FBoardCoordinate(4,1); To = FBoardCoordinate(4,3); }
 else if (WhitePawn(3,4) && At(4,3)) { From = FBoardCoordinate(3,4); To = FBoardCoordinate(4,3); }
 else return;
 const bool bSelected = Snapshot.SelectedPieceID == Position.GetPieceIDAt(From);
 Player->ServerInteract(bSelected ? To : From, Snapshot.Revision);
 Run.LastAction = Run.Elapsed;
}
#endif
