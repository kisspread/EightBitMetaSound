#include "SEightBitSynthWorkbench.h"

#include "EightBitPresetLibrary.h"
#include "EightBitSoundSubsystem.h"
#include "SEightBitWaveform.h"

#include "Components/AudioComponent.h"

#include "Framework/Application/SlateApplication.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "EightBitSynthWorkbench"

namespace EightBitWorkbenchPrivate
{
	const FLinearColor PanelBg(0.05f, 0.05f, 0.06f, 1.0f);
	const FLinearColor ButtonBg(0.16f, 0.16f, 0.17f, 1.0f);
	const FLinearColor ActiveBg(0.93f, 0.62f, 0.16f, 1.0f);
	const FLinearColor PlayBg(0.24f, 0.55f, 0.24f, 1.0f);
}

const TArray<SEightBitSynthWorkbench::FParamRowDef>& SEightBitSynthWorkbench::GetParamRows()
{
	using P = FEightBitSynthParams;
	static const TArray<FParamRowDef> Rows = {
		{ TEXT("Attack"),            &P::EnvAttack,     0.0f, 1.0f,  FName("p_env_attack") },
		{ TEXT("Sustain"),           &P::EnvSustain,    0.0f, 1.0f,  FName("p_env_sustain") },
		{ TEXT("Sustain Punch"),     &P::EnvPunch,      0.0f, 1.0f,  FName("p_env_punch") },
		{ TEXT("Decay"),             &P::EnvDecay,      0.0f, 1.0f,  FName("p_env_decay") },
		{ TEXT("Start Frequency"),   &P::BaseFreq,      0.0f, 1.0f,  FName("p_base_freq") },
		{ TEXT("Min Freq Cutoff"),   &P::FreqLimit,     0.0f, 1.0f,  FName("p_freq_limit") },
		{ TEXT("Slide"),             &P::FreqRamp,     -1.0f, 1.0f,  FName("p_freq_ramp") },
		{ TEXT("Delta Slide"),       &P::FreqDeltaRamp,-1.0f, 1.0f,  FName("p_freq_dramp") },
		{ TEXT("Vibrato Depth"),     &P::VibStrength,   0.0f, 1.0f,  FName("p_vib_strength") },
		{ TEXT("Vibrato Speed"),     &P::VibSpeed,      0.0f, 1.0f,  FName("p_vib_speed") },
		{ TEXT("Change Amount"),     &P::ArpMod,       -1.0f, 1.0f,  FName("p_arp_mod") },
		{ TEXT("Change Speed"),      &P::ArpSpeed,      0.0f, 1.0f,  FName("p_arp_speed") },
		{ TEXT("Duty Cycle"),        &P::Duty,          0.0f, 1.0f,  FName("p_duty") },
		{ TEXT("Duty Sweep"),        &P::DutyRamp,     -1.0f, 1.0f,  FName("p_duty_ramp") },
		{ TEXT("Rate"),              &P::RepeatSpeed,   0.0f, 1.0f,  FName("p_repeat_speed") },
		{ TEXT("Offset"),            &P::FlangerOffset, -1.0f, 1.0f, FName("p_pha_offset") },
		{ TEXT("Sweep"),             &P::FlangerRamp,  -1.0f, 1.0f,  FName("p_pha_ramp") },
		{ TEXT("Cutoff Frequency"),  &P::LpfFreq,       0.0f, 1.0f,  FName("p_lpf_freq") },
		{ TEXT("Cutoff Sweep"),      &P::LpfRamp,      -1.0f, 1.0f,  FName("p_lpf_ramp") },
		{ TEXT("Resonance"),         &P::LpfResonance,  0.0f, 1.0f,  FName("p_lpf_resonance") },
		{ TEXT("Cutoff Frequency"),  &P::HpfFreq,       0.0f, 1.0f,  FName("p_hpf_freq") },
		{ TEXT("Cutoff Sweep"),      &P::HpfRamp,      -1.0f, 1.0f,  FName("p_hpf_ramp") },
		{ TEXT("Gain"),              &P::SoundVolume,   0.0f, 1.0f,  FName("sound_vol") },
	};
	return Rows;
}

