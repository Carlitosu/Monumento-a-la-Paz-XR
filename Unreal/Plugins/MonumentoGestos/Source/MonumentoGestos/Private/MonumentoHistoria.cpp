#include "MonumentoHistoria.h"
#include "MonumentoExplorar.h"

#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "MonumentoHistoria"

void SMonumentoHistoria::Construct(const FArguments& InArgs)
{
    const FLinearColor Accent(0.32f, 0.85f, 0.94f);
    SetVisibility(TAttribute<EVisibility>::CreateLambda([this]
    {
        return bOpen ? EVisibility::Visible : EVisibility::SelfHitTestInvisible;
    }));

    ChildSlot
    [
        SNew(SOverlay)
        .Visibility(EVisibility::SelfHitTestInvisible)
        + SOverlay::Slot()
        [
            SNew(SBox)
            .Visibility_Lambda([this] { return bOpen ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
            [ SAssignNew(Explore, SMonumentoExplorar) ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(26.0f, 42.0f, 26.0f, 0.0f)
        [
            SNew(SBorder)
            .Visibility_Lambda([this]
            {
                return bOpen || IsExploring() || PlacementHint->GetText().IsEmpty()
                    ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
            })
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.012f, 0.032f, 0.048f, 0.90f))
            .Padding(FMargin(22.0f, 14.0f))
            [
                SAssignNew(PlacementHint, STextBlock)
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 23))
                .AutoWrapText(true)
                .Justification(ETextJustify::Center)
            ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(24.0f, 156.0f, 32.0f, 0.0f)
        [
            SNew(SButton)
            .Visibility_Lambda([this] { return bOpen || !bCanReposition ? EVisibility::Collapsed : EVisibility::Visible; })
            .ContentPadding(FMargin(21.0f, 13.0f)).IsFocusable(false)
            .OnClicked_Lambda([Lighting = InArgs._OnLighting]
            {
                Lighting.ExecuteIfBound();
                return FReply::Handled();
            })
            [
                SNew(STextBlock)
                .Text_Lambda([this]
                {
                    return bNightLighting ? LOCTEXT("ToDay", "Cambiar a día") : LOCTEXT("ToNight", "Cambiar a noche");
                })
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 23))
                .ColorAndOpacity(Accent)
            ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(32.0f, 0.0f, 32.0f, 72.0f)
        [
            SNew(SButton)
            .Visibility_Lambda([this] { return bOpen || !bCanReposition ? EVisibility::Collapsed : EVisibility::Visible; })
            .ContentPadding(FMargin(30.0f, 18.0f))
            .IsFocusable(false)
            .OnClicked_Lambda([Reposition = InArgs._OnReposition]
            {
                Reposition.ExecuteIfBound();
                return FReply::Handled();
            })
            [
                SNew(STextBlock)
                .Text_Lambda([this]
                {
                    return bRepositioning ? LOCTEXT("CancelPlacement", "Cancelar") : LOCTEXT("Reposition", "Reubicar");
                })
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 28))
                .ColorAndOpacity(Accent)
            ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(32.0f, 0.0f, 32.0f, 72.0f)
        [
            SNew(SButton)
            .Visibility_Lambda([this] { return bOpen ? EVisibility::Collapsed : EVisibility::Visible; })
            .ContentPadding(FMargin(30.0f, 18.0f))
            .IsFocusable(false)
            .OnClicked_Lambda([this] { bOpen = true; return FReply::Handled(); })
            [
                SNew(STextBlock).Text(LOCTEXT("Open", "Historia"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 28))
                .ColorAndOpacity(Accent)
            ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(28.0f, 0.0f, 28.0f, 72.0f)
        [
            SNew(SBox)
            .Visibility_Lambda([this] { return bOpen ? EVisibility::Visible : EVisibility::Collapsed; })
            .MaxDesiredWidth(700.0f)
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(0.012f, 0.032f, 0.048f, 0.96f))
                .Padding(24.0f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(STextBlock).Text(LOCTEXT("Title", "Monumento a la Paz"))
                        .Font(FCoreStyle::GetDefaultFontStyle("Bold", 32))
                        .AutoWrapText(true)
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 18.0f)
                    [
                        SNew(STextBlock).Text(LOCTEXT("Location", "Cerro Juana Laínez · Tegucigalpa"))
                        .Font(FCoreStyle::GetDefaultFontStyle("Regular", 23))
                        .ColorAndOpacity(Accent).AutoWrapText(true)
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SBox).MaxDesiredHeight(370.0f)
                        [
                            SNew(SScrollBox)
                            + SScrollBox::Slot().Padding(0.0f, 0.0f, 12.0f, 0.0f)
                            [
                                SNew(STextBlock)
                                .Text(LOCTEXT("History", "El monumento se inauguró en 1948 para conmemorar el fin de la Segunda Guerra Mundial. Fue diseñado por el arquitecto Francisco Prats y construido con materiales hondureños.\n\nEn 2011, la alcaldía lo reconoció como símbolo de la identidad capitalina. En 2026, el Congreso lo declaró Monumento Nacional. En el cerro también se realizan actos de honor a la bandera de Honduras."))
                                .Font(FCoreStyle::GetDefaultFontStyle("Regular", 24))
                                .AutoWrapText(true)
                            ]
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 16.0f, 0.0f, 18.0f)
                    [
                        SNew(STextBlock).Text(LOCTEXT("Sources", "Fuentes: La Gaceta, decreto 205-2026 · Secretaría de Defensa Nacional"))
                        .Font(FCoreStyle::GetDefaultFontStyle("Regular", 17))
                        .ColorAndOpacity(FLinearColor(0.70f, 0.78f, 0.83f)).AutoWrapText(true)
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
                    [
                        SNew(SButton)
                        .ContentPadding(FMargin(24.0f, 14.0f))
                        .IsFocusable(false)
                        .OnClicked_Lambda([this] { bOpen = false; return FReply::Handled(); })
                        [
                            SNew(STextBlock).Text(LOCTEXT("Close", "Cerrar"))
                            .Font(FCoreStyle::GetDefaultFontStyle("Bold", 24))
                            .ColorAndOpacity(Accent)
                        ]
                    ]
                ]
            ]
        ]
    ];
}

bool SMonumentoHistoria::IsExploring() const
{
    return Explore.IsValid() && Explore->IsExploring();
}

void SMonumentoHistoria::UpdateExplorePoints(const APlayerController& Controller, const UStaticMeshComponent* Mesh)
{
    Explore->UpdatePoints(Controller, Mesh);
}

void SMonumentoHistoria::SetPlacementHint(const FText& Hint)
{
    if (!PlacementHint->GetText().EqualTo(Hint))
    {
        PlacementHint->SetText(Hint);
    }
}

void SMonumentoHistoria::SetRepositionState(bool bAvailable, bool bActive)
{
    if (bCanReposition != bAvailable || bRepositioning != bActive)
    {
        bCanReposition = bAvailable;
        bRepositioning = bActive;
        Invalidate(EInvalidateWidgetReason::Layout | EInvalidateWidgetReason::Visibility);
    }
}

FReply SMonumentoHistoria::OnTouchStarted(const FGeometry&, const FPointerEvent&)
{
    return bOpen ? FReply::Handled() : FReply::Unhandled();
}

FReply SMonumentoHistoria::OnTouchMoved(const FGeometry&, const FPointerEvent&)
{
    return bOpen ? FReply::Handled() : FReply::Unhandled();
}

FReply SMonumentoHistoria::OnTouchEnded(const FGeometry&, const FPointerEvent&)
{
    return bOpen ? FReply::Handled() : FReply::Unhandled();
}

#undef LOCTEXT_NAMESPACE
