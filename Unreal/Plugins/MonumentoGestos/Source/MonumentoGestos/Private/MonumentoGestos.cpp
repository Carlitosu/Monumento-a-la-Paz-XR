#include "ARBlueprintLibrary.h"
#include "ARTraceResult.h"
#include "ARTrackable.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Modules/ModuleManager.h"
#include "MonumentoHistoria.h"
#include "MonumentoIluminacion.h"

#define LOCTEXT_NAMESPACE "MonumentoColocacion"

class FMonumentoGestos final : public IModuleInterface
{
public:
    void StartupModule() override
    {
        TickHandle = FWorldDelegates::OnWorldPostActorTick.AddRaw(this, &FMonumentoGestos::Update);
    }

    void ShutdownModule() override
    {
        FWorldDelegates::OnWorldPostActorTick.Remove(TickHandle);
        UnbindPlacementInput();
        Lighting.BindWorld(nullptr);
        if (Viewport.IsValid() && History.IsValid())
        {
            Viewport->RemoveViewportWidgetContent(History.ToSharedRef());
        }
        History.Reset();
    }

private:
    FDelegateHandle TickHandle;
    TWeakObjectPtr<UWorld> ActiveWorld;
    TWeakObjectPtr<AStaticMeshActor> Monument;
    TWeakObjectPtr<APlayerController> InputController;
    TWeakObjectPtr<UInputComponent> PlacementInput;
    TWeakObjectPtr<UClass> MonumentClass;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TSharedPtr<SMonumentoHistoria> History;
    FMonumentoIluminacion Lighting;
    FVector2D PreviousSeparation = FVector2D::ZeroVector;
    FVector2D TouchStart = FVector2D::ZeroVector;
    TOptional<FVector2D> PlacementPoint;
    double TouchStartedAt = 0.0;
    double PlacementDeadline = 0.0;
    double EstimateAfter = 0.0;
    double NextPlacementAttempt = 0.0;
    bool bWaitingForTap = false;
    bool bPlacementMissed = false;
    bool bApproximatePlacement = false;
    bool bRepositionRequested = false;
    bool bTrackingGesture = false;

    static UStaticMeshComponent* FindVisibleMesh(AStaticMeshActor* Actor)
    {
        TInlineComponentArray<UStaticMeshComponent*> Meshes(Actor);
        for (UStaticMeshComponent* Mesh : Meshes)
        {
            if (Mesh != Actor->GetRootComponent() && Mesh->GetStaticMesh())
            {
                return Mesh;
            }
        }
        return nullptr;
    }

    void ToggleReposition()
    {
        bRepositionRequested = Monument.IsValid() && !bRepositionRequested;
        PlacementPoint.Reset();
        bWaitingForTap = false;
        bPlacementMissed = false;
        bTrackingGesture = false;
    }

    void UnbindPlacementInput()
    {
        if (InputController.IsValid() && PlacementInput.IsValid())
        {
            InputController->PopInputComponent(PlacementInput.Get());
        }
        PlacementInput.Reset();
        InputController.Reset();
    }

    void BindPlacementInput(APlayerController* Controller)
    {
        UnbindPlacementInput();
        InputController = Controller;
        UInputComponent* Component = NewObject<UInputComponent>(Controller);
        Component->Priority = 1;
        Component->RegisterComponent();
        PlacementInput = Component;

        FInputTouchBinding Pressed(IE_Pressed);
        Pressed.TouchDelegate.GetDelegateForManualSet().BindRaw(this, &FMonumentoGestos::OnPlacementPressed);
        Component->TouchBindings.Add(MoveTemp(Pressed));

        FInputTouchBinding Released(IE_Released);
        Released.TouchDelegate.GetDelegateForManualSet().BindRaw(this, &FMonumentoGestos::OnPlacementReleased);
        Component->TouchBindings.Add(MoveTemp(Released));
        Controller->PushInputComponent(Component);
    }

