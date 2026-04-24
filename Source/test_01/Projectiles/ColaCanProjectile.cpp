// Copyright Epic Games, Inc. All Rights Reserved.

#include "ColaCanProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicsEngine/RadialForceComponent.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/KismetSystemLibrary.h"
#include "../Destructibles/IDamageableObject.h"
#include "../Enemies/BaseEnemy.h"
#include "../Interactables/Checkpoint.h"
#include "../Interactables/GoalTrigger.h"

AColaCanProjectile::AColaCanProjectile()
{
    PrimaryActorTick.bCanEverTick = true;

    CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
    RootComponent = CollisionSphere;
    CollisionSphere->InitSphereRadius(15.0f);
    CollisionSphere->SetCollisionProfileName(TEXT("PhysicsActor"));  // 使用物理Actor配置
    CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    CollisionSphere->SetCollisionObjectType(ECC_PhysicsBody);  // 物理物体类型
    CollisionSphere->SetCollisionResponseToAllChannels(ECR_Block);
    CollisionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    CollisionSphere->SetSimulatePhysics(true);  // 启用物理模拟，让摩擦力和重力生效
    CollisionSphere->SetEnableGravity(true);    // 启用重力
    CollisionSphere->SetGenerateOverlapEvents(true);
    CollisionSphere->OnComponentHit.AddDynamic(this, &AColaCanProjectile::OnHit);
    CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AColaCanProjectile::OnOverlapBegin);
    
    // 设置物理材质属性以增加摩擦力
    CollisionSphere->SetPhysMaterialOverride(nullptr);  // 使用默认物理材质
    CollisionSphere->BodyInstance.bOverrideMass = true;
    CollisionSphere->BodyInstance.SetMassOverride(1.0f);  // 设置质量为1kg
    CollisionSphere->BodyInstance.LinearDamping = 0.5f;   // 线性阻尼（空气阻力）
    CollisionSphere->BodyInstance.AngularDamping = 0.5f;  // 角阻尼（旋转阻力）

    CanMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CanMesh"));
    CanMesh->SetupAttachment(RootComponent);
    CanMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CanMesh->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.8f));

    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
    ProjectileMovement->UpdatedComponent = CollisionSphere;
    ProjectileMovement->InitialSpeed = 2000.0f;  // 使用硬编码默认值
    ProjectileMovement->MaxSpeed = 3000.0f;
    ProjectileMovement->bRotationFollowsVelocity = true;
    ProjectileMovement->bShouldBounce = true;
    ProjectileMovement->Bounciness = 0.3f;
    ProjectileMovement->Friction = 0.2f;
    ProjectileMovement->ProjectileGravityScale = 1.0f;

    // 不在构造函数设置InitialLifeSpan，在BeginPlay中设置
}

void AColaCanProjectile::BeginPlay()
{
    Super::BeginPlay();

    // 在BeginPlay中应用配置（此时Config已初始化）
    ProjectileMovement->InitialSpeed = Config.InitialSpeed;
    ProjectileMovement->MaxSpeed = Config.MaxSpeed;
    
    // 注意：速度在FireInDirection中设置，这里不设置
    
    // 不设置生命周期，让可乐罐一直存在直到速度为0后5秒
    // SetLifeSpan(Config.LifeSpan);
    
    UE_LOG(LogTemp, Log, TEXT("ColaCan spawned at %s, waiting for FireInDirection"), *GetActorLocation().ToString());

    if (LaunchSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), LaunchSound, GetActorLocation());
    }

    if (TrailEffect)
    {
        ActiveTrailEffect = UGameplayStatics::SpawnEmitterAttached(
            TrailEffect,
            RootComponent,
            NAME_None,
            FVector::ZeroVector,
            FRotator::ZeroRotator,
            EAttachLocation::KeepRelativeOffset
        );
    }
}

