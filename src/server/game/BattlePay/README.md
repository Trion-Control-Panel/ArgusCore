# BattlePay (in-game Shop) - adding tabs and items

All shop content lives in the **world** database, loaded once at server startup
(`BattlePayMgr::LoadProductCatalog()`). After editing any of these tables, restart the worldserver (or
add a `.reload` path if one gets built later) - there is currently no hot-reload.

## The tables, and how they relate

```
battlepay_product_group  (a tab, e.g. "Mounts")
        |
        | GroupID
        v
battlepay_shop_entry      (one row = one tile placement of a product inside a tab)
        |
        | ProductID
        v
battlepay_product          (the purchasable thing: price, flags, WebsiteType)
        |
        | ProductID
        v
battlepay_product_item     (one row per item the product delivers, quantity included)
```

`battlepay_product`, `battlepay_shop_entry`, and `battlepay_display_info` all separately reference a
**display info** row (`battlepay_display_info.DisplayInfoId`) for the name, description, icon and models. Point
all three at the *same* `DisplayInfoId` for a given product - the loader doesn't require it, but
nothing stops the name from disagreeing across the two, which reads as a bug to a player.

## Icons and 3D models on the tiles

Both work (confirmed in game with the 7.3.5.26972 client). What the client does with a display info, read from the
client itself:

| `battlepay_display_info` column | client use |
|---|---|
| `FileDataID` | icon of the tile (an `Item.IconFileDataID`, for example) |
| `UiModelSceneID` | scene that overrides the scene of the tile's models; leave 0 |
| `Name1` / `Name3` / `Name4` | name / description / tooltip |
| `Flags` | display flags (hide price, never show the model, always show the icon, ...) |

The 3D models are the `battlepay_display_info_visuals` rows of the display info: `DisplayId` is a
CreatureDisplayInfo id, `VisualId` the UiModelScene the model is shown in. The shop puts the model on the actor
tagged `item`, so only scenes that have one work. Centred: 10 (NormalizedScale 0.37, the default here), 77 (0.4),
75 (0.5), 72 (0.7), 76 (0.9); 74 (0.25) and 62 (0.1) do not fit the model to the frame. Off-centre, tuned for
particular products: 78-84, 100, 104, 105. A **higher** NormalizedScale shows the model **smaller** (tested in
game), so pick 75 or 72 for a model that overflows its tile with 10. The scenes of the mount and pet
journals (`Mount.UiModelSceneID`, `BattlePetSpecies.CardUIModelSceneID`) have no `item` actor and show nothing.
A tile with a model shows the model, one without shows the icon.

The client draws a tile from the display info of the **shop entry** (`battlepay_shop_entry.DisplayInfoID`) and falls
back, field by field, to the product's. Point both at the same row.

History, so nobody repeats it: the reference cores put the icon into the second optional of the display info
("VisualsId"), which is the scene override - tiles then ask for a scene with the id of an icon file and stay empty
while the preview works. And a shop entry that carried a display info used to crash the client ("Not enough
memory") because its presence bit was written into the wrong byte; fixed in `ProductListResponse::Write`.

## Adding a new tab (product group)

```sql
INSERT INTO `battlepay_product_group` (`GroupID`, `Name`, `IconFileDataID`, `DisplayType`, `Ordering`) VALUES
(100, 'Toys and Trinkets', 237429, 0, 2);
```

- `GroupID`: pick an unused id. **Never use 22** - it's client-hardcoded as the Services/character-boost
  tab (`Battlepay::ProductGroups::Services` in `BattlePayData.h`). The other values in
  `Battlepay::ProductGroups` (Mount=1, Pets=2, Golds=4, Professions=5, ..., Featured=17) are just this
  port's own convention for the IDs already seeded (matching what the real Blizzard shop historically
  used) - not client-enforced like 22 is, but worth avoiding for a genuinely new tab to prevent
  confusion. Picking something clearly outside that range (e.g. 100+) sidesteps the question entirely.
- `IconFileDataID`: this one **does** work (unlike per-product icons above) - it's a plain,
  unconditionally-sent field, confirmed rendering correctly on the real client. Look up a real
  FileDataID for the tab icon from `logs/db2csv/Item.csv`'s `IconFileDataID` column (keyed by an
  ItemID whose icon you want to reuse) or an existing UI atlas icon.
- `DisplayType`: `0` = default grid, `1` = splash, `2` = double-wide (`Battlepay::GroupDisplayType`).
- `Ordering`: lower shows first.

## Adding a new item to an existing (or new) tab

Four inserts, using product ID `4` and display info ID `4` as an example (pick unused IDs):

```sql
-- 1. Display info: name, description and icon of the tile.
INSERT INTO `battlepay_display_info` (`DisplayInfoId`, `FileDataID`, `Name1`, `Name3`) VALUES
(4, 133858, 'Bag of Fireworks', 'A bundle of festival fireworks.'); -- FileDataID: look up Item.IconFileDataID of the item

-- 2. The product itself: price and classification.
INSERT INTO `battlepay_product` (`ProductID`, `Type`, `WebsiteType`, `DisplayInfoID`, `ShopPointsPrice`) VALUES
(4, 0, 3, 4, 250); -- WebsiteType 3 = Item (see Battlepay::WebsiteType in BattlePayData.h)

-- 3. What it actually delivers - AT LEAST ONE ROW REQUIRED (unless GrantsBoost is set, see below), or
--    the product takes payment and delivers nothing. ProductFilter/DeliverAndDeduct's item path is
--    entirely item-driven - there is no working delivery path for Gold/Currency/etc. WebsiteTypes
--    despite the enum listing them (see the comment on Battlepay::WebsiteType in BattlePayData.h).
--    GrantsBoost (below) is a separate mechanism, independent of WebsiteType/Items.
INSERT INTO `battlepay_product_item` (`ProductID`, `ItemID`, `Quantity`) VALUES
(4, 21100, 5); -- 5x Firework - Blue

-- 4. Where it shows up: which tab, in what order.
INSERT INTO `battlepay_shop_entry` (`GroupID`, `ProductID`, `Ordering`, `DisplayInfoID`) VALUES
(100, 4, 0, 4);
```