    void OnPlacementPressed(ETouchIndex::Type Finger, FVector ScreenPosition)
    {
        bWaitingForTap = Finger == ETouchIndex::Touch1 && (!Monument.IsValid() || bApproximatePlacement || bRepositionRequested) &&
            History.IsValid() && !History->IsOpen() && !History->IsExploring();
        if (bWaitingForTap)
        {
            TouchStart = FVector2D(ScreenPosition.X, ScreenPosition.Y);
            TouchStartedAt = FPlatformTime::Seconds();
        }
    }

    void OnPlacementReleased(ETouchIndex::Type Finger, FVector ScreenPosition)
    {
        if (Finger != ETouchIndex::Touch1 || !bWaitingForTap)
        {
            return;
        }
        bWaitingForTap = false;
        const double Now = FPlatformTime::Seconds();
        const FVector2D Point(ScreenPosition.X, ScreenPosition.Y);
        int32 Width = 0, Height = 0;
        InputController->GetViewportSize(Width, Height);
        const double TapSlop = FMath::Max(12.0, FMath::Min(Width, Height) * 0.025);
        if (Now - TouchStartedAt > 0.8 || FVector2D::DistSquared(Point, TouchStart) > FMath::Square(TapSlop))
        {
            return;
        }
        PlacementPoint = Point;
        PlacementDeadline = Now + 2.5;
        EstimateAfter = Now + 0.85;
        NextPlacementAttempt = Now;
        bPlacementMissed = false;
        UE_LOG(LogTemp, Display, TEXT("Monumento AR: toque recibido en %.0f, %.0f"), Point.X, Point.Y);
    }

    bool PlaceMonument(UWorld* World, const FTransform& Pose, const FARTraceResult* Hit)
    {
        if (!MonumentClass.IsValid())
        {
            MonumentClass = LoadClass<AStaticMeshActor>(nullptr, TEXT("/Game/AR/BP_CuboPruebaAR.BP_CuboPruebaAR_C"));
        }
        if (!MonumentClass.IsValid())
        {
            return false;
        }
        FActorSpawnParameters Spawn;
        Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(MonumentClass.Get(), Pose, Spawn);
        if (!Actor)
        {
            return false;
        }
        USceneComponent* Root = Actor->GetRootComponent();
        const UARPin* Pin = Hit
            ? UARBlueprintLibrary::PinComponentToTraceResult(Root, *Hit, TEXT("Monumento"))
            : UARBlueprintLibrary::PinComponent(Root, Pose, nullptr, TEXT("MonumentoAproximado"));
        if (!Pin)
        {
            Actor->Destroy();
            return false;
        }
        if (Monument.IsValid())
        {
            const UStaticMeshComponent* Previous = FindVisibleMesh(Monument.Get());
            UStaticMeshComponent* Current = FindVisibleMesh(Actor);
            if (Previous && Current)
            {
                Current->SetRelativeScale3D(Previous->GetRelativeScale3D());
                Current->SetRelativeRotation(Previous->GetRelativeRotation());
            }
            UARBlueprintLibrary::UnpinComponent(Monument->GetRootComponent());
            Monument->Destroy();
            UE_LOG(LogTemp, Display, TEXT("Monumento AR: maqueta reubicada"));
        }
        Monument = Actor;
        PlacementPoint.Reset();
        bApproximatePlacement = Hit == nullptr;
        bRepositionRequested = false;
        return true;
    }

