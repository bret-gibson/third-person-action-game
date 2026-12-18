#include "Controllers/EnemyAIController.h"

#include "Characters/SlashCharacter.h"
#include "Components/SlashStateTreeAIComponent.h"
#include "Enemy/Data/SlashEnemyPerceptionProfile.h"
#include "Enemy/Enemy.h"
#include "SlashLogCategories.h"

#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionTypes.h"
#include "Perception/AISense_Damage.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISenseConfig_Damage.h"
#include "Perception/AISenseConfig_Sight.h"

AEnemyAIController::AEnemyAIController()
{
	bAttachToPawn = true;

	StateTreeAIComponent = CreateDefaultSubobject<USlashStateTreeAIComponent>(TEXT("State Tree AI Component"));

	PerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception Component"));

	// Defaults for enemies without a perception profile come from the profile class's own defaults.
	// OnPossess overwrites them from the profile.
	const USlashEnemyPerceptionProfile* DefaultProfile = GetDefault<USlashEnemyPerceptionProfile>();

	UAISenseConfig_Sight* SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = DefaultProfile->SightRadius;
	SightConfig->LoseSightRadius = DefaultProfile->LoseSightRadius;
	SightConfig->PeripheralVisionAngleDegrees = DefaultProfile->PeripheralVisionAngleDegrees;
	SightConfig->SetMaxAge(DefaultProfile->SightMaxAge);
	SightConfig->PointOfViewBackwardOffset = DefaultProfile->PointOfViewBackwardOffset;
	SightConfig->NearClippingRadius = DefaultProfile->NearClippingRadius;
	SightConfig->AutoSuccessRangeFromLastSeenLocation = DefaultProfile->AutoSuccessRangeFromLastSeenLocation;

	// Relies on GetTeamAttitudeTowards to decide who counts as an enemy
	SightConfig->DetectionByAffiliation = DefaultProfile->DetectionByAffiliation;

	PerceptionComponent->ConfigureSense(*SightConfig);
	PerceptionComponent->SetDominantSense(UAISense_Sight::StaticClass());

	UAISenseConfig_Damage* DamageConfig = CreateDefaultSubobject<UAISenseConfig_Damage>(TEXT("DamageConfig"));
	DamageConfig->SetMaxAge(DefaultProfile->DamageMaxAge);
	PerceptionComponent->ConfigureSense(*DamageConfig);
}

ETeamAttitude::Type AEnemyAIController::GetTeamAttitudeTowards(const AActor& Other) const
{
	const IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(&Other);

	// Fall back to the owner's team so things like a player's weapon count as the player
	if (!TeamAgent)
	{
		TeamAgent = Cast<IGenericTeamAgentInterface>(Other.GetOwner());
	}

	if (!TeamAgent)
	{
		return ETeamAttitude::Neutral;
	}

	switch (static_cast<ESlashTeam>(TeamAgent->GetGenericTeamId().GetId()))
	{
	case ESlashTeam::Player:
		return ETeamAttitude::Hostile;
	case ESlashTeam::Enemy:
		return ETeamAttitude::Friendly;
	default:
		return ETeamAttitude::Neutral;
	}
}

void AEnemyAIController::SetAcquiredTarget(AActor* NewTarget)
{
	if (NewTarget == AcquiredTarget)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(LoseTargetTimerHandle);

	AActor* OldTarget = AcquiredTarget;

	UE_LOG(LogSlashAI, Verbose, TEXT("AEnemyAIController: %s target changed from %s to %s"), *GetNameSafe(GetPawn()),
	       *GetNameSafe(OldTarget), *GetNameSafe(NewTarget));

	if (ASlashCharacter* OldCharacter = Cast<ASlashCharacter>(OldTarget); IsValid(OldCharacter))
	{
		OldCharacter->OnDied.RemoveDynamic(this, &AEnemyAIController::HandleTargetDied);
	}

	AcquiredTarget = NewTarget;

	if (ASlashCharacter* NewCharacter = Cast<ASlashCharacter>(NewTarget); IsValid(NewCharacter))
	{
		NewCharacter->OnDied.AddUniqueDynamic(this, &AEnemyAIController::HandleTargetDied);
	}

	OnAcquiredTargetChanged.Broadcast();
}

void AEnemyAIController::ReportDamageEvent(AActor* DamagedActor, AActor* InstigatorActor,
                                           const float DamageAmount) const
{
	if (!ensureMsgf(IsValid(DamagedActor),
	                TEXT("AEnemyAIController: ReportDamageEvent called with a null damaged actor")))
	{
		return;
	}

	const FVector EventLocation = DamagedActor->GetActorLocation();
	const FVector InstigatorLocation = IsValid(InstigatorActor)
		                                   ? InstigatorActor->GetActorLocation()
		                                   : EventLocation;

	UAISense_Damage::ReportDamageEvent(
		GetWorld(),
		DamagedActor,
		InstigatorActor,
		DamageAmount,
		EventLocation,
		InstigatorLocation
	);
}

