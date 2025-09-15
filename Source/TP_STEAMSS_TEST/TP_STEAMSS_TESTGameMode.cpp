// Copyright Epic Games, Inc. All Rights Reserved.

#include "TP_STEAMSS_TESTGameMode.h"
#include "TP_STEAMSS_TESTCharacter.h"
#include "UObject/ConstructorHelpers.h"

ATP_STEAMSS_TESTGameMode::ATP_STEAMSS_TESTGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
