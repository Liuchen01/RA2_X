// Copyright Epic Games, Inc. All Rights Reserved.


#include "StrategyPlayerController.h"
#include "InputKeyEventArgs.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "InputMappingContext.h"
#include "Camera/CameraComponent.h"
#include "StrategyPawn.h"
#include "Camera/CameraComponent.h"
#include "InputActionValue.h"
#include "StrategyHUD.h"
#include "Engine/CollisionProfile.h"
#include "Kismet/GameplayStatics.h"
#include "StrategyUnit.h"
#include "NavigationSystem.h"
#include "Engine/OverlapResult.h"
#include "Combat/CombatUnit.h"
#include "Combat/PrototypeGameMode.h"
#include "Combat/ResourceNode.h"
#include "Combat/CombatHUD.h"
#include "UI/MenuStore.h"

AStrategyPlayerController::AStrategyPlayerController()
{
	// mouse cursor should always be shown
	bShowMouseCursor = true;
}

void AStrategyPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only set up input on local player controllers
	if (IsLocalPlayerController())
	{
		// add the input mapping context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			// choose the context based on the input mode
			UInputMappingContext* ChosenContext = nullptr;

			switch (InputMode)
			{
			case SIM_Mouse:
				ChosenContext = MouseMappingContext;
				break;
			case SIM_Touch:
				ChosenContext = TouchMappingContext;
				break;
			}

			Subsystem->AddMappingContext(ChosenContext, 0);
		}

		// bind the input mappings
		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
		{
			// Camera
			EnhancedInputComponent->BindAction(MoveCameraAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::MoveCamera);
			EnhancedInputComponent->BindAction(ZoomCameraAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::ZoomCamera);
			EnhancedInputComponent->BindAction(ResetCameraAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::ResetCamera);

			// 鼠标交互由 InputKey/PlayerTick 统一处理，避免模板蓝图里的
			// “左键选择、右键移动”继续重复触发。
			EnhancedInputComponent->BindAction(SelectionModifierAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::SelectionModifier);
			EnhancedInputComponent->BindAction(SelectionModifierAction, ETriggerEvent::Completed, this, &AStrategyPlayerController::SelectionModifier);
			EnhancedInputComponent->BindAction(SelectionModifierAction, ETriggerEvent::Canceled, this, &AStrategyPlayerController::SelectionModifier);

			// Touch Interaction
			EnhancedInputComponent->BindAction(TouchPrimaryHoldAction, ETriggerEvent::Started, this, &AStrategyPlayerController::TouchPrimaryHoldStarted);
			EnhancedInputComponent->BindAction(TouchPrimaryHoldAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::TouchPrimaryHoldTriggered);
			EnhancedInputComponent->BindAction(TouchPrimaryHoldAction, ETriggerEvent::Completed, this, &AStrategyPlayerController::TouchPrimaryHoldCompleted);

			EnhancedInputComponent->BindAction(TouchSecondaryAction, ETriggerEvent::Started, this, &AStrategyPlayerController::TouchSecondaryStarted);
			EnhancedInputComponent->BindAction(TouchSecondaryAction, ETriggerEvent::Triggered, this, &AStrategyPlayerController::TouchSecondaryTriggered);
			EnhancedInputComponent->BindAction(TouchSecondaryAction, ETriggerEvent::Completed, this, &AStrategyPlayerController::TouchSecondaryCompleted);
			EnhancedInputComponent->BindAction(TouchSecondaryAction, ETriggerEvent::Canceled, this, &AStrategyPlayerController::TouchSecondaryCompleted);

		}
	}
}

void AStrategyPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// ensure we have the right pawn type
	ControlledPawn = Cast<AStrategyPawn>(InPawn);
	check(ControlledPawn);

	// 读取设置中的镜头手感倍率
	const FMenuSettings Settings = MenuStore::LoadSettings();
	CameraMoveSpeedMultiplier = Settings.CameraMoveSpeed;
	CameraZoomSpeedMultiplier = Settings.CameraZoomSpeed;

	// set the zoom level from the pawn's camera
	DefaultZoom = CameraZoom = ControlledPawn->GetCamera()->OrthoWidth;

	// cast the HUD pointer
	StrategyHUD = Cast<AStrategyHUD>(GetHUD());
	check(StrategyHUD);
}

