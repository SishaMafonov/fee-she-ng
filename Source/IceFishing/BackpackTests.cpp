#include "BackpackComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "LakeGameMode.h"
#include "FishSpecies.h"
#include "SBackpack.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridTest, "IceFishing.Backpack.Storage",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FGridTest::RunTest(const FString& Parameters)
{
    FPackStorage Grid;
    TestEqual(TEXT("Starter footprint"), Grid.UsedCells(), 18);
    TestTrue(TEXT("One rocket"),Grid.At({5,0})==EPackItem::Firework && Grid.Bounds(EPackItem::Firework).Area()==1);
    TestFalse(TEXT("Rocket protects its cell"),Grid.Move(EPackItem::Bait,{5,0}));
    TestTrue(TEXT("Move rocket"),Grid.Move(EPackItem::Firework,{8,9}));
    TestTrue(TEXT("Single use"),Grid.UseFirework() && !Grid.UseFirework());
    TestTrue(TEXT("Cell freed"),Grid.At({8,9})==EPackItem::None && Grid.UsedCells()==17);
    TestFalse(TEXT("Cannot move a used rocket"),Grid.Move(EPackItem::Firework,{1,2}));
    TestTrue(TEXT("One starter jar of ten worms"),Grid.JarCount()==1 && Grid.BaitCount()==10);
    TestTrue(TEXT("Only worms at the start"),Grid.EquippedBait()==EBait::Worms && !Grid.HasOtherBait() &&
        !Grid.EquipBait(EBait::Minnows) && !Grid.CycleBait());
    TestTrue(TEXT("Bait in one cell"),Grid.At({4,0})==EPackItem::Bait && Grid.Bounds(EPackItem::Bait).Area()==1);
    TestFalse(TEXT("Bait cannot overlap rod"),Grid.Move(EPackItem::Bait,{0,8}));
    TestFalse(TEXT("Container cannot overlap bait"),Grid.Move(EPackItem::Container,{3,0}));
    TestTrue(TEXT("Move bait"),Grid.Move(EPackItem::Bait,{6,6}));
    TestTrue(TEXT("Original slot freed"),Grid.At({4,0})==EPackItem::None);
    for (int32 I=10; I>0; --I)
        TestTrue(TEXT("One worm per use"),Grid.UseBait() && Grid.BaitCount()==I-1);
    TestFalse(TEXT("No eleventh worm"),Grid.UseBait());
    TestTrue(TEXT("Empty stack still visible"),Grid.BaitCount()==0 && Grid.At({6,6})==EPackItem::Bait);
    TestTrue(TEXT("Two jars refill the moved stack"),Grid.BuyJars(2) && Grid.BaitCount()==20 &&
        Grid.JarCount()==2 && Grid.Balance()==8000 && Grid.At({6,6})==EPackItem::Bait);
    TestTrue(TEXT("A partial jar still occupies one spot"),Grid.UseBait() && Grid.BaitCount()==19 && Grid.JarCount()==2);
    TestTrue(TEXT("Ten jars stay in one cell"),Grid.BuyJars(8) && Grid.BaitCount()==99 &&
        Grid.JarCount()==10 && Grid.UsedCells()==17);
    Grid.StoreFish(TEXT("Perch"));
    Grid.SellAll();
    TestTrue(TEXT("Full jars cannot split across cells"),Grid.BuyJars(2) && Grid.BaitCount()==119 &&
        Grid.BaitStacks().Num()==2 && Grid.BaitStacks()[0].Units==99 && Grid.BaitStacks()[1].Units==20 &&
        Grid.BaitIndexAt({4,0})==1 && Grid.UsedCells()==18);
    TestFalse(TEXT("Bait stacks cannot overlap"),Grid.Move(EPackItem::Bait,{6,6},1));
    TestFalse(TEXT("Overflow cell blocks the container"),Grid.Move(EPackItem::Container,{4,0}));
    for (int32 I=0; I<20; ++I) Grid.UseBait();
    TestTrue(TEXT("Overflow cell freed first"),Grid.At({4,0})==EPackItem::None && Grid.UsedCells()==17 &&
        Grid.BaitCount()==99 && Grid.BaitIndexAt({6,6})==0);
    for (int32 I=0; I<9; ++I) Grid.UseBait();
    TestTrue(TEXT("Refill the existing stack first"),Grid.BuyJars(1) && Grid.BaitCount()==100 &&
        Grid.JarCount()==10 && Grid.UsedCells()==17);
    for (int32 Row = 0; Row < 10; ++Row)
        TestTrue(TEXT("Entire rod column"), Grid.At({0, Row}) == EPackItem::Rod);
    TestFalse(TEXT("Rod cannot overlap container"), Grid.Move(EPackItem::Rod, {2,0}));
    TestFalse(TEXT("Rod cannot leave bottom edge"), Grid.Move(EPackItem::Rod, {5,1}));
    TestFalse(TEXT("Drill stays essential"), Grid.Move(EPackItem::Drill, {6,3}));
    TestFalse(TEXT("No negative coordinates"), Grid.Move(EPackItem::Container, {-1,3}));
    TestFalse(TEXT("No partial fit"), Grid.Move(EPackItem::Container, {8,8}));
    TestTrue(TEXT("Failed moves leave items intact"), Grid.At({3,1}) == EPackItem::Container);
    TestTrue(TEXT("Bottom right corner fits"), Grid.Move(EPackItem::Container, {7,8}));
    TestTrue(TEXT("Rod can use freed column"), Grid.Move(EPackItem::Rod, {1,0}));
    TestFalse(TEXT("No empty fish entries"), Grid.StoreFish(NAME_None));
    for (int32 I=0; I<FPackStorage::FishCapacity; ++I)
        TestTrue(TEXT("Store catch"), Grid.StoreFish(TEXT("Perch")));
    TestFalse(TEXT("Full container"), Grid.StoreFish(TEXT("Pike")));
    TestTrue(TEXT("Move filled container"), Grid.Move(EPackItem::Container, {2,2}));
    TestEqual(TEXT("Catch preserved"), Grid.Catch().Num(), FPackStorage::FishCapacity);
    FPackStorage Mixed;
    Mixed.StoreFish(TEXT("Angler"));
    Mixed.SellAll();
    TestTrue(TEXT("Different types use separate cells"),Mixed.BuyJars(10,EBait::Sweetcorn) &&
        Mixed.BuyJars(1,EBait::Shrimp) && Mixed.BuyJars(1,EBait::Sweetcorn) &&
        Mixed.BaitStacks().Num()==4 && Mixed.BaitStacks()[1].Units==100 &&
        Mixed.BaitStacks()[2].Type==EBait::Shrimp && Mixed.BaitStacks()[3].Type==EBait::Sweetcorn);
    TestTrue(TEXT("A purchase leaves the current bait equipped"),Mixed.EquippedBait()==EBait::Worms &&
        Mixed.BaitCount()==10 && Mixed.BaitCount(EBait::Sweetcorn)==110 && Mixed.CycleBait());
    TestTrue(TEXT("Use only newest matching stack"),Mixed.UseBait() && Mixed.BaitStacks()[3].Units==9 &&
        Mixed.BaitCount(EBait::Shrimp)==10 && Mixed.BaitCount(EBait::Worms)==10);
    for (int32 I=0; I<109; ++I) Mixed.UseBait();
    TestTrue(TEXT("No fallback spending when empty"),!Mixed.UseBait() && Mixed.BaitStacks().Num()==2 &&
        Mixed.HasOtherBait() && Mixed.CycleBait() && Mixed.EquippedBait()==EBait::Shrimp && Mixed.BaitCount()==10);
    return true;
}

