# AI teammates that talk and help (design draft, Dec 23)

State: design only. No game code yet. Waiting for comments from Sultan and for a stable Brutal version 2.

## What the player gets
- Fixed messages and buttons. No free chat.
- AI asks: "Attack now, or build up first?" (Attack / Build up / You pick).
- AI calls for help: "Tanks are attacking my base." (I'm coming / I can't / Show me).
- Player calls: Help me / Attack with me / Attack here / Hold back.
- AI always answers, with a reason when it says no.

## Rules (first values, change after play tests)
- Only AI allies talk, and only to their human allies.
- At most one question each 2 minutes. No answer in 20 s: the AI decides.
- Two humans: the first answer to a question counts, and both see who answered.
- Help call: the AI comes if its own base is safe and it has an army. A second call is ignored for 30 s.
- Brutal only at first.

## Technical plan
- The AI state and decisions are in game logic, the same on every PC. State goes in crc() and xfer().
- AI -> player: logic raises an event, each client shows it only if its local player is an ally. The UI never changes logic state.
- Player -> AI: one new network message (request kind, target AI, position) added before the debug block in MessageStream.h,
  handled in Core/GameEngine/Source/GameLogic/System/GameLogicDispatch.cpp. Never a direct call from UI to AI.
- UI is drawn and clicked in code, so no new data files are necessary.
- Army orders use the Brutal army code (AIArmyCommander.cpp, AISkirmishPlayer.cpp, branch claude/project-thread-4lam95, not on GitHub yet).
- All players need the same build. Replays from this build do not play on others.

## Not verified
- A multiplayer match with Brutal is not tested yet.
- VC6 does not see changed headers: always do a clean build.