void AColaCanProjectile::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // 检查速度，当速度接近0时开始计时
    // 优先使用物理组件的速度
    FVector CurrentVelocity = FVector::ZeroVector;
    if (CollisionSphere && CollisionSphere->IsSimulatingPhysics())
    {
        CurrentVelocity = CollisionSphere->GetPhysicsLinearVelocity();
    }
    else if (ProjectileMovement)
    {
        CurrentVelocity = ProjectileMovement->Velocity;
    }
    
    float CurrentSpeed = CurrentVelocity.Size();
    
    // 速度小于阈值，开始停留计时
    if (CurrentSpeed < 10.0f && !bHasExploded)
    {
        StopTime += DeltaTime;
        
        // 停留5秒后销毁
        if (StopTime >= 5.0f)
        {
            UE_LOG(LogTemp, Log, TEXT("ColaCan stopped for 5 seconds, destroying..."));
            Destroy();
        }
    }
    else
    {
        // 还在运动，重置计时
        StopTime = 0.0f;
    }
    
    // 物理模拟模式下，手动检测碰撞（因为OnHit可能不触发）
    if (CollisionSphere && CollisionSphere->IsSimulatingPhysics() && !bHasExploded)
    {
        CheckPhysicsCollision();
    }
}

void AColaCanProjectile::CheckPhysicsCollision()
{
    // 获取当前位置
    FVector CurrentLocation = GetActorLocation();
    float Radius = CollisionSphere->GetScaledSphereRadius();
    
    // 进行重叠检测，查找可破坏物体和敌人
    TArray<AActor*> OverlappingActors;
    TArray<UPrimitiveComponent*> OverlappingComponents;
    
    // 使用简单的球形碰撞检测
    UKismetSystemLibrary::SphereOverlapActors(
        GetWorld(),
        CurrentLocation,
        Radius + 10.0f,  // 稍微扩大检测范围
        TArray<TEnumAsByte<EObjectTypeQuery>>(),
        AActor::StaticClass(),
        TArray<AActor*>{this, GetOwner()},
        OverlappingActors
    );
    
    for (AActor* OtherActor : OverlappingActors)
    {
        if (!OtherActor)
        {
            continue;
        }
        
        // 忽略重生点、玩家起始点和终点
        if (OtherActor->IsA(ACheckpoint::StaticClass()) || 
            OtherActor->IsA(APlayerStart::StaticClass()) ||
            OtherActor->IsA(AGoalTrigger::StaticClass()))
        {
            continue;
        }
        
        // 检查是否是敌人或可破坏物体
        bool bShouldExplode = false;
        
        ABaseEnemy* Enemy = Cast<ABaseEnemy>(OtherActor);
        if (Enemy)
        {
            bShouldExplode = true;
        }
        
        if (OtherActor->GetClass()->ImplementsInterface(UIDamageableObject::StaticClass()))
        {
            bShouldExplode = true;
        }
        
        if (bShouldExplode && Config.bExplodeOnImpact)
        {
            UE_LOG(LogTemp, Log, TEXT("ColaCan physics collision with %s, exploding!"), *OtherActor->GetName());
            Explode();
            return;
        }
    }
}

void AColaCanProjectile::FireInDirection(const FVector& ShootDirection)
{
    LaunchDirection = ShootDirection.GetSafeNormal();
    
    // 使用物理系统发射 - 添加冲量
    if (CollisionSphere && CollisionSphere->IsSimulatingPhysics())
    {
        // 先唤醒物理体
        CollisionSphere->WakeRigidBody();
        
        // 计算冲量 (F = ma, Impulse = mv)
        float Mass = CollisionSphere->GetMass();
        FVector Impulse = LaunchDirection * Config.InitialSpeed * Mass;
        
        // 在中心位置添加冲量
        CollisionSphere->AddImpulse(Impulse, NAME_None, true);
        
        UE_LOG(LogTemp, Log, TEXT("FireInDirection: %s, Impulse: %s, Mass: %.2f"), 
            *LaunchDirection.ToString(), 
            *Impulse.ToString(),
            Mass);
    }
    else if (ProjectileMovement)
    {
        // 备用方案：使用ProjectileMovement
        ProjectileMovement->Velocity = LaunchDirection * Config.InitialSpeed;
        UE_LOG(LogTemp, Log, TEXT("FireInDirection (ProjectileMovement): %s, Velocity: %s"), 
            *LaunchDirection.ToString(), 
            *ProjectileMovement->Velocity.ToString());
    }
}

