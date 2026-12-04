#include "MonumentoIluminacion.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

void FMonumentoIluminacion::BindWorld(UWorld* World)
{
    bNight = false;
    ApplyLighting();
    UpdateMesh(nullptr);
    KeyLight.Reset();
    SkyLight.Reset();

    if (!World)
    {
        return;
    }
    for (TActorIterator<ADirectionalLight> It(World); It; ++It)
    {
        UDirectionalLightComponent* Light = It->FindComponentByClass<UDirectionalLightComponent>();
        if (Light && Light->Mobility == EComponentMobility::Movable)
        {
            KeyLight = Light;
            DayKeyIntensity = Light->Intensity;
            DayKeyColor = Light->GetLightColor();
            break;
        }
    }
    for (TActorIterator<ASkyLight> It(World); It; ++It)
    {
        USkyLightComponent* Light = It->GetLightComponent();
        if (Light && Light->Mobility == EComponentMobility::Movable)
        {
            SkyLight = Light;
            DaySkyIntensity = Light->Intensity;
            DaySkyColor = Light->GetLightColor();
            break;
        }
    }
}

void FMonumentoIluminacion::UpdateMesh(UStaticMeshComponent* Mesh)
{
    if (ActiveMesh.Get() != Mesh || (ActiveMesh.IsStale() && !Mesh))
    {
        for (const auto& Light : LampLights)
        {
            if (Light.IsValid())
            {
                Light->DestroyComponent();
            }
        }
        LampLights.Reset();
        LampMaterial.Reset();
        ActiveMesh = Mesh;
        if (bNight && Mesh)
        {
            CreateLampLights();
        }
    }

    if (bNight && Mesh)
    {
        const float Scale = Mesh->GetComponentScale().GetAbsMax();
        if (!FMath::IsNearlyEqual(Scale, LampScale))
        {
            LampScale = Scale;
            for (const auto& Light : LampLights)
            {
                if (Light.IsValid())
                {
                    Light->SetAttenuationRadius(7.0f * LampScale);
                }
            }
        }
    }
}

void FMonumentoIluminacion::CreateLampLights()
{
    UStaticMeshComponent* Mesh = ActiveMesh.Get();
    if (!Mesh || LampLights.Num() > 0)
    {
        return;
    }
    for (int32 Index = 0; Index < Mesh->GetNumMaterials(); ++Index)
    {
        const UMaterialInterface* Material = Mesh->GetMaterial(Index);
        if (Material && Material->GetFName() == TEXT("M_FarolDiaNoche"))
        {
            LampMaterial = Mesh->CreateDynamicMaterialInstance(Index);
            break;
        }
    }
    AActor* Owner = Mesh->GetOwner();
    LampScale = Mesh->GetComponentScale().GetAbsMax();
    for (const UStaticMeshSocket* Socket : Mesh->GetStaticMesh()->GetSocketsByTag(TEXT("Farol")))
    {
        UPointLightComponent* Point = NewObject<UPointLightComponent>(Owner);
        Owner->AddInstanceComponent(Point);
        Point->SetupAttachment(Mesh, Socket->SocketName);
        Point->SetMobility(EComponentMobility::Movable);
        Point->SetCastShadows(false);
        Point->SetUseInverseSquaredFalloff(false);
        Point->SetLightFalloffExponent(2.4f);
        Point->SetLightColor(FLinearColor(1.0f, 0.37f, 0.085f));
        Point->SetIntensity(4.0f);
        Point->SetAttenuationRadius(7.0f * LampScale);
        Point->RegisterComponent();
        LampLights.Add(Point);
    }
    if (LampMaterial.IsValid())
    {
        LampMaterial->SetScalarParameterValue(TEXT("BrilloNocturno"), 2.8f);
    }
}

void FMonumentoIluminacion::ApplyLighting()
{
    if (KeyLight.IsValid())
    {
        KeyLight->SetIntensity(bNight ? DayKeyIntensity * 0.28f : DayKeyIntensity);
        KeyLight->SetLightColor(bNight ? FLinearColor(0.16f, 0.43f, 1.0f) : DayKeyColor);
    }
    if (SkyLight.IsValid())
    {
        SkyLight->SetIntensity(bNight ? DaySkyIntensity * 0.33f : DaySkyIntensity);
        SkyLight->SetLightColor(bNight ? FLinearColor(0.27f, 0.47f, 1.0f) : DaySkyColor);
    }
    for (const auto& Light : LampLights)
    {
        if (Light.IsValid())
        {
            Light->SetVisibility(bNight);
        }
    }
    if (LampMaterial.IsValid())
    {
        LampMaterial->SetScalarParameterValue(TEXT("BrilloNocturno"), bNight ? 2.8f : 0.0f);
    }
}

void FMonumentoIluminacion::Toggle()
{
    if (!ActiveMesh.IsValid())
    {
        return;
    }
    bNight = !bNight;
    if (bNight)
    {
        CreateLampLights();
    }
    ApplyLighting();
    UE_LOG(LogTemp, Display, TEXT("Monumento AR: iluminación %s, luces %d"),
        bNight ? TEXT("noche") : TEXT("día"), LampLights.Num());
}
