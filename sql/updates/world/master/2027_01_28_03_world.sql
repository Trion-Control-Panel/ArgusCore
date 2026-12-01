-- spell_proc row reported by SpellMgr::LoadSpellProcs at startup:
-- "doesn't have any `ProcFlags` value defined, proc will not be triggered." - 129914 Power Strikes (the buff).
-- The buff has no SpellAuraOptions row in 7.3.5, so the row (ProcFlags 0) had nothing to fall back to and
-- spell_monk_power_strike_proc (OnEffectProc: +1 Chi through 121283) never ran.
-- "Your next Tiger Palm will generate $s1 additional Chi": the row already restricts the proc to Tiger Palm
-- (SpellFamilyName 53, SpellFamilyMask0 0x400 = SpellClassOptions of 100780, the only Monk spell with that bit) and
-- drops the buff on use (AttributesMask 0x10). Tiger Palm has SpellCategories.DefenseType 2 (melee), for which
-- Spell::prepareDataForTriggerSystem raises PROC_FLAG_DEAL_MELEE_ABILITY (0x10).
UPDATE `spell_proc` SET `ProcFlags` = 0x10 WHERE `SpellId` = 129914;
