// In-engine automation tests for the Prompt 1 prototype.
// Run: UnrealEditor-Cmd BlackFrequency.uproject -ExecCmds="Automation RunTest BlackFrequency;Quit"
//      -unattended -nullrhi -nosplash -ReportExportPath="<dir>"
// The engine-independent rules are also covered without Unreal by Tools/LogicTests.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Inventory/BFInventoryComponent.h"
#include "Logic/BFDoorMath.h"
#include "Logic/BFMovementMath.h"
#include "Logic/BFSettingsMath.h"
#include "Player/BFInputConfig.h"
#include "UI/BFPauseMenu.h"
#include "UObject/Package.h"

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
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBFPauseMenuNavigationTest, "BlackFrequency.UI.PauseMenuNavigation", BF_TEST_FLAGS)
bool FBFPauseMenuNavigationTest::RunTest(const FString& Parameters)
{
	FBFPauseMenu Menu;
	Menu.Open();
	TestEqual(TEXT("starts on Resume"), Menu.GetSelectedIndex(), 0);
	Menu.Navigate(-1);
	TestEqual(TEXT("wraps to Quit"), Menu.GetSelectedIndex(), 2);
	Menu.Navigate(+1);
	TestTrue(TEXT("Resume resumes"), Menu.Confirm() == EBFMenuResult::Resume);

	Menu.SetSelectedIndex(1);
	Menu.Confirm();
	TestTrue(TEXT("opens settings"), Menu.GetPage() == EBFMenuPage::Settings);
	TestTrue(TEXT("back from settings stays in menu"), Menu.Back() == EBFMenuResult::None);
	TestTrue(TEXT("back to main"), Menu.GetPage() == EBFMenuPage::Main);
	TestTrue(TEXT("back from main resumes"), Menu.Back() == EBFMenuResult::Resume);
	return true;
}

#undef BF_TEST_FLAGS

#endif // WITH_DEV_AUTOMATION_TESTS
