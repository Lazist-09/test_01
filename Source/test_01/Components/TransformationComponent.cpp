// Copyright Epic Games, Inc. All Rights Reserved.

#include "TransformationComponent.h"
#include "TimerManager.h"
#include "Sound/SoundBase.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "Kismet/GameplayStatics.h"

UTransformationComponent::UTransformationComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UTransformationComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UTransformationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (bIsTransformed && RemainingTime > 0.0f)
    {
        RemainingTime -= DeltaTime;
        if (RemainingTime <= 0.0f && bAutoRevert)
        {
            RevertTransformation();
        }
    }

    if (bIsOnCooldown && CooldownRemaining > 0.0f)
    {
        CooldownRemaining -= DeltaTime;
        if (CooldownRemaining <= 0.0f)
        {
            bIsOnCooldown = false;
        }
    }
}

void UTransformationComponent::StartTransformation()
{
    if (!CanTransform())
    {
        return;
    }

    bIsTransformed = true;
    RemainingTime = TransformationDuration;

    PlayTransformEffects();

    OnTransformationComplete.Broadcast();

    if (bAutoRevert && TransformationDuration > 0.0f)
    {
        GetWorld()->GetTimerManager().SetTimer(
            TransformationTimerHandle,
            this,
            &UTransformationComponent::OnTransformationTimerComplete,
            TransformationDuration,
            false
        );
    }
}

void UTransformationComponent::RevertTransformation()
{
    if (!bIsTransformed)
    {
        return;
    }

    bIsTransformed = false;
    bIsOnCooldown = true;
    CooldownRemaining = TransformationCooldown;
    RemainingTime = 0.0f;

    PlayRevertEffects();

    OnRevertComplete.Broadcast();

    GetWorld()->GetTimerManager().ClearTimer(TransformationTimerHandle);
}

bool UTransformationComponent::CanTransform() const
{
    return !bIsTransformed && !bIsOnCooldown;
}

void UTransformationComponent::OnTransformationTimerComplete()
{
    if (bAutoRevert)
    {
        RevertTransformation();
    }
}

void UTransformationComponent::OnCooldownTimerComplete()
{
    bIsOnCooldown = false;
}

void UTransformationComponent::PlayTransformEffects()
{
    if (GetOwner())
    {
        if (TransformSound)
        {
            UGameplayStatics::PlaySoundAtLocation(GetWorld(), TransformSound, GetOwner()->GetActorLocation());
        }

        if (TransformEffect)
        {
            UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), TransformEffect, GetOwner()->GetActorTransform());
        }
    }
}

void UTransformationComponent::PlayRevertEffects()
{
    if (GetOwner())
    {
        if (RevertSound)
        {
            UGameplayStatics::PlaySoundAtLocation(GetWorld(), RevertSound, GetOwner()->GetActorLocation());
        }

        if (RevertEffect)
        {
            UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), RevertEffect, GetOwner()->GetActorTransform());
        }
    }
}
