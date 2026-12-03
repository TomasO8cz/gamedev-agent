// In-engine automation tests for the Prompt 1 and Prompt 2 prototypes.
// Run: UnrealEditor-Cmd BlackFrequency.uproject -ExecCmds="Automation RunTest BlackFrequency;Quit"
//      -unattended -nullrhi -nosplash -ReportExportPath="<dir>"
// The engine-independent rules are also covered without Unreal by Tools/LogicTests.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/GameInstance.h"
#include "InputMappingContext.h"
#include "Inventory/BFInventoryComponent.h"
#include "Logic/BFDoorMath.h"
#include "Logic/BFMovementMath.h"
#include "Logic/BFRadioMath.h"
#include "Logic/BFSettingsMath.h"
#include "Player/BFInputConfig.h"
#include "Radio/BFRadioReceiverComponent.h"
#include "Radio/BFRadioSignalSubsystem.h"
#include "SaveSystem/BFSaveGame.h"
#include "Story/BFStoryFlagSubsystem.h"
#include "UI/BFPauseMenu.h"
#include "UObject/Package.h"
#include "World/BFPrototypeContent.h"

// A macro rather than a constant: EAutomationTestFlags changed from a namespaced enum to an
// enum class in UE 5.5, and this spelling compiles with both.
#define BF_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace
{
	FBFItemData MakeItem(const TCHAR* Id, int32 MaxStack)
	{
		FBFItemData Item;
		Item.ItemId = Id;
		Item.MaxStack = MaxStack;
		return Item;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBFLogicSmokeTest, "BlackFrequency.Logic.Smoke", BF_TEST_FLAGS)
bool FBFLogicSmokeTest::RunTest(const FString& Parameters)
{
	// Proves the Logic/ headers compile and behave identically inside the engine build.
	BFLogic::FGaitInput In;
	In.InputMagnitude = 1.0f;
	In.ForwardInput = 1.0f;
	In.bWantsSprint = true;
	TestTrue(TEXT("sprint forward"), BFLogic::SelectGait(In) == BFLogic::EGait::Sprint);
	TestEqual(TEXT("two foot plants per cycle"), BFLogic::CountFootPlants(0.0f, 0.99f), 2);
	TestEqual(TEXT("door swings away"), BFLogic::ChooseSwingSign(1.0f), -1.0f);
	TestEqual(TEXT("fov clamp"), BFLogic::Settings::FieldOfView.Clamp(500.0f), BFLogic::Settings::FieldOfView.Max);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBFInventoryCapacityTest, "BlackFrequency.Inventory.CapacityAndStacking", BF_TEST_FLAGS)
bool FBFInventoryCapacityTest::RunTest(const FString& Parameters)
{
	UBFInventoryComponent* Inventory = NewObject<UBFInventoryComponent>();
	const int32 Capacity = Inventory->GetCapacity();

	const FBFItemData Battery = MakeItem(TEXT("Battery"), 4);
	TestTrue(TEXT("stack of 4 fits one slot"), Inventory->AddItem(Battery, 4));
	TestEqual(TEXT("one slot used"), Inventory->GetSlots().Num(), 1);
	TestTrue(TEXT("fifth battery opens a slot"), Inventory->AddItem(Battery, 1));
	TestEqual(TEXT("two slots used"), Inventory->GetSlots().Num(), 2);

	for (int32 Index = 2; Index < Capacity; ++Index)
	{
		TestTrue(TEXT("fill remaining slots"), Inventory->AddItem(MakeItem(*FString::Printf(TEXT("Key_%d"), Index), 1)));
	}
	TestFalse(TEXT("full inventory rejects a new item"), Inventory->AddItem(MakeItem(TEXT("Extra"), 1)));
	TestTrue(TEXT("but still tops up an existing stack"), Inventory->AddItem(Battery, 3));
	TestFalse(TEXT("all-or-nothing when the stack overflows"), Inventory->AddItem(Battery, 1));
	TestEqual(TEXT("battery count"), Inventory->GetItemCount(TEXT("Battery")), 8);

	TestEqual(TEXT("remove returns amount removed"), Inventory->RemoveItem(TEXT("Battery"), 10), 8);
	TestFalse(TEXT("gone"), Inventory->HasItem(TEXT("Battery")));
	TestFalse(TEXT("invalid id rejected"), Inventory->AddItem(FBFItemData(), 1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBFDefaultInputConfigTest, "BlackFrequency.Input.DefaultConfigComplete", BF_TEST_FLAGS)
bool FBFDefaultInputConfigTest::RunTest(const FString& Parameters)
{
	UBFInputConfig* Config = UBFInputConfig::CreateDefaultConfig(GetTransientPackage());
	TestNotNull(TEXT("config created"), Config);
	TestTrue(TEXT("every action and context assigned"), Config && Config->IsComplete());
	TestTrue(TEXT("pause triggers while paused"), Config && Config->Pause->bTriggerWhenPaused);
	TestFalse(TEXT("movement does not trigger while paused"), Config && Config->Move->bTriggerWhenPaused);

	// Every action reachable in a context must be mapped in it (Prompt 2 added the inventory).
	auto IsMapped = [](const UInputMappingContext* Context, const UInputAction* Action)
	{
		return Context && Context->GetMappings().ContainsByPredicate([Action](const FEnhancedActionKeyMapping& M) { return M.Action == Action; });
	};
	if (Config)
	{
		for (const UInputAction* Action : {Config->Flashlight.Get(), Config->FlashlightCrank.Get(), Config->RadioToggle.Get(), Config->RadioTune.Get(),
			     Config->RadioMarkBearing.Get(), Config->RadioRespond.Get(), Config->RadioPlayback.Get(), Config->Inventory.Get()})
		{
			TestTrue(FString::Printf(TEXT("%s mapped in gameplay"), *GetNameSafe(Action)), IsMapped(Config->GameplayContext, Action));
		}
		for (const UInputAction* Action : {Config->MenuConfirm.Get(), Config->MenuBack.Get(), Config->MenuInspect.Get(), Config->Inventory.Get(), Config->Pause.Get()})
		{
			TestTrue(FString::Printf(TEXT("%s mapped in inventory"), *GetNameSafe(Action)), IsMapped(Config->InventoryContext, Action));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBFPauseMenuNavigationTest, "BlackFrequency.UI.PauseMenuNavigation", BF_TEST_FLAGS)
bool FBFPauseMenuNavigationTest::RunTest(const FString& Parameters)
{
	FBFPauseMenu Menu;
	Menu.Open();
	TestEqual(TEXT("starts on Resume"), Menu.GetSelectedIndex(), 0);
	Menu.Navigate(-1);
	TestEqual(TEXT("wraps to Quit"), Menu.GetSelectedIndex(), 4);
	TestTrue(TEXT("Quit quits"), Menu.Confirm() == EBFMenuResult::QuitToDesktop);
	Menu.Navigate(+1);
	TestTrue(TEXT("Resume resumes"), Menu.Confirm() == EBFMenuResult::Resume);

	Menu.SetSelectedIndex(1);
	TestTrue(TEXT("Save Game"), Menu.Confirm() == EBFMenuResult::SaveGame);
	Menu.SetSelectedIndex(2);
	TestTrue(TEXT("Load Game"), Menu.Confirm() == EBFMenuResult::LoadGame);

	Menu.SetSelectedIndex(3);
	Menu.Confirm();
	TestTrue(TEXT("opens settings"), Menu.GetPage() == EBFMenuPage::Settings);
	TestTrue(TEXT("back from settings stays in menu"), Menu.Back() == EBFMenuResult::None);
	TestTrue(TEXT("back to main"), Menu.GetPage() == EBFMenuPage::Main);
	TestTrue(TEXT("back from main resumes"), Menu.Back() == EBFMenuResult::Resume);
	return true;
}

// --- Prompt 2 ------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBFInventoryKeyPouchTest, "BlackFrequency.Inventory.KeyPouchAndSave", BF_TEST_FLAGS)
bool FBFInventoryKeyPouchTest::RunTest(const FString& Parameters)
{
	UBFInventoryComponent* Inventory = NewObject<UBFInventoryComponent>();
	for (int32 Index = 0; Index < Inventory->GetCapacity(); ++Index)
	{
		Inventory->AddItem(MakeItem(*FString::Printf(TEXT("Junk_%d"), Index), 1));
	}
	TestFalse(TEXT("inventory is full"), Inventory->AddItem(MakeItem(TEXT("MoreJunk"), 1)));
	TestTrue(TEXT("a quest item still fits (no soft-lock)"), Inventory->AddItem(BFPrototypeContent::Cassette()));
	TestTrue(TEXT("a key item still fits"), Inventory->AddItem(BFPrototypeContent::HandheldRadio()));
	TestEqual(TEXT("key pouch holds both"), Inventory->GetKeyItems().Num(), 2);
	TestFalse(TEXT("using without an IBFItemUser owner fails"), Inventory->UseItem(BFPrototypeContent::Cassette().ItemId));
	TestTrue(TEXT("...and does not consume"), Inventory->HasItem(BFPrototypeContent::Cassette().ItemId));

	UBFSaveGame* Save = NewObject<UBFSaveGame>();
	Inventory->WriteSaveData(*Save);
	UBFInventoryComponent* Restored = NewObject<UBFInventoryComponent>();
	Restored->ReadSaveData(*Save);
	TestEqual(TEXT("slots survive a save round trip"), Restored->GetSlots().Num(), Inventory->GetSlots().Num());
	TestEqual(TEXT("key items survive a save round trip"), Restored->GetKeyItems().Num(), 2);
	const FBFItemData* Tape = Restored->FindItem(BFPrototypeContent::Cassette().ItemId);
	TestTrue(TEXT("item definition restored"), Tape && Tape->LinkedSignalId == BFPrototypeContent::TapeSignal);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBFSaveRecordTest, "BlackFrequency.Save.RecordRoundTripAndFlags", BF_TEST_FLAGS)
bool FBFSaveRecordTest::RunTest(const FString& Parameters)
{
	UBFSaveGame* Save = NewObject<UBFSaveGame>();
	FBFRadioSaveData Out;
	TestFalse(TEXT("missing record reads as false"), Save->ReadRecord(TEXT("Radio"), Out));

	UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
	UBFStoryFlagSubsystem* Flags = NewObject<UBFStoryFlagSubsystem>(GameInstance);
	Flags->SetFlag(TEXT("Door_Open"), 3);
	FBFFlagCondition Condition;
	Condition.Flag = TEXT("Door_Open");
	TestTrue(TEXT(">= 1 passes"), Flags->EvaluateCondition(Condition));
	Condition.Comparison = EBFFlagComparison::Equal;
	Condition.Value = 2;
	TestFalse(TEXT("== 2 fails"), Flags->EvaluateCondition(Condition));
	TestTrue(TEXT("empty condition list passes"), Flags->EvaluateAll({}));

	Flags->WriteSaveData(*Save);
	UBFStoryFlagSubsystem* Loaded = NewObject<UBFStoryFlagSubsystem>(GameInstance);
	Loaded->ReadSaveData(*Save);
	TestEqual(TEXT("flag survives a save round trip"), Loaded->GetFlag(TEXT("Door_Open")), 3);
	TestEqual(TEXT("unknown flag reads 0"), Loaded->GetFlag(TEXT("Nope")), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBFRadioSignalTest, "BlackFrequency.Radio.TuningDetectionDiscovery", BF_TEST_FLAGS)
bool FBFRadioSignalTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
	UBFRadioSignalSubsystem* Signals = NewObject<UBFRadioSignalSubsystem>(GameInstance);
	for (const FBFRadioSignalDefinition& Signal : BFPrototypeContent::Signals())
	{
		Signals->RegisterSignal(Signal);
	}

	// A broadcast is heard at its frequency, not between stations.
	const FBFRadioReception OnWeather = Signals->Evaluate(FVector::ZeroVector, FVector::ForwardVector, 89.3f, 1.0f, 0.0f);
	TestTrue(TEXT("weather locked"), OnWeather.bLocked && OnWeather.SignalId == BFPrototypeContent::WeatherSignal);
	TestFalse(TEXT("not discovered yet: generic label"), OnWeather.bDiscovered);
	const FBFRadioReception Between = Signals->Evaluate(FVector::ZeroVector, FVector::ForwardVector, 97.0f, 1.0f, 0.0f);
	TestTrue(TEXT("static between stations"), Between.SignalId.IsNone() && Between.StaticLevel > 0.9f);

	// The technician is too weak for the handheld but clear on the station's receiver.
	TestFalse(TEXT("technician garbled on handheld"), Signals->Evaluate(FVector::ZeroVector, FVector::ForwardVector, 91.7f, 1.0f, 0.6f).bLocked);
	TestTrue(TEXT("technician clear on station"), Signals->Evaluate(FVector::ZeroVector, FVector::ForwardVector, 91.7f, 1.3f, 0.0f).bLocked);

	// A ranged signal needs its transmitter in the level.
	TestTrue(TEXT("unknown silent without a source"), Signals->Evaluate(FVector::ZeroVector, FVector::ForwardVector, 101.7f, 1.0f, 0.0f).SignalId.IsNone());
	// A tape is never on the air.
	TestTrue(TEXT("no tape on the air"), Signals->GetReplayableRecordings().Num() == 0);

	Signals->MarkDiscovered(BFPrototypeContent::TechnicianSignal);
	Signals->MarkDiscovered(BFPrototypeContent::TapeSignal);
	TestEqual(TEXT("two replayable recordings"), Signals->GetReplayableRecordings().Num(), 2);
	TestTrue(TEXT("real name once discovered"), Signals->GetDisplayName(BFPrototypeContent::TechnicianSignal).ToString().Contains(TEXT("Technician")));

	UBFSaveGame* Save = NewObject<UBFSaveGame>();
	Signals->WriteSaveData(*Save);
	UBFRadioSignalSubsystem* Loaded = NewObject<UBFRadioSignalSubsystem>(GameInstance);
	Loaded->ReadSaveData(*Save);
	TestTrue(TEXT("discovery survives a save round trip"), Loaded->IsDiscovered(BFPrototypeContent::TapeSignal));
	TestFalse(TEXT("undiscovered stays undiscovered"), Loaded->IsDiscovered(BFPrototypeContent::WeatherSignal));

	// Receiver dial: snaps to the band step and clamps to the FM band.
	UBFRadioReceiverComponent* Receiver = NewObject<UBFRadioReceiverComponent>();
	Receiver->SetFrequency(94.12f);
	TestEqual(TEXT("snaps to 0.05 MHz"), Receiver->GetFrequency(), 94.1f, 0.001f);
	Receiver->SetFrequency(150.0f);
	TestEqual(TEXT("clamps to band top"), Receiver->GetFrequency(), BFLogic::Radio::FBand().Max, 0.001f);
	Receiver->Tune(-2.0f);
	TestEqual(TEXT("tunes in steps"), Receiver->GetFrequency(), 107.9f, 0.001f);
	return true;
}

#undef BF_TEST_FLAGS

#endif // WITH_DEV_AUTOMATION_TESTS
