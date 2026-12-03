# EnemyAI — THE LISTENER (not implemented yet)

Planned in **Prompt 3**. Nothing in this folder exists yet; this note reserves the folder and
records its contract.

Will own: `ABFListenerAIController`, `ABFListenerCharacter`, Behavior Tree tasks/services,
perception configuration (sight + hearing), the three phases (Presence, Manifestation, Hunt),
difficulty parameters and the AI debug overlay.

Already prepared elsewhere: player footsteps call `AActor::MakeNoise` with gait-based loudness
(`Player/BFFootstepComponent`), so hearing perception works once this module exists.

Adds module dependencies: `AIModule`, `NavigationSystem`, `GameplayTasks`.
May include: Core, Logic, Interaction, Audio. Must not include: UI, Player.
See ../../../../Documentation/PROJECT_ARCHITECTURE.md.
