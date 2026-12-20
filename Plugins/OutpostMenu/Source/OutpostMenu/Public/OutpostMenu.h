#pragma once

#include "Blueprint/UserWidget.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
#include "OutpostMenu.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;

UCLASS(Blueprintable)
class OUTPOSTMENU_API UOutpostMenuWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu")
    FString InstructorName = TEXT("[Enter your instructor's name]");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu")
    FName GameplayLevel = TEXT("/Game/ForestRelayOutpost/L_ForestRelayOutpost");

    UFUNCTION(BlueprintNativeEvent, Category = "Menu")
    void PlayOutpost();

    UFUNCTION(BlueprintNativeEvent, Category = "Menu")
    void ShowControls();

    UFUNCTION(BlueprintNativeEvent, Category = "Menu")
    void ShowCredits();

    UFUNCTION(BlueprintCallable, Category = "Menu", meta = (DisplayName = "Display Controls and Rules"))
    void DisplayControlsAndRules();

    UFUNCTION(BlueprintCallable, Category = "Menu", meta = (DisplayName = "Display Menu Credits"))
    void DisplayMenuCredits();

    UFUNCTION(BlueprintNativeEvent, Category = "Menu")
    void QuitOutpost();

    UFUNCTION(BlueprintCallable, Category = "Menu")
    void ReplayAnimations();

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

private:
    UTextBlock* AddText(UVerticalBox* Parent, const FString& Content, int32 Size,
                        const FLinearColor& Color, float BottomPadding);
    UButton* AddButton(UVerticalBox* Parent, const FString& Label);

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> Title;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> Information;

    UPROPERTY(Transient)
    TObjectPtr<UVerticalBox> Buttons;

    void AdvanceIntro();
    FTimerHandle IntroTimer;
    float IntroTime = 0.0f;
};

UCLASS(Blueprintable)
class OUTPOSTMENU_API AOutpostMenuMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AOutpostMenuMode();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Menu")
    TSubclassOf<UOutpostMenuWidget> MenuWidgetClass;

protected:
    virtual void StartPlay() override;
};
