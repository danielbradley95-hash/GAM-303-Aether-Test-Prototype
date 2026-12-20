#include "AetherFacility.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/GameModeBase.h"
AAetherFacility::AAetherFacility(){PrimaryActorTick.bCanEverTick=true;}
AStaticMeshActor* AAetherFacility::Box(FVector P,FVector S,FLinearColor C,bool Physics){
 auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(Origin+P,FRotator::ZeroRotator);
 auto* M=A->GetStaticMeshComponent(); M->SetMobility(EComponentMobility::Movable);
 M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
 A->SetActorScale3D(S/100.0); M->SetCollisionProfileName(Physics?TEXT("PhysicsActor"):TEXT("BlockAll"));
 if(auto* D=M->CreateDynamicMaterialInstance(0)){D->SetVectorParameterValue(TEXT("Color"),C);}
 if(Physics){M->SetMassOverrideInKg(NAME_None,25,true);M->SetSimulatePhysics(true);} return A;
}
void AAetherFacility::Sign(FVector P,const FString& T){
 auto* A=GetWorld()->SpawnActor<AActor>(Origin+P,FRotator::ZeroRotator);
 auto* C=NewObject<UTextRenderComponent>(A); A->SetRootComponent(C); C->RegisterComponent(); A->SetActorLocation(Origin+P); A->SetActorRotation(FRotator(0,180,0)); C->SetText(FText::FromString(T)); C->SetWorldSize(36); C->SetHorizontalAlignment(EHTA_Center); C->SetTextRenderColor(FColor::Cyan);
}
void AAetherFacility::Build(){
 const FLinearColor Gray(.28,.34,.42),Dark(.12,.16,.2),Green(.05,.8,.25),Blue(.05,.7,1),Orange(.85,.35,.06);
 for(int i=0;i<4;i++){
 float X=600+i*1200;
 Box({X,0,-25},{1200,900,50},Gray); Box({X,-475,220},{1200,50,440},Dark); Box({X,475,220},{1200,50,440},Dark); Box({X,0,465},{1200,1000,50},Gray);
 auto* L=GetWorld()->SpawnActor<APointLight>(Origin+FVector(X,0,350),FRotator::ZeroRotator); L->GetLightComponent()->SetMobility(EComponentMobility::Movable); Cast<UPointLightComponent>(L->GetLightComponent())->SetIntensity(18000); Cast<UPointLightComponent>(L->GetLightComponent())->SetAttenuationRadius(1000);
 for(int j=0;j<6;j++) Box({X-500+j*200,0,1},{4,880,2},Dark)->SetActorEnableCollision(false);
 }
 Box({0,0,220},{50,900,440},Dark);Box({4800,0,220},{50,900,440},Dark);
 for(int i=1;i<=3;i++){float X=i*1200; Box({X,-300,220},{50,300,440},Dark);Box({X,300,220},{50,300,440},Dark);Box({X,0,370},{50,300,140},Dark); Doors.Add(Box({X,0,150},{45,300,300},Orange));}
 for(FVector P: {FVector(350,-240,75),FVector(650,240,75),FVector(950,0,75),FVector(2900,-260,340),FVector(3300,250,75)}){auto* T=Box(P,{45,45,45},Blue);T->SetActorRotation(FRotator(45,45,0));T->SetActorEnableCollision(false);Tokens.Add(T);}
 Box({2900,-260,75},{240,240,150},Gray);
 for(FVector P:{FVector(1500,-220,45),FVector(2600,0,45),FVector(3100,0,45)}){Blocks.Add(Box(P,{80,80,80},Orange,true));BlockStarts.Add(Origin+P);}
 Plates.Add(Box({2000,230,8},{150,150,16},Green));Plates.Add(Box({3450,-230,8},{150,150,16},Green));
 Box({4200,0,5},{240,240,10},Blue);Box({4300,-125,125},{25,25,250},Blue);Box({4300,125,125},{25,25,250},Blue);Box({4300,0,250},{25,275,25},Blue);
 Box({3100,350,3},{220,150,6},FLinearColor::Red);
 Sign({1050,0,300},TEXT("01 / COLLECT 3 FRAGMENTS"));Sign({2250,0,300},TEXT("02 / BLOCK ON GREEN PLATE"));Sign({3450,0,300},TEXT("03 / STACK, COLLECT, POWER"));Sign({4650,0,300},TEXT("04 / EXIT"));
}
void AAetherFacility::ResetBlocks(){if(Held){Held->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);Held->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);Held->GetStaticMeshComponent()->SetSimulatePhysics(true);Held=nullptr;}for(int i=0;i<Blocks.Num();i++){auto* M=Blocks[i]->GetStaticMeshComponent();M->SetPhysicsLinearVelocity(FVector::ZeroVector);M->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);Blocks[i]->SetActorLocationAndRotation(BlockStarts[i],FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);}}
void AAetherFacility::Tick(float Dt){
 Super::Tick(Dt);
 auto* PC=GetWorld()->GetFirstPlayerController();
 if(!PC || !PC->IsLocalController()) return;
 if(!PC->GetPawn() && !bAttemptedRestart){
  bAttemptedRestart=true;
  if(auto* Mode=GetWorld()->GetAuthGameMode()) Mode->RestartPlayer(PC);
 }
 APawn* P=PC->GetPawn();
 if(!P) return;
 if(InputPawn.Get()!=P){
  PC->SetInputMode(FInputModeGameOnly());
  PC->SetShowMouseCursor(false);
  PC->ResetIgnoreMoveInput();
  PC->ResetIgnoreLookInput();
  if(auto* LP=PC->GetLocalPlayer()){
   if(auto* Subsystem=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LP)){
    if(auto* Default=LoadObject<UInputMappingContext>(nullptr,TEXT("/Game/Input/IMC_Default.IMC_Default"))) Subsystem->AddMappingContext(Default,0);
    if(auto* Mouse=LoadObject<UInputMappingContext>(nullptr,TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook"))) Subsystem->AddMappingContext(Mouse,0);
   }
  }
  InputPawn=P;
 }

 bool E=PC->IsInputKeyDown(EKeys::E),R=PC->IsInputKeyDown(EKeys::R),M=PC->IsInputKeyDown(EKeys::M);bool Press=E&&!bE,Reset=R&&!bR,Menu=M&&!bM;bE=E;bR=R;bM=M;
 if(!Overlay){Overlay=CreateWidget<UUserWidget>(PC,UUserWidget::StaticClass());if(Overlay&&!Overlay->WidgetTree)Overlay->WidgetTree=NewObject<UWidgetTree>(Overlay,TEXT("AetherWidgetTree"));if(Overlay&&Overlay->WidgetTree){auto* Canvas=Overlay->WidgetTree->ConstructWidget<UCanvasPanel>();Overlay->WidgetTree->RootWidget=Canvas;Status=Overlay->WidgetTree->ConstructWidget<UTextBlock>();Status->SetColorAndOpacity(FSlateColor(FLinearColor::White));auto* Slot=Canvas->AddChildToCanvas(Status);Slot->SetPosition(FVector2D(30,30));Slot->SetAutoSize(true);Overlay->AddToViewport(10);Overlay->SetVisibility(ESlateVisibility::HitTestInvisible);}}
 auto Say=[&](const FString& S){if(Status)Status->SetText(FText::FromString(S));else if(GEngine)GEngine->AddOnScreenDebugMessage(9123,0.2f,FColor::White,S);};
 if(Menu){UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/ForestRelayOutpost/Menu/L_MainMenu")));return;}
 if(!bInside){Say(TEXT("AETHER TEST | Explore the outpost\nE: Enter test facility   M: Main menu"));if(Press){Build();P->SetActorLocation(Origin+FVector(180,0,100),false,nullptr,ETeleportType::TeleportPhysics);PC->SetControlRotation(FRotator::ZeroRotator);bInside=true;}return;}
 if(bWon){Say(FString::Printf(TEXT("TEST COMPLETE!  %d/5 fragments | %.1f seconds\nM: Main menu"),Count,Elapsed));return;}Elapsed+=Dt;
 FVector Pos=P->GetActorLocation();FVector Local=Pos-Origin;
 if(Reset||Local.Z< -100|| (Local.X>2990&&Local.X<3210&&Local.Y>275)){ResetBlocks();float X=Local.X<1200?180:Local.X<2400?1350:2550;P->SetActorLocation(Origin+FVector(X,0,100),false,nullptr,ETeleportType::TeleportPhysics);return;}
 FString Hint=TEXT("E: interact / drop   R: reset blocks   M: menu");
 AStaticMeshActor* Near=nullptr;float Best=190;
 for(AStaticMeshActor* T:Tokens){if(IsValid(T)){T->AddActorWorldRotation(FRotator(0,Dt*60,0));float D=FVector::Dist(Pos,T->GetActorLocation());if(D<Best){Best=D;Near=T;}}}
 if(Near){Hint=TEXT("E: collect energy fragment");if(Press&&!Held){Tokens.Remove(Near);Near->Destroy();Count++;Press=false;}}
 FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
 if(Held){Hint=TEXT("E: drop block");if(Press){Held->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);Held->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);Held->GetStaticMeshComponent()->SetSimulatePhysics(true);Held=nullptr;}}
 else if(Press){FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(P);if(GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+View.Vector()*300,ECC_Visibility,Q)){auto* B=Cast<AStaticMeshActor>(Hit.GetActor());if(B&&Blocks.Contains(B)){Held=B;auto* C=B->GetStaticMeshComponent();C->SetSimulatePhysics(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}}}
 if(Held){FVector Target=Eye+View.Vector()*160;FHitResult H;FCollisionQueryParams Q;Q.AddIgnoredActor(P);Q.AddIgnoredActor(Held);if(GetWorld()->LineTraceSingleByChannel(H,Eye,Target,ECC_Visibility,Q))Target=H.Location-View.Vector()*55;Held->SetActorLocation(Target);}
 for(int i=0;i<Plates.Num();i++){for(AStaticMeshActor* B:Blocks){if(B==Held)continue;FVector D=B->GetActorLocation()-Plates[i]->GetActorLocation();if(FMath::Abs(D.X)<65&&FMath::Abs(D.Y)<65&&D.Z>20&&D.Z<100){if(i==0)bPlateOne=true;else bPlateTwo=true;}}}
 bool Open[]={Count>=3,bPlateOne,Count>=5&&bPlateTwo};for(int i=0;i<3;i++)if(Open[i]){FVector D=Doors[i]->GetActorLocation();D.Z=Origin.Z+600;Doors[i]->SetActorLocation(D);Doors[i]->SetActorEnableCollision(false);}
 if(Local.X>4050&&Local.X<4350&&FMath::Abs(Local.Y)<130&&Count>=5&&bPlateOne&&bPlateTwo)bWon=true;
 Say(FString::Printf(TEXT("AETHER TEST | Fragments %d/5 | %.1fs\nPlate 1: %s   Plate 2: %s\n%s"),Count,Elapsed,bPlateOne?TEXT("ON"):TEXT("OFF"),bPlateTwo?TEXT("ON"):TEXT("OFF"),*Hint));
}
