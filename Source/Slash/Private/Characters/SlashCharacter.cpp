#include "Characters/SlashCharacter.h"

#include "Components/AttributeComponent.h"
#include "Components/TargetingComponent.h"
#include "GameModes/SlashPlayerState.h"
#include "Items/Item.h"
#include "Items/Weapons/Weapon.h"
#include "SlashCollisionProfiles.h"
#include "SlashLogCategories.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputMappingContext.h"

ASlashCharacter::ASlashCharacter()
{
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 650.f, 0.f);

	GetMesh()->SetGenerateOverlapEvents(true);
	GetMesh()->SetCollisionProfileName(SlashCollisionProfile::PawnSkeletonDefault);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->TargetArmLength = 400.f;
	CameraBoom->SetRelativeRotation(FRotator(-30.f, 0.f, 0.f));
	CameraBoom->bUsePawnControlRotation = true;

	ViewCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ViewCamera"));
	ViewCamera->SetupAttachment(CameraBoom);

	Targeting = CreateDefaultSubobject<UTargetingComponent>(TEXT("Targeting"));

	Team = ESlashTeam::Player;
}

void ASlashCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	if (ensureMsgf(IsValid(SlashDefaultContext),
	               TEXT("ASlashCharacter: %s has no SlashDefaultContext set, so it gets no input"), *GetName()))
	{
		AddMappingContext(SlashDefaultContext, 0);
	}
}

void ASlashCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);

	EnhancedInputComponent->BindAction(MovementAction, ETriggerEvent::Triggered, this, &ASlashCharacter::Move);
	EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASlashCharacter::Look);
	EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ASlashCharacter::Jump);
	EnhancedInputComponent->BindAction(PickupAction, ETriggerEvent::Started, this, &ASlashCharacter::Pickup);
	EnhancedInputComponent->BindAction(EquipAction, ETriggerEvent::Started, this, &ASlashCharacter::Equip);
	EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Started, this, &ASlashCharacter::Attack);
	EnhancedInputComponent->BindAction(DodgeAction, ETriggerEvent::Started, this, &ASlashCharacter::Dodge);
}

void ASlashCharacter::Jump()
{
	if (IsUnoccupied())
	{
		Super::Jump();
	}
}

AActor* ASlashCharacter::GetCombatTarget() const
{
	return Targeting->GetCurrentTarget();
}

void ASlashCharacter::SetOverlappingItem(AItem* Item)
{
	if (Item != JustDroppedWeapon)
	{
		OverlappingItem = Item;
	}
}

void ASlashCharacter::ClearOverlappingItem(const AItem* Item)
{
	if (OverlappingItem == Item)
	{
		OverlappingItem = nullptr;
	}

	if (Item == JustDroppedWeapon)
	{
		JustDroppedWeapon = nullptr;
	}
}

void ASlashCharacter::AddSouls(const int32 Amount)
{
	ASlashPlayerState* SlashPlayerState = GetPlayerState<ASlashPlayerState>();
	if (!IsValid(SlashPlayerState))
	{
		return;
	}

	SlashPlayerState->AddSouls(Amount);
	UE_LOG(LogSlash, Verbose, TEXT("ASlashCharacter: Picked up %d souls, %d total"), Amount,
	       SlashPlayerState->GetSouls());
}

void ASlashCharacter::AddGold(const int32 Amount)
{
	ASlashPlayerState* SlashPlayerState = GetPlayerState<ASlashPlayerState>();
	if (!IsValid(SlashPlayerState))
	{
		return;
	}

	SlashPlayerState->AddGold(Amount);
	UE_LOG(LogSlash, Verbose, TEXT("ASlashCharacter: Picked up %d gold, %d total"), Amount,
	       SlashPlayerState->GetGold());
}

