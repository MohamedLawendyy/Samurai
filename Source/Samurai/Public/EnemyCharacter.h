// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BaseCharacter.h"
#include "EnemyCharacter.generated.h"

class UAnimSequenceBase;

UCLASS(Blueprintable)
class SAMURAI_API AEnemyCharacter : public ABaseCharacter
{
	GENERATED_BODY()

public:
	AEnemyCharacter();

protected:
	virtual void OnDeath_Implementation() override;

	/** Aggro / detection range for AI logic. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float AggroRange;

	/** Death animation used to compute destroy delay. Should match the Sword_Death sequence used by AnimBP_Enemy. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Death")
	TObjectPtr<UAnimSequenceBase> DeathAnimation;

	/** Extra delay after the death animation finishes before the actor is destroyed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Death", meta = (ClampMin = "0.0"))
	float DestroyDelayAfterDeath;
};
