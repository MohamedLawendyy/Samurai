// Copyright Epic Games, Inc. All Rights Reserved.

#include "BaseCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/Engine.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

ABaseCharacter::ABaseCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	WeaponSocketName = TEXT("WeaponSocket");
	MaxHealth = 100.f;
	Health = MaxHealth;
	MeleeDamage = 20.f;
	MeleeRange = 150.f;
	MeleeRadius = 40.f;
	bDebugMelee = false;

	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(GetMesh(), WeaponSocketName);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WeaponCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("WeaponCollision"));
	WeaponCollision->SetupAttachment(WeaponMesh);
	WeaponCollision->SetBoxExtent(FVector(60.f, 5.f, 5.f));
	WeaponCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponCollision->SetCollisionObjectType(ECC_WorldDynamic);
	WeaponCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	WeaponCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	WeaponCollision->SetGenerateOverlapEvents(true);
}

void ABaseCharacter::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;

	if (WeaponCollision)
	{
		WeaponCollision->OnComponentBeginOverlap.AddDynamic(this, &ABaseCharacter::OnWeaponOverlap);
	}
}

void ABaseCharacter::EnableWeaponCollision()
{
	DamagedActorsThisSwing.Reset();
	if (WeaponCollision)
	{
		WeaponCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
}

void ABaseCharacter::DisableWeaponCollision()
{
	if (WeaponCollision)
	{
		WeaponCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	DamagedActorsThisSwing.Reset();
}

void ABaseCharacter::OnWeaponOverlap(UPrimitiveComponent* /*OverlappedComp*/, AActor* OtherActor, UPrimitiveComponent* /*OtherComp*/, int32 /*OtherBodyIndex*/, bool /*bFromSweep*/, const FHitResult& /*SweepResult*/)
{
	if (!OtherActor || OtherActor == this || DamagedActorsThisSwing.Contains(OtherActor))
	{
		return;
	}

	// No friendly fire: skip if the other actor is a character of the same class as us
	// (e.g. enemy swinging at another enemy). Player vs enemy still passes through because their classes differ.
	if (ABaseCharacter* OtherChar = Cast<ABaseCharacter>(OtherActor))
	{
		if (OtherChar->GetClass() == GetClass())
		{
			return;
		}
	}

	DamagedActorsThisSwing.Add(OtherActor);

	UGameplayStatics::ApplyDamage(
		OtherActor,
		MeleeDamage,
		GetController(),
		this,
		UDamageType::StaticClass());
}

float ABaseCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	if (ActualDamage > 0.f && Health > 0.f)
	{
		Health = FMath::Max(0.f, Health - ActualDamage);

		if (GEngine)
		{
			const FString Msg = FString::Printf(TEXT("%s took %.1f damage  (HP %.1f / %.1f)"),
				*GetName(), ActualDamage, Health, MaxHealth);
			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, Msg);
		}

		if (Health <= 0.f)
		{
			OnDeath();
		}
	}

	return ActualDamage;
}

void ABaseCharacter::OnDeath_Implementation()
{
	OnDied.Broadcast(this);
}

float ABaseCharacter::Heal(float Amount)
{
	if (Amount <= 0.f || Health <= 0.f)
	{
		return 0.f;
	}
	const float Old = Health;
	Health = FMath::Min(MaxHealth, Health + Amount);
	const float Delta = Health - Old;

	if (Delta > 0.f && GEngine)
	{
		const FString Msg = FString::Printf(TEXT("%s healed %.1f  (HP %.1f / %.1f)"),
			*GetName(), Delta, Health, MaxHealth);
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, Msg);
	}
	return Delta;
}

float ABaseCharacter::PlayAttackMontage()
{
	if (!AttackMontage)
	{
		return 0.f;
	}
	USkeletalMeshComponent* Skel = GetMesh();
	if (!Skel)
	{
		return 0.f;
	}
	UAnimInstance* AnimInst = Skel->GetAnimInstance();
	if (!AnimInst)
	{
		return 0.f;
	}
	if (AnimInst->Montage_IsPlaying(AttackMontage))
	{
		return 0.f;
	}
	return AnimInst->Montage_Play(AttackMontage);
}

void ABaseCharacter::PerformMeleeAttack()
{
	if (!GetMesh())
	{
		return;
	}

	FVector Start;
	if (WeaponMesh && WeaponMesh->DoesSocketExist(TEXT("Tip")))
	{
		Start = WeaponMesh->GetSocketLocation(TEXT("Tip"));
	}
	else if (GetMesh()->DoesSocketExist(WeaponSocketName))
	{
		Start = GetMesh()->GetSocketLocation(WeaponSocketName);
	}
	else
	{
		Start = GetActorLocation();
	}

	const FVector End = Start + GetActorForwardVector() * MeleeRange;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(MeleeAttack), false, this);
	Params.AddIgnoredActor(this);

	TArray<FHitResult> Hits;
	const bool bHit = GetWorld()->SweepMultiByChannel(
		Hits,
		Start,
		End,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(MeleeRadius),
		Params);

#if ENABLE_DRAW_DEBUG
	if (bDebugMelee)
	{
		DrawDebugSphere(GetWorld(), Start, MeleeRadius, 12, FColor::Green, false, 1.0f);
		DrawDebugSphere(GetWorld(), End, MeleeRadius, 12, FColor::Red, false, 1.0f);
		DrawDebugLine(GetWorld(), Start, End, FColor::Yellow, false, 1.0f, 0, 1.0f);
	}
#endif

	if (!bHit)
	{
		return;
	}

	TSet<AActor*> DamagedActors;
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor || HitActor == this || DamagedActors.Contains(HitActor))
		{
			continue;
		}
		DamagedActors.Add(HitActor);

		UGameplayStatics::ApplyDamage(
			HitActor,
			MeleeDamage,
			GetController(),
			this,
			UDamageType::StaticClass());
	}
}
