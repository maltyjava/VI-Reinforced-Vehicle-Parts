-- Durability Upgrades, the part that runs in the game
-- The mod shop's "Durability" tab (at the end of Bodywork) and its parts are in the changed game files that go with this mod
-- (mods\loose\durability and mods\rpf\packs.rpf). This script gives them their names, and writes to ViceHook.log
-- which of the parts the player's car has. Without the changed files it does nothing you can see.

-- ---- texts: safe to edit ------------------------------------------------------------------------------------

local TEXTS = {
  durability_tab           = "Durability",
  durability_tab_bumper_f  = "Reinforced Front Bumper",
  durability_tab_bumper_r  = "Reinforced Rear Bumper",
  durability_tab_sides     = "Reinforced Panels",
  durability_tab_windows   = "Bulletproof Windows",
  durability_tab_tyres     = "Bulletproof Tyres",
  durability_tab_armour    = "Reinforced Chassis",
  durability_bumper_f      = "Reinforced Front Bumper",
  durability_bumper_f_desc = "Stronger metal in the front third of the car. Less crumpling and wheel bending in front-end crashes.",
  durability_bumper_r      = "Reinforced Rear Bumper",
  durability_bumper_r_desc = "Stronger metal in the rear third of the car. Less crumpling and wheel bending in rear-end crashes.",
  durability_sides         = "Reinforced Panels",
  durability_sides_desc    = "Stronger metal along both sides, around the doors. Less crumpling in side impacts.",
  durability_glass         = "Bulletproof Windows",
  durability_glass_desc    = "Bulletproof glass. Gunfire does little or no damage to the windows.",
  durability_tyres         = "Bulletproof Tyres",
  durability_tyres_desc    = "Bulletproof tyres. Gunfire does little or no damage to the tyres.",
  durability_armour        = "Reinforced Chassis",
  durability_armour_desc   = "Much less engine damage in crashes. Also protects the body, engine and fuel tank from gunfire. Doesn't reduce crumpling.",
}

-- ---- the parts, as the game files number them ---------------------------------------------------------------

local PARTS = {
  {id = 0x75B38F4D, name = "reinforced front bumper"},
  {id = 0x6456864B, name = "reinforced rear bumper"},
  {id = 0x13DB00EF, name = "reinforced panels"},
  {id = 0xB8F23806, name = "bulletproof windows"},
  {id = 0x814A5969, name = "bulletproof tyres"},
  {id = 0x06F8B9A9, name = "reinforced chassis (level 4 armor)"},
}

-- The game may not be ready for texts when the mod starts. And when a mod's files change while the game runs,
-- ViceHook first starts the new copy and then takes back the old copy's texts, which are the same ones, so the names
-- would go blank. So this looks every two seconds, and gives any that is missing again.
local said = false
local function giveTexts()
  local missing, given = 0, 0
  for label, text in pairs(TEXTS) do
    if vh.text_label_get(label) ~= text then
      if vh.text_label(label, text) then given = given + 1 else missing = missing + 1 end
    end
  end
  if given > 0 then vh.log(string.format("durability: %d texts %s", given, said and "were gone and are set again" or "set")) end
  if missing == 0 then said = true end
  vh.after(2000, giveTexts)
end
giveTexts()

local N = vh.native
local last, nextLook = nil, 0
vh.on_frame(function()
  local now = vh.ticks()
  if now < nextLook then return end
  nextLook = now + 1000
  local car = N("PED::GET_VEHICLE_PED_IS_USING", N("PLAYER::PLAYER_PED_ID"), false)
  if not car or car == 0 then last = nil return end
  local list, full = vh.vehicle_parts(car)
  if not list then return end
  local has = {}
  for _, id in ipairs(list) do has[id & 0xFFFFFFFF] = true end
  local found = {}
  for _, p in ipairs(PARTS) do if has[p.id] then found[#found + 1] = p.name end end
  local key = vh.model_key(car)
  local line = string.format("durability: %s has %s%s", key and vh.model_name(key) or "this car",
    #found > 0 and table.concat(found, ", ") or "none of the logged parts", full and "" or " (the game's list was not readable)")
  if line ~= last then
    last = line
    vh.log(line)
  end
end)

-- ---- what the game loaded, for the log ----------------------------------------------------------------------
-- The mod shop shows a tab only when its (filter, tab) pair is in the shop's own list. This says whether the
-- game took the six pairs from the changed files. It changes nothing.

local SHOP = 0x497F3BBE
local TABS = {
  {id = 0x17ED67BF, name = "front bumper"},
  {id = 0xC4AEC157, name = "rear bumper"},
  {id = 0x6FE50413, name = "panels"},
  {id = 0xE87A3760, name = "windows"},
  {id = 0x4BB00B3C, name = "tyres"},
  {id = 0x1069EF36, name = "chassis"},
}

local looks = 0
local function checkShop()
  looks = looks + 1
  local list = vh.shop_items(SHOP)
  if not list then
    if looks < 30 then vh.after(2000, checkShop) return end
    vh.log("durability: the car shop's list was not readable")
    return
  end
  local there = {}
  for _, pair in ipairs(list) do there[(pair.category or pair[2] or 0) & 0xFFFFFFFF] = true end
  local yes, no = {}, {}
  for _, t in ipairs(TABS) do table.insert(there[t.id] and yes or no, t.name) end
  vh.log(string.format("durability: the car shop's list has %d entries; Durability lists in it: %s%s", #list,
    #yes > 0 and table.concat(yes, ", ") or "none", #no > 0 and "; MISSING: " .. table.concat(no, ", ") or ""))
end
vh.after(5000, checkShop)
