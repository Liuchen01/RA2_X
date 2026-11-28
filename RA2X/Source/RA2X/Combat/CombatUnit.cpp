#include "CombatUnit.h"

#include "DrawDebugHelpers.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	/** 引擎自带的基础立方体，避免依赖任何项目美术资源 */
	const TCHAR* UnitCubeMeshPath = TEXT("/Engine/BasicShapes/Cube.Cube");

	/** 基础形状材质，供动态实例染色 */
	const TCHAR* UnitBasicMaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");

	/** 阵营代表色：金 / 蓝 / 红，和菜单里的阵营色一致 */
	FLinearColor FactionColor(const FString& FactionId)
	{
		if (FactionId == TEXT("CN"))
		{
			return FLinearColor(0.92f, 0.63f, 0.20f);	// 金
		}
		if (FactionId == TEXT("US"))
		{
			return FLinearColor(0.25f, 0.50f, 0.85f);	// 蓝
		}
		if (FactionId == TEXT("RU"))
		{
			return FLinearColor(0.85f, 0.22f, 0.20f);	// 红
		}

		return FLinearColor(0.7f, 0.7f, 0.7f);
	}
}

ACombatUnit::ACombatUnit()
{
	PrimaryActorTick.bCanEverTick = true;

	// 身体网格：挂在胶囊体上，按类别缩放
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetCollisionProfileName(FName("NoCollision"));
	BodyMesh->SetCastShadow(true);

	// 立方体默认边长 100，原点在中心，所以 Z 方向抬 50 才刚好贴地
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f));

	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

void ACombatUnit::BeginPlay()
{
	Super::BeginPlay();

	// 生成后 BodyMesh 才真正注册，材质实例在这里建最稳
	ApplyFactionColor();
	ApplyBodyShape();
}

bool ACombatUnit::InitFromAsset(const FString& InAssetCode, const FString& InFactionId)
{
	const FUnitCombatStats* Found = UnitCombatStats::Find(InAssetCode);
	if (!Found)
	{
		UE_LOG(LogTemp, Warning, TEXT("ACombatUnit::InitFromAsset - 未知资产 Code: %s"), *InAssetCode);
		return false;
	}

	Stats = *Found;
	AssetCode = InAssetCode;
	FactionId = InFactionId;
	CurrentHp = FMath::Max(Stats.MaxHp, 1);
	FireCooldown = 0.0f;
	bDead = false;

	// 移动速度按数值表走；建筑/防御 MoveSpeed 为 0 时保持默认，避免除零式的怪行为
	if (Stats.MoveSpeed > 0.0f)
	{
		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->MaxWalkSpeed = Stats.MoveSpeed;
		}
	}

	ApplyBodyShape();
	ApplyFactionColor();

	// 建筑/防御不能走，关掉 CharacterMovement 的地面模拟；空军保持悬浮。
	if (Stats.bIsBuilding || Stats.bIsDefense)
	{
		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_None);
		}
		SetActorEnableCollision(true);
	}
	else if (Stats.bIsAir)
	{
		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_Flying);
		}
	}

	return true;
}

void ACombatUnit::ApplyBodyShape()
{
	if (!BodyMesh)
	{
		return;
	}

	// 运行时才加载网格：构造函数里做静态加载在热重载时容易拿到空指针
	if (!BodyMesh->GetStaticMesh())
	{
		if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, UnitCubeMeshPath))
		{
			BodyMesh->SetStaticMesh(Cube);
		}
	}

	// 立方体原始边长 100cm：BodyScale 直接乘上去就是真实厘米尺寸
	// （1.9 → 190cm 车长），不要再除以 100，否则坦克会缩成 2cm 看不见。
	const FVector Scale = Stats.BodyScale;
	BodyMesh->SetRelativeScale3D(Scale);

	// 让体型底部刚好坐在地面上：半高 + 类别抬升
	const float HalfHeight = 50.0f * Stats.BodyScale.Z;
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, HalfHeight + Stats.BodyZOffset));
}

void ACombatUnit::ApplyFactionColor()
{
	if (!BodyMesh)
	{
		return;
	}

	if (!BodyMaterial)
	{
		if (UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, UnitBasicMaterialPath))
		{
			BodyMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			BodyMesh->SetMaterial(0, BodyMaterial);
		}
	}

	if (BodyMaterial)
	{
		// BasicShapeMaterial 的颜色参数名在不同引擎版本里不一致，
		// 先枚举真实存在的参数名再设，避免设了个不存在的名字导致整块纯白。
		TArray<FMaterialParameterInfo> VectorParams;
		TArray<FGuid> VectorIds;
		BodyMaterial->GetAllVectorParameterInfo(VectorParams, VectorIds);

		const FLinearColor Color = FactionColor(FactionId);

		if (VectorParams.Num() == 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("ACombatUnit::ApplyFactionColor - 材质没有 Vector 参数，单位将显示为默认色"));
			return;
		}

		// BasicShapeMaterial 只有 Color 一个向量参数（已用 GetAllVectorParameterInfo 核实），
		// 但不同引擎版本可能改名，这里按枚举结果逐个设，不写死名字。
		for (const FMaterialParameterInfo& Info : VectorParams)
		{
			BodyMaterial->SetVectorParameterValue(Info.Name, Color);
		}
	}
}

