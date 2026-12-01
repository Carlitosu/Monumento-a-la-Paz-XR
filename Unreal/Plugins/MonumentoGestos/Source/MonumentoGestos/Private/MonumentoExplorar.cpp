#include "MonumentoExplorar.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "MonumentoExplorar"

namespace
{
    const FLinearColor Accent(0.32f, 0.85f, 0.94f);
    const FLinearColor PanelColor(0.012f, 0.032f, 0.048f, 0.96f);
    const FVector2D MarkerSize(134.0, 51.0);

    struct FPointOfInterest
    {
        FText Title;
        FText Description;
        const TCHAR* Preview;
    };

    const FPointOfInterest& PointAt(int32 Index)
    {
        static const FPointOfInterest Points[] = {
            {LOCTEXT("FlagTitle", "Bandera"),
             LOCTEXT("FlagDetail", "La bandera de Honduras tiene cinco estrellas en la franja blanca. Rodea la maqueta para verlas por ambos lados mientras la tela ondea."),
             nullptr},
            {LOCTEXT("RingsTitle", "Anillos"),
             LOCTEXT("RingsDetail", "Los dos anillos se apoyan sobre las columnas. En el detalle se ven la abertura central y los bordes biselados."),
             TEXT("/Game/Explorar/T_Anillos.T_Anillos")},
            {LOCTEXT("SquareTitle", "Plaza"),
             LOCTEXT("SquareDetail", "En la vista superior de la maqueta se aprecian los bancos, las jardineras y los senderos alrededor del monumento."),
             TEXT("/Game/Explorar/T_Plaza.T_Plaza")},
        };
        return Points[Index];
    }
}

void SMonumentoExplorar::Construct(const FArguments&)
{
    PreviewBrush.DrawAs = ESlateBrushDrawType::Image;
    PreviewBrush.ImageSize = FVector2D(400, 225);

    const TSharedRef<SCanvas> Canvas = SNew(SCanvas);
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Points); ++Index)
    {
        Canvas->AddSlot()
        .Position_Lambda([this, Index] { return CanvasPosition(Index); })
        .Size(MarkerSize)
        .HAlign(HAlign_Center).VAlign(VAlign_Center)
        [
            SNew(SButton)
            .Visibility_Lambda([this, Index]
            {
                return bExploring && bPointOnScreen[Index] ? EVisibility::Visible : EVisibility::Collapsed;
            })
            .ButtonColorAndOpacity_Lambda([this, Index]
            {
                return FSlateColor(Selected == Index ? FLinearColor(0.12f, 0.55f, 0.63f) : FLinearColor::White);
            })
            .HAlign(HAlign_Center).VAlign(VAlign_Center)
            .IsFocusable(false)
            .OnClicked_Lambda([this, Index] { SelectPoint(Index); return FReply::Handled(); })
            [
                SNew(STextBlock).Text(PointAt(Index).Title)
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 23))
                .ColorAndOpacity(Accent)
            ]
        ];
    }

    SetVisibility(EVisibility::SelfHitTestInvisible);
    ChildSlot
    [
        SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
        + SOverlay::Slot()[Canvas]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(28, 0, 28, 152)
        [
            SNew(SBorder)
            .Visibility_Lambda([this] { return bExploring && Selected != INDEX_NONE ? EVisibility::Visible : EVisibility::Collapsed; })
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(PanelColor).Padding(18)
            [
                SNew(SBox).MaxDesiredWidth(448)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                        [
                            SNew(STextBlock)
                            .Text_Lambda([this] { return Selected == INDEX_NONE ? FText::GetEmpty() : PointAt(Selected).Title; })
                            .Font(FCoreStyle::GetDefaultFontStyle("Bold", 28)).ColorAndOpacity(Accent)
                        ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            SNew(SButton).IsFocusable(false).ContentPadding(FMargin(14, 8))
                            .OnClicked_Lambda([this] { SelectPoint(INDEX_NONE); return FReply::Handled(); })
                            [
                                SNew(STextBlock).Text(LOCTEXT("Close", "Cerrar"))
                                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).ColorAndOpacity(Accent)
                            ]
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 10, 0, 0)
                    [
                        SNew(SImage).Image(&PreviewBrush)
                        .Visibility_Lambda([this] { return PreviewTexture.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
                    [
                        SNew(STextBlock)
                        .Text_Lambda([this] { return Selected == INDEX_NONE ? FText::GetEmpty() : PointAt(Selected).Description; })
                        .Font(FCoreStyle::GetDefaultFontStyle("Regular", 22)).AutoWrapText(true)
                    ]
                ]
            ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 72)
        [
            SNew(SButton)
            .Visibility_Lambda([this] { return bAvailable ? EVisibility::Visible : EVisibility::Collapsed; })
            .ContentPadding(FMargin(25, 18)).IsFocusable(false)
            .OnClicked_Lambda([this]
            {
                bExploring = !bExploring;
                SelectPoint(INDEX_NONE);
                return FReply::Handled();
            })
            [
                SNew(STextBlock)
                .Text_Lambda([this] { return bExploring ? LOCTEXT("Exit", "Salir") : LOCTEXT("Explore", "Explorar"); })
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 28)).ColorAndOpacity(Accent)
            ]
        ]
    ];
}

