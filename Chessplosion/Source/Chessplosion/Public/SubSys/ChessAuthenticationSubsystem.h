#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ChessAuthenticationSubsystem.generated.h"


class FUniqueNetId;

UENUM(BlueprintType)
enum class EAuthenticationState : uint8
{
	Unknown,
	SigningIn,
	Authenticated,
	Failed
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnAuthenticationStateChanged,
	EAuthenticationState,
	NewState
);

UCLASS()
class CHESSPLOSION_API UChessAuthenticationSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UChessAuthenticationSubsystem();

	UFUNCTION(BlueprintCallable, Category = "Chessplosion|Authentication")
	void SignInWithGoogle();

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Authentication")
	bool IsAuthenticated() const;

	UFUNCTION(BlueprintPure, Category = "Chessplosion|Authentication")
	EAuthenticationState GetAuthenticationState() const;

	UPROPERTY(BlueprintAssignable, Category = "Chessplosion|Authentication")
	FOnAuthenticationStateChanged OnAuthenticationStateChanged;

private:
	void SetAuthenticationState(EAuthenticationState NewState);

	void HandleLoginComplete(
		int32 LocalUserNum,
		bool bWasSuccessful,
		const FUniqueNetId& UserId,
		const FString& Error
	);

	EAuthenticationState AuthenticationState;
};