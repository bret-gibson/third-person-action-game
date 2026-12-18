#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AttributeComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChangedSignature, const float, NewHealthPercent, const float,
                                             HealthBarFillSpeed);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStaminaChangedSignature, const float, NewStaminaPercent, const float,
                                             StaminaBarFillSpeed);

/** A character's health and stamina, with change events for the HUD */
UCLASS(ClassGroup = (Slash), meta = (BlueprintSpawnableComponent))
class SLASH_API UAttributeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAttributeComponent();

	/** Heals up to MaxHealth and returns true. Returns false adding nothing if already at full health or dead. */
	bool TryAddHealth(const float AddedHealth);

	void ReceiveDamage(const float Damage);

	/** Spends the stamina and restarts regen. Returns false spending nothing if there isn't enough. */
	bool TryUseStamina(const float StaminaCost);

	/** Restarts the regen timer, so regen begins StaminaRegenDelay seconds after this call */
	void StartStaminaRegen();

	UPROPERTY(BlueprintAssignable, Category = "Actor Attributes|Events")
	FOnHealthChangedSignature OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Actor Attributes|Events")
	FOnStaminaChangedSignature OnStaminaChanged;

private:
	void RegenerateStamina();

	UPROPERTY(EditAnywhere, Category = "Actor Attributes", meta = (ClampMin = "0"))
	float Health = 100.f;

	UPROPERTY(EditAnywhere, Category = "Actor Attributes", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	/** How fast the health bars fill on a heal, as a fraction of the bar per second. There's no health regen. */
	UPROPERTY(EditAnywhere, Category = "Actor Attributes", meta = (ClampMin = "0.01"))
	float HealthBarFillSpeed = 4.f;

	UPROPERTY(EditAnywhere, Category = "Actor Attributes", meta = (ClampMin = "0"))
	float Stamina = 100.f;

	UPROPERTY(EditAnywhere, Category = "Actor Attributes", meta = (ClampMin = "1"))
	float MaxStamina = 100.f;

	/** Stamina spent per dodge */
	UPROPERTY(EditAnywhere, Category = "Actor Attributes", meta = (ClampMin = "0"))
	float DodgeCost = 20.f;

	/** Stamina added per regen step */
	UPROPERTY(EditAnywhere, Category = "Actor Attributes", meta = (ClampMin = "0"))
	float StaminaRegenAmount = 1.f;

	/** Seconds between regen steps */
	UPROPERTY(EditAnywhere, Category = "Actor Attributes", meta = (ClampMin = "0.01"))
	float StaminaRegenRate = 0.1f;

	/** Seconds after using stamina before regen starts */
	UPROPERTY(EditAnywhere, Category = "Actor Attributes", meta = (ClampMin = "0"))
	float StaminaRegenDelay = 2.f;

	FTimerHandle StaminaRegenTimerHandle;

public:
	float GetHealthPercent() const;
	float GetStaminaPercent() const;
	bool IsAlive() const;
	FORCEINLINE float GetHealth() const { return Health; }
	FORCEINLINE float GetDodgeCost() const { return DodgeCost; }
	FORCEINLINE float GetHealthBarFillSpeed() const { return HealthBarFillSpeed; }
	/** Stamina regen speed as a fraction of the bar per second. The HUD bar fills at this speed to match the regen */
	FORCEINLINE float GetStaminaRegenStepSpeed() const { return StaminaRegenAmount / (MaxStamina * StaminaRegenRate); }
};