bool ASlashCharacter::TryAddHealth(const float Amount)
{
	if (!Attributes->TryAddHealth(Amount))
	{
		return false;
	}

	UE_LOG(LogSlash, Verbose, TEXT("ASlashCharacter: Healed %.0f, %.0f health (%.0f%%)"), Amount,
	       Attributes->GetHealth(), Attributes->GetHealthPercent() * 100.f);

	return true;
}

void ASlashCharacter::DisableOverlapEvents()
{
	GetCapsuleComponent()->SetGenerateOverlapEvents(false);
	GetMesh()->SetGenerateOverlapEvents(false);
}

void ASlashCharacter::AttackEnd()
{
	ActionState = EActionState::Unoccupied;
}

void ASlashCharacter::DodgeEnd()
{
	ActionState = EActionState::Unoccupied;
}

void ASlashCharacter::Die_Implementation()
{
	Super::Die_Implementation();

	ActionState = EActionState::Dead;

	Targeting->StopTargeting();

	if (IsValid(EquippedWeapon))
	{
		DropWeapon();
	}

	OnDied.Broadcast(this);
}

void ASlashCharacter::GetHit_Implementation(const FVector& ImpactPoint, AActor* HitCauser)
{
	Super::GetHit_Implementation(ImpactPoint, HitCauser);

	/*
	 * Only a notify in the hit react montage (HitReactEnd) clears HitReaction.
	 * Skip setting state if the react didn't play.
	 */
	if (IsAlive() && IsHitReactPlaying())
	{
		ActionState = EActionState::HitReaction;
	}
}

void ASlashCharacter::AddMappingContext(const UInputMappingContext* MappingContext, const int32 Priority) const
{
	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!IsValid(PlayerController))
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(
		PlayerController->GetLocalPlayer());
	if (!IsValid(Subsystem))
	{
		return;
	}

	Subsystem->AddMappingContext(MappingContext, Priority);
}

void ASlashCharacter::Move(const FInputActionValue& Value)
{
	if (!IsUnoccupied())
	{
		return;
	}

	const FVector2D MovementVector = Value.Get<FVector2D>();
	if (!IsValid(GetController()) || MovementVector.IsZero())
	{
		return;
	}

	// Move relative to the camera, using only its yaw so looking up or down doesn't tilt the movement
	const FRotator ControlRotation = GetControlRotation();
	const FRotator YawRotation = FRotator(0.f, ControlRotation.Yaw, 0.f);

	// The move input action is a 2D axis - Y is forward/back and X is right/left
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	AddMovementInput(ForwardDirection, MovementVector.Y);

	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	AddMovementInput(RightDirection, MovementVector.X);
}

void ASlashCharacter::Look(const FInputActionValue& Value)
{
	if (const FVector2D LookAxisValue = Value.Get<FVector2D>(); IsValid(GetController()) && !LookAxisValue.IsZero())
	{
		AddControllerYawInput(LookAxisValue.X);
		AddControllerPitchInput(LookAxisValue.Y);
	}
}

void ASlashCharacter::Pickup()
{
	// Only weapons use the pickup button
	AWeapon* OverlappingWeapon = Cast<AWeapon>(OverlappingItem.Get());
	if (!IsUnoccupied() || !IsValid(OverlappingWeapon))
	{
		return;
	}

	if (IsValid(EquippedWeapon))
	{
		DropWeapon();
	}

	EquipWeapon(OverlappingWeapon);
}

void ASlashCharacter::Attack()
{
	if (CanAttack() && TryPlayAttackMontage())
	{
		ActionState = EActionState::Attacking;
	}
}

void ASlashCharacter::Dodge()
{
	if (IsUnoccupied() && Attributes->TryUseStamina(Attributes->GetDodgeCost()) && TryPlayDodgeMontage())
	{
		ActionState = EActionState::Dodge;
	}
}

void ASlashCharacter::EquipWeapon(AWeapon* Weapon)
{
	UE_LOG(LogSlash, Verbose, TEXT("ASlashCharacter: Equipped %s"), *Weapon->GetName());

	Weapon->Equip(GetMesh(), MainWeaponSocketName, this, this, true);
	CharacterState = GetCharacterStateFromWeaponType(Weapon->GetWeaponType());
	bIsOffHandIKActive = CharacterState == ECharacterState::ArmedTwoHandedWeapon;
	EquippedWeapon = Weapon;
	OverlappingItem = nullptr;
}