bool AStrategyPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
	// 鼠标操作由本控制器统一接管：左键拖框选择、左键点击下令；
	// 不再让模板里的右键移动/攻击输入继续生效。
	if (Params.Key == EKeys::LeftMouseButton || Params.Key == EKeys::RightMouseButton)
	{
		return HandleMouseButton(Params);
	}

	if (Params.Event == IE_Pressed)
	{
		APrototypeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APrototypeGameMode>() : nullptr;

		if (Params.Key == EKeys::Escape)
		{
			SetPause(false);
			UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Maps/LVL_MainMenu")));
			return true;
		}

		if (Params.Key == EKeys::SpaceBar)
		{
			SetPause(!IsPaused());
			return true;
		}

		if (GameMode)
		{
			const TArray<FBuildOption> Options = GameMode->GetPlayerBuildOptions();
			const int32 HotkeyIndex = Params.Key == EKeys::One ? 0
				: Params.Key == EKeys::Two ? 1
				: Params.Key == EKeys::Three ? 2
				: Params.Key == EKeys::Four ? 3
				: Params.Key == EKeys::Five ? 4
				: Params.Key == EKeys::Six ? 5
				: Params.Key == EKeys::Seven ? 6
				: Params.Key == EKeys::Eight ? 7
				: Params.Key == EKeys::Nine ? 8
				: INDEX_NONE;
			if (HotkeyIndex != INDEX_NONE)
			{
				if (Options.IsValidIndex(HotkeyIndex))
				{
					GameMode->TryBuildPlayerAsset(Options[HotkeyIndex].AssetCode);
				}
				return true;
			}
		}
	}

	return Super::InputKey(Params);
}

void AStrategyPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (!bLeftMouseDown || bLeftMouseConsumedByHUD)
	{
		return;
	}

	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (!GetMousePosition(MouseX, MouseY))
	{
		return;
	}

	LeftMouseCurrentPosition = FVector2D(MouseX, MouseY);

	if (!bLeftMouseSelecting
		&& FVector2D::Distance(LeftMousePressPosition, LeftMouseCurrentPosition) >= SelectionDragThreshold)
	{
		bLeftMouseSelecting = true;
		StartingSelectionPosition = LeftMousePressPosition;
	}

	if (bLeftMouseSelecting && StrategyHUD)
	{
		// 框选不进入右侧指挥栏。
		const ACombatHUD* CombatHUD = Cast<ACombatHUD>(StrategyHUD);
		const float SelectionRight = CombatHUD ? CombatHUD->GetMapViewportRight() : FLT_MAX;
		if (LeftMousePressPosition.X >= SelectionRight)
		{
			bLeftMouseSelecting = false;
			return;
		}

		const FVector2D ClampedCurrent(
			FMath::Min(LeftMouseCurrentPosition.X, SelectionRight - 1.0f),
			LeftMouseCurrentPosition.Y);
		StrategyHUD->DragSelectUpdate(StartingSelectionPosition,
			ClampedCurrent - StartingSelectionPosition, ClampedCurrent, true);
	}
}

bool AStrategyPlayerController::HandleMouseButton(const FInputKeyEventArgs& Params)
{
	// 右键不再移动/攻击；建筑放置模式下用于取消。
	if (Params.Key == EKeys::RightMouseButton)
	{
		if (Params.Event == IE_Pressed)
		{
			if (APrototypeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APrototypeGameMode>() : nullptr)
			{
				GameMode->CancelBuildingPlacement();
			}
		}
		return true;
	}

	if (Params.Key != EKeys::LeftMouseButton)
	{
		return false;
	}

	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (!GetMousePosition(MouseX, MouseY))
	{
		return true;
	}

	const FVector2D MousePosition(MouseX, MouseY);
	AHUD* HUD = GetHUD();
	const bool bOverHUD = HUD && HUD->GetHitBoxAtCoordinates(MousePosition, true) != nullptr;

	if (Params.Event == IE_Pressed)
	{
		// 按钮或右侧空白侧栏先消费按下，避免把点击落成地图命令。
		if (bOverHUD)
		{
			HUD->UpdateAndDispatchHitBoxClickEvents(MousePosition, IE_Pressed);
			bLeftMouseConsumedByHUD = true;
			bLeftMouseDown = false;
			bLeftMouseSelecting = false;
			return true;
		}

		bLeftMouseDown = true;
		bLeftMouseConsumedByHUD = false;
		bLeftMouseSelecting = false;
		LeftMousePressPosition = MousePosition;
		LeftMouseCurrentPosition = MousePosition;
		StartingSelectionPosition = MousePosition;
		return true;
	}

	if (Params.Event == IE_Released)
	{
		// 按下发生在 HUD 上：只转发释放，不产生地图命令。
		if (bLeftMouseConsumedByHUD)
		{
			if (HUD)
			{
				HUD->UpdateAndDispatchHitBoxClickEvents(MousePosition, IE_Released);
			}
			bLeftMouseConsumedByHUD = false;
			bLeftMouseDown = false;
			bLeftMouseSelecting = false;
			return true;
		}

		if (!bLeftMouseDown)
		{
			return true;
		}

		bLeftMouseDown = false;
		LeftMouseCurrentPosition = MousePosition;

		// 松开瞬间也判断一次拖动距离，避免快速拖框落在两帧之间被当成单击。
		if (!bLeftMouseSelecting
			&& FVector2D::Distance(LeftMousePressPosition, MousePosition) >= SelectionDragThreshold)
		{
			bLeftMouseSelecting = true;
			StartingSelectionPosition = LeftMousePressPosition;
		}

		if (bLeftMouseSelecting)
		{
			FinishLeftMouseSelection(MousePosition);
		}
		else if (!bOverHUD)
		{
			IssueLeftClickCommand();
		}

		bLeftMouseSelecting = false;
		bLeftMouseConsumedByHUD = false;

		if (StrategyHUD)
		{
			StrategyHUD->DragSelectUpdate(FVector2D::ZeroVector, FVector2D::ZeroVector,
				FVector2D::ZeroVector, false);
		}
		return true;
	}

	// 按住/重复事件继续由状态机消费。
	return true;
}

