#include "Components/TargetingComponent.h"

#include "DebugMacros.h"
#include "Interfaces/TargetableInterface.h"
#include "SlashCollisionChannels.h"
#include "SlashLogCategories.h"

#include "Engine/OverlapResult.h"

UTargetingComponent::UTargetingComponent()
{
	// Only ticks to draw debug shapes - enabled in BeginPlay when bShowTargetingDebug is set
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UTargetingComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                        FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bShowTargetingDebug)
	{
		DrawTargetingDebug();
	}
}

void UTargetingComponent::StopTargeting()
{
	if (const AActor* Owner = GetOwner(); IsValid(Owner))
	{
		Owner->GetWorldTimerManager().ClearTimer(TargetingTimerHandle);
	}

	SetCurrentTarget(nullptr);
}

void UTargetingComponent::BeginPlay()
{
	Super::BeginPlay();

	SetComponentTickEnabled(bShowTargetingDebug);

	if (AActor* Owner = GetOwner(); IsValid(Owner))
	{
		Owner->GetWorldTimerManager().SetTimer(
			TargetingTimerHandle,
			this,
			&UTargetingComponent::RefreshTarget,
			TargetingInterval,
			true
		);
	}
}

TArray<FOverlapResult> UTargetingComponent::TraceForTargets() const
{
	const AActor* Owner = GetOwner();

	TArray<FOverlapResult> OverlapResults;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Owner);

	GetWorld()->OverlapMultiByChannel(
		OverlapResults,
		Owner->GetActorLocation(),
		FQuat::Identity,
		SlashCollisionChannel::Targetable,
		FCollisionShape::MakeSphere(TargetingSphereRadius),
		QueryParams
	);

	return OverlapResults;
}

bool UTargetingComponent::HasLineOfSight(const AActor* Target) const
{
	const AActor* Owner = GetOwner();

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Owner);
	QueryParams.AddIgnoredActor(Target);

	// Level geometry blocks, characters don't
	return !GetWorld()->LineTraceTestByChannel(
		Owner->GetActorLocation(),
		Target->GetActorLocation(),
		SlashCollisionChannel::LineOfSight,
		QueryParams
	);
}

AActor* UTargetingComponent::FindBestTarget(const TArray<FOverlapResult>& OverlapResults) const
{
	if (OverlapResults.IsEmpty())
	{
		return nullptr;
	}

	// The camera's view point comes from the controller so this needs a possessed pawn
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!IsValid(OwnerPawn) || !IsValid(OwnerPawn->GetController()))
	{
		return nullptr;
	}

	const FVector MyLocation = OwnerPawn->GetActorLocation();

	// Dot product of two unit vectors is the cosine of the angle between them so compare against
	// the cone angle's cosine
	const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(LockHalfAngle));

	// Score from the camera's view so the lock on picks what the player is looking at
	FVector CamLocation;
	FRotator CamRotation;
	OwnerPawn->GetController()->GetPlayerViewPoint(CamLocation, CamRotation);
	const FVector CamForward = CamRotation.Vector();

	// Overlaps return one result per component so the same actor can show up more than once
	TSet<AActor*> Seen;
	AActor* Best = nullptr;
	float BestScore = -FLT_MAX;

	for (const FOverlapResult& Result : OverlapResults)
	{
		AActor* Candidate = Result.GetActor();
		if (!IsValidTarget(Candidate) || Seen.Contains(Candidate))
		{
			continue;
		}
		Seen.Add(Candidate);

		FVector CamToTarget = Candidate->GetActorLocation() - CamLocation;
		// Normalize fails on a zero length vector so skip a target sitting exactly at the camera
		if (!CamToTarget.Normalize())
		{
			continue;
		}

		const float Dot = FVector::DotProduct(CamForward, CamToTarget);
		if (Dot < CosHalfAngle)
		{
			continue;
		}

		if (!HasLineOfSight(Candidate))
		{
			continue;
		}

		// Distance from the character, not the camera, so the camera boom doesn't change which enemy counts as closest
		const float Distance = FVector::Dist(Candidate->GetActorLocation(), MyLocation);
		const float NormalizedDistance = Distance / DistanceScoreScale;

		float Score = Dot * LockAngleWeight - NormalizedDistance * LockDistanceWeight;

		// Stickiness - bias toward the current lock so it doesn't ping-pong between enemies
		// whose scores wobble (e.g. root motion attacks)
		if (Candidate == CurrentTarget)
		{
			Score += LockBias;
		}

		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}

	return Best;
}

bool UTargetingComponent::IsValidTarget(AActor* Target) const
{
	if (IsValid(Target) && Target->Implements<UTargetableInterface>())
	{
		return ITargetableInterface::Execute_CanBeTargeted(Target);
	}

	return false;
}

void UTargetingComponent::SetCurrentTarget(AActor* NewTarget)
{
	if (CurrentTarget == NewTarget)
	{
		return;
	}

	if (CurrentTarget.IsValid() && CurrentTarget->Implements<UTargetableInterface>())
	{
		ITargetableInterface::Execute_OnUntargeted(CurrentTarget.Get());
	}

	UE_LOG(LogSlash, Verbose, TEXT("UTargetingComponent: Lock on target changed from %s to %s"),
	       *GetNameSafe(CurrentTarget.Get()), *GetNameSafe(NewTarget));

	CurrentTarget = NewTarget;

	if (CurrentTarget.IsValid() && CurrentTarget->Implements<UTargetableInterface>())
	{
		ITargetableInterface::Execute_OnTargeted(CurrentTarget.Get());
	}
}

void UTargetingComponent::RefreshTarget()
{
	// An invalid CurrentTarget is dropped here too: FindBestTarget skips it and SetCurrentTarget untargets it
	const TArray<FOverlapResult> PotentialTargets = TraceForTargets();
	SetCurrentTarget(FindBestTarget(PotentialTargets));
}

void UTargetingComponent::DrawTargetingDebug() const
{
	DRAW_SPHERE_SINGLE_FRAME(GetOwner()->GetActorLocation(), TargetingSphereRadius, FColor::Green);
	if (CurrentTarget.IsValid())
	{
		DRAW_BOX_SINGLE_FRAME(CurrentTarget->GetActorLocation(), FVector(30.f, 30.f, 100.f), FColor::Red);
	}
}
