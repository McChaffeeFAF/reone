# Guests and minigames (swoop races, turrets)

The host's game simulates every minigame (`MiniGameSession` and the module's own scripts, as
always). A guest takes part by owning the input:

- **A race a guest starts (Free Mode).** The NPC prompt for a minigame NPC now has a *Race*
  answer. Accepting it makes the host load the race module (found from the dialog's
  `StartNewModule("...mg")`, without running the dialog's story scripts). When the module's
  minigame starts, the guest owns it: the host's own keys are ignored and the guest's input
  drives the one input seam (`MiniGameInput`). Everyone else watches the host's screen.
- **A turret the host hands over.** When the host starts a turret (or any minigame) it can give the
  controls to a guest: a prompt on the host's screen, or `CoopSession::handMiniGame(clientId, true)`
  (the same shape as the terminal hand-over). The host's own story minigame keeps its effects.
- **Letting go.** The owner's `MiniGameQuit` command, or leaving the game, gives the controls back to
  the host, who finishes it (a minigame ends when its scripts leave the module; there is no early exit).

## Protocol (version 5)

The ids follow the workbench additions (`BenchView` 27, `BenchUpgrade`..`BenchClose` 27-31, rejects 33-37).

| addition | |
|---|---|
| `MiniGameControl` (message 28, client to host) | `seq`, `steer` (-1..1), `fire`, `pitchRate`/`yawRate` (-1..1), `pitchDelta`/`yawDelta` (one-shot degrees, at most 45) |
| `MiniGameState` (message 29, host to client) | about ten times a second: kind, module, owner, ticks, elapsed, speed, offset (turret aim), hit points, every actor's role, hit points, dead flag and position; on the last message `active` false, `finished`, `quit` and `prize` |
| `MiniGameQuit` command (32) | |
| `NotYourMiniGame` (38), `MiniGameBusy` (39) rejects | not the player driving it; a minigame is running or already requested |

A control message that is out of range or not finite fails to decode, which counts against the sender
like any malformed message. A message from a player who is not driving (or when nothing is running) is
ignored and counted.

## Determinism

A run is a function of the owner's inputs and the host tick each was applied on. `CoopMiniGame::apply`
writes the newest input into the seam once per tick, before the simulation reads it. Inputs older than
half a second (15 ticks) fall back to neutral, so a stalled player lets go of the controls; one-shot aim
deltas add up (at most a quarter turn) and are used by exactly one tick; a lower or repeated `seq` is dropped.

## Results

- **Story effects.** A race a guest starts is sandboxed: the party's credits and XP and every global
  variable are saved when it is requested and put back when it ends, so a guest winning the Taris race
  does not win the story's race. `guestMinigamesAffectStory` (host option, off) keeps them. A minigame the
  host hands over is the host's story minigame and keeps its effects.
- **Prize.** A swoop race the guest finishes with the bike alive pays `guestRacePrize` credits (default
  100): Free Mode pays the guest's own credits, Story Mode the shared credits. Turrets pay nothing, and a
  guest who quit gets nothing. The engine has no result of its own (the scripts write globals), so
  "finished" means the minigame ran to its end with the player's actor alive.
- **Time.** The guest gets a notice with its time and prize; the same figures are in the final state.
- `guestMinigames` (host option, on) turns guest-started minigames off.

## Not done: drawing it on the guest's screen

The guest's client receives `MiniGameState` and can send `MiniGameControl` (`CoopSession::miniGameState`,
`clientSendMiniGameControl`, `clientQuitMiniGame`), but it does not load the minigame's models or camera,
so it shows nothing of the race. The state carries what a view needs (positions, speed, aim, hit points),
and `SwoopRace`/`Turret` are the views to port, reading their actors from `MiniGameState` instead of the
local session. A guest's local keys are not mapped to `MiniGameControl` either. The host-side prompt for
handing over a turret exists, but there is no command-line switch for the options above yet.
