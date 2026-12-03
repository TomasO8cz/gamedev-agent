#include "World/BFPrototypeContent.h"

#define LOCTEXT_NAMESPACE "BFPrototypeContent"

namespace BFPrototypeContent
{
	FBFItemData Flashlight()
	{
		FBFItemData Item;
		Item.ItemId = FlashlightId;
		Item.DisplayName = LOCTEXT("FlashlightName", "Flashlight");
		Item.Description = LOCTEXT("FlashlightDesc", "Heavy rubber flashlight with a hand-crank dynamo.\n[F] on/off   [V] brightness   hold [H] to crank (it's loud).");
		Item.Category = EBFItemCategory::Tool;
		Item.UseType = EBFItemUse::ToggleFlashlight;
		Item.PlaceholderScale = FVector(0.25f, 0.06f, 0.06f);
		return Item;
	}

	FBFItemData Battery()
	{
		FBFItemData Item;
		Item.ItemId = TEXT("Item_Battery");
		Item.DisplayName = LOCTEXT("BatteryName", "Battery");
		Item.Description = LOCTEXT("BatteryDesc", "A 4.5 V block battery. Still has its paper wrapper.");
		Item.Category = EBFItemCategory::Battery;
		Item.MaxStack = 4;
		Item.UseType = EBFItemUse::Battery;
		Item.UseAmount = 1.0f;
		Item.bConsumeOnUse = true;
		Item.PlaceholderScale = FVector(0.06f, 0.06f, 0.1f);
		return Item;
	}

	FBFItemData Bandage()
	{
		FBFItemData Item;
		Item.ItemId = TEXT("Item_Bandage");
		Item.DisplayName = LOCTEXT("BandageName", "Bandage");
		Item.Description = LOCTEXT("BandageDesc", "A sealed field dressing from the station's first-aid box.");
		Item.Category = EBFItemCategory::Medical;
		Item.MaxStack = 3;
		Item.UseType = EBFItemUse::Medical;
		Item.UseAmount = 35.0f;
		Item.bConsumeOnUse = true;
		Item.PlaceholderScale = FVector(0.08f, 0.08f, 0.04f);
		return Item;
	}

	FBFItemData HandheldRadio()
	{
		FBFItemData Item;
		Item.ItemId = HandheldRadioId;
		Item.DisplayName = LOCTEXT("HandheldName", "Handheld Receiver");
		Item.Description = LOCTEXT("HandheldDesc", "A direction-finding receiver with a stubby antenna. Louder when it points at the source.\n[R] on/off   [G] mark a bearing - two bearings from different places locate a transmitter.");
		Item.Category = EBFItemCategory::KeyItem;
		Item.UseType = EBFItemUse::ToggleRadio;
		Item.PlaceholderScale = FVector(0.08f, 0.04f, 0.18f);
		return Item;
	}

	FBFItemData Screwdriver()
	{
		FBFItemData Item;
		Item.ItemId = TEXT("Item_Screwdriver");
		Item.DisplayName = LOCTEXT("ScrewdriverName", "Screwdriver");
		Item.Description = LOCTEXT("ScrewdriverDesc", "Flat-head screwdriver. Someone wrapped the handle in electrical tape.");
		Item.Category = EBFItemCategory::Tool;
		Item.PlaceholderScale = FVector(0.2f, 0.02f, 0.02f);
		return Item;
	}

	FBFItemData Cassette()
	{
		FBFItemData Item;
		Item.ItemId = TEXT("Item_Cassette_Technician");
		Item.DisplayName = LOCTEXT("TapeName", "Unlabelled Cassette");
		Item.Description = LOCTEXT("TapeDesc", "A worn cassette. Someone scratched a number into the label: 91.7\nPlay it on the station's tape deck.");
		Item.Category = EBFItemCategory::Quest;
		Item.UseType = EBFItemUse::PlayRecording;
		Item.LinkedSignalId = TapeSignal;
		Item.PlaceholderScale = FVector(0.10f, 0.065f, 0.015f);
		return Item;
	}