void SEightBitSynthWorkbench::Construct(const FArguments& InArgs)
{
	ParentTab = InArgs._ParentTab;
	RandomStream.Initialize(static_cast<int32>(FPlatformTime::Cycles() & 0x7FFFFFFF));
	Params = UEightBitPresetLibrary::GeneratePreset(EEightBitPresetType::PickupCoin, 1337);

	auto MakePanel = [](TSharedRef<SWidget> Content)
	{
		return SNew(SBorder)
			.BorderBackgroundColor(EightBitWorkbenchPrivate::PanelBg)
			.Padding(8.0f)
			[
				Content
			];
	};

	// ---- Left column: generator ----
	TSharedRef<SVerticalBox> LeftBox = SNew(SVerticalBox);

	LeftBox->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[
		MakeHeader(LOCTEXT("GeneratorHeader", "Generator"))
	];

	LeftBox->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
	[
		SNew(SButton)
		.OnClicked_Lambda([this]() { GenerateFromPreset(EEightBitPresetType::Random); return FReply::Handled(); })
		.ButtonColorAndOpacity(EightBitWorkbenchPrivate::ButtonBg)
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(LOCTEXT("Random", "Random"))
		]
	];

	TArray<TPair<FText, EEightBitPresetType>> Presets = {
		{ LOCTEXT("PickupCoin", "Pickup/coin"),   EEightBitPresetType::PickupCoin },
		{ LOCTEXT("LaserShoot", "Laser/shoot"),   EEightBitPresetType::LaserShoot },
		{ LOCTEXT("Explosion", "Explosion"),      EEightBitPresetType::Explosion },
		{ LOCTEXT("PowerUp", "Powerup"),          EEightBitPresetType::PowerUp },
		{ LOCTEXT("HitHurt", "Hit/hurt"),         EEightBitPresetType::HitHurt },
		{ LOCTEXT("Jump", "Jump"),                EEightBitPresetType::Jump },
		{ LOCTEXT("Click", "Click"),              EEightBitPresetType::Click },
		{ LOCTEXT("BlipSelect", "Blip/select"),   EEightBitPresetType::BlipSelect },
		{ LOCTEXT("Synth", "Synth"),              EEightBitPresetType::Synth },
		{ LOCTEXT("Tone", "Tone"),                EEightBitPresetType::Tone }
	};

	for (const TPair<FText, EEightBitPresetType>& Entry : Presets)
	{
		LeftBox->AddSlot().AutoHeight().Padding(0, 0, 0, 3)
		[
			MakePresetButton(Entry.Key, Entry.Value)
		];
	}

	LeftBox->AddSlot().AutoHeight().Padding(0, 8, 0, 3)
	[
		SNew(SButton)
		.OnClicked_Lambda([this]() { MutateCurrent(); return FReply::Handled(); })
		.ButtonColorAndOpacity(EightBitWorkbenchPrivate::ButtonBg)
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(LOCTEXT("Mutate", "Mutate"))
		]
	];

	LeftBox->AddSlot().AutoHeight().Padding(0, 3, 0, 0)
	[
		SNew(SButton)
		.OnClicked_Lambda([this]() { PlayCurrent(); return FReply::Handled(); })
		.ButtonColorAndOpacity(EightBitWorkbenchPrivate::PlayBg)
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(LOCTEXT("PlayLeft", "Play")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
		]
	];

	// ---- Middle column: manual settings ----
	TSharedRef<SVerticalBox> MiddleBox = SNew(SVerticalBox);

	MiddleBox->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[
		MakeHeader(LOCTEXT("SettingsHeader", "Manual Settings"))
	];

	TSharedRef<SHorizontalBox> WaveRow = SNew(SHorizontalBox);
	TArray<TPair<FText, EEightBitWaveShape>> Waves = {
		{ LOCTEXT("Square", "Square"), EEightBitWaveShape::Square },
		{ LOCTEXT("Sawtooth", "Sawtooth"), EEightBitWaveShape::Sawtooth },
		{ LOCTEXT("Sine", "Sine"), EEightBitWaveShape::Sine },
		{ LOCTEXT("Noise", "Noise"), EEightBitWaveShape::Noise }
	};
	for (const TPair<FText, EEightBitWaveShape>& Entry : Waves)
	{
		WaveRow->AddSlot().FillWidth(1.0f).Padding(1, 0)
		[
			MakeWaveButton(Entry.Key, Entry.Value)
		];
	}
	MiddleBox->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[
		WaveRow
	];

	TSharedRef<SScrollBox> ParamScroll = SNew(SScrollBox).Orientation(EOrientation::Orient_Vertical);
	const TArray<FParamRowDef>& Rows = GetParamRows();
	for (int32 i = 0; i < Rows.Num(); ++i)
	{
		// Group headers at known boundaries
		if (i == 0)
		{
			ParamScroll->AddSlot().Padding(0, 2, 0, 2)[MakeHeader(LOCTEXT("EnvelopeHeader", "Envelope"))];
		}
		else if (i == 4)
		{
			ParamScroll->AddSlot().Padding(0, 6, 0, 2)[MakeHeader(LOCTEXT("FrequencyHeader", "Frequency"))];
		}
		else if (i == 8)
		{
			ParamScroll->AddSlot().Padding(0, 6, 0, 2)[MakeHeader(LOCTEXT("VibratoHeader", "Vibrato"))];
		}
		else if (i == 10)
		{
			ParamScroll->AddSlot().Padding(0, 6, 0, 2)[MakeHeader(LOCTEXT("ArpeggioHeader", "Arpeggiation"))];
		}
		else if (i == 12)
		{
			ParamScroll->AddSlot().Padding(0, 6, 0, 2)[MakeHeader(LOCTEXT("DutyHeader", "Duty Cycle"))];
		}
		else if (i == 14)
		{
			ParamScroll->AddSlot().Padding(0, 6, 0, 2)[MakeHeader(LOCTEXT("RetriggerHeader", "Retrigger"))];
		}
		else if (i == 15)
		{
			ParamScroll->AddSlot().Padding(0, 6, 0, 2)[MakeHeader(LOCTEXT("FlangerHeader", "Flanger"))];
		}
		else if (i == 17)
		{
			ParamScroll->AddSlot().Padding(0, 6, 0, 2)[MakeHeader(LOCTEXT("LowPassHeader", "Low-Pass Filter"))];
		}
		else if (i == 20)
		{
			ParamScroll->AddSlot().Padding(0, 6, 0, 2)[MakeHeader(LOCTEXT("HighPassHeader", "High-Pass Filter"))];
		}
		else if (i == 22)
		{
			ParamScroll->AddSlot().Padding(0, 6, 0, 2)[MakeHeader(LOCTEXT("OutputHeader", "Output"))];
		}

		ParamScroll->AddSlot().Padding(0, 1)
		[
			MakeParamRow(Rows[i])
		];
	}

	MiddleBox->AddSlot().FillHeight(1.0f)
	[
		ParamScroll
	];

	// ---- Right column: sound ----
	TSharedRef<SVerticalBox> RightBox = SNew(SVerticalBox);

	RightBox->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[
		MakeHeader(LOCTEXT("SoundHeader", "Sound"))
	];

	RightBox->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[
		SNew(SButton)
		.OnClicked_Lambda([this]() { PlayCurrent(); return FReply::Handled(); })
		.ButtonColorAndOpacity(EightBitWorkbenchPrivate::PlayBg)
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(LOCTEXT("PlayRight", "Play")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
		]
	];

	WaveformWidget = SNew(SEightBitWaveform).BarColor(FLinearColor(0.85f, 0.87f, 0.9f, 1.0f));

	RightBox->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[
		SNew(SBox).HeightOverride(96.0f)
		[
			WaveformWidget.ToSharedRef()
		]
	];

	RightBox->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
	[
		SNew(STextBlock).Text(this, &SEightBitSynthWorkbench::GetStatsText).AutoWrapText(true)
	];

	RightBox->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
	[
		SNew(STextBlock).Text(LOCTEXT("SampleRateLabel", "Sample Rate (Hz)"))
	];

	TSharedRef<SHorizontalBox> RateRow = SNew(SHorizontalBox);
	TArray<TPair<FText, EEightBitSampleRateMode>> Rates = {
		{ LOCTEXT("44k", "44k"), EEightBitSampleRateMode::Rate44100 },
		{ LOCTEXT("22k", "22k"), EEightBitSampleRateMode::Rate22050 },
		{ LOCTEXT("11k", "11k"), EEightBitSampleRateMode::Rate11025 },
		{ LOCTEXT("8k", "8k"), EEightBitSampleRateMode::Rate8000 }
	};
	for (const TPair<FText, EEightBitSampleRateMode>& Entry : Rates)
	{
		RateRow->AddSlot().FillWidth(1.0f).Padding(1, 0)
		[
			MakeRateButton(Entry.Key, Entry.Value)
		];
	}
	RightBox->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[RateRow];

	RightBox->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
	[
		SNew(STextBlock).Text(LOCTEXT("SampleSizeLabel", "Sample size"))
	];

	TSharedRef<SHorizontalBox> DepthRow = SNew(SHorizontalBox);
	DepthRow->AddSlot().FillWidth(1.0f).Padding(1, 0)
	[
		MakeBitDepthButton(LOCTEXT("16bit", "16 bit"), EEightBitBitDepth::Bits16)
	];
	DepthRow->AddSlot().FillWidth(1.0f).Padding(1, 0)
	[
		MakeBitDepthButton(LOCTEXT("8bit", "8 bit"), EEightBitBitDepth::Bits8)
	];
	RightBox->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[DepthRow];

	RightBox->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(SButton)
			.OnClicked_Lambda([this]() { ExportWav(); return FReply::Handled(); })
			.ButtonColorAndOpacity(EightBitWorkbenchPrivate::ButtonBg)
			.HAlign(HAlign_Center)
			[ SNew(STextBlock).Text(LOCTEXT("DownloadWav", "Download .wav")) ]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(4, 0, 0, 0)
		[
			SNew(SButton)
			.OnClicked_Lambda([this]() { SaveJson(); return FReply::Handled(); })
			.ButtonColorAndOpacity(EightBitWorkbenchPrivate::ButtonBg)
			.HAlign(HAlign_Center)
			[ SNew(STextBlock).Text(LOCTEXT("SaveJson", "Save .json")) ]
		]
	];

	RightBox->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(SButton)
			.OnClicked_Lambda([this]() { LoadJson(); return FReply::Handled(); })
			.ButtonColorAndOpacity(EightBitWorkbenchPrivate::ButtonBg)
			.HAlign(HAlign_Center)
			[ SNew(STextBlock).Text(LOCTEXT("LoadJson", "Open Save")) ]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(4, 0, 0, 0)
		[
			SNew(SButton)
			.OnClicked_Lambda([this]() { StopPlayback(); return FReply::Handled(); })
			.ButtonColorAndOpacity(EightBitWorkbenchPrivate::ButtonBg)
			.HAlign(HAlign_Center)
			[ SNew(STextBlock).Text(LOCTEXT("Stop", "Stop")) ]
		]
	];

	RightBox->AddSlot().AutoHeight().Padding(0, 6, 0, 2)
	[
		SNew(STextBlock).Text(LOCTEXT("ShareCodeLabel", "Share Code (Base58)"))
	];

	RightBox->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
	[
		SAssignNew(ShareCodeBox, SEditableTextBox)
		.Text(this, &SEightBitSynthWorkbench::GetShareCodeText)
		.IsReadOnly(true)
	];

	RightBox->AddSlot().AutoHeight()
	[
		SNew(STextBlock)
		.Text(this, &SEightBitSynthWorkbench::GetExportStatusText)
		.AutoWrapText(true)
		.ColorAndOpacity(FSlateColor(FLinearColor(0.6f, 0.75f, 0.6f, 1.0f)))
	];

	ChildSlot
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).WidthOverride(190.0f)
			[
				MakePanel(LeftBox)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).WidthOverride(520.0f)
			[
				MakePanel(MiddleBox)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).WidthOverride(330.0f)
			[
				MakePanel(RightBox)
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(SSpacer)
		]
	];

	// Prime statistics + waveform now that all widgets exist
	RefreshPreview();
}