void ASlashCharacter::DropWeapon()
{
	UE_LOG(LogSlash, Verbose, TEXT("ASlashCharacter: Dropped %s"), *EquippedWeapon->GetName());

	JustDroppedWeapon = EquippedWeapon.Get();

	FVector DropLocation;
	FRotator DropRotation;
	ComputeDropTransform(DropLocation, DropRotation);
	EquippedWeapon->Drop(DropLocation, DropRotation);

	EquippedWeapon = nullptr;
}

bool ASlashCharacter::CanAttack() const
{
	return IsUnoccupied() && CharacterState != ECharacterState::Unarmed;
}

void ASlashCharacter::Equip()
{
	if (CanDisarm())
	{
		Disarm();
	}
	else if (CanArm())
	{
		Arm();
	}
}

bool ASlashCharacter::TryPlayEquipMontage(const FName& SectionName)
{
	UAnimMontage* EquipMontage = EquippedWeapon->GetEquipMontage();
	if (!IsValid(EquipMontage))
	{
		UE_LOG(LogSlash, Error, TEXT("ASlashCharacter: weapon %s has no EquipMontage set"), *EquippedWeapon->GetName());
		return false;
	}

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (!IsValid(AnimInstance) || !AnimInstance->Montage_Play(EquipMontage))
	{
		return false;
	}

	AnimInstance->Montage_JumpToSection(SectionName, EquipMontage);

	FOnMontageEnded EndDelegate = FOnMontageEnded::CreateUObject(this, &ASlashCharacter::HandleEquipMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, EquipMontage);

	return true;
}

bool ASlashCharacter::CanDisarm() const
{
	return IsUnoccupied() && CharacterState != ECharacterState::Unarmed;
}

bool ASlashCharacter::CanArm() const
{
	return IsUnoccupied() && CharacterState == ECharacterState::Unarmed && IsValid(EquippedWeapon);
}

void ASlashCharacter::Arm()
{
	if (!TryPlayEquipMontage(FName(TEXT("Arm"))))
	{
		return;
	}

	ActionState = EActionState::EquippingWeapon;
	CharacterState = GetCharacterStateFromWeaponType(EquippedWeapon->GetWeaponType());
	bIsOffHandIKActive = false;
}

void ASlashCharacter::Disarm()
{
	if (!TryPlayEquipMontage(FName(TEXT("Disarm"))))
	{
		return;
	}

	ActionState = EActionState::EquippingWeapon;
	CharacterState = ECharacterState::Unarmed;
	bIsOffHandIKActive = false;
}

bool ASlashCharacter::IsUnoccupied() const
{
	return ActionState == EActionState::Unoccupied;
}

void ASlashCharacter::AttachWeaponToHand() const
{
	if (IsValid(EquippedWeapon))
	{
		const FVector LocationOffset = EquippedWeapon->GetAttachmentLocationOffset();
		const FRotator RotationOffset = EquippedWeapon->GetAttachmentRotationOffset();
		EquippedWeapon->AttachMeshToSocket(GetMesh(), MainWeaponSocketName, LocationOffset, RotationOffset);
	}
}

void ASlashCharacter::AttachWeaponToBack() const
{
	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->AttachMeshToSocket(GetMesh(), SpineSocketName);
	}
}

void ASlashCharacter::FinishArming()
{
	ActionState = EActionState::Unoccupied;
	bIsOffHandIKActive = CharacterState == ECharacterState::ArmedTwoHandedWeapon;
}

void ASlashCharacter::HitReactEnd()
{
	ActionState = EActionState::Unoccupied;
}

