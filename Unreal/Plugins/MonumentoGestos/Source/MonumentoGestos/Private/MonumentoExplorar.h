#pragma once

#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class APlayerController;
class UStaticMeshComponent;

class SMonumentoExplorar final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SMonumentoExplorar) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    void UpdatePoints(const APlayerController& Controller, const UStaticMeshComponent* Mesh);
    bool IsExploring() const { return bExploring; }

private:
    void SelectPoint(int32 Index);
    FVector2D CanvasPosition(int32 Index) const;

    FVector2D Points[3]{};
    bool bPointOnScreen[3]{};
    bool bAvailable = false;
    bool bExploring = false;
    int32 Selected = INDEX_NONE;
    TStrongObjectPtr<UTexture2D> PreviewTexture;
    FSlateBrush PreviewBrush;
};
