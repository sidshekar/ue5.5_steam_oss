// Fill out your copyright notice in the Description page of Project Settings.


#include "MyPlayerController.h"


#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"

#include "EngineGlobals.h"
#include "Runtime/Engine/Classes/Engine/Engine.h"

#include "Kismet/GameplayStatics.h"

#include "GameFramework/PlayerState.h"

//SEARCH_KEYWORDS, _PRESENCE, _LOBBIES, TEC. 
#include "Online/OnlineSessionNames.h"


const FName SESSION_NAME = "AIEI_Session";
TSharedPtr<class FOnlineSessionSearch > searchSettings;

#define DISPLAY_LOG(fmt, ...) if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Purple, FString::Printf(TEXT(fmt), ##__VA_ARGS__));


AMyPlayerController::AMyPlayerController() {

	IOnlineSubsystem* subSystem = Online::GetSubsystem(GetWorld());

	UE_LOG(LogTemp, Warning, TEXT("[PlayerController found subsystem %s]"), *subSystem->GetSubsystemName().ToString());

	Login();
}


void AMyPlayerController::Login() {

	IOnlineSubsystem* subSystem = Online::GetSubsystem(GetWorld());

	if (subSystem) {

		IOnlineIdentityPtr identityInterface = subSystem->GetIdentityInterface();

		if (identityInterface.IsValid()) {
		
			ULocalPlayer* localPlayer = Cast<ULocalPlayer>(Player);// Capital P!!

			if (localPlayer != NULL) {
			
				int controllerId = localPlayer->GetControllerId();

				// Check if local player is logged in
				if (identityInterface->GetLoginStatus(controllerId) != ELoginStatus::LoggedIn) {
				
					// Call LoginDelegate function to login

					identityInterface->AddOnLoginCompleteDelegate_Handle(controllerId, FOnLoginCompleteDelegate::CreateUObject(this, &AMyPlayerController::OnLoginCompleteDelegate));

					identityInterface->AutoLogin(controllerId);
				
				
				}
			
			}
		
		}

	}

	

}

void AMyPlayerController::OnLoginCompleteDelegate(int32 localUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error) {

		
	IOnlineSubsystem* subSystem = Online::GetSubsystem(GetWorld());

	if (subSystem) {

		IOnlineIdentityPtr identityInterface = subSystem->GetIdentityInterface();

		if (identityInterface.IsValid()) {

			ULocalPlayer* localPlayer = Cast<ULocalPlayer>(Player);// Capital P!!

			if (localPlayer != NULL) {

				// Include PlayerState.h
				// Set uniquenetid to player state
				FUniqueNetIdRepl uniqueNetId = PlayerState->GetUniqueId();
				uniqueNetId.SetUniqueNetId(FUniqueNetIdWrapper(UserId).GetUniqueNetId());
				PlayerState->SetUniqueId(uniqueNetId);

				//check login state
				int controllerId = localPlayer->GetControllerId();
				ELoginStatus::Type status = identityInterface->GetLoginStatus(controllerId);
				DISPLAY_LOG("Login Status: %s", ELoginStatus::ToString(status));
			}
		}
		else {

			DISPLAY_LOG(" Login FAILED ");
		}
	}
}

bool AMyPlayerController::HostSession() {

	IOnlineSubsystem* subSystem = Online::GetSubsystem(GetWorld());

	if (subSystem) {
	
		IOnlineSessionPtr sessionInterface = subSystem->GetSessionInterface();

		if (sessionInterface.IsValid()) {
		
			TSharedPtr<class FOnlineSessionSettings> sessionSettings = MakeShareable(new FOnlineSessionSettings());

			sessionSettings->NumPublicConnections = 4; // Only Online Connection
			sessionSettings->NumPrivateConnections = 4; // No LAN connections
			sessionSettings->bShouldAdvertise = true; // should broadcast
			sessionSettings->bAllowJoinInProgress = true; // allow join after session begins
			sessionSettings->bAllowInvites = true;// allow to receive invites

			sessionSettings->bUsesPresence = true; // use friendlist
			sessionSettings->bAllowJoinViaPresence = true;// join via friendlist
			
			sessionSettings->bUseLobbiesIfAvailable = true;// Use lobby if available in subsystem
			

			// Via Online service only no LAN !!
			sessionSettings->Set(SEARCH_KEYWORDS, FString("AIEI_UNREAL_GAME"), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

			// add the session create delegate on the Session Interface
			sessionInterface->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this, &AMyPlayerController::OnCreateSessionCompleteDelegate));

			TSharedPtr<const FUniqueNetId> uniqueNetId = GetLocalPlayer()->GetPreferredUniqueNetId().GetUniqueNetId();

			bool res = sessionInterface->CreateSession(*uniqueNetId, SESSION_NAME, *sessionSettings);

			if (res) {
				DISPLAY_LOG("CREATED SESSION ");
			} else {
				DISPLAY_LOG("FAILED TO CREATE SESSION ");
			}
		
		}

	}

	return false;
}

void AMyPlayerController::OnCreateSessionCompleteDelegate(FName InSessionName, bool bWasSuccessful) {

	if (bWasSuccessful) {
	
		UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/ThirdPerson/Maps/ThirdPersonMap")), true, "listen");
	}

}

