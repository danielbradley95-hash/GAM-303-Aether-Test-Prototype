#include "OutpostMenu.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"
#include "Styling/CoreStyle.h"

#include "AetherFacility.h"
#include "EngineUtils.h"
class FOutpostModule : public IModuleInterface {
 FDelegateHandle Handle;
 void OnTick(UWorld* W,ELevelTick,float){
  if(!W || !W->IsGameWorld() || !W->GetMapName().Contains(TEXT("L_ForestRelayOutpost")) || !W->HasBegunPlay()) return;
  for(TActorIterator<AAetherFacility> It(W);It;++It) return;
  W->SpawnActor<AAetherFacility>();
 }
 public: void StartupModule() override {Handle=FWorldDelegates::OnWorldPostActorTick.AddRaw(this,&FOutpostModule::OnTick);}
 void ShutdownModule() override {FWorldDelegates::OnWorldPostActorTick.Remove(Handle);}
};
IMPLEMENT_MODULE(FOutpostModule, OutpostMenu)

namespace
{
    const FLinearColor Gold(0.96f, 0.64f, 0.22f);
    const FLinearColor Ivory(0.91f, 0.94f, 0.91f);
    const FLinearColor Muted(0.60f, 0.72f, 0.67f);
}

UTextBlock* UOutpostMenuWidget::AddText(
    UVerticalBox* Parent, const FString& Content, int32 Size,
    const FLinearColor& Color, float BottomPadding)
{
    UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
    Text->SetText(FText::FromString(Content));
    Text->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), Size));
    Text->SetColorAndOpacity(FSlateColor(Color));
    Text->SetAutoWrapText(true);
    Parent->AddChildToVerticalBox(Text)->SetPadding(FMargin(0, 0, 0, BottomPadding));
    return Text;
}

UButton* UOutpostMenuWidget::AddButton(UVerticalBox* Parent, const FString& Label)
{
    UButton* Button = WidgetTree->ConstructWidget<UButton>();
    Button->SetBackgroundColor(FLinearColor(0.16f, 0.31f, 0.26f));
    UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
    Text->SetText(FText::FromString(Label));
    Text->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 20));
    Text->SetColorAndOpacity(FSlateColor(Ivory));
    Text->SetJustification(ETextJustify::Center);
    Button->AddChild(Text);
    USizeBox* Height = WidgetTree->ConstructWidget<USizeBox>();
    Height->SetHeightOverride(50.0f);
    Height->AddChild(Button);
    Parent->AddChildToVerticalBox(Height)->SetPadding(FMargin(0, 0, 0, 8));
    return Button;
}

void UOutpostMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (!WidgetTree)
    {
        return;
    }

    UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
    Background->SetBrushColor(FLinearColor(0.018f, 0.044f, 0.038f));
    Background->SetHorizontalAlignment(HAlign_Center);
    Background->SetVerticalAlignment(VAlign_Center);
    Background->SetPadding(FMargin(28));
    WidgetTree->RootWidget = Background;

    USizeBox* ColumnWidth = WidgetTree->ConstructWidget<USizeBox>();
    ColumnWidth->SetWidthOverride(480);
    Background->AddChild(ColumnWidth);
    UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
    ColumnWidth->AddChild(Column);

    Title = AddText(Column, TEXT("Aether Test"), 37, Gold, 22);
    Title->SetJustification(ETextJustify::Center);
    Buttons = WidgetTree->ConstructWidget<UVerticalBox>();
    Column->AddChildToVerticalBox(Buttons);
    AddButton(Buttons, TEXT("Play"))->OnClicked.AddDynamic(this, &UOutpostMenuWidget::PlayOutpost);
    AddButton(Buttons, TEXT("Controls"))->OnClicked.AddDynamic(this, &UOutpostMenuWidget::ShowControls);
    AddButton(Buttons, TEXT("Credits"))->OnClicked.AddDynamic(this, &UOutpostMenuWidget::ShowCredits);
    AddButton(Buttons, TEXT("Quit"))->OnClicked.AddDynamic(this, &UOutpostMenuWidget::QuitOutpost);
    Information = AddText(Column, TEXT(""), 17, Muted, 0);
    Information->SetMinDesiredWidth(440.0f);
}

void UOutpostMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();
    ReplayAnimations();
}

void UOutpostMenuWidget::NativeDestruct()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(IntroTimer);
    }
    Super::NativeDestruct();
}