namespace
{
    class FPackInteraction final : public IAutomationLatentCommand
    {
        FAutomationTestBase& Test;
        TWeakObjectPtr<APlayerController> User;
        float Next = 0;
        int32 Step = 0;

        void Photo(const TCHAR* Name)
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("LakePhotos")))
                FScreenshotRequest::RequestScreenshot(FString(Name)+TEXT(".png"),true,false);
        }

        void Drag(SWidget& Widget, FVector2D From, FVector2D To)
        {
            const FGeometry G = Widget.GetCachedGeometry();
            const auto Space = G.GetLocalSize();
            const float Scale = FMath::Min(1.25f, (Space/FVector2D(1000,762)).GetMin()*.94f);
            auto Cursor = [&](FVector2D P) {
                return G.LocalToAbsolute((P-FVector2D(500,381))*Scale + Space*.5f);
            };
            const TSet<FKey> Buttons = {EKeys::LeftMouseButton};
            const FPointerEvent Down(0,Cursor(From),Cursor(From),Buttons,EKeys::LeftMouseButton,0,FModifierKeysState());
            const FPointerEvent Up(0,Cursor(To),Cursor(From),Buttons,EKeys::LeftMouseButton,0,FModifierKeysState());
            Widget.OnMouseButtonDown(G, Down);
            Widget.OnMouseMove(G, Up);
            Widget.OnMouseButtonUp(G, Up);
        }

    public:
        FPackInteraction(FAutomationTestBase& InTest, APlayerController* PC) : Test(InTest), User(PC) {}
        virtual bool Update() override
        {
            APlayerController* PC = User.Get();
            ALakeWalker* Pawn = PC ? Cast<ALakeWalker>(PC->GetPawn()) : nullptr;
            if (!Test.TestNotNull(TEXT("Local walker"),Pawn)) return true;
            const float Now = Pawn->GetWorld()->GetTimeSeconds();
            if (Now < Next) return false;
            Next = Now + .6f;
            UBackpackComponent* Pack = Pawn->Backpack;
            auto Focus = FSlateApplication::Get().GetKeyboardFocusedWidget();
            switch (Step++)
            {
                case 0:
                    Test.TestEqual(TEXT("Default drill"), Pack->DrillLevel, 1);
                    Test.TestTrue(TEXT("Starts empty"), Pack->Storage.Catch().Num()==0);
                    PC->InputKey(EKeys::B,IE_Pressed,1,false);
                    break;
                case 1:
                    PC->InputKey(EKeys::B,IE_Released,0,false);
                    Test.TestTrue(TEXT("B opens backpack"),Pack->IsOpen());
                    Test.TestTrue(TEXT("Modal input"),PC->IsMoveInputIgnored() && PC->IsLookInputIgnored() && PC->bShowMouseCursor);
                    Photo(TEXT("Backpack"));
                    break;
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                case 16:
                case 17:
                case 18:
                    if (!Test.TestTrue(TEXT("Pack focused"),Focus.IsValid() && Focus->GetType()==TEXT("SBackpack")))
                    {
                        Pack->Close();
                        return true;
                    }
                    if (Step==3)
                    {
                        Drag(*Focus,{72,350},{170,350});
                        Test.TestTrue(TEXT("Overlap rejected"),Pack->Storage.At({0,5})==EPackItem::Rod);
                        Drag(*Focus,{72,350},{558,400});
                        Test.TestTrue(TEXT("Rod moved to column ten"),Pack->Storage.At({9,9})==EPackItem::Rod);
                    }
                    else if (Step==4)
                    {
                        Photo(TEXT("BackpackRod"));
                    }
                    else if (Step==5)
                    {
                        Drag(*Focus,{151,171},{307,526});
                        Test.TestTrue(TEXT("Container moved"),Pack->Storage.At({4,7})==EPackItem::Container);
                        for (const auto& Entry : LakeFish::Species)
                            Test.TestTrue(Entry.Label,Pack->Storage.StoreFish(Entry.Id));
                        Test.TestEqual(TEXT("One of each fills the container"),Pack->Storage.Catch().Num(),FPackStorage::FishCapacity);
                    }
                    else if (Step==6)
                    {
                        Photo(TEXT("BackpackFish"));
                    }
                    else if (Step==7)
                    {
                        Drag(*Focus,{289,165},{180,272});
                        Test.TestTrue(TEXT("Bait stack moves intact"),Pack->Storage.At({2,2})==EPackItem::Bait &&
                            Pack->Storage.BaitCount()==10);
                    }
                    else if (Step==8)
                    {
                        Photo(TEXT("BackpackBait"));
                    }
                    else if (Step==9)
                    {
                        Test.TestTrue(TEXT("Buy past the first cell"),Pack->Storage.BuyJars(10) &&
                            Pack->Storage.BaitIndexAt({0,0})==1);
                        Drag(*Focus,{74,166},{237,272});
                        Test.TestTrue(TEXT("Move just the overflow stack"),Pack->Storage.BaitIndexAt({3,2})==1 &&
                            Pack->Storage.BaitIndexAt({2,2})==0 && Pack->Storage.At({0,0})==EPackItem::None);
                    }
                    else if (Step==10)
                    {
                        Photo(TEXT("BackpackBaitStacks"));
                    }
                    else if (Step==11)
                    {
                        Drag(*Focus,{180,272},{180,272});
                        for (int32 I=0; I<110; ++I) Pack->Storage.UseBait();
                    }
                    else if (Step==12)
                    {
                        Photo(TEXT("BackpackBaitEmpty"));
                    }
                    else if (Step==13)
                    {
                        Drag(*Focus,{688,635},{688,635});
                    }
                    else if (Step==14)
                    {
                        Photo(TEXT("BackpackDrill"));
                    }
                    else if (Step==15)
                    {
                        Drag(*Focus,{343,166},{343,166});
                    }
                    else if (Step==16)
                    {
                        Photo(TEXT("BackpackFirework"));
                    }
                    else if (Step==17)
                    {
                        auto& Box = Pack->Storage;
                        Box.SellAll();
                        for (int32 I=1; I<LakeBait::Count; ++I)
                            Test.TestTrue(TEXT("Add a new jar"),Box.BuyJars(1,EBait(I)));
                        Test.TestTrue(TEXT("Empty pack uses purchase"),Box.EquippedBait()==EBait::Sweetcorn);
                        Drag(*Focus,{236,166},{236,272});
                        Test.TestTrue(TEXT("Dragging does not equip"),Box.EquippedBait()==EBait::Sweetcorn &&
                            Box.BaitIndexAt({3,2})==4);
                        Drag(*Focus,{236,272},{236,272});
                        Test.TestTrue(TEXT("Click equips moved jar"),Box.EquippedBait()==EBait::Anchovies);
                    }
                    else if (Step==18) Photo(TEXT("BackpackMixedBait"));
                    else
                    {
                        Drag(*Focus,{931,54},{931,54});
                        Test.TestFalse(TEXT("Close button"),Pack->IsOpen());
                        Test.TestFalse(TEXT("Controls restored"),PC->IsMoveInputIgnored() || PC->IsLookInputIgnored() || PC->bShowMouseCursor);
                        Pack->Open(PC);
                        Test.TestTrue(TEXT("Placement survives reopen"),Pack->Storage.At({9,0})==EPackItem::Rod);
                        Test.TestTrue(TEXT("No refill on reopen"),Pack->Storage.At({2,2})==EPackItem::Bait &&
                            Pack->Storage.BaitCount(EBait::Worms)==0 && Pack->Storage.EquippedBait()==EBait::Anchovies);
                        const auto Reopened = FSlateApplication::Get().GetKeyboardFocusedWidget();
                        if (Reopened.IsValid())
                        {
                            const FKeyEvent B(EKeys::B,FModifierKeysState(),0,false,0,0);
                            Reopened->OnKeyDown(Reopened->GetCachedGeometry(),B);
                        }
                        Test.TestFalse(TEXT("B closes backpack"),Pack->IsOpen());
                        if (Pack->IsOpen()) Pack->Close();
                        Pack->Storage = FPackStorage();
                        return true;
                    }
                    break;
            }
            return false;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPackTest, "IceFishing.Backpack.Popup",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPackTest::RunTest(const FString& Parameters)
{
    auto* Client = GEngine->GameViewport;
    auto* PC = Client && Client->GetWorld() ? Client->GetWorld()->GetFirstPlayerController() : nullptr;
    if (!TestNotNull(TEXT("Player controller"), PC)) return false;
    ADD_LATENT_AUTOMATION_COMMAND(FPackInteraction(*this, PC));
    return true;
}
#endif
