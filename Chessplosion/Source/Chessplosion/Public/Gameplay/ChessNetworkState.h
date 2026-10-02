#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/ChessTypes.h"
#include "ChessNetworkState.generated.h"

// One coherent snapshot: clients render outcomes, never run authoritative moves.
USTRUCT(BlueprintType)
struct FChessNetworkSnapshot
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly) FChessPosition Position;
 UPROPERTY(BlueprintReadOnly) FChessMatchResult Result;
 UPROPERTY(BlueprintReadOnly) EMatchState MatchState = EMatchState::Booting;
 UPROPERTY(BlueprintReadOnly) bool bReady = false;
 UPROPERTY(BlueprintReadOnly) bool bDisconnected = false;
 UPROPERTY(BlueprintReadOnly) int32 Revision = 0;
 UPROPERTY(BlueprintReadOnly) int32 SelectedPieceID = INDEX_NONE;
 UPROPERTY(BlueprintReadOnly) TArray<FChessMove> AvailableMoves;
};

UCLASS()
class CHESSPLOSION_API AChessNetworkState : public AGameStateBase
{
 GENERATED_BODY()
public:
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
 UPROPERTY(Replicated, BlueprintReadOnly, Category="Chess|Network")
 FChessNetworkSnapshot Snapshot;
};