void ASlashCharacter::ComputeDropTransform(FVector& OutLocation, FRotator& OutRotation) const
{
	const FVector Forward = GetActorForwardVector();
	const FVector CharacterLocation = GetActorLocation();
	const FVector InFront = CharacterLocation + Forward * DropDistance;

	float DropWallPadding = 0.f;
	if (IsValid(EquippedWeapon))
	{
		DropWallPadding = EquippedWeapon->GetItemMesh()->Bounds.SphereRadius;
	}

	// Extend past the drop point so walls within the padding are caught
	const FVector WallTraceEnd = InFront + Forward * DropWallPadding;

	// WorldStatic only - enemy meshes are WorldDynamic for weapon traces, so including
	// WorldDynamic lets drops land on enemies. Revisit if drops need to consider WorldDynamic.
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);

	const FCollisionQueryParams Params(SCENE_QUERY_STAT(DropTrace), false, this);

	FHitResult HitFront;

	const bool bHitFront = GetWorld()->LineTraceSingleByObjectType(
		HitFront, CharacterLocation, WallTraceEnd, ObjectParams, Params);

	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	const FVector TraceUpOffset = FVector(0.f, 0.f, FMath::Clamp(DropTraceUp, 0.f, HalfHeight));

	// The ground trace must reach at least the feet, plus a margin for slopes and steps
	const float MinTraceDown = HalfHeight + DropTraceDownMargin;
	const FVector TraceDownOffset = FVector(0.f, 0.f, FMath::Max(DropTraceDown, MinTraceDown));

	FVector DropPoint = InFront;

	if (bHitFront)
	{
		FVector PushDirection = HitFront.ImpactNormal.GetSafeNormal2D();

		// If the normal can't give a direction, fall back to pushing towards the character
		if (PushDirection.IsNearlyZero())
		{
			PushDirection = -Forward;
		}

		DropPoint = HitFront.ImpactPoint + PushDirection * DropWallPadding;
	}

	const FVector TraceStart = DropPoint + TraceUpOffset;
	const FVector TraceEnd = DropPoint - TraceDownOffset;

	FHitResult HitDown;

	const bool bHitDown = GetWorld()->LineTraceSingleByObjectType(
		HitDown, TraceStart, TraceEnd, ObjectParams, Params);

	// If no ground was found, fall back to foot height. Drop applies the weapon's Z offset either way,
	// so it ends up at the same height as other items on the ground.
	const FVector FeetDropPoint = DropPoint - FVector(0.f, 0.f, HalfHeight);

	OutLocation = bHitDown ? HitDown.ImpactPoint : FeetDropPoint;

	// Face the weapon away from the character
	OutRotation = FRotator(0.f, GetActorRotation().Yaw, 0.f);
}

void ASlashCharacter::HandleEquipMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// The notifies handle a montage that plays to the end. Nothing to fix without a weapon (drops on death).
	if (!bInterrupted || !IsValid(EquippedWeapon))
	{
		return;
	}

	// A newer Arm or Disarm with the same montage is in charge now
	const UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (IsValid(AnimInstance) && AnimInstance->Montage_IsPlaying(Montage))
	{
		return;
	}

	// CharacterState changed when the equip started, but the attach notify may not have run
	if (CharacterState == ECharacterState::Unarmed)
	{
		AttachWeaponToBack();
	}
	else
	{
		AttachWeaponToHand();
	}

	bIsOffHandIKActive = CharacterState == ECharacterState::ArmedTwoHandedWeapon;

	// Whatever cut the montage off may have set its own state (hit react sets HitReaction). Keep that one.
	if (ActionState == EActionState::EquippingWeapon)
	{
		ActionState = EActionState::Unoccupied;
	}
}

ECharacterState ASlashCharacter::GetCharacterStateFromWeaponType(const EWeaponType WeaponType)
{
	if (WeaponType == EWeaponType::TwoHanded)
	{
		return ECharacterState::ArmedTwoHandedWeapon;
	}

	return ECharacterState::ArmedOneHandedWeapon;
}
