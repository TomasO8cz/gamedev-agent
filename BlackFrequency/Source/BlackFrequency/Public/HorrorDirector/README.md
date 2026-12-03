# HorrorDirector (not implemented yet)

Planned in **Prompt 4**. Central, context-aware event scheduler: weighted selection, cooldowns,
anti-repetition, and conditions on chapter, location, previous events, story flags and
progression. No context-free jumpscares.

Hooks already available: `ABFDoor::OnLockedAttempt`, `ABFLightSwitch::OnToggled`,
`ABFInteractableActor::OnInteracted`, `UBFRadioReceiverComponent::OnPowerChanged`,
`UBFRadioSignalSubsystem::OnSignalDiscovered` / `OnSignalLocated`,
`UBFStoryFlagSubsystem::OnFlagChanged`, `UBFVitalsComponent::OnHealthChanged`, and the
flashlight state (`UBFFlashlightComponent::IsOn` / `IsLow`).

May include: Core, Logic, Story, EnemyAI, Radio, Audio, Interaction.