bool AStrategyPlayerController::FinishLeftMouseSelection(const FVector2D& CurrentPosition)
{
	if (!StrategyHUD)
	{
		return false;
	}

	const ACombatHUD* CombatHUD = Cast<ACombatHUD>(StrategyHUD);
	const float SelectionRight = CombatHUD ? CombatHUD->GetMapViewportRight() : FLT_MAX;
	if (StartingSelectionPosition.X >= SelectionRight)
	{
		return false;
	}

	const FVector2D ClampedCurrent(
		FMath::Min(CurrentPosition.X, SelectionRight - 1.0f), CurrentPosition.Y);
	TArray<AStrategyUnit*> BoxedUnits;
	StrategyHUD->GetActorsInSelectionRectangle(StartingSelectionPosition, ClampedCurrent, BoxedUnits, true);
	DragSelectUnits(BoxedUnits);
	return true;
}

void AStrategyPlayerController::IssueLeftClickCommand()
{
	// 建筑放置模式：左键地图直接落位，不移动当前选中的部队。
	if (APrototypeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APrototypeGameMode>() : nullptr)
	{
		if (GameMode->IsPlacingBuilding())
		{
			FVector Location;
			if (GetLocationUnderCursor(Location))
			{
				GameMode->TryPlacePendingBuilding(Location);
			}
			return;
		}
	}

	// 有选中单位：左键点敌人攻击，点矿产采集，点地图移动。
	if (ControlledUnits.Num() > 0 && GetLocationUnderCursor(CachedInteraction))
	{
		if (TryIssueAttackCommand())
		{
			return;
		}

		if (TryIssueHarvestCommand())
		{
			return;
		}

		DoMoveUnitsCommand();
		return;
	}

	// 没有选中单位时，左键单击只做单选。
	if (GetLocationUnderCursor(CachedSelection))
	{
		DoSelectionCommand();
	}
}

void AStrategyPlayerController::DragSelectUnits(const TArray<AStrategyUnit*>& Units)
{
	// do we have units in the list?
	if (Units.Num() > 0)
	{
		// ensure any previous units are deselected
		DoDeselectAllCommand();

		// select each new unit
		for (AStrategyUnit* CurrentUnit : Units)
		{
			if (const ACombatUnit* Combat = Cast<ACombatUnit>(CurrentUnit))
			{
				if (!PlayerFaction.IsEmpty() && Combat->GetFactionId() != PlayerFaction)
				{
					continue;
				}
			}

			// add the unit to the selection list
			ControlledUnits.Add(CurrentUnit);

			// select the unit
			CurrentUnit->UnitSelected();
		}

	}
	else
	{

		// release any currently selected units since nothing is on the box
		if (ControlledUnits.Num() > 0)
		{
			DoDeselectAllCommand();
		}

	}
}

const TArray<AStrategyUnit*>& AStrategyPlayerController::GetSelectedUnits()
{
	return ControlledUnits;
}

void AStrategyPlayerController::MoveCamera(const FInputActionValue& Value)
{
	FVector2D InputVector = Value.Get<FVector2D>();

	// get the forward input component vector
	FRotator ForwardRot = GetControlRotation();
	ForwardRot.Pitch = 0.0f;

	// get the right input component vector
	FRotator RightRot = GetControlRotation();
	ForwardRot.Pitch = 0.0f;
	ForwardRot.Roll = 0.0f;

	// add the forward input
	ControlledPawn->AddMovementInput(ForwardRot.RotateVector(FVector::ForwardVector),
		(InputVector.X + InputVector.Y) * CameraMoveSpeedMultiplier);

	// add the right input
	ControlledPawn->AddMovementInput(RightRot.RotateVector(FVector::RightVector),
		(InputVector.X - InputVector.Y) * CameraMoveSpeedMultiplier);

}

