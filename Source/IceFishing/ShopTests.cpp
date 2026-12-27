#include "TackleShop.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "LakeGameMode.h"
#include "BackpackComponent.h"
#include "FishingComponent.h"
#include "FishSpecies.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMarketTest,"IceFishing.Shop.Market",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FMarketTest::RunTest(const FString& Parameters)
{
    FPackStorage Box;
    int32 Level = 1;
    TestTrue(TEXT("Starting stock"),Box.Balance()==10000 && Box.JarStock()==100 && Box.BaitCount()==10);
    TestFalse(TEXT("No credit for rod"),Box.UpgradeRod(Level));
    TestFalse(TEXT("Invalid quantity"),Box.BuyJars(0) || Box.BuyJars(-1) || Box.BuyJars(MAX_int32));
    TestTrue(TEXT("Fill starter cell"),Box.BuyJars(9) && Box.BaitCount()==100 && Box.UsedCells()==18);
    TestTrue(TEXT("Next jar skips the rocket"),Box.BuyJars(1) && Box.Balance()==0 && Box.BaitCount()==110 &&
        Box.BaitIndexAt({6,0})==1 && Box.UsedCells()==19 && Box.JarStock()==90);
    auto EmptyBait = [&Box]() {
        for (int32 I=Box.BaitCount(); I>0; --I) Box.UseBait();
    };
    EmptyBait();
    TestTrue(TEXT("No credit for bait"),!Box.BuyJars(1) && Box.BaitCount()==0 && Box.JarStock()==90);
    for (const auto& Species : LakeFish::Species)
    {
        TestTrue(Species.Label,Species.PriceCents()>LakeBait::Get(EBait::Worms).JarPrice);
        Box.StoreFish(Species.Id);
    }
    const int32 Total = Box.CatchValue();
    TestTrue(TEXT("No unknown sale"),!Box.SellOne(TEXT("Boot")));
    TestTrue(TEXT("Sell just one perch"),Box.SellOne(TEXT("Perch"))==4000 && Box.Catch().Num()==9);
    TestTrue(TEXT("No double sale"),!Box.SellOne(TEXT("Perch")));
    TestTrue(TEXT("Empty the container"),Box.SellAll()==Total-4000 && Box.Catch().Num()==0 && !Box.SellAll());
    TestTrue(TEXT("Upgrade exactly once"),Box.UpgradeRod(Level) && Level==2 && !Box.UpgradeRod(Level) && Box.Balance()==Total-50000);
    TestTrue(TEXT("Bulk purchase wraps to the next row"),Box.BuyJars(89) && Box.JarStock()==1 &&
        Box.BaitCount()==890 && Box.JarCount()==89 && Box.UsedCells()==26 && Box.BaitIndexAt({4,1})==5 &&
        Box.BaitIndexAt({7,1})==8 && Box.BaitStacks()[8].Units==90);
    EmptyBait();
    TestTrue(TEXT("Only original empty jar remains"),Box.UsedCells()==18 && Box.BaitIndexAt({4,0})==0);
    const int32 Balance = Box.Balance();
    TestTrue(TEXT("Insufficient stock is atomic"),!Box.BuyJars(2) && Box.JarStock()==1 &&
        Box.Balance()==Balance && Box.BaitCount()==0);
    TestTrue(TEXT("Sold out"),Box.BuyJars(1) && Box.BaitCount()==10 && Box.JarStock()==0 && !Box.BuyJars(1));
    TestTrue(TEXT("Independent shop stocks"),Box.JarStock(EBait::Sweetcorn)==100 && Box.JarsAvailable(EBait::Worms)==0);
    FPackStorage Market;
    TestTrue(TEXT("Expensive bait requires a sale"),!Market.BuyJars(1,EBait::Anchovies) &&
        Market.Balance()==10000 && Market.JarStock(EBait::Anchovies)==100 && Market.UsedCells()==18);
    Market.StoreFish(TEXT("Angler"));
    Market.SellAll();
    for (int32 I=0; I<LakeBait::Count; ++I)
    {
        const auto Type = EBait(I);
        const auto Cost = LakeBait::Get(Type).JarPrice;
        const int32 Before = Market.Balance();
        TestTrue(TEXT("Increasing prices"),!I || Cost>LakeBait::Types[I-1].JarPrice);
        TestTrue(TEXT("Selected jar price and stock"),Market.BuyJars(1,Type) &&
            Market.Balance()==Before-Cost && Market.JarStock(Type)==99 && Market.BaitCount(Type)==(I ? 10 : 20));
    }
    return true;
}

