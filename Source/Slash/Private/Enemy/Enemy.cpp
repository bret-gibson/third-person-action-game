#include "Enemy/Enemy.h"

#include "Components/AttributeComponent.h"
#include "Components/SlashStateTreeAIComponent.h"
#include "Controllers/EnemyAIController.h"
#include "GameModes/SlashGameMode.h"
#include "HUD/HealthBarComponent.h"
#include "Items/Pickups/Soul.h"
#include "Items/Weapons/Weapon.h"
#include "SlashCollisionChannels.h"
#include "SlashCollisionProfiles.h"
#include "SlashLogCategories.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "StateTree.h"

AEnemy::AEnemy()
{
	GetMesh()->SetGenerateOverlapEvents(true);
	GetMesh()->SetCollisionProfileName(SlashCollisionProfile::PawnSkeletonDefault);

	HealthBarWidget = CreateDefaultSubobject<UHealthBarComponent>(TEXT("HealthBar"));
	HealthBarWidget->SetupAttachment(GetRootComponent());
	HealthBarWidget->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	ReticleWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("Reticle"));
	ReticleWidget->SetupAttachment(GetRootComponent());
	ReticleWidget->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	Team = ESlashTeam::Enemy;

	HitReactCooldown = 3.5f;

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

float AEnemy::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
                         AActor* DamageCauser)
{
	const float DamageTaken = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	// Only a pawn can become the AI's target, not a weapon or a hazard with no instigator
	APawn* Attacker = IsValid(EventInstigator) ? EventInstigator->GetPawn() : nullptr;
	if (!IsValid(Attacker))
	{
		UE_LOG(LogSlashAI, Verbose,
		       TEXT("AEnemy: %s took damage from %s with no instigating pawn, not reported to the AI"), *GetName(),
		       *GetNameSafe(DamageCauser));
	}
	else if (IsValid(EnemyController))
	{
		EnemyController->ReportDamageEvent(this, Attacker, DamageTaken);
	}

	return DamageTaken;
}

void AEnemy::Destroyed()
{
	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->Destroy();
	}

	Super::Destroyed();
}

void AEnemy::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	EnemyController = Cast<AEnemyAIController>(NewController);
	ensureMsgf(IsValid(EnemyController), TEXT("AEnemy: %s is not possessed by an AEnemyAIController"), *GetName());

	// If possessed after BeginPlay, BeginPlay's start attempt has already run
	if (HasActorBegunPlay())
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &AEnemy::StartStateTree);
	}
}

AActor* AEnemy::GetCombatTarget() const
{
	const AAIController* AIController = Cast<AAIController>(GetController());
	return IsValid(AIController) ? AIController->GetFocusActor() : nullptr;
}

void AEnemy::OnTargeted_Implementation()
{
	SetReticleVisibility(true);
}

void AEnemy::OnUntargeted_Implementation()
{
	SetReticleVisibility(false);
}

bool AEnemy::CanBeTargeted_Implementation() const
{
	return IsAlive();
}

int32 AEnemy::PickSequentialAttackSection(const int32 NumSections)
{
	if (NumSections <= 0)
	{
		return 0;
	}

	// Wrap, and stay in range if this montage has fewer sections than the last (e.g. an override)
	const int32 Section = NextAttackSection % NumSections;
	NextAttackSection = Section + 1;
	return Section;
}

void AEnemy::BeginPlay()
{
	Super::BeginPlay();
	InitializeEnemy();

	if (ASlashGameMode* GameMode = GetWorld()->GetAuthGameMode<ASlashGameMode>(); IsValid(GameMode))
	{
		GameMode->RegisterEnemy();
	}

	// Targeting lock on finds enemies with an overlap on this channel. Changes to the capsule's collision
	// could make this enemy silently untargetable.
	if (GetCapsuleComponent()->GetCollisionResponseToChannel(SlashCollisionChannel::Targetable) == ECR_Ignore)
	{
		UE_LOG(LogSlash, Error, TEXT("AEnemy: %s ignores the Targetable channel, so the player can't lock on to it"),
		       *GetName());
	}

	// Wait a tick for the controller to begin play. A later possession starts from PossessedBy.
	GetWorldTimerManager().SetTimerForNextTick(this, &AEnemy::StartStateTree);
}