void AStrategyPlayerController::ZoomCamera(const FInputActionValue& Value)
{
	// scale the input and subtract from the current zoom level
	float ZoomLevel = CameraZoom - (Value.Get<float>() * ZoomScaling * CameraZoomSpeedMultiplier);

	// clamp to min/max zoom levels
	CameraZoom = FMath::Clamp(ZoomLevel, MinZoomLevel, MaxZoomLevel);

	// update the pawn's camera
	ControlledPawn->SetZoomModifier(CameraZoom);

}

void AStrategyPlayerController::ResetCamera(const FInputActionValue& Value)
{
	// reset zoom level to its initial value
	CameraZoom = DefaultZoom;

	// update the pawn's camera
	ControlledPawn->SetZoomModifier(DefaultZoom);

}

void AStrategyPlayerController::SelectHoldStarted(const FInputActionValue& Value)
{
	// save the selection start position
	StartingSelectionPosition = GetMouseLocation();

}

void AStrategyPlayerController::SelectHoldTriggered(const FInputActionValue& Value)
{

	// get the current mouse position
	FVector2D SelectionPosition = GetMouseLocation();

	// calculate the size of the selection box
	FVector2D SelectionSize = SelectionPosition - StartingSelectionPosition;

	// update the selection box on the HUD
	if (StrategyHUD)
	{
		StrategyHUD->DragSelectUpdate(StartingSelectionPosition, SelectionSize, SelectionPosition, true);
	}
	
}

void AStrategyPlayerController::SelectHoldCompleted(const FInputActionValue& Value)
{
	// reset the drag box on the HUD
	if (StrategyHUD)
	{
		StrategyHUD->DragSelectUpdate(FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector, false);
	}
}

void AStrategyPlayerController::SelectClick(const FInputActionValue& Value)
{
	// 鼠标输入由 InputKey/PlayerTick 接管；保留此函数仅为兼容模板蓝图绑定。
}

void AStrategyPlayerController::SelectionModifier(const FInputActionValue& Value)
{

	// update the selection modifier flag
	bSelectionModifier = Value.Get<bool>();
}

void AStrategyPlayerController::InteractHoldStarted(const FInputActionValue& Value)
{

	// save the starting interaction position
	StartingInteractionPosition = GetMouseLocation();
}

void AStrategyPlayerController::InteractHoldTriggered(const FInputActionValue& Value)
{

	// do a drag scroll 
	DoDragScrollCommand();
}

void AStrategyPlayerController::InteractClickStarted(const FInputActionValue& Value)
{

	// reset the interaction flag
	ResetInteraction();
}

void AStrategyPlayerController::InteractClickCompleted(const FInputActionValue& Value)
{
	// 鼠标输入由 InputKey/PlayerTick 接管；保留此函数仅为兼容模板蓝图绑定。
}

void AStrategyPlayerController::TouchPrimaryHoldStarted(const FInputActionValue& Value)
{
	// save the tap press time
	LastTapPressTime = GetWorld()->GetRealTimeSeconds();

	// save the starting interaction position
	StartingInteractionPosition = Value.Get<FVector2D>();
}

void AStrategyPlayerController::TouchPrimaryHoldTriggered(const FInputActionValue& Value)
{
	// is this touch longer than a tap?
	if ((GetWorld()->GetRealTimeSeconds() - LastTapPressTime) > TouchTapMaxAllowedTime)
	{
		// if we're not doing a box select, do a drag scroll
		if (!bSelectionModifier)
		{
			DoDragScrollCommand();
		}
	}
}

void AStrategyPlayerController::TouchPrimaryHoldCompleted(const FInputActionValue& Value)
{
	// check if we're doing a tap or double tap.
	// we have to do this manually because EnhancedInput tap triggers work differently on touch inputs
	bool bTapped = false;
	bool bDoubleTapped = false;

	CheckTouchTap(bTapped, bDoubleTapped);

	// do we have a double tap?
	if (bTapped)
	{
		if (bDoubleTapped)
		{
			// ensure are we not doing a box select
			if (!bSelectionModifier)
			{
				// depending on the double tap toggle, select or deselect all units
				if (bDoubleTapActive)
				{
					DoDeselectAllCommand();
				}
				else
				{
					DoSelectAllOnScreenCommand();
				}

				// toggle the double tap flag
				bDoubleTapActive = !bDoubleTapActive;
			}
		}

	// no double tap, handle this touch input normally
	}
	else
	{

		// ensure we're not already box selecting, or were just box selecting
		if (!(bSelectionModifier || (GetWorld()->GetRealTimeSeconds() - LastBoxSelectTime) < TouchTapMaxAllowedTime))
		{
			// project the touch location and cache the selection point
			CachedInteraction = CachedSelection = ProjectTouchPointToWorldSpace();

			// do a selection action with the cached location
			DoSelectionCommand();
		}

	}

}