	TArray<FBFRadioSignalDefinition> Signals()
	{
		TArray<FBFRadioSignalDefinition> Result;

		{
			FBFRadioSignalDefinition& S = Result.AddDefaulted_GetRef();
			S.SignalId = WeatherSignal;
			S.DisplayName = LOCTEXT("WeatherName", "Coastal weather service");
			S.Type = EBFSignalType::Broadcast;
			S.Frequency = 89.3f;
			S.BaseStrength = 0.8f;
			S.Subtitle = LOCTEXT("WeatherSub", "...gale warning remains in effect. Visibility near zero along the ridge.\nResidents are advised to stay indoors until further notice...");
		}
		{
			FBFRadioSignalDefinition& S = Result.AddDefaulted_GetRef();
			S.SignalId = NumbersSignal;
			S.DisplayName = LOCTEXT("NumbersName", "Number sequence");
			S.Type = EBFSignalType::NumberStation;
			S.Frequency = 94.1f;
			S.BaseStrength = 0.7f;
			S.Subtitle = LOCTEXT("NumbersSub", "Nine-eight-point-zero. One-zero-three-point-five. Eight-eight-point-one.\nHold each. In order. Nine-eight-point-zero...");
		}
		{
			FBFRadioSignalDefinition& S = Result.AddDefaulted_GetRef();
			S.SignalId = TechnicianSignal;
			S.DisplayName = LOCTEXT("TechName", "Technician's log (live)");
			S.Type = EBFSignalType::VoiceRecording;
			S.Frequency = 91.7f;
			S.BaseStrength = 0.45f; // too weak for the handheld: needs the station's receiver
			S.bCanBeReplayed = true;
			S.Subtitle = LOCTEXT("TechSub", "Day nine. The carrier on one-oh-one-seven is back. It isn't ours.\nI locked the spare receiver in the closet. Numbers are on ninety-four-one.");
			FBFRadioSignalVariant& Answered = S.Variants.AddDefaulted_GetRef();
			FBFFlagCondition& Condition = Answered.Conditions.AddDefaulted_GetRef();
			Condition.Flag = UnknownAnsweredFlag;
			Answered.StrengthMultiplier = 1.4f;
			Answered.Subtitle = LOCTEXT("TechAnswered", "You answered it. Why did you answer it?\nIt knows where the station is now.");
		}
		{
			FBFRadioSignalDefinition& S = Result.AddDefaulted_GetRef();
			S.SignalId = UnknownSignal;
			S.DisplayName = LOCTEXT("UnknownName", "The carrier on 101.7");
			S.Type = EBFSignalType::Unknown;
			S.Frequency = 101.7f;
			S.HalfBandwidth = 0.15f;
			S.BaseStrength = 1.0f;
			S.Range = 4000.0f;
			S.DiscoveredFlag = TEXT("Signal_Unknown_Heard");
			S.Subtitle = LOCTEXT("UnknownSub", "(breathing)  ...is anyone there?  ...is anyone there?  ...is anyone there?");
			S.Response.bEnabled = true;
			S.Response.Prompt = LOCTEXT("UnknownPrompt", "Answer");
			S.Response.FlagToSet = UnknownAnsweredFlag;
			S.Response.ReplySubtitle = LOCTEXT("UnknownReply", "You: \"Yes. I'm here.\"   ...   \"I know.\"");
		}
		{
			FBFRadioSignalDefinition& S = Result.AddDefaulted_GetRef();
			S.SignalId = TapeSignal;
			S.DisplayName = LOCTEXT("TapeSigName", "Tape: technician, day six");
			S.Type = EBFSignalType::VoiceRecording;
			S.bOnAir = false;
			S.bCanBeReplayed = true;
			S.Subtitle = LOCTEXT("TapeSigSub", "If you're hearing this I'm not at the desk. Listen on ninety-one-seven.\nThe station receiver is better than the handheld. Don't answer anything.");
		}
		return Result;
	}
}

#undef LOCTEXT_NAMESPACE
