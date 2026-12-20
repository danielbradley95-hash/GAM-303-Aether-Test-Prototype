#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AetherFacility.generated.h"
class AStaticMeshActor;
class APawn;
class UTextRenderComponent;
class UTextBlock;
class UUserWidget;
UCLASS()
class OUTPOSTMENU_API AAetherFacility : public AActor
{
 GENERATED_BODY()
public:
 AAetherFacility();
 virtual void Tick(float DeltaSeconds) override;
private:
 AStaticMeshActor* Box(FVector Pos,FVector Size,FLinearColor Color,bool Physics=false);
 void Sign(FVector Pos,const FString& Text);
 void Build();
 void ResetBlocks();
 UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Tokens;
 UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Blocks;
 UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Plates;
 UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Doors;
 UPROPERTY() TObjectPtr<AStaticMeshActor> Held;
 UPROPERTY() TObjectPtr<UUserWidget> Overlay;
 UPROPERTY() TObjectPtr<UTextBlock> Status;
 TArray<FVector> BlockStarts;
 FVector Origin=FVector(0,0,20000);
 bool bInside=false,bWon=false,bE=false,bR=false,bM=false,bPlateOne=false,bPlateTwo=false;
 TWeakObjectPtr<APawn> InputPawn;
 bool bAttemptedRestart=false;
 int32 Count=0;
 float Elapsed=0;
};