TSharedRef<SWidget> SEightBitSynthWorkbench::MakeHeader(const FText& Text)
{
	return SNew(STextBlock)
		.Text(Text)
		.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
		.ColorAndOpacity(FSlateColor(FLinearColor(0.62f, 0.66f, 0.72f, 1.0f)));
}

TSharedRef<SWidget> SEightBitSynthWorkbench::MakeParamRow(const FParamRowDef& Row)
{
	TWeakPtr<SEightBitSynthWorkbench> WeakSelf = SharedThis(this);

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.34f).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Row.Label))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.86f, 0.88f, 1.0f)))
		]
		+ SHorizontalBox::Slot().FillWidth(0.40f).VAlign(VAlign_Center).Padding(4, 0)
		[
			SNew(SSlider)
			.MinValue(Row.Min)
			.MaxValue(Row.Max)
			.Value_Lambda([WeakSelf, Row]()
			{
				TSharedPtr<SEightBitSynthWorkbench> Self = WeakSelf.Pin();
				return Self.IsValid() ? Self->Params.*(Row.Member) : 0.0f;
			})
			.OnValueChanged_Lambda([WeakSelf, Row](float NewValue)
			{
				TSharedPtr<SEightBitSynthWorkbench> Self = WeakSelf.Pin();
				if (!Self.IsValid())
				{
					return;
				}
				Self->Params.*(Row.Member) = NewValue;
				Self->RefreshPreview();
			})
		]
		+ SHorizontalBox::Slot().FillWidth(0.30f).VAlign(VAlign_Center).HAlign(HAlign_Right).Padding(2, 0, 0, 0)
		[
			SNew(SBox).MinDesiredWidth(104.0f)
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 8))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.72f, 0.76f, 0.82f, 1.0f)))
				.Text_Lambda([WeakSelf, Row]()
				{
					TSharedPtr<SEightBitSynthWorkbench> Self = WeakSelf.Pin();
					if (!Self.IsValid())
					{
						return FText::GetEmpty();
					}
					return FText::FromString(UEightBitPresetLibrary::FormatParameterValue(Row.UnitKey, Self->Params.*(Row.Member)));
				})
			]
		];
}