Notes:
- `ShopPointsPrice` is the single account-wide currency price (see the "BattlePay Phase 2" entry in
  `ARGUSCORE_FIXES.md` for why - the real client purchase flow has no per-purchase currency choice).
- Set `battlepay_shop_entry.DisplayInfoID` to the display info of the product: the tile is drawn from it.
- A multi-item bundle just means multiple `battlepay_product_item` rows with the same `ProductID` -
  the client only shows a per-item tooltip breakdown when there's more than one (see
  `BattlePayMgr::SendProductList()`'s `packetItem.ItemID` handling).
- `ClassMask` on `battlepay_product` (0 = all classes) restricts a product to specific classes -
  matches `Player::GetClassMask()`'s bitmask, not raw class IDs.
- `Team` on `battlepay_product` (0 = both factions, 1 = Alliance only, 2 = Horde only) restricts a
  product to one faction. Independently of it, the faction flags and allowable races of the delivered
  items are honoured. In the world a product of the other faction is not listed; at character select
  everything is listed and the purchase is refused if the target character is of the other faction.
- To credit a test account with Shop Points to buy the new item: `.battlepay credit <account> <amount>`
  (see `src/server/scripts/Commands/cs_battlepay.cpp`).

## Bundling a free Character Boost with a product

Any product (regardless of `WebsiteType`) can grant a free Character Boost as a bonus alongside
whatever it normally delivers, via `battlepay_product.GrantsBoost` + the existing `CustomValue` column
(reused here as the target level, e.g. `110`):

```sql
UPDATE `battlepay_product` SET `GrantsBoost` = 1, `CustomValue` = 110 WHERE `ProductID` = 4;
```

The boost is applied to `purchase.TargetCharacter` - the same character the player already picks when
buying anything - via `BattlePayMgr::ApplyCharacterBoost`. **Important limitations of this first pass**
(see `ARGUSCORE_FIXES.md` for the full reasoning):

- **The target character must be online at purchase time.** Boost mechanics (leveling, gear, talents)
  need a live `Player*` - there's no offline/mail-style fallback the way normal items have. A
  `GrantsBoost` purchase targeting an offline character is denied outright, not silently partial.
- **No interactive spec-choice wizard.** The real retail Character Boost popup lets you pick a
  spec/loadout before applying - not built here (see the character-select section below for what *is*
  built). The boost auto-applies to the target's *current* class and spec (falling back to the class's
  real default spec, `Player::GetDefaultSpecId()`, only if the character never picked one).
- What it grants: level (`CustomValue`), a full gear loadout for the character's class (real Blizzard
  data - `CharacterLoadout.db2`/`CharacterLoadoutItem.db2`, `Purpose == 3`, the same DB2 this server
  already uses for character-creation starting items at `Purpose == 9`), a talent reset, the 4 flying-
  mount spells + Pathfinder (if `CustomValue >= 110`), and a flat starting gold amount (currently a
  placeholder 1000g in `ApplyCharacterBoost` - tune freely, it's a product decision).
- Professions are **not** granted - no mechanism exists anywhere (local or reference) that grants actual
  profession recipes automatically, only raw skill values, which wouldn't be very useful on its own.

## Character-select Character Boost (create/redeem a boosted character)

The retail "Boost" button at character select, letting a player boost a new or existing character without logging
into it first. It is independent of the in-game `GrantsBoost` bonus above and uses its own credit system instead of a
purchase.

**Status: works** (confirmed in game with the 7.3.5.26972 client).

- Credits live in `battlepay_pending_boost` (auth DB). Grant one with `.battlepay grantboost <account> <level>` or
  `INSERT INTO battlepay_pending_boost (BattlenetAccountId, ProductID, TargetLevel) VALUES (?, 200, ?)`. `ProductID`
  must be a real `battlepay_product` row with a display info; `200` is the one kept for this.
- `BattlePayMgr::SendDistributionList` sends the credits. The client only counts one as a boost when the product has
  Type 1, the boost type in the field sent as `UnkInt4` (1 = Level 90 Boost, 2 = Level 100 Boost, matched against
  `CharacterServiceInfo.db2`) and, for a free boost, bit 0x80 in `UnkInt5`. See `FillDistributionProduct`.
- `BattlePayMgr::AssignDistributionToCharacter` (`CMSG_BATTLE_PAY_DISTRIBUTION_ASSIGN_TO_TARGET`) validates the
  credit and the character, then `ApplyCharacterBoostOffline` sets level, position, flying skills, gold and a clean
  talent slate with SQL, since the character is offline.
- Gear: the character is shown in the boost gear at once (`characters.equipmentCache` is rewritten), the items
  themselves are equipped at the first login (`AT_LOGIN_BOOST_GEAR`, `EquipCharacterBoostGear`). What the character
  wore goes to its bags, or by mail when they are full.

Known gaps:
- The specialization chosen in the boost screen (`SpecializationID` of the assign packet) is not applied.
- The client offers only the class's "recommended" specialization for the Level 100 Boost. That is client data
  (`CharacterServiceInfo` flag plus `ChrSpecialization` flags), not something the server restricts.
- The client does not play the cheer animation of its level-up effect at character select: its routine for a
  character-select model applies only the model attachments and procedural effects of the visual kit.
- A deleted boosted character does not give the credit back, as on retail.