void UOutpostMenuWidget::ReplayAnimations()
{
    UWorld* World = GetWorld();
    if (!World || !Title || !Buttons || IsDesignTime())
    {
        return;
    }

    IntroTime = 0.0f;
    Title->SetRenderOpacity(0.0f);
    for (int32 Index = 0; Index < Buttons->GetChildrenCount(); ++Index)
    {
        UWidget* Row = Buttons->GetChildAt(Index);
        Row->SetRenderTranslation(FVector2D(0.0, 38.0));
        Row->SetRenderOpacity(0.0f);
        Row->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
    // Limit catch-up after loading so the intro cannot finish in a single frame.
    World->GetTimerManager().ClearTimer(IntroTimer);
    IntroTimer = World->GetTimerManager().SetTimerForNextTick(
        this, &UOutpostMenuWidget::AdvanceIntro);
}

void UOutpostMenuWidget::AdvanceIntro()
{
    UWorld* World = GetWorld();
    if (!World || !Title || !Buttons)
    {
        return;
    }
    IntroTime += FMath::Min(World->GetDeltaSeconds(), 0.05f);
    constexpr float FadeDuration = 3.0f;
    constexpr float SlideStart = FadeDuration + 0.5f;
    constexpr float RowDuration = 1.4f;
    constexpr float RowDelay = 0.7f;
    Title->SetRenderOpacity(FMath::Clamp(IntroTime / FadeDuration, 0.0f, 1.0f));

    bool AllRowsVisible = true;
    for (int32 Index = 0; Index < Buttons->GetChildrenCount(); ++Index)
    {
        UWidget* Row = Buttons->GetChildAt(Index);
        const float Start = SlideStart + Index * RowDelay;
        const float Progress = FMath::Clamp((IntroTime - Start) / RowDuration, 0.0f, 1.0f);
        const float Ease = Progress * Progress * (3.0f - 2.0f * Progress);
        Row->SetRenderTranslation(FVector2D(0.0, 38.0 * (1.0f - Ease)));
        Row->SetRenderOpacity(Ease);
        if (Progress >= 1.0f)
        {
            Row->SetVisibility(ESlateVisibility::Visible);
        }
        else
        {
            AllRowsVisible = false;
        }
    }
    if (AllRowsVisible)
    {
        return;
    }
    IntroTimer = World->GetTimerManager().SetTimerForNextTick(
        this, &UOutpostMenuWidget::AdvanceIntro);
}

void UOutpostMenuWidget::PlayOutpost_Implementation()
{
    if (!FPackageName::DoesPackageExist(GameplayLevel.ToString()))
    {
        Information->SetText(FText::FromString(TEXT("Outpost map could not be found. Check Gameplay Level in the menu defaults.")));
        return;
    }
    if (APlayerController* Controller = GetOwningPlayer())
    {
        Controller->SetInputMode(FInputModeGameOnly());
        Controller->SetShowMouseCursor(false);
    }
    UGameplayStatics::OpenLevel(this, GameplayLevel);
}

void UOutpostMenuWidget::ShowControls_Implementation()
{
    DisplayControlsAndRules();
}

void UOutpostMenuWidget::DisplayControlsAndRules()
{
    if (!Information)
    {
        return;
    }
    Information->SetText(FText::FromString(
        TEXT("CONTROLS\nWASD  Move     Mouse  Look     Space  Jump\n\n")
        TEXT("RULES\nExplore the outpost. Press E to enter the facility. Collect five fragments, move blocks onto green plates, and reach the exit. E: interact/drop. R: reset blocks. M: menu.")));
}

void UOutpostMenuWidget::ShowCredits_Implementation()
{
    DisplayMenuCredits();
}

void UOutpostMenuWidget::DisplayMenuCredits()
{
    if (!Information)
    {
        return;
    }
    Information->SetText(FText::FromString(
        FString::Printf(TEXT("CREDITS\nDaniel Bradley\nGAM-303 Design of Virtual Game Environments\nInstructor: %s"),
                        *InstructorName)));
}

void UOutpostMenuWidget::QuitOutpost_Implementation()
{
    UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

AOutpostMenuMode::AOutpostMenuMode()
{
    DefaultPawnClass = nullptr;
    MenuWidgetClass = UOutpostMenuWidget::StaticClass();
}

void AOutpostMenuMode::StartPlay()
{
    Super::StartPlay();
    APlayerController* Controller = GetWorld()->GetFirstPlayerController();
    if (!Controller || !MenuWidgetClass)
    {
        return;
    }
    if (UOutpostMenuWidget* Menu = CreateWidget<UOutpostMenuWidget>(Controller, MenuWidgetClass))
    {
        Menu->AddToViewport();
        FInputModeUIOnly Input;
        Input.SetWidgetToFocus(Menu->TakeWidget());
        Controller->SetInputMode(Input);
        Controller->SetShowMouseCursor(true);
    }
}
