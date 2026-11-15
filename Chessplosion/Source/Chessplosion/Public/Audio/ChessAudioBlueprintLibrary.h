#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ChessAudioBlueprintLibrary.generated.h"
class USoundBase;
UCLASS()
class CHESSPLOSION_API UChessAudioBlueprintLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 /** Use for startup widgets which do not inherit the menu base. */
 UFUNCTION(BlueprintCallable, Category="Chessplosion|Audio", meta=(WorldContext="WorldContextObject"))
 static void PlayUISound(const UObject* WorldContextObject, USoundBase* Sound);
};