TSharedRef<SWidget> SEightBitSynthWorkbench::MakePresetButton(const FText& Label, EEightBitPresetType Type)
{
	return SNew(SButton)
		.OnClicked_Lambda([this, Type]() { GenerateFromPreset(Type); return FReply::Handled(); })
		.ButtonColorAndOpacity(EightBitWorkbenchPrivate::ButtonBg)
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(Label)
		];
}

TSharedRef<SWidget> SEightBitSynthWorkbench::MakeWaveButton(const FText& Label, EEightBitWaveShape Shape)
{
	TWeakPtr<SEightBitSynthWorkbench> WeakSelf = SharedThis(this);
	return SNew(SButton)
		.OnClicked_Lambda([this, Shape]()
		{
			Params.WaveShape = Shape;
			RefreshPreview();
			return FReply::Handled();
		})
		.ButtonColorAndOpacity_Lambda([WeakSelf, Shape]()
		{
			TSharedPtr<SEightBitSynthWorkbench> Self = WeakSelf.Pin();
			if (Self.IsValid() && Self->Params.WaveShape == Shape)
			{
				return EightBitWorkbenchPrivate::ActiveBg;
			}
			return EightBitWorkbenchPrivate::ButtonBg;
		})
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(Label)
		];
}

TSharedRef<SWidget> SEightBitSynthWorkbench::MakeRateButton(const FText& Label, EEightBitSampleRateMode Mode)
{
	TWeakPtr<SEightBitSynthWorkbench> WeakSelf = SharedThis(this);
	return SNew(SButton)
		.OnClicked_Lambda([this, Mode]()
		{
			Params.SampleRateMode = Mode;
			RefreshPreview();
			return FReply::Handled();
		})
		.ButtonColorAndOpacity_Lambda([WeakSelf, Mode]()
		{
			TSharedPtr<SEightBitSynthWorkbench> Self = WeakSelf.Pin();
			if (Self.IsValid() && Self->Params.SampleRateMode == Mode)
			{
				return EightBitWorkbenchPrivate::ActiveBg;
			}
			return EightBitWorkbenchPrivate::ButtonBg;
		})
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(Label)
		];
}

