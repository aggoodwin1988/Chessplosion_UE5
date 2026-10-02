#include "Gameplay/ChessNetworkState.h"
#include "Net/UnrealNetwork.h"
void AChessNetworkState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(AChessNetworkState, Snapshot);
}