float ACombatUnit::GetHealthFraction() const
{
	if (Stats.MaxHp <= 0)
	{
		return 0.0f;
	}

	return FMath::Clamp(static_cast<float>(CurrentHp) / static_cast<float>(Stats.MaxHp), 0.0f, 1.0f);
}

bool ACombatUnit::CanAttackTarget(const ACombatUnit* Target) const
{
	if (!Target || Target->IsDead() || !Stats.bCanAttack)
	{
		return false;
	}
	return Target->IsAir() ? Stats.bCanTargetAir : Stats.bCanTargetGround;
}

bool ACombatUnit::IsEnemyOf(const ACombatUnit* Other) const
{
	if (!Other || Other == this)
	{
		return false;
	}

	// 任一为空阵营时不算敌对，避免误伤中立物
	if (FactionId.IsEmpty() || Other->FactionId.IsEmpty())
	{
		return false;
	}

	return FactionId != Other->FactionId;
}

void ACombatUnit::SetAttackTarget(ACombatUnit* Target)
{
	if (!Target || Target == this || Target->IsDead())
	{
		return;
	}

	// 不能打自己人
	if (!IsEnemyOf(Target))
	{
		return;
	}

	// 不能攻击的单位（工程师 / 建筑）不接受攻击指令
	if (!CanAttackTarget(Target))
	{
		return;
	}

	AttackTarget = Target;

	// 目标在射程外就自动走过去：这样「右键敌人」一个动作就够，
	// 玩家不用先点地移动、再点敌人攻击。
	if (Stats.bCanAttack)
	{
		const float Distance = FVector::Dist(GetActorLocation(), Target->GetActorLocation());

		if (Distance > Stats.AttackRange)
		{
			const FVector Direction =
				(Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
			// 停在射程的 85% 处，避免在边界上反复进出射程
			const FVector ApproachPoint =
				Target->GetActorLocation() - Direction * (Stats.AttackRange * 0.85f);

			MoveToLocation(ApproachPoint, 60.0f);
			return;
		}
	}

	// 已在射程内：停下才能稳定开火
	StopMoving();
}

void ACombatUnit::ClearAttackTarget()
{
	AttackTarget.Reset();
}

void ACombatUnit::StopMoving()
{
	// 直接移动没有寻路组件可停，清掉目标并把速度归零即可
	bDirectMoving = false;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}
}

bool ACombatUnit::MoveToLocation(const FVector& Location, float AcceptanceRadius)
{
	// 建筑 / 防御的 MoveSpeed 为 0，不接受移动指令
	if (Stats.MoveSpeed <= 0.0f)
	{
		return false;
	}

	MoveGoal = Location;
	MoveAcceptanceRadius = FMath::Max(AcceptanceRadius, 30.0f);
	bDirectMoving = true;

	return true;
}

void ACombatUnit::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 死亡动画：缩到 0 后销毁
	if (bDead)
	{
		DeathElapsed += DeltaSeconds;

		if (BodyMesh)
		{
			const float T = FMath::Clamp(DeathElapsed / DeathDuration, 0.0f, 1.0f);
			const FVector Scale = Stats.BodyScale * (1.0f - T);
			BodyMesh->SetRelativeScale3D(Scale);
		}

		if (DeathElapsed >= DeathDuration)
		{
			Destroy();
		}

		return;
	}

	// 空军固定在悬浮高度，移动只处理 XY。
	if (Stats.bIsAir)
	{
		FVector Location = GetActorLocation();
		Location.Z = Stats.BodyZOffset + 180.0f;
		SetActorLocation(Location, false, nullptr, ETeleportType::None);
	}

	if (FireCooldown > 0.0f)
	{
		FireCooldown -= DeltaSeconds;
	}
	if (AutoAcquireCooldown > 0.0f)
	{
		AutoAcquireCooldown -= DeltaSeconds;
	}

	// ---- 建筑/防御自动索敌 ----
	if (bAutoAttackEnabled && (Stats.bIsDefense || Stats.bIsBuilding)
		&& CanAttack() && !AttackTarget.IsValid() && AutoAcquireCooldown <= 0.0f)
	{
		AutoAcquireCooldown = 0.5f;
		if (ACombatUnit* Nearest = FindNearestEnemy(Stats.AttackRange))
		{
			AttackTarget = Nearest;
		}
	}

	// ---- 直接移动（无 NavMesh 走法） ----
	if (bDirectMoving)
	{
		const FVector Current = GetActorLocation();
		FVector ToGoal = MoveGoal - Current;
		ToGoal.Z = 0.0f;

		const float Distance = static_cast<float>(ToGoal.Size());

		if (Distance <= MoveAcceptanceRadius)
		{
			bDirectMoving = false;
			StopMoving();
		}
		else
		{
			const FVector Direction = ToGoal / Distance;
			AddMovementInput(Direction, 1.0f);

			const FRotator Facing(0.0f, Direction.Rotation().Yaw, 0.0f);
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Facing, DeltaSeconds, 6.0f));
		}
	}

	// ---- 目标有效性检查 ----
	ACombatUnit* Target = AttackTarget.Get();

	if (!Target || Target->IsDead() || !CanAttackTarget(Target))
	{
		ClearAttackTarget();
		return;
	}

	const FVector MyLocation = GetActorLocation();
	const FVector TargetLocation = Target->GetActorLocation();
	const float Distance = FVector::Dist(MyLocation, TargetLocation);

	if (Distance > Stats.AttackRange)
	{
		// 固定防御不追人；移动单位追到射程内。
		if (Stats.bIsDefense || Stats.bIsBuilding)
		{
			ClearAttackTarget();
			return;
		}

		const bool bStillMoving = bDirectMoving || GetVelocity().SizeSquared2D() > 100.0f;
		if (!bStillMoving)
		{
			ClearAttackTarget();
		}
		return;
	}

	if (bDirectMoving && !Stats.bIsDefense && !Stats.bIsBuilding)
	{
		StopMoving();
	}

	const FRotator FacingRotation = (TargetLocation - MyLocation).Rotation();
	SetActorRotation(FRotator(0.0f, FacingRotation.Yaw, 0.0f));

	if (FireCooldown <= 0.0f)
	{
		FireCooldown = FMath::Max(Stats.FireInterval, 0.1f);

		Target->TakeDamage(static_cast<float>(Stats.Damage),
			FDamageEvent(), GetController(), this);

		DrawAttackTrace(TargetLocation);
	}
}

