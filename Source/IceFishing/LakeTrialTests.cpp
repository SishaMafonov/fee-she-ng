#include "LakeJournal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "BackpackComponent.h"
#include "LakeAreas.h"
#include "LakeGameMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Components/BoxComponent.h"
#include "FishAlmanac.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLakeComparisonTest,"IceFishing.Trials.Baseline",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FLakeComparisonTest::RunTest(const FString& Parameters)
{
    using Input = FFishingFight::EInput;
    using Result = FFishingFight::EResult;
    auto* Pack = NewObject<UBackpackComponent>();
    FLakeJournal Log;
    Log.Start(773,*Pack,true);
    auto& Box = Pack->Storage;
    Box.SetTrialKit(100,EBait::Minnows,10);
    Pack->RodLevel = 2;
    const FVector Point(-7200,0,0);
    Log.Event(TEXT("start"),*Pack,Point);
    auto* Book = UFishAlmanac::Load(FString());
    auto Roll = [] { return 99; };
    for (int32 Index : {0,4})
    {
        const auto& Entry = LakeFish::Species[Index];
        FFishingFight Fight;
        TestTrue(TEXT("Settled"),Box.UseBait());
        Log.BeginCast(Point,*Pack,.5f);
        Fight.Begin(0,Pack->RodLevel,Box.EquippedBait());
        Fight.ForcedSpecies = Index;
        Fight.Step(5,Input::Tick,Roll,.5f);
        const float Hook = Fight.BiteAt+Fight.SweepSeconds*.5f;
        Fight.Step(Hook,Input::Press,Roll);
        const float Lift = Hook+(Index==0 ? 9.5f : 33.25f);
        Fight.Step(Lift,Input::Tick,Roll);
        const auto Outcome = Fight.Pull(Lift+.2f,Fight.PullDistance);
        TestTrue(Entry.Label,Outcome==Result::Caught && Fight.SpeciesIndex==Index &&
            FMath::IsNearlyEqual(Fight.LongestHold(Lift),Lift-Hook,.001f));
        TestTrue(TEXT("Kept"),Box.StoreFish(Entry.Id));
        if (Book->RecordCatch(Index)) Log.Event(TEXT("discovery"),*Pack,Point,Entry.Id);
        Log.Finish(Fight,Outcome,Lift+.2f,*Pack,true,.5f);
    }
    const int32 Paid = Box.SellAll();
    Log.Event(TEXT("shop"),*Pack,Point,TEXT("All"),Paid,2);
    TestTrue(TEXT("Two costs and one sale"),Box.BaitCount()==8 && Box.Balance()==20000 &&
        Paid==10000 && !Box.SellAll() && Book->Count()==2);
    Log.Event(TEXT("end"),*Pack,Point);
    AddInfo(TEXT("Baseline journal ")+Log.Session);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLakeReliefTest,"IceFishing.Trials.EmergencyWorms",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FLakeReliefTest::RunTest(const FString& Parameters)
{
    FPackStorage Option;
    Option.SetTrialKit(150,EBait::Worms,0);
    TestTrue(TEXT("One optional purchase after rod"),!Option.BuyFinder(1) && Option.BuyFinder(2) &&
        !Option.BuyFinder(2) && Option.HasFinder() && Option.Balance()==0 && Option.UsedCells()==18);
    FPackStorage Box;
    Box.SetTrialKit(500,EBait::Anchovies,0);
    int32 Rod = 1;
    TestFalse(TEXT("Affordable worms disqualify even with expensive bait selected"),Box.ClaimWorms());
    TestTrue(TEXT("Last money on rod"),Box.UpgradeRod(Rod) && Box.Balance()==0 && Box.ClaimWorms());
    TestTrue(TEXT("Only once, no stock change"),!Box.ClaimWorms() && Box.BaitStacks().Num()==1 &&
        Box.BaitCount()==3 && Box.EquippedBait()==EBait::Worms && Box.JarStock()==100);
    FPackStorage Losses = Box;
    for (int32 I=0; I<3; ++I)
    {
        TestFalse(TEXT("No repeated claim"),Losses.ClaimWorms());
        TestTrue(TEXT("Paid for lost cast"),Losses.UseBait());
    }
    TestTrue(TEXT("Eligible after three losses"),Losses.ClaimWorms() && Losses.BaitCount()==3);
    FFishingFight Fight;
    using Input = FFishingFight::EInput;
    auto Zero = [] { return 0; };
    TestTrue(TEXT("Paid once"),Box.UseBait());
    Fight.Begin(0,Rod);
    Fight.Step(6.78f,Input::Press,Zero);
    Fight.Step(16.3f,Input::Tick,Zero);
    TestTrue(TEXT("Back in business"),Fight.Pull(16.5f,5)==FFishingFight::EResult::Caught &&
        Box.StoreFish(LakeFish::Species[Fight.SpeciesIndex].Id) && Box.SellAll()==4000 &&
        Box.Balance()==4000 && Box.BaitCount()==2);
    Box.SetTrialKit(0,EBait::Worms,0);
    Box.StoreFish(TEXT("Perch"));
    TestFalse(TEXT("Sell first"),Box.ClaimWorms());
    Box.SetTrialKit(100000,EBait::Worms,0);
    for (int32 I=0; I<LakeBait::Count; ++I)
    {
        TestTrue(TEXT("Buy remaining stock"),Box.BuyJars(100,EBait(I)));
        while (Box.UseBait()) {}
    }
    TestTrue(TEXT("Sold out with money"),Box.ClaimWorms() && Box.JarStock()==0 && Box.BaitCount()==3);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLakePikeTest,"IceFishing.Trials.Pike",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FLakePikeTest::RunTest(const FString& Parameters)
{
    using Input = FFishingFight::EInput;
    using Result = FFishingFight::EResult;
    using Pull = FFishingFight::EPull;
    auto Zero = [] { return 0; };
    auto Start = [&](bool Wide=false,float Offset=0.f,int32 Species=4)
    {
        FFishingFight F;
        F.Begin(0,2,EBait::Minnows);
        F.ForcedSpecies=Species;
        F.WideHook=Wide;
        F.PikeTrial=true;
        F.Step(5,Input::Tick,Zero);
        F.Step(F.BiteAt+.5f*F.SweepSeconds+Offset,Input::Press,Zero);
        return F;
    };
    TestFalse(TEXT("120 ms band rejects +90 ms"),Start(false,.09f).Held);
    TestTrue(TEXT("240 ms band"),Start(true,-.119f).Held && Start(true,.119f).Held && !Start(true,.121f).Held);
    auto Perch = Start(false,0,0);
    Perch.Step(Perch.HookedAt+9.5f,Input::Tick,Zero);
    TestTrue(TEXT("Perch comparison"),!Perch.ActiveReel && Perch.Pull(Perch.HookedAt+10,5)==Result::Caught);
    auto Edge = Start();
    Edge.Line=99.99f;
    Edge.Tension=99.99f;
    TestTrue(TEXT("Break takes priority"),Edge.Step(Edge.HookedAt+.01f,Input::Tick,Zero)==Result::Snapped &&
        Edge.Progress==100);
    for (int32 Policy=0; Policy<3; ++Policy)
    {
        float First = 0;
        for (int32 FPS : {30,60,120})
        {
            auto F = Start();
            Result Outcome = Result::Continue;
            float Elapsed = 0;
            int32 Warnings=0;
            for (int32 Frame=0; Frame<60*FPS && Outcome==Result::Continue; ++Frame)
            {
                Elapsed = float(Frame)/FPS;
                const float Now = F.HookedAt+Elapsed;
                // The same timed response at each FPS, 200 ms after the cue.
                // Resume after the first two full pulls and the shorter tired pull.
                const bool Ease = Policy==1 || (Policy==2 &&
                    ((Elapsed>=2.7f && Elapsed<5.2f) || (Elapsed>=7.7f && Elapsed<10.2f) ||
                     (Elapsed>=12.7f && Elapsed<14.6f)));
                const auto Old = F.Resistance;
                Outcome = F.Step(Now,F.Held==Ease ? (Ease ? Input::Release : Input::Press) : Input::Tick,Zero);
                if (F.Resistance==Pull::Warning && Old!=F.Resistance) ++Warnings;
                if (F.Phase==FFishingFight::EPhase::Pulling)
                {
                    const float Load = F.Tension, Energy = F.Stamina;
                    F.Step(Now+.25f,Input::Release,Zero);
                    TestTrue(TEXT("Frozen during lift"),Load==F.Tension && Energy==F.Stamina && !F.Held);
                    Outcome = F.Pull(Now+.5f,5);
                }
            }
            TestTrue(TEXT("Input outcome"),Outcome==(Policy==0 ? Result::Snapped : Policy==1 ?
                Result::TooSlow : Result::Caught) && (Policy==1 || Warnings>0));
            TestTrue(TEXT("Time within slowest frame"),First==0 || FMath::Abs(Elapsed-First)<=1.f/30+.001f);
            if (!First) First=Elapsed;
            AddInfo(FString::Printf(TEXT("Policy %d at %d FPS, %.3f s, %d warnings"),Policy,FPS,Elapsed,Warnings));
        }
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLakeCareerTest,"IceFishing.Trials.Career",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FLakeCareerTest::RunTest(const FString& Parameters)
{
    const FString Slot = TEXT("CareerTest_")+FGuid::NewGuid().ToString();
    const FString Legacy = Slot+TEXT("_old");
    TArray<uint8> Copy;
    if (UGameplayStatics::LoadDataFromSlot(Copy,TEXT("FishAlmanac_WinterLake"),0))
    {
        TestTrue(TEXT("Copy legacy bytes"),UGameplayStatics::SaveDataToSlot(Copy,Legacy,0));
        auto* Source = UFishAlmanac::Load(Legacy);
        auto* Import = UFishAlmanac::Load(Slot,Legacy);
        AddInfo(FString::Printf(TEXT("Legacy copy %d bytes, %d discoveries"),Copy.Num(),Source->Count()));
        TestFalse(TEXT("Readable legacy format"),Source->HasUnsavedChanges());
        Import->SavePack(*NewObject<UBackpackComponent>());
        Import = UFishAlmanac::Load(Slot);
        for (int32 I=0; I<LakeFish::Count; ++I)
            TestTrue(TEXT("Migrated flag, size unknown"),Import->HasCaught(I)==Source->HasCaught(I) &&
                !Import->Record(I).LongestMM && !Import->Record(I).HeaviestG);
        TestTrue(TEXT("Unlock unchanged"),Import->IsNextLevelUnlocked()==Source->IsNextLevelUnlocked());
        UGameplayStatics::DeleteGameInSlot(Slot,0);
        UGameplayStatics::DeleteGameInSlot(Legacy,0);
    }
    auto* Old = UFishAlmanac::Load(Legacy);
    for (int32 I=0; I<LakeFish::Count; ++I) Old->RecordCatch(I);
    auto* Book = UFishAlmanac::Load(Slot,Legacy);
    auto* Pack = NewObject<UBackpackComponent>();
    auto Reload = [&]()
    {
        Book = UFishAlmanac::Load(Slot);
        Pack = NewObject<UBackpackComponent>();
        TestTrue(TEXT("Restored v1"),Book->RestorePack(*Pack));
        TestTrue(TEXT("All discoveries and unlock retained"),Book->Count()==10 && Book->IsNextLevelUnlocked());
    };
    TestFalse(TEXT("Legacy has no wallet"),Book->RestorePack(*Pack));
    Pack->Storage.SetTrialKit(800,EBait::Worms,0);
    TestTrue(TEXT("Upgrade and purchase"),Pack->Storage.UpgradeRod(Pack->RodLevel) &&
        Pack->Storage.BuyJars(1,EBait::Anchovies));
    Pack->Storage.Move(EPackItem::Rod,{9,0});
    Pack->Storage.UseFirework();
    Book->SavePack(*Pack);
    Reload();
    TestTrue(TEXT("Purchases and layout retained, stock refreshed"),Pack->RodLevel==2 &&
        Pack->Storage.Balance()==8000 && Pack->Storage.BaitCount()==10 &&
        Pack->Storage.EquippedBait()==EBait::Anchovies && Pack->Storage.JarStock(EBait::Anchovies)==100 &&
        !Pack->Storage.HasFirework() && Pack->Storage.At({9,9})==EPackItem::Rod);
    while (Pack->Storage.UseBait()) {}
    Book->SavePack(*Pack);
    Reload();
    TestTrue(TEXT("Last settled bait stays spent"),!Pack->Storage.BaitCount() && !Pack->Storage.HasOtherBait());
    const int32 Previous = Book->Record(4).Landed;
    Pack->Storage.StoreFish(TEXT("Pike"));
    Book->RecordCatch(4,720,3300,Pack);
    Reload();
    TestTrue(TEXT("Unsold record restored once"),Pack->Storage.Catch().Num()==1 &&
        Book->Record(4).Landed==Previous+1 && Book->Record(4).LongestMM==720);
    Book->RecordCatch(4,650,3500,Pack);
    Book->RecordCatch(4,430,700,Pack);
    const auto Best = Book->Record(4);
    TestTrue(TEXT("Independent maxima survive smaller repeats"),Best.Landed==Previous+3 &&
        Best.LongestMM==720 && Best.HeaviestG==3500);
    TestEqual(TEXT("Fixed payout"),Pack->Storage.SellAll(),6000);
    Book->SavePack(*Pack);
    Reload();
    TestTrue(TEXT("No duplicate sale, grant or record"),Pack->Storage.Balance()==14000 &&
        !Pack->Storage.SellAll() && !Pack->Storage.BaitCount() && Book->Record(4).Landed==Best.Landed);
    UGameplayStatics::DeleteGameInSlot(Slot,0);
    UGameplayStatics::DeleteGameInSlot(Legacy,0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLakeHabitatTest,"IceFishing.Trials.Habitat",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FLakeHabitatTest::RunTest(const FString& Parameters)
{
    using Area = LakeFish::EArea;
    TestTrue(TEXT("Location boundary"),LakeFish::AreaAt(-1)==Area::Shore && LakeFish::AreaAt(0)==Area::Trench);
    for (Area Region : {Area::Original,Area::Shore,Area::Trench})
    {
        int32 Counts[LakeFish::Count] = {};
        for (int32 I=0; I<100; ++I)
        {
            for (int32 B=0; B<int32(EBait::Anchovies); ++B)
                TestEqual(TEXT("Other bait unchanged"),LakeFish::Draw(I,EBait(B),Region),LakeFish::Draw(I,EBait(B)));
            ++Counts[LakeFish::Draw(I,EBait::Anchovies,Region)];
        }
        TestTrue(TEXT("Anchovy distribution"),Region==Area::Original ? Counts[4]==84 && Counts[8]==8 && Counts[9]==8 :
            Region==Area::Shore ? Counts[4]==94 && Counts[8]==3 && Counts[9]==3 :
            Counts[4]==65 && Counts[8]==28 && Counts[9]==7);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLakePressureTest,"IceFishing.Trials.Pressure",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FLakePressureTest::RunTest(const FString& Parameters)
{
    FLakePressure Single, Group;
    const FVector Origin(-1500,100,0);
    for (int32 I=0; I<20; ++I)
    {
        const float Now = I*20;
        Single.Add(Origin,Now);
        Group.Add(Origin+FVector((I%5)*150,(I/5)*150,0),Now);
        TestEqual(TEXT("One vs twenty pre-drilled holes"),Single.Penalty(Origin,Now),Group.Penalty(Origin,Now));
    }
    TestTrue(TEXT("Capped with viable alternative"),Group.Penalty(Origin,380)==20 &&
        Group.Penalty({-1,100,0},380)==20 && !Group.Penalty({0,100,0},380));
    TestTrue(TEXT("Idle restoration"),Group.Penalty(Origin,455)==10 && Group.Penalty(Origin,505)==0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLakeBlockedTest,"IceFishing.Trials.BlockedRescue",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FLakeBlockedTest::RunTest(const FString& Parameters)
{
    auto* World = GEngine->GameViewport->GetWorld();
    auto* Player = CastChecked<ALakeWalker>(World->GetFirstPlayerController()->GetPawn());
    const FVector Origin = Player->GetActorLocation();
    Player->SetActorLocation(FVector(-7700,0,-100),false,nullptr,ETeleportType::TeleportPhysics);
    FVector First, Other;
    if (TestTrue(TEXT("Free candidate"),Player->FindRescue(First)))
    {
        auto* Obstacle = World->SpawnActor<AActor>();
        auto* Block = NewObject<UBoxComponent>(Obstacle);
        Obstacle->SetRootComponent(Block);
        Block->SetCollisionProfileName(TEXT("BlockAll"));
        Block->SetBoxExtent(FVector(60,60,55));
        Block->SetWorldLocation(First);
        Block->RegisterComponent();
        TestTrue(TEXT("Skip blocked candidate"),Player->FindRescue(Other) && FVector::Dist2D(First,Other)>60);
        Obstacle->Destroy();
    }
    Player->SetActorLocation(FVector(50000,50000,-100),false,nullptr,ETeleportType::TeleportPhysics);
    TestFalse(TEXT("No local ice invokes bank fallback"),Player->FindRescue(Other));
    Player->SetActorLocation(Origin,false,nullptr,ETeleportType::TeleportPhysics);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLakeEconomyTest,"IceFishing.Trials.Economy",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FLakeEconomyTest::RunTest(const FString& Parameters)
{
    using Area = LakeFish::EArea;
    // Controlled estimates, never written to the play journal. Hold weather,
    // input errors and travel speed constant across paired runs.
    constexpr int32 Runs = 1000;
    for (int32 Level : {1,2})
    for (int32 Scenario=0; Scenario<5; ++Scenario)
    {
        const auto Bait = Scenario==0 ? EBait::Worms : EBait::Anchovies;
        const Area Region = Scenario<3 ? Area::Original : Scenario==3 ? Area::Shore : Area::Trench;
        const bool Active = Scenario>=2;
        FRandomStream Rng(773);
        int32 Releases = 0, Losses = 0, Value = 0, Beluga = 0;
        double Seconds = 0;
        for (int32 I=0; I<Runs; ++I)
        {
            // 20 casts, one return at the end. Separate worm runs below
            // model a return every ten casts for the first rod.
            const float Return = 2.f*(Region==Area::Trench ? 150.f : 25.f)/6.4f+15.f;
            int32 Held = 0;
            Seconds += Return+2.6f;
            for (int32 Cast=0; Cast<20; ++Cast)
            {
                const int32 Species = LakeFish::Draw(Rng.RandHelper(100),Bait,Region);
                const auto& Fish = LakeFish::Species[Species];
                const bool Hooked = Rng.RandHelper(100)<90;
                const bool Lifted = Rng.RandHelper(100)<95;
                Seconds += 1.85f;
                Value -= LakeBait::Get(Bait).JarPrice/FPackStorage::BaitPerJar;
                bool Bite = false;
                for (int32 Check=0; Check<FFishingFight::CheckCount; ++Check)
                {
                    Seconds += FFishingFight::CheckInterval;
                    if (Rng.RandHelper(100)<FFishingFight::FishChance(.5f)) { Bite=true; break; }
                }
                if (!Bite) { ++Losses; Seconds+=1.05; continue; }
                Seconds += FFishingFight::ApproachSeconds+.43;
                if (!Hooked || Fish.MinRodLevel>Level)
                {
                    ++Losses;
                    Seconds += 1.05+(Hooked ? FFishingFight::EscapeSeconds : 0);
                    continue;
                }
                FFishingFight Fight;
                Fight.Begin(0,Level,Bait);
                Fight.PikeTrial=Active;
                Fight.ForcedSpecies=Species;
                auto Roll = [] { return 0; };
                Fight.Step(6.78f,FFishingFight::EInput::Press,Roll);
                if (Fight.ActiveReel)
                {
                    for (int32 Frame=1; Frame<=30*45 && Fight.Phase==FFishingFight::EPhase::Reeling; ++Frame)
                    {
                        const bool Ease = Fight.Resistance==FFishingFight::EPull::Warning ||
                            Fight.Resistance==FFishingFight::EPull::Surge;
                        const auto Input = Ease ? FFishingFight::EInput::Release : FFishingFight::EInput::Press;
                        if (Fight.Step(Fight.HookedAt+Frame/30.f,Input,Roll)!=FFishingFight::EResult::Continue)
                            return false;
                    }
                    if (Fight.Phase!=FFishingFight::EPhase::Pulling) return false;
                    Seconds += Fight.PullUntil-Fight.PullSeconds-Fight.HookedAt;
                }
                else Seconds += (100-Fight.StartProgress)*Fight.SecondsPerPoint();
                if (!Lifted) { ++Losses; Seconds+=Fight.PullSeconds+1.05; continue; }
                Seconds += .5+3.72;
                if (Species==8) ++Beluga;
                if (Held>=FPackStorage::FishCapacity) ++Releases;
                else { ++Held; Value+=Fish.PriceCents(); }
            }
        }
        TestTrue(TEXT("Includes unsuccessful attempts"),Losses>0 && Seconds>0);
        AddInfo(FString::Printf(TEXT("Model rod %d, %s, %s, active %d, net %.2f/min, beluga %.3f/min, %d losses, %d releases"),
            Level,LakeBait::Get(Bait).Label,LakeFish::AreaLabel(Region),int32(Active),
            .6*Value/Seconds,60*Beluga/Seconds,Losses,Releases));
    }
    FRandomStream Rng(773);
    TArray<float> TimeToRod;
    for (int32 I=0; I<Runs; ++I)
    {
        FPackStorage Box;
        float Seconds=0;
        int32 Level=1;
        for (int32 Trip=0; Trip<12; ++Trip)
        {
            Seconds += 2.6f+2.f*25/6.4f+15;
            while (Box.UseBait())
            {
                Seconds+=1.85f;
                bool Bite=false;
                for (int32 Check=0; Check<FFishingFight::CheckCount; ++Check)
                {
                    Seconds+=FFishingFight::CheckInterval;
                    if (Rng.RandHelper(100)<FFishingFight::FishChance(.5f)) { Bite=true; break; }
                }
                if (!Bite) { Seconds+=1.05f; continue; }
                Seconds += FFishingFight::ApproachSeconds+.43f;
                if (Rng.RandHelper(100)>=90) { Seconds+=1.05f; continue; }
                Seconds += 9.5f;
                if (Rng.RandHelper(100)>=95) { Seconds+=4.05f; continue; }
                Seconds += .5f+3.72f;
                Box.StoreFish(LakeFish::Species[LakeFish::Draw(Rng.RandHelper(100),EBait::Worms)].Id);
            }
            Box.SellAll();
            if (!Box.BuyJars(1)) break;
            if (Box.UpgradeRod(Level)) { TimeToRod.Add(Seconds/60); break; }
        }
    }
    TimeToRod.Sort();
    if (!TestEqual(TEXT("Reached first upgrade and retained ten worms"),TimeToRod.Num(),Runs)) return false;
    AddInfo(FString::Printf(TEXT("Model time to rod plus jar, median %.2f min, p95 %.2f min"),
        TimeToRod[Runs/2],TimeToRod[Runs*95/100-1]));
    return true;
}
#endif
