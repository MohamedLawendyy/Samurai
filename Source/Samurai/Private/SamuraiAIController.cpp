// Copyright Epic Games, Inc. All Rights Reserved.

#include "SamuraiAIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ASamuraiAIController::ASamuraiAIController()
{
	TargetBlackboardKey = TEXT("TargetActor");

	static ConstructorHelpers::FObjectFinder<UBehaviorTree> BTFinder(TEXT("/Game/AI/BT_Enemy.BT_Enemy"));
	if (BTFinder.Succeeded())
	{
		BehaviorTreeAsset = BTFinder.Object;
	}
}

void ASamuraiAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (BehaviorTreeAsset && BehaviorTreeAsset->BlackboardAsset)
	{
		UBlackboardComponent* BBComp = nullptr;
		UseBlackboard(BehaviorTreeAsset->BlackboardAsset, BBComp);
		RunBehaviorTree(BehaviorTreeAsset);
	}

	RefreshTarget();
	GetWorldTimerManager().SetTimer(TargetRefreshTimer, this, &ASamuraiAIController::RefreshTarget, 0.5f, true);
}

void ASamuraiAIController::RefreshTarget()
{
	if (!Blackboard)
	{
		return;
	}
	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		Blackboard->SetValueAsObject(TargetBlackboardKey, PlayerPawn);
	}
}
