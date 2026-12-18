#pragma once

#include "CoreMinimal.h"
#include "Characters/BaseCharacter.h"
#include "Characters/CharacterStates.h"
#include "Interfaces/PickupInterface.h"
#include "InputActionValue.h"
#include "SlashCharacter.generated.h"

enum class EWeaponType : uint8;
class UInputComponent;
class UInputMappingContext;
class UInputAction;
class USpringArmComponent;
class UCameraComponent;
class AItem;
class AWeapon;
class UTargetingComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCharacterDiedSignature, ASlashCharacter*, DeadCharacter);

/** The player character: input, camera, picking up and equipping weapons, and lock on through UTargetingComponent */
UCLASS()
class SLASH_API ASlashCharacter : public ABaseCharacter, public IPickupInterface
{
	GENERATED_BODY()

public:
	ASlashCharacter();

	//~ APawn overrides
	virtual void NotifyControllerChanged() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	//~ ACharacter overrides
	virtual void Jump() override;

	//~ ABaseCharacter overrides
	virtual AActor* GetCombatTarget() const override;

	//~ IPickupInterface overrides
	virtual void SetOverlappingItem(AItem* Item) override;
	virtual void ClearOverlappingItem(const AItem* Item) override;
	virtual void AddSouls(const int32 Amount) override;
	virtual void AddGold(const int32 Amount) override;
	virtual bool TryAddHealth(const float Amount) override;

	/** Called by the game mode when the game ends. Stops pickups (and weapon hits that also start from an overlap). */
	void DisableOverlapEvents();

	/** Fires once when the player dies. The game mode and enemy AI controllers listen for it. */
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnCharacterDiedSignature OnDied;

protected:
	//~ ABaseCharacter overrides
	virtual void AttackEnd() override;
	virtual void DodgeEnd() override;
	virtual void Die_Implementation() override;

	//~ IHitInterface overrides
	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* HitCauser) override;

	void AddMappingContext(const UInputMappingContext* MappingContext, const int32 Priority) const;

	// Bound to input actions in SetupPlayerInputComponent
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Pickup();
	void Attack();
	void Dodge();

	void EquipWeapon(AWeapon* Weapon);
	void DropWeapon();
	bool CanAttack() const;

	void Equip();
	bool TryPlayEquipMontage(const FName& SectionName);
	bool CanDisarm() const;
	bool CanArm() const;
	void Arm();
	void Disarm();
	bool IsUnoccupied() const;

	/** Called by a notify in the equip montage's Arm section. Attaches the weapon to the hand socket. */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void AttachWeaponToHand() const;

	/** Called by a notify in the equip montage's Disarm section. Attaches the weapon to the spine socket. */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void AttachWeaponToBack() const;

	/**
	 * Called by a notify in both sections of the equip montage. Lets the player act again and turns on
	 * off hand IK if a two handed weapon was drawn.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void FinishArming();

	/** Called by a notify in the hit react montage. Lets the player act again. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void HitReactEnd();

	/** Whether the Anim Blueprint puts the off hand on the weapon. Only on for a fully drawn two handed weapon. */
	UPROPERTY(BlueprintReadOnly, Category = "Weapon")
	bool bIsOffHandIKActive = false;

private:
	/** Drops in front of the player, pulled back from walls and placed on the ground */
	void ComputeDropTransform(FVector& OutLocation, FRotator& OutRotation) const;

	/**
	 * Bound as the end delegate in TryPlayEquipMontage.
	 * If the montage was cut off before its notifies ran (like from a hit react), puts the weapon in the socket
	 * that matches CharacterState and finishes the equip.
	 */
	void HandleEquipMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	EActionState ActionState = EActionState::Unoccupied;

	ECharacterState CharacterState = ECharacterState::Unarmed;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> ViewCamera;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTargetingComponent> Targeting;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> SlashDefaultContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MovementAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> PickupAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> EquipAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DodgeAction;

	/** Back socket on the mesh that the weapon attaches to while sheathed */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	FName SpineSocketName = TEXT("SpineSocket");

	UPROPERTY(VisibleInstanceOnly, Category = "Pickup")
	TWeakObjectPtr<AItem> OverlappingItem;

	/** The weapon just dropped. It can't become the overlapping item again until the player steps off it. */
	UPROPERTY(VisibleInstanceOnly, Category = "Pickup")
	TWeakObjectPtr<AWeapon> JustDroppedWeapon;

	/** How far in front of the player a dropped weapon lands, in cm */
	UPROPERTY(EditAnywhere, Category = "Drop", meta = (ClampMin = "0"))
	float DropDistance = 100.f;

	/** How far above the drop point the ground trace starts, in cm. Capped at the capsule half height. */
	UPROPERTY(EditAnywhere, Category = "Drop", meta = (ClampMin = "0"))
	float DropTraceUp = 50.f;

	/** Ground trace length below the drop point, in cm. Never shorter than the feet plus DropTraceDownMargin. */
	UPROPERTY(EditAnywhere, Category = "Drop", meta = (ClampMin = "0"))
	float DropTraceDown = 1000.f;

	/** Extra trace length past the feet, in cm, so slopes and steps are still found */
	UPROPERTY(EditAnywhere, Category = "Drop", meta = (ClampMin = "0"))
	float DropTraceDownMargin = 10.f;

public:
	FORCEINLINE ECharacterState GetCharacterState() const { return CharacterState; }
	FORCEINLINE EActionState GetActionState() const { return ActionState; }
	FORCEINLINE bool GetIsOffHandIKActive() const { return bIsOffHandIKActive; }
	static ECharacterState GetCharacterStateFromWeaponType(const EWeaponType WeaponType);
};
