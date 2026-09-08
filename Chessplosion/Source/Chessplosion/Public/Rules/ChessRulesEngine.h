#pragma once

#include "CoreMinimal.h"
#include "Core/ChessTypes.h"

class CHESSPLOSION_API FChessRulesEngine final
{
public:
    static bool GeneratePseudoLegalMovesForPiece(
        const FChessPosition& Position,
        int32 PieceID,
        TArray<FChessMove>& OutMoves
    );

private:
    FChessRulesEngine() = delete;
};