void AColaCanProjectile::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
    if (!OtherActor || OtherActor == this || OtherActor == GetOwner())
    {
        return;
    }

    // 忽略重生点、玩家起始点和终点
    if (OtherActor->IsA(ACheckpoint::StaticClass()) || 
        OtherActor->IsA(APlayerStart::StaticClass()) ||
        OtherActor->IsA(AGoalTrigger::StaticClass()))
    {
        return;
    }

    // 只对敌人或可破坏物体造成伤害，地面和墙壁只反弹
    bool bShouldDamage = false;
    
    // 检查是否是敌人
    ABaseEnemy* Enemy = Cast<ABaseEnemy>(OtherActor);
    if (Enemy)
    {
        bShouldDamage = true;
    }
    
    // 检查是否实现了可破坏接口
    if (OtherActor->GetClass()->ImplementsInterface(UIDamageableObject::StaticClass()))
    {
        bShouldDamage = true;
    }
    
    // 只对需要伤害的目标造成伤害，其他情况只反弹
    if (bShouldDamage && Config.bExplodeOnImpact)
    {
        Explode();
    }
    // 否则让ProjectileMovement处理反弹（bShouldBounce = true）
}

void AColaCanProjectile::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (!OtherActor || OtherActor == this || OtherActor == GetOwner())
    {
        return;
    }

    // 忽略重生点、玩家起始点和终点
    if (OtherActor->IsA(ACheckpoint::StaticClass()) || 
        OtherActor->IsA(APlayerStart::StaticClass()) ||
        OtherActor->IsA(AGoalTrigger::StaticClass()))
    {
        return;
    }

    if (Config.bExplodeOnImpact)
    {
        Explode();
    }
}

void AColaCanProjectile::Explode()
{
    if (bHasExploded)
    {
        return;
    }

    bHasExploded = true;

    ApplyDamageAndPhysics();

    SpawnExplosionEffect();
    PlayExplosionSound();

    DestroyProjectile();
}

void AColaCanProjectile::ApplyDamageAndPhysics()
{
    FVector ExplosionLocation = GetActorLocation();

    TArray<FHitResult> HitResults;
    FCollisionShape CollisionShape = FCollisionShape::MakeSphere(Config.ExplosionRadius);

    bool bHit = GetWorld()->SweepMultiByChannel(
        HitResults,
        ExplosionLocation,
        ExplosionLocation,
        FQuat::Identity,
        ECC_GameTraceChannel1,
        CollisionShape
    );

    TSet<AActor*> ProcessedActors;

    for (const FHitResult& Hit : HitResults)
    {
        AActor* HitActor = Hit.GetActor();
        if (!HitActor || ProcessedActors.Contains(HitActor))
        {
            continue;
        }

        ProcessedActors.Add(HitActor);

        if (HitActor->GetClass()->ImplementsInterface(UIDamageableObject::StaticClass()))
        {
            IIDamageableObject::Execute_OnDestroyed(HitActor, this, Config.Damage);
        }

        ABaseEnemy* Enemy = Cast<ABaseEnemy>(HitActor);
        if (Enemy)
        {
            Enemy->TakeDamage(Config.Damage, FDamageEvent(), GetInstigatorController(), this);
        }

        UPrimitiveComponent* PrimComp = Cast<UPrimitiveComponent>(HitActor->GetRootComponent());
        if (PrimComp && PrimComp->IsSimulatingPhysics())
        {
            FVector Direction = (HitActor->GetActorLocation() - ExplosionLocation).GetSafeNormal();
            float Distance = FVector::Dist(HitActor->GetActorLocation(), ExplosionLocation);
            float ForceMultiplier = 1.0f - FMath::Clamp(Distance / Config.ExplosionRadius, 0.0f, 1.0f);
            FVector Force = Direction * Config.ExplosionForce * ForceMultiplier;

            PrimComp->AddImpulse(Force, NAME_None, true);
        }
    }

}

void AColaCanProjectile::SpawnExplosionEffect()
{
    if (ExplosionEffect)
    {
        UGameplayStatics::SpawnEmitterAtLocation(
            GetWorld(),
            ExplosionEffect,
            GetActorLocation(),
            FRotator::ZeroRotator,
            FVector(Config.ExplosionRadius / 100.0f)
        );
    }
}

void AColaCanProjectile::PlayExplosionSound()
{
    if (ExplosionSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), ExplosionSound, GetActorLocation());
    }
}

void AColaCanProjectile::DestroyProjectile()
{
    if (ActiveTrailEffect)
    {
        ActiveTrailEffect->DeactivateSystem();
    }

    Destroy();
}
