// EmberRuins - 体力コンポーネント

#include "Ruins/Player/ERHealthComponent.h"
#include "GameFramework/Actor.h"

UERHealthComponent::UERHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UERHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentHp = MaxHp;
	bIsDead = false;

	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &UERHealthComponent::HandleAnyDamage);
	}

	OnHealthChanged.Broadcast(CurrentHp, MaxHp);
}

void UERHealthComponent::HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	AController* InstigatedBy, AActor* DamageCauser)
{
	if (bIsDead || Damage <= 0.f)
	{
		return;
	}

	CurrentHp = FMath::Clamp(CurrentHp - Damage, 0.f, MaxHp);
	OnHealthChanged.Broadcast(CurrentHp, MaxHp);

	if (CurrentHp <= 0.f)
	{
		// 死亡は 1 回のみ
		bIsDead = true;
		OnDeath.Broadcast();
	}
}

void UERHealthComponent::Heal(float Amount)
{
	if (bIsDead || Amount <= 0.f)
	{
		return;
	}

	CurrentHp = FMath::Clamp(CurrentHp + Amount, 0.f, MaxHp);
	OnHealthChanged.Broadcast(CurrentHp, MaxHp);
}

void UERHealthComponent::HealFull()
{
	if (bIsDead)
	{
		return;
	}

	CurrentHp = MaxHp;
	OnHealthChanged.Broadcast(CurrentHp, MaxHp);
}

void UERHealthComponent::SetCurrentHp(float NewHp)
{
	CurrentHp = FMath::Clamp(NewHp, 1.f, MaxHp);
	OnHealthChanged.Broadcast(CurrentHp, MaxHp);
}