ACombatUnit* ACombatUnit::FindNearestEnemy(float MaxRange) const
{
	UWorld* World = GetWorld();
	if (!World || MaxRange <= 0.0f)
	{
		return nullptr;
	}

	ACombatUnit* Best = nullptr;
	float BestDistSq = FMath::Square(MaxRange);
	for (TActorIterator<ACombatUnit> It(World); It; ++It)
	{
		ACombatUnit* Other = *It;
		if (!IsValid(Other) || Other->IsDead() || !IsEnemyOf(Other) || !CanAttackTarget(Other))
		{
			continue;
		}
		const float DistSq = FVector::DistSquared2D(GetActorLocation(), Other->GetActorLocation());
		if (DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Other;
		}
	}
	return Best;
}

void ACombatUnit::SetCurrentHp(int32 InHp)
{
	CurrentHp = FMath::Clamp(InHp, 0, Stats.MaxHp);
	if (CurrentHp <= 0 && !bDead)
	{
		Die();
	}
}

int32 ACombatUnit::Repair(int32 Amount)
{
	if (bDead || Amount <= 0 || CurrentHp >= Stats.MaxHp)
	{
		return 0;
	}
	const int32 Before = CurrentHp;
	CurrentHp = FMath::Min(CurrentHp + Amount, Stats.MaxHp);
	return CurrentHp - Before;
}

void ACombatUnit::SetFactionId(const FString& InFactionId)
{
	FactionId = InFactionId;
	ApplyFactionColor();
}

void ACombatUnit::DrawAttackTrace(const FVector& TargetLocation) const
{
	if (!GetWorld())
	{
		return;
	}

	// 从自身胸口高度画到目标胸口高度，0.1 秒后消失
	const FVector Start = GetActorLocation() + FVector(0.0f, 0.0f, Stats.BodyZOffset + 30.0f);
	const FVector End = TargetLocation + FVector(0.0f, 0.0f, 30.0f);

	DrawDebugLine(GetWorld(), Start, End, FColor::Yellow, false, 0.1f, 0, 3.0f);
}

float ACombatUnit::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const int32 Applied = FMath::RoundToInt(DamageAmount);
	CurrentHp -= Applied;

	UE_LOG(LogTemp, Log, TEXT("[战斗] %s(%s) 受到 %d 伤害 → HP %d/%d"),
		*AssetCode, *FactionId, Applied, FMath::Max(CurrentHp, 0), Stats.MaxHp);

	if (CurrentHp <= 0)
	{
		CurrentHp = 0;
		Die();
	}

	return static_cast<float>(Applied);
}

void ACombatUnit::Die()
{
	if (bDead)
	{
		return;
	}

	bDead = true;
	DeathElapsed = 0.0f;
	ClearAttackTarget();

	UE_LOG(LogTemp, Log, TEXT("[战斗] %s(%s) 被击毁"), *AssetCode, *FactionId);

	// 死了就别再挡视线 / 挡射线，也别再被选中
	SetActorEnableCollision(false);

	// 从玩家控制器与任何瞄准者那里摘掉自己，避免悬挂引用
	for (TActorIterator<ACombatUnit> It(GetWorld()); It; ++It)
	{
		if (ACombatUnit* Other = *It)
		{
			if (Other->AttackTarget.Get() == this)
			{
				Other->ClearAttackTarget();
			}
		}
	}
}