namespace
{
    class FShopTrip final : public IAutomationLatentCommand
    {
        FAutomationTestBase& Test;
        TWeakObjectPtr<ALakeWalker> Pawn;
        FPackStorage Saved;
        FTransform Start;
        FRotator Rotation;
        int32 Level = 1;
        int32 Step = 0;
        float Next = 0;
        float Deadline = 0;
        int32 Value = 0;

        void Photo(const TCHAR* Name)
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("LakePhotos")))
                FScreenshotRequest::RequestScreenshot(FString(Name)+TEXT(".png"),true,false);
        }

        void Click(SWidget& Widget,FVector2D P)
        {
            const FGeometry G = Widget.GetCachedGeometry();
            const auto Design = FVector2D(1100,760);
            const float Scale = FMath::Min(1.35f,(G.GetLocalSize()/Design).GetMin()*.94f);
            const auto Pos = G.LocalToAbsolute((P-Design*.5f)*Scale+G.GetLocalSize()*.5f);
            const TSet<FKey> Buttons = {EKeys::LeftMouseButton};
            const FPointerEvent Mouse(0,Pos,Pos,Buttons,EKeys::LeftMouseButton,0,FModifierKeysState());
            Widget.OnMouseButtonDown(G,Mouse);
            Widget.OnMouseButtonUp(G,Mouse);
        }

    public:
        FShopTrip(FAutomationTestBase& InTest,ALakeWalker* P) : Test(InTest),Pawn(P) {}

        virtual bool Update() override
        {
            if (!Test.TestTrue(TEXT("Shop player"),Pawn.IsValid() && Pawn->Shop)) return true;
            auto* PC = CastChecked<APlayerController>(Pawn->GetController());
            const float Now = Pawn->GetWorld()->TimeSeconds;
            if (Now<Next) return false;
            Next = Now+.62f;
            auto* Movement = Pawn->GetCharacterMovement();
            auto* Pack = Pawn->Backpack;
            auto& Box = Pack->Storage;
            auto Tap = [&](FKey Key) {
                PC->InputKey(Key,IE_Pressed,1,false);
                PC->InputKey(Key,IE_Released,0,false);
            };
            auto Stand = [&](FVector P,FRotator View) {
                Movement->StopMovementImmediately();
                Movement->SetMovementMode(MOVE_Falling);
                Pawn->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(View);
            };
            auto End = [&]() {
                Pack->Close();
                Pack->RodLevel = Level;
                Box = Saved;
                Stand(Start.GetLocation(),Rotation);
                return true;
            };
            auto Focus = FSlateApplication::Get().GetKeyboardFocusedWidget();
            if (Step>=8 && Step<=12 &&
                !Test.TestTrue(TEXT("Catalogue has focus"),Focus.IsValid() && Focus->GetType()==TEXT("SShop"))) return End();
            if (Step>0 && Now>Deadline)
            {
                Test.AddError(FString::Printf(TEXT("Shop movement blocked at step %d: %s"),Step,*Pawn->GetActorLocation().ToString()));
                return End();
            }
            switch (Step++)
            {
                case 0:
                    Deadline = Now+37;
                    Saved = Box;
                    Start = Pawn->GetActorTransform();
                    Rotation = PC->GetControlRotation();
                    Level = Pack->RodLevel;
                    Box = FPackStorage();
                    Pack->RodLevel = 1;
                    for (const auto& Entry : LakeFish::Species)
                        Test.TestTrue(Entry.Label,Pack->Art(Entry.Id)!=nullptr);
                    for (const auto& Type : LakeBait::Types)
                        Test.TestNotNull(Type.Label,Pack->Art(Type.Icon));
                    for (auto Id : {TEXT("Perch"),TEXT("Perch"),TEXT("Bream"),TEXT("Zander"),TEXT("Angler")})
                        Box.StoreFish(Id);
                    Value = Box.CatchValue();
                    Stand(FVector(-11300,0,278),FRotator(-5,-55,0));
                    Next = Now+1.4f;
                    break;
                case 1:
                    Photo(TEXT("ShopOutside"));
                    break;
                case 2:
                    PC->SetControlRotation(FRotator(-5,-90,0));
                    if (Pawn->GetActorLocation().Y > -650)
                    {
                        Pawn->AddMovementInput(-FVector::RightVector);
                        --Step;
                        Next = Now;
                        break;
                    }
                    Movement->StopMovementImmediately();
                    PC->SetControlRotation(FRotator(-6,9,0));
                    break;
                case 3:
                    Photo(TEXT("ShopDoor"));
                    Test.TestTrue(TEXT("Entry reachable from spawn"),Pawn->Shop->Prompt(Pawn.Get()).Contains(TEXT("Enter")));
                    break;
                case 4:
                    Tap(EKeys::E);
                    Next = Now+1.5f;
                    break;
                case 5:
                    if (!Test.TestTrue(TEXT("Inside on floor"),Pawn->InShop() && Movement->IsMovingOnGround())) return End();
                    Photo(TEXT("ShopRoom"));
                    Tap(EKeys::F);
                    Test.TestFalse(TEXT("No rod in store"),Pawn->Fishing->IsEquipped());
                    break;
                case 6:
                    if (Pawn->GetActorLocation().X-Pawn->Shop->GetActorLocation().X<24)
                    {
                        Pawn->AddMovementInput(FVector::ForwardVector);
                        --Step;
                        Next = Now;
                        break;
                    }
                    Movement->StopMovementImmediately();
                    Test.TestTrue(TEXT("At counter"),Pawn->Shop->Prompt(Pawn.Get()).Contains(TEXT("Maya")));
                    Photo(TEXT("ShopKeeper"));
                    Next = Now+.8f;
                    break;
                case 7:
                    Tap(EKeys::E);
                    break;
                case 8:
                    Photo(TEXT("ShopCatalogue"));
                    Test.TestTrue(TEXT("Modal"),Pack->IsOpen() && PC->IsMoveInputIgnored() && PC->IsLookInputIgnored());
                    break;
                case 9:
                    Click(*Focus,{201,350});
                    Test.TestTrue(TEXT("Insufficient funds"),Box.Balance()==10000 && Pack->RodLevel==1);
                    Click(*Focus,{998,178});
                    Test.TestTrue(TEXT("Single sale"),Box.Balance()==14000 && Box.FishCount(TEXT("Perch"))==1);
                    Click(*Focus,{865,631});
                    Test.TestTrue(TEXT("Sell all"),Box.Balance()==10000+Value && Box.Catch().Num()==0);
                    break;
                case 10:
                    Click(*Focus,{228,350});
                    Click(*Focus,{228,350});
                    Test.TestTrue(TEXT("Single purchase"),Pack->RodLevel==2 && Box.Balance()==Value-40000);
                    Click(*Focus,{302,535});
                    Click(*Focus,{302,535});
                    Click(*Focus,{195,535});
                    Click(*Focus,{197,605});
                    Test.TestTrue(TEXT("Two jars add twenty worms"),Box.BaitCount()==30 && Box.JarStock()==98 && Box.Balance()==Value-42000);
                    break;
                case 11:
                    Photo(TEXT("ShopBought"));
                    break;
                case 12:
                    for (int32 I=0; I<8; ++I) Click(*Focus,{302,535});
                    Click(*Focus,{197,605});
                    Test.TestTrue(TEXT("Shop splits nine jars across two cells"),Box.BaitIndexAt({6,0})==1 &&
                        Box.BaitStacks()[0].Units==100 && Box.BaitStacks()[1].Units==20 && Box.JarCount()==12);
                    Click(*Focus,{390,426});
                    Click(*Focus,{197,605});
                    Test.TestTrue(TEXT("No credit for anchovies"),Box.BaitCount(EBait::Anchovies)==0 && Box.Balance()==Value-51000);
                    Click(*Focus,{313,426});
                    Click(*Focus,{197,605});
                    Test.TestTrue(TEXT("Shrimp tab buys shrimp only"),Box.BaitCount(EBait::Shrimp)==10 &&
                        Box.JarStock(EBait::Shrimp)==99 && Box.BaitCount()==120);
                    Step = 30;
                    break;
                case 30:
                    Photo(TEXT("ShopShrimp"));
                    break;
                case 31:
                    if (!Test.TestTrue(TEXT("Bait shop still focused"),Focus.IsValid() && Focus->GetType()==TEXT("SShop"))) return End();
                    {
                        const FPackStorage FullKit = Box;
                        Box.SetTrialKit(500,EBait::Worms,0);
                        Pack->RodLevel = 1;
                        Click(*Focus,{228,350});
                        Click(*Focus,{197,605});
                        Click(*Focus,{197,605});
                        Test.TestTrue(TEXT("Emergency counter click grants once"),Pack->RodLevel==2 &&
                            Box.Balance()==0 && Box.JarStock()==100 && Box.BaitCount()==3);
                        Box = FullKit;
                    }
                    Focus->OnKeyDown(Focus->GetCachedGeometry(),FKeyEvent(EKeys::Escape,FModifierKeysState(),0,false,0,0));
                    Test.TestFalse(TEXT("Close restores game"),Pack->IsOpen() || PC->IsMoveInputIgnored() || PC->IsLookInputIgnored());
                    PC->SetControlRotation(FRotator(-6,180,0));
                    Step = 13;
                    break;
                case 13:
                    Photo(TEXT("ShopExit"));
                    break;
                case 14:
                    if (Pawn->GetActorLocation().X-Pawn->Shop->GetActorLocation().X > -145)
                    {
                        Pawn->AddMovementInput(-FVector::ForwardVector);
                        --Step;
                        Next = Now;
                        break;
                    }
                    Tap(EKeys::E);
                    Next = Now+1.f;
                    break;
                case 15:
                    Test.TestTrue(TEXT("Back outside"),!Pawn->InShop() && Movement->IsMovingOnGround());
                    Test.TestTrue(TEXT("Transactions survive exit"),Box.BaitCount()==120 && Box.JarStock()==89 &&
                        Box.Balance()==Value-63000 && Box.BaitCount(EBait::Shrimp)==10 && Pack->RodLevel==2);
                    Tap(EKeys::F);
                    break;
                case 16:
                {
                    TInlineComponentArray<UStaticMeshComponent*> Parts(Pawn.Get());
                    Test.TestTrue(TEXT("Equipped upgraded rod"),Parts.ContainsByPredicate([](UStaticMeshComponent* Part) {
                        return Part->IsVisible() && GetNameSafe(Part->GetStaticMesh())==TEXT("AnglerRod2");
                    }));
                    Photo(TEXT("ShopRod"));
                    break;
                }
                case 17:
                    Tap(EKeys::F);
                    Stand(FVector(-10534,-565,300),FRotator(-7,189,0));
                    break;
                case 18:
                    Tap(EKeys::E);
                    Next = Now+.9f;
                    break;
                case 19:
                    Test.TestTrue(TEXT("Lake-side door and revisit"),Pawn->InShop() && Box.JarStock()==89);
                    PC->SetControlRotation(FRotator(0,180,0));
                    break;
                case 20:
                    Tap(EKeys::E);
                    break;
                default:
                    Test.TestFalse(TEXT("Exit after revisit"),Pawn->InShop());
                    return End();
            }
            return false;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopTest,"IceFishing.Shop.Visit",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FShopTest::RunTest(const FString& Parameters)
{
    auto* Client = GEngine->GameViewport;
    auto* PC = Client && Client->GetWorld() ? Client->GetWorld()->GetFirstPlayerController() : nullptr;
    auto* Player = PC ? Cast<ALakeWalker>(PC->GetPawn()) : nullptr;
    if (!TestNotNull(TEXT("Local walker"),Player)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FShopTrip(*this,Player));
    return true;
}
#endif