TSharedRef<SWidget> SEightBitSynthWorkbench::MakeBitDepthButton(const FText& Label, EEightBitBitDepth Depth)
{
	TWeakPtr<SEightBitSynthWorkbench> WeakSelf = SharedThis(this);
	return SNew(SButton)
		.OnClicked_Lambda([this, Depth]()
		{
			Params.BitDepth = Depth;
			RefreshPreview();
			return FReply::Handled();
		})
		.ButtonColorAndOpacity_Lambda([WeakSelf, Depth]()
		{
			TSharedPtr<SEightBitSynthWorkbench> Self = WeakSelf.Pin();
			if (Self.IsValid() && Self->Params.BitDepth == Depth)
			{
				return EightBitWorkbenchPrivate::ActiveBg;
			}
			return EightBitWorkbenchPrivate::ButtonBg;
		})
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(Label)
		];
}

void SEightBitSynthWorkbench::GenerateFromPreset(EEightBitPresetType Type)
{
	const int32 Seed = FMath::Rand();
	Params = UEightBitPresetLibrary::GeneratePreset(Type, Seed);
	RefreshPreview();
}

void SEightBitSynthWorkbench::MutateCurrent()
{
	Params = UEightBitPresetLibrary::Mutate(Params, FMath::Rand());
	RefreshPreview();
}

