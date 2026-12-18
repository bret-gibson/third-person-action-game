#pragma once

#include "CoreMinimal.h"
#include "Items/Item.h"
#include "Items/Weapons/WeaponType.h"
#include "Weapon.generated.h"

class UBoxComponent;
class USceneComponent;
class UPrimitiveComponent;
class USoundBase;
class UAnimMontage;

/**
 * A weapon the player can pick up, equip and drop. Enemies spawn with one. Hits are found with a box trace when
 * the weapon box overlaps something.
 */
UCLASS()
class SLASH_API AWeapon : public AItem
{
	GENERATED_BODY()

public:
	AWeapon();

	/** Attaches to the socket and turns off the pickup sphere. The new owner is who the weapon's hits come from. */
	void Equip(USceneComponent* InParent, const FName& InSocketName, AActor* NewOwner, APawn* NewInstigator,
	           const bool bPlayEquipSound = true);

	/** Detaches and puts the weapon back in the world. Pass a point on the ground: GroundClearance is added. */
	void Drop(const FVector& DropLocation, const FRotator& DropRotation);

	/** Snaps to the socket, then applies the offsets relative to it */
	void AttachMeshToSocket(USceneComponent* InParent, const FName& InSocketName,
	                        const FVector& LocationOffset = FVector::ZeroVector,
	                        const FRotator& RotationOffset = FRotator::ZeroRotator);

	/** Turns the weapon box on or off and clears IgnoreActors so the next swing can hit the same actors again */
	void SetWeaponBoxCollisionEnabled(const ECollisionEnabled::Type CollisionEnabled);

protected:
	//~ AActor overrides
	virtual void BeginPlay() override;

	void PlayEquipSound() const;
	void DisableSphereCollision() const;
	void DeactivateEmbers() const;

	/**
	 * Fires Event Create Fields in the weapon Blueprint which applies Chaos fields at the hit point to break
	 * breakables and scatter the pieces
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon")
	void CreateFields(const FVector& FieldLocation);

	/** Offset from the hand socket so weapons of different sizes sit right in the hand */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FVector AttachmentLocationOffset = FVector::ZeroVector;

	/** Rotation offset from the hand socket so weapons of different sizes sit right in the hand */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FRotator AttachmentRotationOffset = FRotator::ZeroRotator;

private:
	/** Traces from BoxTraceStart to BoxTraceEnd and adds the hit actor to IgnoreActors */
	void BoxTrace(FHitResult& BoxHit);

	/** Also true if either actor is invalid so a hit never goes through without a valid owner */
	bool IsFriendlyHit(const AActor* OtherActor) const;

	bool IsHitActorDodging(const AActor* Actor) const;

	bool CanHit(const AActor* Actor) const;

	UFUNCTION()
	void HandleBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                           UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	                           bool bFromSweep, const FHitResult& SweepResult);

	/** Actors already hit this swing. Each is only hit once. Cleared when the weapon box is turned on or off. */
	UPROPERTY(VisibleInstanceOnly, Category = "Weapon")
	TArray<TObjectPtr<AActor>> IgnoreActors;

	/** Passed to BoxTraceSingle as HalfSize, in cm */
	UPROPERTY(EditAnywhere, Category = "Weapon")
	FVector BoxTraceExtent = FVector(5.f);

	UPROPERTY(EditAnywhere, Category = "Weapon|Debug")
	bool bShowBoxTraceDebug = false;

	/** Played on equip */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	TObjectPtr<USoundBase> EquipSound;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> WeaponBox;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> BoxTraceStart;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> BoxTraceEnd;

	UPROPERTY(EditDefaultsOnly, Category = "Montages")
	TObjectPtr<UAnimMontage> AttackMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Montages")
	TObjectPtr<UAnimMontage> EquipMontage;

	/** Decides which armed CharacterState (and so which animations) the player uses */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	EWeaponType WeaponType;

	UPROPERTY(EditAnywhere, Category = "Weapon", meta = (ClampMin = "0"))
	float Damage = 20.f;

public:
	UFUNCTION(BlueprintPure, Category = "Weapon")
	FORCEINLINE EWeaponType GetWeaponType() const { return WeaponType; }

	FORCEINLINE UAnimMontage* GetAttackMontage() const { return AttackMontage; }
	FORCEINLINE UAnimMontage* GetEquipMontage() const { return EquipMontage; }
	FORCEINLINE FVector GetAttachmentLocationOffset() const { return AttachmentLocationOffset; }
	FORCEINLINE FRotator GetAttachmentRotationOffset() const { return AttachmentRotationOffset; }
};