    void UpdatePlacement(UWorld* World, const APlayerController* Controller)
    {
        if (!PlacementPoint.IsSet())
        {
            return;
        }
        const double Now = FPlatformTime::Seconds();
        if (Now >= PlacementDeadline)
        {
            PlacementPoint.Reset();
            bPlacementMissed = true;
            UE_LOG(LogTemp, Display, TEXT("Monumento AR: seguimiento insuficiente para anclar"));
            return;
        }
        if (Now < NextPlacementAttempt || UARBlueprintLibrary::GetTrackingQuality() != EARTrackingQuality::OrientationAndPosition)
        {
            return;
        }
        NextPlacementAttempt = Now + 0.12;
        const TArray<FARTraceResult> Hits = UARBlueprintLibrary::LineTraceTrackedObjects(
            PlacementPoint.GetValue(), false, true, true, true);
        for (const FARTraceResult& Hit : Hits)
        {
            const UARPlaneGeometry* Plane = Cast<UARPlaneGeometry>(Hit.GetTrackedGeometry());
            if (!Plane || Plane->GetOrientation() != EARPlaneOrientation::Horizontal ||
                Hit.GetDistanceFromCamera() < 18.0 || Hit.GetDistanceFromCamera() > 350.0)
            {
                continue;
            }
            // Accept the same ray just past a detected plane edge, with a 10 cm margin.
            const FTransform Pose = Hit.GetLocalToWorldTransform();
            if (Hit.GetTraceChannel() == EARLineTraceChannels::GroundPlane)
            {
                const FVector PointOnPlane = Plane->GetLocalToWorldTransform().InverseTransformPosition(Pose.GetLocation()) - Plane->GetCenter();
                const FVector Extent = Plane->GetExtent();
                if (FMath::Abs(PointOnPlane.X) > Extent.X + 10.0 || FMath::Abs(PointOnPlane.Y) > Extent.Y + 10.0)
                {
                    continue;
                }
            }
            if (PlaceMonument(World, Pose, &Hit))
            {
                UE_LOG(LogTemp, Display, TEXT("Monumento AR: maqueta anclada a %.0f cm"), Hit.GetDistanceFromCamera());
                return;
            }
        }

        // An explicit move can use a new estimated position while tracking is stable.
        // An ordinary tap on an approximate preview only refines it to a real surface.
        if (Now >= EstimateAfter && (!Monument.IsValid() || bRepositionRequested))
        {
            const FVector2D Point = PlacementPoint.GetValue();
            FVector Origin, Direction;
            if (Controller->DeprojectScreenPositionToWorld(Point.X, Point.Y, Origin, Direction) &&
                PlaceMonument(World, FTransform(FQuat::Identity, Origin + Direction * 65.0), nullptr))
            {
                UE_LOG(LogTemp, Display, TEXT("Monumento AR: maqueta anclada a distancia aproximada"));
            }
        }
    }

