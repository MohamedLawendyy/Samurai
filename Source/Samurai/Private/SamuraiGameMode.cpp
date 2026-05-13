// Copyright Epic Games, Inc. All Rights Reserved.

#include "SamuraiGameMode.h"
#include "PlayerCharacter.h"

ASamuraiGameMode::ASamuraiGameMode()
{
	DefaultPawnClass = APlayerCharacter::StaticClass();
}