void AEnemyAIController::BeginPlay()
{
	Super::BeginPlay();

	PerceptionComponent->OnTargetPerceptionUpdated.AddDynamic(this, &AEnemyAIController::HandleTargetPerceptionUpdated);
	PerceptionComponent->OnTargetPerceptionForgotten.AddDynamic(
		this, &AEnemyAIController::HandleTargetPerceptionForgotten);
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	OwningCharacter = Cast<AEnemy>(InPawn);
	if (!ensureMsgf(IsValid(OwningCharacter), TEXT("AEnemyAIController: possessed pawn %s is not an AEnemy"),
	                *GetNameSafe(InPawn)))
	{
		return;
	}

	if (const USlashEnemyPerceptionProfile* Profile = OwningCharacter->GetPerceptionProfile(); IsValid(Profile))
	{
		ApplyPerceptionProfile(Profile);
	}
	else
	{
		UE_LOG(LogSlashAI, Warning,
		       TEXT("AEnemyAIController: %s has no PerceptionProfile, using default profile values"),
		       *GetNameSafe(OwningCharacter));
	}
}

void AEnemyAIController::OnUnPossess()
{
	Super::OnUnPossess();

	OwningCharacter = nullptr;
}

void AEnemyAIController::ForgetPerceptionActor(AActor* ActorToForget)
{
	if (!ensureMsgf(IsValid(ActorToForget), TEXT("AEnemyAIController: ForgetPerceptionActor called with a null actor")))
	{
		return;
	}

	PerceptionComponent->ForgetActor(ActorToForget);
	UE_LOG(LogSlashAI, Verbose, TEXT("AEnemyAIController: Forgot actor %s"), *ActorToForget->GetName());
}

TArray<AActor*> AEnemyAIController::GetAllSeenActors() const
{
	TArray<AActor*> SensedActors;
	PerceptionComponent->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), SensedActors);
	return SensedActors;
}

void AEnemyAIController::HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!IsValid(Actor))
	{
		return;
	}

	// Damage isn't filtered by affiliation like sight is. Check hostility here.
	if (GetTeamAttitudeTowards(*Actor) != ETeamAttitude::Hostile)
	{
		return;
	}

	const FAISenseID SightID = UAISense::GetSenseID<UAISense_Sight>();
	const FAISenseID DamageID = UAISense::GetSenseID<UAISense_Damage>();

	if (Stimulus.Type == SightID)
	{
		if (Stimulus.WasSuccessfullySensed())
		{
			if (Actor == AcquiredTarget)
			{
				GetWorldTimerManager().ClearTimer(LoseTargetTimerHandle); // Seen again, keep chasing
			}

			OnSightStimulusDetected.Broadcast(Actor, Stimulus);
		}
		else if (Actor == AcquiredTarget)
		{
			// Only the target starts the timer. Ensures other hostiles leaving sight don't reset it.
			const UAISenseConfig_Sight* ActiveSight = Cast<UAISenseConfig_Sight>(
				PerceptionComponent->GetSenseConfig(SightID));

			StartLoseTargetTimer(Actor, IsValid(ActiveSight) ? ActiveSight->GetMaxAge() : 0.f,
			                     GetDefault<USlashEnemyPerceptionProfile>()->SightMaxAge);
		}
	}
	else if (Stimulus.Type == DamageID)
	{
		if (Stimulus.WasSuccessfullySensed())
		{
			OnDamageStimulusDetected.Broadcast(Actor, Stimulus);

			// Engaged by damage but can't see the attacker, so start the give up countdown.
			// Skip if the attacker is visible - sight events only fire on change, so nothing
			// would clear this timer, and the enemy would give up while looking at the target.
			if (Actor == AcquiredTarget && !GetAllSeenActors().Contains(Actor))
			{
				const UAISenseConfig_Damage* ActiveDamage = Cast<UAISenseConfig_Damage>(
					PerceptionComponent->GetSenseConfig(DamageID));

				StartLoseTargetTimer(Actor, IsValid(ActiveDamage) ? ActiveDamage->GetMaxAge() : 0.f,
				                     GetDefault<USlashEnemyPerceptionProfile>()->DamageMaxAge);
			}
		}
	}
}

void AEnemyAIController::HandleTargetPerceptionForgotten(AActor* Actor)
{
	// Only fires with the Forget Stale Actors project setting on. It's off in this project,
	// so StartLoseTargetTimer forgets targets instead.
	OnStimulusForgotten.Broadcast(Actor);
}

void AEnemyAIController::HandleTargetDied(ASlashCharacter* DeadCharacter)
{
	if (DeadCharacter == AcquiredTarget)
	{
		SetAcquiredTarget(nullptr);
	}
}

