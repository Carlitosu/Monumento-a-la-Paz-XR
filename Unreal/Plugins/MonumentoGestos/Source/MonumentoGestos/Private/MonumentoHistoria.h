#pragma once

#include "Widgets/SCompoundWidget.h"

class SMonumentoHistoria final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SMonumentoHistoria) {}
        SLATE_EVENT(FSimpleDelegate, OnReposition)
        SLATE_EVENT(FSimpleDelegate, OnLighting)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    bool IsOpen() const { return bOpen; }
    bool IsExploring() const;
    void SetPlacementHint(const FText& Hint);
    void SetRepositionState(bool bAvailable, bool bActive);
    void SetNightLighting(bool bNight) { bNightLighting = bNight; }
    void UpdateExplorePoints(const class APlayerController& Controller, const class UStaticMeshComponent* Mesh);

    FReply OnTouchStarted(const FGeometry&, const FPointerEvent&) override;
    FReply OnTouchMoved(const FGeometry&, const FPointerEvent&) override;
    FReply OnTouchEnded(const FGeometry&, const FPointerEvent&) override;

private:
    bool bOpen = false;
    bool bCanReposition = false;
    bool bRepositioning = false;
    bool bNightLighting = false;
    TSharedPtr<class STextBlock> PlacementHint;
    TSharedPtr<class SMonumentoExplorar> Explore;
};