    void Update(UWorld* World, ELevelTick, float)
    {
        if (!World || !World->IsGameWorld())
        {
            return;
        }
        if (ActiveWorld.Get() != World)
        {
            ActiveWorld = World;
            Lighting.BindWorld(World);
            Monument.Reset();
            PlacementPoint.Reset();
            bWaitingForTap = false;
            bPlacementMissed = false;
            bApproximatePlacement = false;
            bRepositionRequested = false;
            bTrackingGesture = false;
        }
        APlayerController* Controller = World->GetFirstPlayerController();
        if (!Controller)
        {
            return;
        }
        if (InputController.Get() != Controller || !PlacementInput.IsValid())
        {
            BindPlacementInput(Controller);
        }
        const UGameInstance* GameInstance = World->GetGameInstance();
        UGameViewportClient* GameViewport = GameInstance ? GameInstance->GetGameViewportClient() : nullptr;
        if (GameViewport && (!History.IsValid() || Viewport.Get() != GameViewport))
        {
            if (Viewport.IsValid() && History.IsValid())
            {
                Viewport->RemoveViewportWidgetContent(History.ToSharedRef());
            }
            Viewport = GameViewport;
            History = SNew(SMonumentoHistoria)
                .OnReposition(FSimpleDelegate::CreateRaw(this, &FMonumentoGestos::ToggleReposition))
                .OnLighting(FSimpleDelegate::CreateRaw(&Lighting, &FMonumentoIluminacion::Toggle));
            GameViewport->AddViewportWidgetContent(History.ToSharedRef(), 10);
        }
        if (History.IsValid() && History->IsOpen())
        {
            PlacementPoint.Reset();
            bWaitingForTap = false;
            bTrackingGesture = false;
            return;
        }
        FVector2D First, Second;
        bool bFirst = false;
        bool bSecond = false;
        Controller->GetInputTouchState(ETouchIndex::Touch1, First.X, First.Y, bFirst);
        Controller->GetInputTouchState(ETouchIndex::Touch2, Second.X, Second.Y, bSecond);

        // Keep the first placed instance. A second tap may otherwise place
        // another one while starting the two-finger gesture.
        TArray<AStaticMeshActor*, TInlineAllocator<2>> ExtraMonuments;
        for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
        {
            if (It->GetClass()->GetFName() != FName(TEXT("BP_CuboPruebaAR_C")))
            {
                continue;
            }
            if (!Monument.IsValid())
            {
                Monument = *It;
            }
            else if (Monument.Get() != *It)
            {
                ExtraMonuments.Add(*It);
            }
        }
        for (AStaticMeshActor* Extra : ExtraMonuments)
        {
            UARBlueprintLibrary::UnpinComponent(Extra->GetRootComponent());
            Extra->Destroy();
        }

        UpdatePlacement(World, Controller);
        UStaticMeshComponent* VisibleMesh = Monument.IsValid() ? FindVisibleMesh(Monument.Get()) : nullptr;
        Lighting.UpdateMesh(VisibleMesh);
        if (History.IsValid())
        {
            FText Hint;
            if (PlacementPoint.IsSet())
            {
                Hint = LOCTEXT("Searching", "Buscando superficie… Mueve el celular suavemente.");
            }
            else if (bRepositionRequested)
            {
                Hint = LOCTEXT("ChooseNewPosition", "Toca el nuevo lugar para la maqueta.");
            }
            else if (bApproximatePlacement)
            {
                Hint = LOCTEXT("Approximate", "Posición aproximada. Para ajustarla, toca una mesa o el suelo.");
            }
            else if (!Monument.IsValid())
            {
                if (bPlacementMissed)
                {
                    Hint = LOCTEXT("Retry", "Apunta a una superficie iluminada con detalles y vuelve a tocar.");
                }
                else
                {
                    Hint = LOCTEXT("Place", "Apunta a una mesa o al suelo y toca donde quieras colocar la maqueta.");
                }
            }
            History->SetPlacementHint(Hint);
            History->SetRepositionState(Monument.IsValid(), bRepositionRequested);
            History->SetNightLighting(Lighting.IsNight());
            History->UpdateExplorePoints(*Controller, bRepositionRequested ? nullptr : VisibleMesh);
        }

        const FVector2D Separation = Second - First;
        const double Distance = Separation.Size();
        if (!Monument.IsValid() || !bFirst || !bSecond || Distance < 16.0)
        {
            bTrackingGesture = false;
            return;
        }
        if (!bTrackingGesture)
        {
            PreviousSeparation = Separation;
            bTrackingGesture = true;
            return;
        }

        if (UStaticMeshComponent* Mesh = VisibleMesh)
        {
            const double Ratio = Distance / PreviousSeparation.Size();
            const double Scale = FMath::Clamp(Mesh->GetRelativeScale3D().X * Ratio, 0.5, 2.0);
            const double OldAngle = FMath::RadiansToDegrees(FMath::Atan2(PreviousSeparation.Y, PreviousSeparation.X));
            const double NewAngle = FMath::RadiansToDegrees(FMath::Atan2(Separation.Y, Separation.X));
            FRotator Rotation = Mesh->GetRelativeRotation();
            Rotation.Yaw = FRotator::NormalizeAxis(Rotation.Yaw - FMath::FindDeltaAngleDegrees(OldAngle, NewAngle));
            Mesh->SetRelativeScale3D(FVector(Scale));
            Mesh->SetRelativeRotation(Rotation);
        }
        PreviousSeparation = Separation;
    }
};

IMPLEMENT_MODULE(FMonumentoGestos, MonumentoGestos)

#undef LOCTEXT_NAMESPACE