void AEnemyAIController::ApplyPerceptionProfile(const USlashEnemyPerceptionProfile* Profile)
{
	if (!IsValid(Profile))
	{
		return;
	}

	const USlashEnemyPerceptionProfile* DefaultProfile = GetDefault<USlashEnemyPerceptionProfile>();

	UAISenseConfig_Sight* ActiveSightConfig = Cast<UAISenseConfig_Sight>(
		PerceptionComponent->GetSenseConfig(UAISense::GetSenseID<UAISense_Sight>()));
	if (IsValid(ActiveSightConfig))
	{
		ActiveSightConfig->SightRadius = Profile->SightRadius;
		ActiveSightConfig->LoseSightRadius = FMath::Max(Profile->LoseSightRadius, Profile->SightRadius + 1.f);

		if (Profile->LoseSightRadius <= Profile->SightRadius)
		{
			UE_LOG(LogSlashAI, Warning,
			       TEXT(
				       "AEnemyAIController: %s has LoseSightRadius (%.0f) <= SightRadius (%.0f), using SightRadius + 1 (%.0f) as LoseSightRadius"
			       ), *Profile->GetName(), Profile->LoseSightRadius, Profile->SightRadius, Profile->SightRadius + 1.f);
		}

		ActiveSightConfig->PeripheralVisionAngleDegrees = Profile->PeripheralVisionAngleDegrees;
		ActiveSightConfig->PointOfViewBackwardOffset = Profile->PointOfViewBackwardOffset;
		ActiveSightConfig->NearClippingRadius = FMath::Min(Profile->NearClippingRadius,
		                                                   Profile->PointOfViewBackwardOffset);

		if (Profile->NearClippingRadius > Profile->PointOfViewBackwardOffset)
		{
			UE_LOG(LogSlashAI, Warning,
			       TEXT(
				       "AEnemyAIController: %s has NearClippingRadius (%.0f) > PointOfViewBackwardOffset (%.0f), PointOfViewBackwardOffset value will be used as NearClippingRadius"
			       ), *Profile->GetName(), Profile->NearClippingRadius, Profile->PointOfViewBackwardOffset);
		}

		ActiveSightConfig->AutoSuccessRangeFromLastSeenLocation = Profile->AutoSuccessRangeFromLastSeenLocation;

		const float SightAge = Profile->SightMaxAge > 0.f ? Profile->SightMaxAge : DefaultProfile->SightMaxAge;

		if (Profile->SightMaxAge <= 0.f)
		{
			UE_LOG(LogSlashAI, Warning, TEXT("AEnemyAIController: %s has SightMaxAge <= 0, using default %.1f"),
			       *Profile->GetName(), DefaultProfile->SightMaxAge);
		}

		ActiveSightConfig->SetMaxAge(SightAge);
		ActiveSightConfig->DetectionByAffiliation = Profile->DetectionByAffiliation;
		PerceptionComponent->ConfigureSense(*ActiveSightConfig);
	}

	UAISenseConfig_Damage* ActiveDamageConfig = Cast<UAISenseConfig_Damage>(
		PerceptionComponent->GetSenseConfig(UAISense::GetSenseID<UAISense_Damage>()));
	if (IsValid(ActiveDamageConfig))
	{
		const float DamageAge = Profile->DamageMaxAge > 0.f ? Profile->DamageMaxAge : DefaultProfile->DamageMaxAge;

		if (Profile->DamageMaxAge <= 0.f)
		{
			UE_LOG(LogSlashAI, Warning, TEXT("AEnemyAIController: %s has DamageMaxAge <= 0, using default %.1f"),
			       *Profile->GetName(), DefaultProfile->DamageMaxAge);
		}

		ActiveDamageConfig->SetMaxAge(DamageAge);
		PerceptionComponent->ConfigureSense(*ActiveDamageConfig);
	}

	// Ensure updates take effect
	PerceptionComponent->RequestStimuliListenerUpdate();
}

void AEnemyAIController::StartLoseTargetTimer(AActor* Target, const float GiveUpTime, const float FallbackGiveUpTime)
{
	const float TimerDelay = GiveUpTime > 0.f ? GiveUpTime : FallbackGiveUpTime;

	const TWeakObjectPtr<AActor> WeakTarget = Target;
	GetWorldTimerManager().SetTimer(
		LoseTargetTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this, WeakTarget]()
		{
			if (WeakTarget.IsValid() && WeakTarget.Get() == AcquiredTarget)
			{
				// Also clear the target from perception memory. Remove this to keep the engine's "seen before"
				// memory (Forget Stale Actors is off in the project settings).
				ForgetPerceptionActor(WeakTarget.Get());
				OnStimulusForgotten.Broadcast(WeakTarget.Get());
			}
		}),
		TimerDelay,
		false);
}