void AMyPlayerController::FindSession() {


	IOnlineSubsystem* subSystem = Online::GetSubsystem(GetWorld());

	if (subSystem) {

		IOnlineSessionPtr sessionInterface = subSystem->GetSessionInterface();

		if (sessionInterface.IsValid()) {

			searchSettings = MakeShareable(new FOnlineSessionSearch());
	
			searchSettings->QuerySettings.Set(SEARCH_PRESENCE, true, EOnlineComparisonOp::Equals);
			searchSettings->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);
			searchSettings->QuerySettings.Set(SEARCH_KEYWORDS, FString("AIEI_UNREAL_GAME"), EOnlineComparisonOp::Equals);

			//searchSettings->MaxSearchResults = 200000;
			//searchSettings->TimeoutInSeconds = 10.0f;
		

			sessionInterface->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateUObject(this, &AMyPlayerController::OnFindSessionsCompleteDelegate));


			// Search for sessions based on search conditions
			TSharedRef<FOnlineSessionSearch> searchSettingsRef = searchSettings.ToSharedRef();
			TSharedPtr<const FUniqueNetId> uniqueNetId = GetLocalPlayer()->GetPreferredUniqueNetId().GetUniqueNetId();

			bool res = sessionInterface->FindSessions(*uniqueNetId, searchSettingsRef);
		
			if (res) {
				DISPLAY_LOG("FOUND SESSION ");
			}else {
				DISPLAY_LOG("FAILED TO FIND SESSION ");
			}

			
		}
	}

}

void AMyPlayerController::OnFindSessionsCompleteDelegate(bool bWasSuccessful) {

	if (bWasSuccessful) {
	
		TSharedRef<FOnlineSessionSearch> searchSettingsRef = searchSettings.ToSharedRef();

		if (searchSettingsRef->SearchResults.Num() == 0) {
		
			DISPLAY_LOG("NO SESSION IDs FOUND !! ");
		
		} 
		
		//else 
		for (auto Result : searchSettingsRef->SearchResults)
		{

			//const TCHAR* sessionId = *searchSettings->SearchResults[0].GetSessionIdStr();

			FString sessionId = Result.GetSessionIdStr();
			FString sessionUser = Result.Session.OwningUserName;

			DISPLAY_LOG("FOUND SESSION ID : %s", *sessionId);
			DISPLAY_LOG("HOST NAME : %s", *sessionUser);

			JoinSession();
		
		}
	
	
	} else {
	
		DISPLAY_LOG("FAILED TO FIND SESSION ");
	}

}

void AMyPlayerController::JoinSession() {

	IOnlineSubsystem* subSystem = Online::GetSubsystem(GetWorld());

	if (subSystem) {

		IOnlineSessionPtr sessionInterface = subSystem->GetSessionInterface();

		if (sessionInterface.IsValid()) {
		

			if (searchSettings->SearchResults[0].IsValid()) {
				sessionInterface->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this, &AMyPlayerController::OnJoinSessionCompleteDelegate));

				TSharedPtr<const FUniqueNetId> uniqueNetId = GetLocalPlayer()->GetPreferredUniqueNetId().GetUniqueNetId();

				searchSettings->SearchResults[0].Session.SessionSettings.bUsesPresence = true;
				searchSettings->SearchResults[0].Session.SessionSettings.bUseLobbiesIfAvailable = true;

				sessionInterface->JoinSession(*uniqueNetId, SESSION_NAME, searchSettings->SearchResults[0]);

				DISPLAY_LOG(" JOINING SESSION !! ");
			
			} else {
			
				DISPLAY_LOG(" INVALID SESSION ");
			}
		}
	}
}

void AMyPlayerController::OnJoinSessionCompleteDelegate(FName sessionName, EOnJoinSessionCompleteResult::Type Result) {

	IOnlineSubsystem* subSystem = Online::GetSubsystem(GetWorld());

	if (subSystem) {

		IOnlineSessionPtr sessionInterface = subSystem->GetSessionInterface();

		if (sessionInterface.IsValid()) {

			if (Result == EOnJoinSessionCompleteResult::Success) {
			
			
				FString conncectionInfo;

				if (sessionInterface->GetResolvedConnectString(SESSION_NAME, conncectionInfo)) {
				
					UE_LOG_ONLINE_SESSION(Log, TEXT("JOINED SESSION: TRAVELLING TO %s"), *conncectionInfo);


					// CLIENT TRAVEl to SERVER
					AMyPlayerController::ClientTravel(conncectionInfo, TRAVEL_Absolute);
				}
			
			}



		}
	}
}

void AMyPlayerController::QuitSession() {

	IOnlineSubsystem* subSystem = Online::GetSubsystem(GetWorld());

	if (subSystem) {

		IOnlineSessionPtr sessionInterface = subSystem->GetSessionInterface();

		if (sessionInterface.IsValid()) {
	
			sessionInterface->DestroySession(SESSION_NAME);
		
			UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/ThirdPerson/Maps/ThirdPersonMap")), true, "");
		}
	}


}