void AStrategyPlayerController::TouchSecondaryStarted(const FInputActionValue& Value)
{

	// raise the selection modifier flag
	bSelectionModifier = true;

	// save the starting position for the second finger
	StartingSecondFingerPosition = Value.Get<FVector2D>();
}

void AStrategyPlayerController::TouchSecondaryTriggered(const FInputActionValue& Value)
{
	// update the current position for the second finger
	CurrentSecondFingerPosition = Value.Get<FVector2D>();

	// are we box selecting, and the finger has moved enough on the touchscreen?
	if (bSelectionModifier && !StartingSecondFingerPosition.Equals(CurrentSecondFingerPosition, 10.0f))
	{
		// update the current interaction position
		CurrentInteractionPosition = CurrentSecondFingerPosition;

		// update the selection box on the HUD
		if (StrategyHUD)
		{
			const FVector2D DragSize = CurrentSecondFingerPosition - StartingSecondFingerPosition;

			StrategyHUD->DragSelectUpdate(StartingInteractionPosition, DragSize, CurrentSecondFingerPosition, true);
		}
	}
}

void AStrategyPlayerController::TouchSecondaryCompleted(const FInputActionValue& Value)
{

	// lower the selection modifier flag
	bSelectionModifier = false;

	// save the last box selection time
	LastBoxSelectTime = GetWorld()->GetRealTimeSeconds();

	// hide the selection box on the HUD
	if (StrategyHUD)
	{
		StrategyHUD->DragSelectUpdate(FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector, false);
	}
}

void AStrategyPlayerController::DoSelectionCommand()
{

	// do a sphere sweep to look for actors to select
	FHitResult OutHit;

	const FVector Start = CachedSelection;
	const FVector End = Start + FVector::UpVector * 350.0f;

	FCollisionShape InteractionSphere;
	InteractionSphere.SetSphere(InteractionRadius);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(GetPawn());
	QueryParams.bTraceComplex = true;

	GetWorld()->SweepSingleByObjectType(OutHit, Start, End, FQuat::Identity, ObjectParams, InteractionSphere, QueryParams);

	// if we're using the mouse and are not holding the selection modifier key, deselect any units first
	if (InputMode == SIM_Mouse && !bSelectionModifier)
	{

		DoDeselectAllCommand();
	}

	// did we hit a unit?
	if (OutHit.bBlockingHit)
	{

		// update the target unit
		TargetUnit = Cast<AStrategyUnit>(OutHit.GetActor());

		if (TargetUnit)
		{
			if (const ACombatUnit* Combat = Cast<ACombatUnit>(TargetUnit))
			{
				if (!PlayerFaction.IsEmpty() && Combat->GetFactionId() != PlayerFaction)
				{
					return;
				}
			}


			// is the unit already in the controlled list?
			if (ControlledUnits.Contains(TargetUnit))
			{

				// remove the units from the controlled list
				ControlledUnits.Remove(TargetUnit);

				// tell the unit it's been deselected
				TargetUnit->UnitDeselected();

			}
			else
			{

				// add the unit to the controlled list
				ControlledUnits.Add(TargetUnit);

				// tell the unit it's been selected
				TargetUnit->UnitSelected();

			}
		}

	}
	else
	{

		// are we using touch input?
		if (InputMode == SIM_Touch)
		{
			// move all selected units to the target location
			DoMoveUnitsCommand();
		}

	}
}

void AStrategyPlayerController::DoSelectAllOnScreenCommand()
{

	// find all NPCs currently on screen
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AStrategyUnit::StaticClass(), FoundActors);

	// process each actor found
	for (AActor* CurrentActor : FoundActors)
	{
		// cast back to our unit class
		if (AStrategyUnit* CurrentUnit = Cast<AStrategyUnit>(CurrentActor))
		{
			if (const ACombatUnit* Combat = Cast<ACombatUnit>(CurrentUnit))
			{
				if (!PlayerFaction.IsEmpty() && Combat->GetFactionId() != PlayerFaction)
				{
					continue;
				}
			}

			// has the actor been recently rendered?
			if (CurrentActor->WasRecentlyRendered(0.2f))
			{

				// is the actor not on our controlled units list?
				if (!ControlledUnits.Contains(CurrentUnit))
				{
					// add it to the controlled units list
					ControlledUnits.Add(CurrentUnit);

					// notify it of selection
					CurrentUnit->UnitSelected();
				}
			}
		}		
	}

}

