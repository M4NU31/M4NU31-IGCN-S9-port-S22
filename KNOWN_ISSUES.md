# Known issues

Open items, newest first. Each one says what is known and what is still needed.

## Open

- **Ruud mage skills cannot be cast** (Meteor Strike 724, Meteor Storm 725, Soul Seeker 726)
  - Found: the scroll-use path rejected group-12 items 290–292 (the Ruud scrolls). `CGUseItemRecv` (`src/GameServer/protocol.cpp`) only accepted a hardcoded list of group-12 indices, and `GetSkillNumberInex` (`src/GameServer/MagicInf.cpp`) had no case for 290–292. Those scrolls hit the final `else` and logged `error-L3`, so the skill was never added.
  - Fixed in code (verified by reading): cases 290→724, 291→725, 292→726 added in `MagicInf.cpp`; 290–292 added to the accepted scroll range in `CGUseItemRecv`. GameServer builds clean. Copied to all four `run/4`–`run/7` GameServer folders on 2026-12-08 (old exes in `_backups/gameserver-exe/ruud-20261208/`). No server was running at the time, so it has not been started or tested in game.
  - Still open: a skill cannot be cast even if its scroll is accepted and the cast gate still applies (mana or BP too low at cast time: Meteor Strike 92 / 17, Meteor Storm 105 / 20, Soul Seeker 90 / 16). The `[RuudDiag]` logging (`ObjUseSkill.cpp`, `protocol.cpp` CGMagicAttack) will show which gate rejects a cast once deployed.
  - Next: start the servers, re-use a scroll, then check the log for `error-L3` or `[RuudDiag]`.
  - Note: the shop also sells a group-12 index 300 "Scroll of Meteor Strike" (`run/IGCData/RuudShop.xml` line 162). Index 300 is not mapped and was not changed.

## Closed

- Duplicate event countdown messages (fixed in `run/IGCData/Plugins/LuaAPI/EventHandler.lua`).