void AEnemy::Die_Implementation()
{
	Super::Die_Implementation();

	SetReticleVisibility(false);
	SetHealthBarVisibility(false);
	GetWorldTimerManager().ClearTimer(HealthBarTimerHandle);
	StopStateTree();
	SetLifeSpan(DeathLifespan);
	SpawnSoul();

	if (ASlashGameMode* GameMode = GetWorld()->GetAuthGameMode<ASlashGameMode>(); IsValid(GameMode))
	{
		GameMode->NotifyEnemyDied();
	}
}

void AEnemy::GetHit_Implementation(const FVector& ImpactPoint, AActor* HitCauser)
{
	Super::GetHit_Implementation(ImpactPoint, HitCauser);

	if (IsAlive())
	{
		SetHealthBarVisibility(true);
		GetWorldTimerManager().SetTimer(HealthBarTimerHandle, this, &AEnemy::HideHealthBar, HealthBarDisplayTime);
	}
}

void AEnemy::SpawnSoul()
{
	if (!IsValid(SoulClass))
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	// Set the owner here rather than after spawning. Ensures it's already set when the soul's BeginPlay calls GetOwner()
	SpawnParameters.Owner = this;

	const FVector SpawnLocation = GetActorLocation() + FVector(0.f, 0.f, SoulSpawnZOffset);
	ASoul* SpawnedSoul = GetWorld()->SpawnActor<ASoul>(SoulClass, SpawnLocation, GetActorRotation(),
	                                                   SpawnParameters);
	if (IsValid(SpawnedSoul))
	{
		SpawnedSoul->SetSouls(SoulsDropped);
	}
}

void AEnemy::InitializeEnemy()
{
	GetCharacterMovement()->MaxWalkSpeed = BaseMaxWalkSpeed;
	SpawnDefaultWeapon();
	HealthBarWidget->InitToPercent(Attributes->GetHealthPercent());
}

void AEnemy::SpawnDefaultWeapon()
{
	if (!IsValid(WeaponClass))
	{
		return;
	}

	if (AWeapon* DefaultWeapon = GetWorld()->SpawnActor<AWeapon>(WeaponClass); IsValid(DefaultWeapon))
	{
		DefaultWeapon->Equip(GetMesh(), MainWeaponSocketName, this, this, false);
		EquippedWeapon = DefaultWeapon;
	}
}

void AEnemy::SetHealthBarVisibility(const bool bShouldShow)
{
	if (bIsShowingHealthBar == bShouldShow)
	{
		return;
	}

	bIsShowingHealthBar = bShouldShow;

	HealthBarWidget->SetVisibility(bShouldShow);
}

void AEnemy::HideHealthBar()
{
	SetHealthBarVisibility(false);
}

void AEnemy::StartStateTree()
{
	// BeginPlay and PossessedBy can both schedule a start. Don't restart a running tree.
	if (!IsValid(EnemyController) || !IsAlive() || EnemyController->GetStateTreeAIComponent()->IsRunning())
	{
		return;
	}

	// A streamed level can spread BeginPlay over frames. Wait for the controller if necessary.
	if (!EnemyController->HasActorBegunPlay())
	{
		UE_LOG(LogSlashAI, Verbose, TEXT("AEnemy: %s waiting a tick for its controller to begin play"), *GetName());
		GetWorldTimerManager().SetTimerForNextTick(this, &AEnemy::StartStateTree);
		return;
	}

	if (!IsValid(StateTree))
	{
		UE_LOG(LogSlashAI, Error, TEXT("AEnemy: %s has no StateTree set. No AI is running."), *GetName());
		return;
	}

	EnemyController->GetStateTreeAIComponent()->StartStateTree(StateTree);
}

void AEnemy::StopStateTree()
{
	if (IsValid(EnemyController))
	{
		EnemyController->GetStateTreeAIComponent()->StopStateTree();
	}
}

void AEnemy::SetReticleVisibility(const bool bShouldShow)
{
	if (bIsShowingReticle == bShouldShow)
	{
		return;
	}

	bIsShowingReticle = bShouldShow;

	ReticleWidget->SetVisibility(bShouldShow);
}