void SEightBitSynthWorkbench::PlayCurrent()
{
	UEightBitSoundSubsystem* Subsystem = GEngine ? GEngine->GetEngineSubsystem<UEightBitSoundSubsystem>() : nullptr;
	if (Subsystem)
	{
		ActiveComponent = Subsystem->PlayParams(Params);
	}
}

void SEightBitSynthWorkbench::StopPlayback()
{
	UEightBitSoundSubsystem* Subsystem = GEngine ? GEngine->GetEngineSubsystem<UEightBitSoundSubsystem>() : nullptr;
	if (Subsystem)
	{
		Subsystem->StopPreview();
	}
	ActiveComponent.Reset();
}

void SEightBitSynthWorkbench::ExportWav()
{
	UEightBitSoundSubsystem* Subsystem = GEngine ? GEngine->GetEngineSubsystem<UEightBitSoundSubsystem>() : nullptr;
	if (!Subsystem)
	{
		return;
	}

	const FString Directory = Subsystem->GetScratchDirectory();
	const FString FileName = FString::Printf(TEXT("EightBitSfx_%s.wav"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	LastWavPath = FPaths::Combine(Directory, FileName);

	FEightBitRenderResult Result;
	if (Subsystem->ExportWav(Params, LastWavPath, Result))
	{
		ExportStatus = FString::Printf(TEXT("Saved %d bytes to %s"), Result.FileSizeBytes, *LastWavPath);
	}
	else
	{
		ExportStatus = FString::Printf(TEXT("Failed to write %s"), *LastWavPath);
	}
}

void SEightBitSynthWorkbench::SaveJson()
{
	UEightBitSoundSubsystem* Subsystem = GEngine ? GEngine->GetEngineSubsystem<UEightBitSoundSubsystem>() : nullptr;
	const FString Directory = Subsystem ? Subsystem->GetScratchDirectory() : FPaths::ProjectSavedDir();
	const FString FileName = FString::Printf(TEXT("EightBitSfx_%s.json"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	const FString Path = FPaths::Combine(Directory, FileName);

	if (FFileHelper::SaveStringToFile(UEightBitPresetLibrary::ToJsonString(Params), *Path))
	{
		ExportStatus = FString::Printf(TEXT("Saved preset to %s"), *Path);
	}
	else
	{
		ExportStatus = FString::Printf(TEXT("Failed to write %s"), *Path);
	}
}

void SEightBitSynthWorkbench::LoadJson()
{
	// Load the most recently saved preset from the scratch directory
	UEightBitSoundSubsystem* Subsystem = GEngine ? GEngine->GetEngineSubsystem<UEightBitSoundSubsystem>() : nullptr;
	const FString Directory = Subsystem ? Subsystem->GetScratchDirectory() : FPaths::ProjectSavedDir();

	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Directory / TEXT("*.json")), true, false);
	if (Files.Num() == 0)
	{
		ExportStatus = FString::Printf(TEXT("No saved preset found in %s"), *Directory);
		return;
	}

	Files.Sort();
	const FString Path = FPaths::Combine(Directory, Files.Last());
	FString Json;
	if (FFileHelper::LoadFileToString(Json, *Path))
	{
		FEightBitSynthParams Loaded;
		if (UEightBitPresetLibrary::FromJsonString(Json, Loaded))
		{
			Params = Loaded;
			RefreshPreview();
			ExportStatus = FString::Printf(TEXT("Loaded %s"), *Files.Last());
			return;
		}
	}
	ExportStatus = FString::Printf(TEXT("Failed to parse %s"), *Path);
}

void SEightBitSynthWorkbench::RefreshPreview()
{
	UEightBitSoundSubsystem* Subsystem = GEngine ? GEngine->GetEngineSubsystem<UEightBitSoundSubsystem>() : nullptr;
	if (!Subsystem)
	{
		return;
	}

	const FEightBitRenderResult Result = Subsystem->RenderParams(Params);
	CachedNumSamples = Result.NumSamples;
	CachedClipped = Result.NumClipped;
	CachedFileSize = Result.FileSizeBytes;
	CachedDuration = Result.DurationSeconds;

	if (WaveformWidget.IsValid())
	{
		WaveformWidget->SetPeaks(Result.WaveformPeaks);
		WaveformWidget->SetSamples(Result.WaveformSamples);
	}
	UpdateShareCode();
}

void SEightBitSynthWorkbench::UpdateShareCode()
{
	// Share code is read through GetShareCodeText(); nothing cached here.
}

FText SEightBitSynthWorkbench::GetStatsText() const
{
	return FText::FromString(FString::Printf(
		TEXT("File size:  %d B\nSamples:     %d\nClipped:     %d\nDuration:    %.3f sec\nRate:        %d Hz / %d bit"),
		CachedFileSize,
		CachedNumSamples,
		CachedClipped,
		CachedDuration,
		FEightBitSynthParams::SampleRateModeToHz(Params.SampleRateMode),
		FEightBitSynthParams::BitDepthToInt(Params.BitDepth)));
}

FText SEightBitSynthWorkbench::GetGainText() const
{
	return FText::FromString(UEightBitPresetLibrary::FormatParameterValue(FName("sound_vol"), Params.SoundVolume));
}

FText SEightBitSynthWorkbench::GetShareCodeText() const
{
	return FText::FromString(UEightBitPresetLibrary::ToBase58(Params));
}

FText SEightBitSynthWorkbench::GetExportStatusText() const
{
	return FText::FromString(ExportStatus);
}

FSlateColor SEightBitSynthWorkbench::GetWaveButtonColor(EEightBitWaveShape Shape) const
{
	return FSlateColor(Params.WaveShape == Shape ? EightBitWorkbenchPrivate::ActiveBg : EightBitWorkbenchPrivate::ButtonBg);
}

FSlateColor SEightBitSynthWorkbench::GetRateButtonColor(EEightBitSampleRateMode Mode) const
{
	return FSlateColor(Params.SampleRateMode == Mode ? EightBitWorkbenchPrivate::ActiveBg : EightBitWorkbenchPrivate::ButtonBg);
}

FSlateColor SEightBitSynthWorkbench::GetBitDepthButtonColor(EEightBitBitDepth Depth) const
{
	return FSlateColor(Params.BitDepth == Depth ? EightBitWorkbenchPrivate::ActiveBg : EightBitWorkbenchPrivate::ButtonBg);
}

#undef LOCTEXT_NAMESPACE
