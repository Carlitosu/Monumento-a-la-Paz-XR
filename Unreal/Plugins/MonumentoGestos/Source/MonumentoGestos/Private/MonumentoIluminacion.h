#pragma once

#include "CoreMinimal.h"

class UDirectionalLightComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USkyLightComponent;
class UStaticMeshComponent;
class UWorld;

class FMonumentoIluminacion
{
public:
    void BindWorld(UWorld* World);
    void UpdateMesh(UStaticMeshComponent* Mesh);
    void Toggle();
    bool IsNight() const { return bNight; }

private:
    void ApplyLighting();
    void CreateLampLights();

    TWeakObjectPtr<UDirectionalLightComponent> KeyLight;
    TWeakObjectPtr<USkyLightComponent> SkyLight;
    TWeakObjectPtr<UStaticMeshComponent> ActiveMesh;
    TWeakObjectPtr<UMaterialInstanceDynamic> LampMaterial;
    TArray<TWeakObjectPtr<UPointLightComponent>, TInlineAllocator<4>> LampLights;
    FLinearColor DayKeyColor = FLinearColor::White;
    FLinearColor DaySkyColor = FLinearColor::White;
    float DayKeyIntensity = 0;
    float DaySkyIntensity = 0;
    float LampScale = 1;
    bool bNight = false;
};