void AStrategyPlayerController::DoDeselectAllCommand()
{

	// tell each controlled unit it's been deselected
	for (AStrategyUnit* CurrentUnit : ControlledUnits)
	{
		// ensure the unit hasn't been destroyed
		if (IsValid(CurrentUnit))
		{

			CurrentUnit->UnitDeselected();
		}
	}

	// clear the controlled units list
	ControlledUnits.Empty();
}

void AStrategyPlayerController::DoDragScrollCommand()
{

	// choose the cursor position based on the input mode
	FVector2D WorkingPosition;
	
	if (InputMode == EStrategyInputMode::SIM_Mouse)
	{

		// read the mouse position
		bool bResult = GetMousePosition(WorkingPosition.X, WorkingPosition.Y);

	}
	else
	{

		// read the touch 1 position
		bool bPressed;
		GetInputTouchState(ETouchIndex::Touch1, WorkingPosition.X, WorkingPosition.Y, bPressed);

	}

	// find the difference between the starting interaction position and current coords
	const FVector2D InteractionDelta = StartingInteractionPosition - WorkingPosition;

	const FRotator CameraRot(0.0f, -45.0f, 0.0f);

	// rotate and scale the interaction delta
	const FVector ScrollDelta = CameraRot.RotateVector(FVector(InteractionDelta.X, InteractionDelta.Y, 0.0f)) * DragMultiplier;

	// apply the world offset to the controlled pawn
	ControlledPawn->AddActorWorldOffset(ScrollDelta);
}

