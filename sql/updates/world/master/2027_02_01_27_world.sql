-- gameobject_template: ScriptName of the two battleground flag stands 179830 "Alliance Flag" and 179831 "Horde Flag".
--
-- Both are GAMEOBJECT_TYPE_FLAGSTAND templates sniffed on 5.4.x (VerifiedBuild 17658). Their pickup spells (Data1 = 61265 /
-- 61266) are not in Spell.db2 26972, so GameObject::Use stops with "unknown spell id" and the flag cannot be taken. The 7.3.5
-- references do not cast the template spell either: their GameObject::Use hands the click to the battleground, which casts 23335
-- "Alliance Flag" / 23333 "Horde Flag" (both in Spell.db2 26972, with the flag carrier aura 397 the client shows on the map).
-- The template data is left as sniffed; go_battleground_flag_stand (battleground_warsong_gulch.cpp) takes the click and passes
-- it to the battleground script of the map (ZoneScript::OnFlagTaken), used by Warsong Gulch (489) and Twin Peaks (726).
-- Rows: 2 updated. Validated with a rolled back dry run on the test database.

UPDATE `gameobject_template` SET `ScriptName` = 'go_battleground_flag_stand' WHERE `entry` IN (179830, 179831);
