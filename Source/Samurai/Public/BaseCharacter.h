// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BaseCharacter.generated.h"

class USkeletalMeshComponent;
class UBoxComponent;
class UPrimitiveComponent;

class ABaseCharacter;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBaseCharacterDiedSignature, ABaseCharacter*, DeadCharacter);

UCLASS(Abstract, Blueprintable)
class SAMURAI_API ABaseCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ABaseCharacter();

	/** Broadcast when this character's Health reaches 0 (after OnDeath fires). */
	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FBaseCharacterDiedSignature OnDied;

	/** Apply incoming damage and reduce Health. */
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	/** Performs a melee sphere trace from the weapon socket and applies damage to the first valid hit actor. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void PerformMeleeAttack();

	/** Plays AttackMontage on the character mesh's anim instance. Returns the duration that will play. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	float PlayAttackMontage();

	/** Enables the weapon collider so it can deal damage during a swing. Clears the per-swing hit list. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void EnableWeaponCollision();

	/** Disables the weapon collider when the swing window ends. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void DisableWeaponCollision();

	UFUNCTION(BlueprintPure, Category = "Stats")
	FORCEINLINE float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	FORCEINLINE float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	FORCEINLINE bool IsAlive() const { return Health > 0.f; }

	/** Adds health (clamped to MaxHealth). Returns the actual amount healed. */
	UFUNCTION(BlueprintCallable, Category = "Stats")
	float Heal(float Amount);

protected:
	virtual void BeginPlay() override;

	/** Called when Health reaches 0. */
	UFUNCTION(BlueprintNativeEvent, Category = "Stats")
	void OnDeath();
	virtual void OnDeath_Implementation();

	/** Weapon mesh attached to the character's WeaponSocket. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> WeaponMesh;

	/** Box collider attached to the weapon. Damages actors that overlap it while the swing window is active. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> WeaponCollision;

	UFUNCTION()
	void OnWeaponOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Actors already damaged during the current swing (cleared on EnableWeaponCollision). */
	UPROPERTY(Transient)
	TSet<TObjectPtr<AActor>> DamagedActorsThisSwing;

	/** Socket name on the character mesh that the weapon is attached to. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	FName WeaponSocketName;

	/** Current health. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	float Health;

	/** Maximum health. Health is initialized to this value on BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHealth;

	/** Damage applied per melee hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float MeleeDamage;

	/** Distance from the weapon socket the sphere trace will sweep. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (ClampMin = "0.0"))
	float MeleeRange;

	/** Radius of the melee sphere trace. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (ClampMin = "0.0"))
	float MeleeRadius;

	/** Draw debug shapes for melee traces. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Debug")
	bool bDebugMelee;

	/** Montage played when the character attacks. Damage should fire from an AnimNotify inside the montage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	TObjectPtr<class UAnimMontage> AttackMontage;
};