void SMonumentoExplorar::SelectPoint(int32 Index)
{
    Selected = Index;
    const TCHAR* Preview = Index == INDEX_NONE ? nullptr : PointAt(Index).Preview;
    PreviewTexture.Reset(Preview ? LoadObject<UTexture2D>(nullptr, Preview) : nullptr);
    PreviewBrush.SetResourceObject(PreviewTexture.Get());
    Invalidate(EInvalidateWidgetReason::Layout | EInvalidateWidgetReason::Paint);
    if (Index != INDEX_NONE)
    {
        UE_LOG(LogTemp, Display, TEXT("Monumento AR: Explorar %s; vista %s"), *PointAt(Index).Title.ToString(),
            PreviewTexture.IsValid() ? TEXT("cargada") : TEXT("sin imagen"));
    }
}

FVector2D SMonumentoExplorar::CanvasPosition(int32 Index) const
{
    const FVector2D Size = GetCachedGeometry().GetLocalSize();
    const FVector2D Position = Points[Index] * Size;
    return FVector2D(
        FMath::Clamp(Position.X, MarkerSize.X / 2, FMath::Max(MarkerSize.X / 2, Size.X - MarkerSize.X / 2)),
        FMath::Clamp(Position.Y, MarkerSize.Y / 2, FMath::Max(MarkerSize.Y / 2, Size.Y - 140.0)));
}

void SMonumentoExplorar::UpdatePoints(const APlayerController& Controller, const UStaticMeshComponent* Mesh)
{
    if (bAvailable != (Mesh != nullptr))
    {
        bAvailable = Mesh != nullptr;
        if (!bAvailable)
        {
            bExploring = false;
            SelectPoint(INDEX_NONE);
        }
        Invalidate(EInvalidateWidgetReason::Layout | EInvalidateWidgetReason::Visibility);
    }
    if (!bExploring || !Mesh)
    {
        return;
    }

    int32 Width = 0, Height = 0;
    Controller.GetViewportSize(Width, Height);
    const FTransform Transform = Mesh->GetComponentTransform();
    FVector Eye;
    FRotator ViewRotation;
    Controller.GetPlayerViewPoint(Eye, ViewRotation);
    const FVector LocalEye = Transform.InverseTransformPosition(Eye);
    const FVector2D NearEdge = FVector2D(LocalEye.X, LocalEye.Y).GetSafeNormal();

    // The model is 30 cm across. Put the ring and plaza points on their visible rims.
    const FVector Anchors[] = {
        FVector(0.0, 0.0, 30.3),
        FVector(NearEdge.X * 7.2, NearEdge.Y * 7.2, 16.5),
        FVector(NearEdge.X * 12.1, NearEdge.Y * 12.1, 1.2),
    };
    static_assert(UE_ARRAY_COUNT(Anchors) == UE_ARRAY_COUNT(Points));
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Points); ++Index)
    {
        FVector2D Screen;
        bPointOnScreen[Index] = Width > 0 && Height > 0 &&
            Controller.ProjectWorldLocationToScreen(Transform.TransformPosition(Anchors[Index]), Screen) &&
            Screen.X >= 0 && Screen.X < Width && Screen.Y >= 0 && Screen.Y < Height;
        if (bPointOnScreen[Index])
        {
            Points[Index] = FVector2D(Screen.X / Width, Screen.Y / Height);
        }
    }
}

#undef LOCTEXT_NAMESPACE