bool AStrategyPlayerController::TryIssueAttackCommand()
{
	// 没有选中单位时谈不上攻击
	if (ControlledUnits.Num() == 0)
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// 鼠标位置 → 世界射线
	FVector RayOrigin = FVector::ZeroVector;
	FVector RayDirection = FVector::ZeroVector;

	float MouseX = 0.0f;
	float MouseY = 0.0f;

	if (!GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	if (!DeprojectScreenPositionToWorld(MouseX, MouseY, RayOrigin, RayDirection))
	{
		return false;
	}

	// 射线要够长：俯视相机斜着看出去，地面交点可能在 2 万单位外
	const FVector TraceEnd = RayOrigin + RayDirection * 100000.0f;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(TryIssueAttackCommand), true);

	// 把自己人排除掉：否则射线会先命中我方坦克的胶囊体，永远打不到后面的敌人
	for (const AStrategyUnit* SelectedUnit : ControlledUnits)
	{
		if (IsValid(SelectedUnit))
		{
			QueryParams.AddIgnoredActor(SelectedUnit);
		}
	}

	FHitResult Hit;
	World->LineTraceSingleByObjectType(Hit, RayOrigin, TraceEnd,
		FCollisionObjectQueryParams(ECC_Pawn), QueryParams);

	if (!Hit.bBlockingHit)
	{
		return false;
	}

	ACombatUnit* HitEnemy = Cast<ACombatUnit>(Hit.GetActor());
	if (!HitEnemy || HitEnemy->IsDead())
	{
		return false;
	}

	// 目标必须和至少一个选中单位敌对，否则这次左键不是攻击
	bool bAnyEnemy = false;
	for (const AStrategyUnit* SelectedUnit : ControlledUnits)
	{
		if (const ACombatUnit* Attacker = Cast<ACombatUnit>(SelectedUnit))
		{
			if (Attacker->IsEnemyOf(HitEnemy))
			{
				bAnyEnemy = true;
				break;
			}
		}
	}

	if (!bAnyEnemy)
	{
		return false;
	}

	// 下攻击指令：只让能打且敌对、且在射程内的单位接令
	bool bIssued = false;

	for (AStrategyUnit* SelectedUnit : ControlledUnits)
	{
		ACombatUnit* Attacker = Cast<ACombatUnit>(SelectedUnit);
		if (!Attacker || Attacker->IsDead() || !Attacker->CanAttackTarget(HitEnemy))
		{
			continue;
		}

		if (!Attacker->IsEnemyOf(HitEnemy))
		{
			continue;
		}

		// 射程外先移动靠近，靠近后由单位自身的 Tick 接管开火；
		// 这里只把目标记下来，避免单位站在原地对着空气开火
		const float Distance = FVector::Dist(Attacker->GetActorLocation(), HitEnemy->GetActorLocation());
		Attacker->SetAttackTarget(HitEnemy);

		if (Distance > Attacker->GetCombatRange())
		{
			// 走到射程内留一点余量，避免停在边界上来回抖
			const FVector Direction =
				(HitEnemy->GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D();
			const FVector ApproachPoint =
				HitEnemy->GetActorLocation() - Direction * (Attacker->GetCombatRange() * 0.85f);

			Attacker->MoveToLocation(ApproachPoint, InteractionRadius * 0.5f);
		}

		bIssued = true;
	}

	if (bIssued)
	{
		// 正面反馈，让玩家知道「这一下是攻击不是移动」
		BP_CursorFeedback(HitEnemy->GetActorLocation(), true);
	}

	return bIssued;
}

bool AStrategyPlayerController::TryIssueHarvestCommand()
{
	if (ControlledUnits.Num() == 0)
	{
		return false;
	}

	FHitResult Hit;
	if (!GetHitResultUnderCursorByChannel(SelectionTraceChannel, true, Hit))
	{
		return false;
	}

	AResourceNode* Node = Cast<AResourceNode>(Hit.GetActor());
	if (!Node || Node->IsDepleted())
	{
		return false;
	}

	APrototypeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APrototypeGameMode>() : nullptr;
	if (!GameMode)
	{
		return false;
	}

	bool bIssued = false;
	for (AStrategyUnit* SelectedUnit : ControlledUnits)
	{
		ACombatUnit* Unit = Cast<ACombatUnit>(SelectedUnit);
		if (APrototypeGameMode::IsMiningVehicle(Unit))
		{
			GameMode->CommandHarvest(Unit, Node);
			bIssued = true;
		}
	}

	if (bIssued)
	{
		BP_CursorFeedback(Node->GetActorLocation(), true);
	}
	return bIssued;
}

void AStrategyPlayerController::DoMoveUnitsCommand()
{

	// set the movement goal
	FVector CurrentMoveGoal;

	if (InputMode == EStrategyInputMode::SIM_Mouse)
	{

		// set the cached interaction point as our move goal
		CurrentMoveGoal = CachedInteraction;

	}
	else
	{

		// set the cached selection as our move goal
		CurrentMoveGoal = CachedSelection;

	}

	// get the closest selected unit to the move goal. This will be our lead unit
	AStrategyUnit* Closest = GetClosestSelectedUnitToLocation(CurrentMoveGoal);

	// this will be set to true if any of the move requests fail
	bool bInteractionFailed = false;

	// process each unit in the controlled list
	for (AStrategyUnit* CurrentUnit : ControlledUnits)
	{
		if (IsValid(CurrentUnit))
		{

			// stop the unit
			CurrentUnit->StopMoving();

			// 手动移动采矿车时，取消自动采矿循环。
			if (APrototypeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APrototypeGameMode>() : nullptr)
			{
				GameMode->ClearHarvestOrder(Cast<ACombatUnit>(CurrentUnit));
			}

			// move the lead unit to the goal, all other units to random navigable points around it
			FVector MoveGoal = CurrentMoveGoal;

			if (CurrentUnit != Closest)
			{

				UNavigationSystemV1::K2_GetRandomLocationInNavigableRadius(GetWorld(), CurrentMoveGoal, MoveGoal, InteractionRadius * 0.66f);
			}

			// subscribe to the unit's move completed delegate
			CurrentUnit->OnMoveCompleted.AddDynamic(this, &AStrategyPlayerController::OnMoveCompleted);

			// set up movement to the goal location
			if (!CurrentUnit->MoveToLocation(MoveGoal, InteractionRadius * 0.66f))
			{
				// the move request failed, so flag it
				bInteractionFailed = true;
			}
		}

	}

	// play the cursor feedback depending on whether our move succeeded or not
	BP_CursorFeedback(CachedInteraction, !bInteractionFailed);

}

void AStrategyPlayerController::OnMoveCompleted(AStrategyUnit* MovedUnit)
{
	// is the unit valid?
	if (IsValid(MovedUnit))
	{
		// unsubscribe from the delegate
		MovedUnit->OnMoveCompleted.RemoveDynamic(this, &AStrategyPlayerController::OnMoveCompleted);
		
		// skip if interactions are locked
		if (!bAllowInteraction)
		{
			return;
		}

		// disallow additional interactions until we reset
		bAllowInteraction = false;

		// is the unit close enough to the cached interaction location?
		if(FVector::Dist2D(CachedInteraction, MovedUnit->GetActorLocation()) < InteractionRadius)
		{

			// do an overlap test to find nearby interactive objects
			TArray<FOverlapResult> OutOverlaps;

			FCollisionShape CollisionSphere;
			CollisionSphere.SetSphere(InteractionRadius);

			FCollisionObjectQueryParams ObjectParams;
			ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
			
			FCollisionQueryParams QueryParams;

			QueryParams.AddIgnoredActor(MovedUnit);

			for(const AStrategyUnit* CurSelected : ControlledUnits)
			{
				QueryParams.AddIgnoredActor(CurSelected);
			}

			if (GetWorld()->OverlapMultiByObjectType(OutOverlaps, CachedInteraction, FQuat::Identity, ObjectParams, CollisionSphere, QueryParams))
			{
				for (const FOverlapResult& CurrentOverlap : OutOverlaps)
				{
					if (AStrategyUnit* CurrentUnit = Cast<AStrategyUnit>(CurrentOverlap.GetActor()))
					{
						CurrentUnit->Interact(MovedUnit);
					}
				}
			}
		}
	}
}

AStrategyUnit* AStrategyPlayerController::GetClosestSelectedUnitToLocation(FVector TargetLocation)
{
	// closest unit and distance
	AStrategyUnit* OutUnit = nullptr;
	float Closest = 0.0f;

	// process each unit on the list
	for (AStrategyUnit* CurrentUnit : ControlledUnits)
	{
		if (CurrentUnit != nullptr)
		{
			// have we selected a unit already?
			if (OutUnit != nullptr)
			{
				// calculate the squared distance to the target location
				float Dist = FVector::DistSquared2D(TargetLocation, CurrentUnit->GetActorLocation());

				// is this unit closer?
				if (Dist < Closest)
				{
					// update the closest unit and distance
					OutUnit = CurrentUnit;
					Closest = Dist;
				}

			}
			else
			{

				// no previously selected unit, so use this one
				OutUnit = CurrentUnit;

				// initialize the closest distance
				Closest = FVector::DistSquared2D(TargetLocation, CurrentUnit->GetActorLocation());
			}
		}
		
	}

	// return the selected unit
	return OutUnit;
}

FVector2D AStrategyPlayerController::GetMouseLocation()
{
	// attempt to get the mouse position from this PC
	float MouseX, MouseY;

	if (GetMousePosition(MouseX, MouseY))
	{
		return FVector2D(MouseX, MouseY);
	}

	// return an invalid vector
	return FVector2D::ZeroVector;
}

bool AStrategyPlayerController::GetLocationUnderCursor(FVector& Location)
{
	// trace the visibility channel at the cursor location
	FHitResult OutHit;

	GetHitResultUnderCursorByChannel(SelectionTraceChannel, true, OutHit);

	// if there was a blocking hit, return the hit location
	if (OutHit.bBlockingHit)
	{
		Location = OutHit.Location;
		return true;
	}

	return OutHit.bBlockingHit;
}

FVector AStrategyPlayerController::ProjectTouchPointToWorldSpace()
{
	// get the touch coordinates for the first finger
	float TouchX, TouchY = 0.0f;
	bool bPressed = false;

	GetInputTouchState(ETouchIndex::Touch1, TouchX, TouchY, bPressed);

	FVector WorldLocation = FVector::ZeroVector;
	FVector WorldDirection = FVector::ZeroVector;

	// deproject the coords into world space
	if (DeprojectScreenPositionToWorld(TouchX, TouchY, WorldLocation, WorldDirection))
	{
		// intersect with a horizontal plane and return the resulting point
		const FPlane IntersectPlane(FVector::ZeroVector, FVector::UpVector);

		return FMath::LinePlaneIntersection(WorldLocation, WorldLocation + (WorldDirection * 100000.0f), IntersectPlane);
	}

	// failed to deproject, return a zero vector
	return FVector::ZeroVector;
}

void AStrategyPlayerController::ResetInteraction()
{
	bAllowInteraction = true;
}

void AStrategyPlayerController::CheckTouchTap(bool& bTapped, bool& bDoubleTapped)
{
	// get the current game time
	const float GameTime = GetWorld()->GetRealTimeSeconds();

	// if the player released touch before the max allowed time since press, we have a tap
	bTapped = (GameTime - LastTapPressTime) < TouchTapMaxAllowedTime;

	if (bTapped)
	{
		// we have a double tap if another tap happened before the last release time
		if ((GameTime - LastTapReleaseTime) < TouchDoubleTapMaxAllowedTime)
		{
			// increase the tap counter
			++TapCount;

		}
		else
		{

			// reset the tap counter
			TapCount = 0;
		}

	}
	else
	{

		// reset the tap counter
		TapCount = 0;
	}

	// we have a double tap if the tap count is not zero
	bDoubleTapped = TapCount >= 1;

	// save the tap release time
	LastTapReleaseTime = GameTime;
}
