#include "Animation/Notifies/UpdateWarpTargetNotifyState.h"

#include "Characters/BaseCharacter.h"

#include "Components/SkeletalMeshComponent.h"
#include "MotionWarpingComponent.h"

void UUpdateWarpTargetNotifyState::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                              float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (!IsValid(MeshComp))
	{
		return;
	}

	const ABaseCharacter* Character = Cast<ABaseCharacter>(MeshComp->GetOwner());
	if (!IsValid(Character))
	{
		return;
	}

	UMotionWarpingComponent* MotionWarpingComponent = Character->GetComponentByClass<UMotionWarpingComponent>();
	if (!IsValid(MotionWarpingComponent))
	{
		return;
	}

	const AActor* Target = Character->GetCombatTarget();
	if (!IsValid(Target))
	{
		MotionWarpingComponent->RemoveWarpTarget(WarpTargetNameTranslation);
		MotionWarpingComponent->RemoveWarpTarget(WarpTargetNameRotation);
		return;
	}

	const FVector CharacterLocation = Character->GetActorLocation();
	const float WarpTargetDistance = Character->GetWarpTargetDistance();

	const FVector TargetTranslationLocation = GetTranslationWarpTargetLocation(
		CharacterLocation, Target, WarpTargetDistance);
	const FVector TargetRotationLocation = GetRotationWarpTargetLocation(Target);

	MotionWarpingComponent->AddOrUpdateWarpTargetFromLocation(WarpTargetNameTranslation, TargetTranslationLocation);
	MotionWarpingComponent->AddOrUpdateWarpTargetFromLocation(WarpTargetNameRotation, TargetRotationLocation);
}

void UUpdateWarpTargetNotifyState::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                             const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!IsValid(MeshComp))
	{
		return;
	}

	const ABaseCharacter* Character = Cast<ABaseCharacter>(MeshComp->GetOwner());
	if (!IsValid(Character))
	{
		return;
	}

	UMotionWarpingComponent* MotionWarpingComponent = Character->GetComponentByClass<UMotionWarpingComponent>();
	if (!IsValid(MotionWarpingComponent))
	{
		return;
	}

	MotionWarpingComponent->RemoveWarpTarget(WarpTargetNameTranslation);
	MotionWarpingComponent->RemoveWarpTarget(WarpTargetNameRotation);
}

FString UUpdateWarpTargetNotifyState::GetNotifyName_Implementation() const
{
	return FString(TEXT("UpdateWarpTarget"));
}

FVector UUpdateWarpTargetNotifyState::GetTranslationWarpTargetLocation(const FVector& SourceLocation,
                                                                       const AActor* Target,
                                                                       const float WarpTargetDistance) const
{
	const FVector TargetLocation = Target->GetActorLocation();
	const FVector TargetToSource = (SourceLocation - TargetLocation).GetSafeNormal2D();
	return TargetLocation + TargetToSource * WarpTargetDistance;
}

FVector UUpdateWarpTargetNotifyState::GetRotationWarpTargetLocation(const AActor* Target) const
{
	return Target->GetActorLocation();
}
