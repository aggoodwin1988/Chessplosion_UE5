#pragma once
#include "Commandlets/Commandlet.h"
#include "ChessAudioSetupCommandlet.generated.h"

/** Reproducible migration of existing menus and audio content. No runtime editor dependencies. */
UCLASS()
class UChessAudioSetupCommandlet : public UCommandlet
{
 GENERATED_BODY()
public:
 virtual int32 Main(const FString& Params) override;
};
