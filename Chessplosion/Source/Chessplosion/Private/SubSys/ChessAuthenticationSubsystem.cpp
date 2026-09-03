// ============================================================================
// ChessAuthenticationSubsystem.cpp
// ============================================================================
// Project:
//     Chessplosion
//
// Class:
//     UChessAuthenticationSubsystem
//
// Purpose:
//     I use this subsystem to manage authentication state for Chessplosion and
//     to provide a single entry point for Google sign-in.
//
// Current Authentication Flow:
//     1. I request Google sign-in through SignInWithGoogle().
//     2. On Android, I retrieve the Google Play Online Subsystem.
//     3. I retrieve the Online Identity Interface from that subsystem.
//     4. I bind HandleLoginComplete() to Unreal's asynchronous login callback.
//     5. I start the login request for local user 0.
//     6. When authentication finishes, I transition the subsystem into either
//        Authenticated or Failed.
//
// Platform Behavior:
//     Google Play authentication is currently Android-only.
//     When running in Windows PIE or another non-Android platform, I fail the
//     authentication request cleanly instead of attempting to access the
//     Google Play subsystem.
//
// Notes:
//     AuthenticationState is initialized in the constructor rather than in the
//     header so that initialization remains centralized in the implementation.
//
//     Google authentication is asynchronous. A successfully started Login()
//     request does not mean authentication itself succeeded. The final result
//     is handled inside HandleLoginComplete().
//
// ============================================================================

#include "SubSys/ChessAuthenticationSubsystem.h"

#include "Interfaces/OnlineIdentityInterface.h"
#include "OnlineSubsystem.h"


UChessAuthenticationSubsystem::UChessAuthenticationSubsystem()
{
	// I begin in an unknown state until an authentication attempt is made.
	AuthenticationState = EAuthenticationState::Unknown;
}


void UChessAuthenticationSubsystem::SignInWithGoogle()
{
	// I immediately report that an authentication request is now in progress.
	SetAuthenticationState(EAuthenticationState::SigningIn);

#if PLATFORM_ANDROID

	// I explicitly request the Google Play subsystem because Google Play
	// authentication is the authentication provider used by the Android build.
	IOnlineSubsystem* OnlineSubsystem =
		IOnlineSubsystem::Get(TEXT("GooglePlay"));

	if (!OnlineSubsystem)
	{
		// I cannot continue authentication if the Google Play subsystem failed
		// to load or was not configured correctly for the Android build.
		UE_LOG(
			LogTemp,
			Error,
			TEXT(
				"Google sign-in failed: "
				"Google Play Online Subsystem was unavailable."
			)
		);

		SetAuthenticationState(EAuthenticationState::Failed);
		return;
	}

	// I retrieve Unreal's identity interface from the Google Play subsystem.
	// This interface owns the actual platform authentication request.
	IOnlineIdentityPtr IdentityInterface =
		OnlineSubsystem->GetIdentityInterface();

	if (!IdentityInterface.IsValid())
	{
		// The subsystem exists, but it cannot perform authentication without a
		// valid identity interface.
		UE_LOG(
			LogTemp,
			Error,
			TEXT(
				"Google sign-in failed: "
				"Online Identity Interface was unavailable."
			)
		);

		SetAuthenticationState(EAuthenticationState::Failed);
		return;
	}

	// I register my callback before starting authentication so I receive the
	// asynchronous result when Google Play finishes processing the request.
	IdentityInterface->AddOnLoginCompleteDelegate_Handle(
		0,
		FOnLoginCompleteDelegate::CreateUObject(
			this,
			&UChessAuthenticationSubsystem::HandleLoginComplete
		)
	);

	// I leave the credential structure empty because authentication is handled
	// through the platform's Google Play identity provider rather than through
	// credentials manually entered by the player.
	FOnlineAccountCredentials Credentials;

	// Local user 0 represents the primary local player on this device.
	const bool bLoginStarted =
		IdentityInterface->Login(
			0,
			Credentials
		);

	if (!bLoginStarted)
	{
		// Login() returning false means Unreal could not even begin the
		// authentication operation. This is different from Google rejecting
		// the authentication after the request has already started.
		UE_LOG(
			LogTemp,
			Error,
			TEXT(
				"Google sign-in failed: "
				"Login request could not be started."
			)
		);

		SetAuthenticationState(EAuthenticationState::Failed);
		return;
	}

	// At this point the asynchronous request has started successfully.
	// I do not mark the player authenticated until HandleLoginComplete()
	// receives a successful result.
	UE_LOG(
		LogTemp,
		Log,
		TEXT("Google sign-in request started.")
	);

#else

	// Windows PIE does not have access to Android Google Play authentication.
	// I intentionally fail here instead of attempting to retrieve a subsystem
	// that does not exist and potentially crashing the editor.
	UE_LOG(
		LogTemp,
		Warning,
		TEXT(
			"Google Play authentication is not available "
			"on this platform."
		)
	);

	SetAuthenticationState(EAuthenticationState::Failed);

#endif
}


bool UChessAuthenticationSubsystem::IsAuthenticated() const
{
	// I consider the player authenticated only after the asynchronous login
	// callback has explicitly reported success.
	return AuthenticationState == EAuthenticationState::Authenticated;
}


EAuthenticationState
UChessAuthenticationSubsystem::GetAuthenticationState() const
{
	// I expose the current state so Blueprint/UI code can react appropriately.
	return AuthenticationState;
}


void UChessAuthenticationSubsystem::SetAuthenticationState(
	EAuthenticationState NewState
)
{
	// I avoid rebroadcasting the same state when nothing has changed.
	if (AuthenticationState == NewState)
	{
		return;
	}

	AuthenticationState = NewState;

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Authentication state changed to %d."),
		static_cast<uint8>(AuthenticationState)
	);

	// I broadcast every real state transition so the UI can update without
	// needing to continuously poll this subsystem.
	OnAuthenticationStateChanged.Broadcast(AuthenticationState);
}


void UChessAuthenticationSubsystem::HandleLoginComplete(
	int32 LocalUserNum,
	bool bWasSuccessful,
	const FUniqueNetId& UserId,
	const FString& Error
)
{
	if (!bWasSuccessful)
	{
		// The login operation started, but the provider ultimately rejected or
		// failed the authentication request.
		UE_LOG(
			LogTemp,
			Error,
			TEXT(
				"Google sign-in failed for local user %d. "
				"Error: %s"
			),
			LocalUserNum,
			*Error
		);

		SetAuthenticationState(EAuthenticationState::Failed);
		return;
	}

	// Authentication has now been confirmed by the identity provider.
	UE_LOG(
		LogTemp,
		Log,
		TEXT(
			"Google sign-in succeeded for local user %d. "
			"User ID: %s"
		),
		LocalUserNum,
		*UserId.ToString()
	);

	SetAuthenticationState(EAuthenticationState::Authenticated);
}