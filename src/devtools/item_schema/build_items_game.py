#!/usr/bin/env python3
"""Builds the mod's item schema from Team Fortress 2's.

The mod ships its own copy of scripts/items/items_game.txt, which the game
finds before TF2's. This script makes that copy from TF2's schema:

- Weapons that only reskin another weapon are listed as styles of it, in a
  "mod_loadout" block the loadout code reads. Picking such a style equips the
  reskin's own definition, so its sounds and effects are kept.
- Items reissued under a "Reissued" name are removed.
- MvM specific items get "hidden" "1", so players can't pick them. MvM robots
  are still given them by name.
- The weapon scripts (the encrypted scripts/tf_weapon_*.ctx files in TF2's
  misc VPK) become "weapon_script_<item class>" prefabs holding a "weapon_data"
  block, and every weapon item lists the one for its item class last among its
  prefabs. The game reads a weapon's data only from its item definition, so a
  schema writer can give an item weapon data in the item itself or in any
  prefab it lists. An item class that becomes a different entity per player
  class, like the shotgun or the Saxxy, keeps what its entities share at the
  top of "weapon_data" and the rest in a block per class.
- Item definitions and prefabs list their attributes only in "static_attrs".
  Each "attributes" block becomes lines there, and integer-stored attributes
  that were in one are made float-stored, since "attributes" read every value
  as a float. Prefabs left with nothing of their own once trimmed are removed,
  their parents named in their place.
- Prefabs only one weapon item uses, other than the weapon script prefabs, are
  moved into that item, so a weapon's own data is in its definition.
- Only the cosmetics in KEPT_COSMETICS are kept, with Voodoo-Cursed souls, the
  ones robots wear in TF2's MvM missions and ones code names. Of these, the ones
  robots wear that aren't in KEPT_COSMETICS get "hidden" "1", so players can't
  pick them. Item sets left with no items go too.
- The single-class versions of each cosmetic in MERGED_CLASS_COSMETICS, like
  the Voodoo-Cursed Scout Soul, are merged into that all-class cosmetic. It
  gains a "model_player_per_class" block with each version's model, and an
  "equip_regions_per_class" block with the equip regions a version had beyond
  its own. The versions are removed.
- Only the taunts in KEPT_TAUNTS are kept, with ones code names.
- Weapons with a war paint built in become styles of the stock weapon they're
  painted on, which the loadout offers in its War Paint menu. Ones whose war
  paint was re-released as a "Mk.II" war paint that applies to the same stock
  weapon are removed, read from TF2's scripts/protodefs/proto_defs.vpd.
- Item definitions are ordered weapons first, then cosmetics and other
  wearables, then taunts, then everything else, each group in Valve's order.
- Data for systems the mod removed is trimmed: sections nothing reads, items
  that can never be equipped (medals, tools, crates, bundles, map stamps,
  duplicates of other weapons, weapons of removed game modes and weapons the rebalance
  removes), item keys nothing reads
  or that hold the game's default, attributes of strange tracking, crafting, crates and
  quests, and attribute definitions nothing lists or names. Prefabs no item uses go too,
  as do the weapon script keys nothing reads.

Valve's formatting is kept: the script deletes whole lines, rewrites "prefab"
lines, turns "attributes" blocks into "static_attrs" lines, inserts the weapon
script prefabs and "hidden" lines, appends the "mod_loadout" block and moves whole item
definitions into their groups. Weapon items that prefabs
are moved into are written out again, keeping each line's text. Nothing else
changes. Afterwards it parses its own output and
checks every kept item resolves the same as before, apart from what was meant
to be removed, and that nothing still names a removed item or attribute.

Run it again whenever TF2's schema changes. It reports weapons that look like
reskins but aren't in the tables below, so new ones can be reviewed.
"""

import argparse
import copy
import fnmatch
import os
import re
import struct
import sys

DEFAULT_TF_DIR = os.path.expanduser( '~/.local/share/Steam/steamapps/common/Team Fortress 2/tf' )
REPO_ROOT = os.path.normpath( os.path.join( os.path.dirname( os.path.abspath( __file__ ) ), '..', '..', '..' ) )
DEFAULT_OUTPUT = os.path.join( REPO_ROOT, 'game', 'mod_tf', 'scripts', 'items', 'items_game.txt' )

WEAPON_SLOTS = ( 'primary', 'secondary', 'melee', 'pda', 'pda2', 'building' )

# Base weapon -> weapons that only reskin it, in style menu order
RESKINS = {
	0:		[ 221, 572, 30667 ],		# Bat: Holy Mackerel, Unarmed Combat, Batsaber
	325:	[ 452 ],					# Boston Basher: Three-Rune Blade
	1:		[ 609 ],					# Bottle: Scottish Handshake
	2:		[ 739 ],					# Fire Axe: Lollichop
	38:		[ 457 ],					# Axtinguisher: Postal Pummeler
	153:	[ 466 ],					# Homewrecker: Maul
	5:		[ 587 ],					# Fists: Apoco-Fists
	239:	[ 1100 ],					# Gloves of Running Urgently: Bread Bite
	4:		[ 638, 727 ],				# Knife: Sharp Dresser, Black Rose
	225:	[ 574 ],					# Your Eternal Reward: Wanga Prick
	132:	[ 266, 482 ],				# Eyelander: Headtaker, Nessie's Nine Iron
	30:		[ 297, 947 ],				# Invisibility Watch: Enthusiast's Timepiece, Quackenbirdt
	735:	[ 933, 1102 ],				# Sapper: Ap-Sap, Snack Attack
	15:		[ 298 ],					# Minigun: Iron Curtain
	21:		[ 741, 30474 ],				# Flamethrower: Rainblower, Nostromo Napalmer
	14:		[ 851 ],					# Sniper Rifle: AWPer Hand
	526:	[ 30665 ],					# Machina: Shooting Star
	56:		[ 1092 ],					# Huntsman: Fortified Compound
	405:	[ 608 ],					# Ali Baba's Wee Booties: Bootlegger
	22:		[ 160, 294, 30666 ],		# Pistol: Lugermorph, Lugermorph (Poker Night), C.A.P.P.E.R
	24:		[ 161 ],					# Revolver: Big Kill
	140:	[ 30668 ],					# Wrangler: Giger Counter
	42:		[ 863 ],					# Sandvich: Robo-Sandvich
	58:		[ 1105 ],					# Jarate: Self-Aware Beauty Mark
	222:	[ 1121 ],					# Mad Milk: Mutated Milk
}

# All-class melee weapons, offered as styles of each class's stock melee. Each is
# only offered to the classes that can use it.
ALL_CLASS_MELEES = [
	264,	# Frying Pan
	474,	# Conscientious Objector
	880,	# Freedom Staff
	939,	# Bat Outta Hell
	954,	# Memory Maker
	1013,	# Ham Shank
	1127,	# Crossing Guard
	1123,	# Necro Smasher
	30758,	# Prinny Machete
]

# Matching stats, but kept as their own weapons because the difference affects gameplay
KEEP_SEPARATE = {
	513,	# The Original: fires from the center
	423,	# Saxxy: turns victims to gold
	1071,	# Gold Frying Pan: turns victims to gold
	169,	# Golden Wrench: turns victims to gold
}

# MvM items players can't pick, which get "hidden" "1". Robots are still given them.
MVM_HIDDEN = [
	850,	# Deflector
	1184,	# Gloves of Running Urgently MvM
	489,	# Power Up Canteen (MvM)
	30015,	# Battery Canteens
	30535,	# Kritz Or Treat Canteen
]
MVM_HIDDEN_NAME_PREFIXES = ( 'MvM GateBot ', 'Tour of Duty Badge' )

# Cosmetics are items worn in these slots
COSMETIC_SLOTS = ( 'head', 'misc' )

# The cosmetics kept, by their English names, under the classes they were picked for.
# Every other cosmetic is removed, unless its English name starts with one of
# KEPT_COSMETIC_NAME_PREFIXES, robots wear it in TF2's MvM missions, or code names it.
# Ones kept for robots to wear get "hidden" "1", so players can't pick them.
KEPT_COSMETICS = {
	'scout': [
		"Batter's Helmet", "Baseball Bill's Sports Shine", 'Bonk Helm', 'Ye Olde Baker Boy',
		"Troublemaker's Tossle Cap", 'Milkman', 'Flipped Trilby', 'Essential Accessories', 'Superfan',
		'El Jefe', 'Backwards Ballcap', 'Ball-Kicking Boots', 'Hermes', 'Boston Boom-Bringer', 'Fast Learner',
		'Front Runner', "Dillinger's Duffel", "Fed-Fightin' Fedora", 'Triad Trinket', 'Track Terrorizer',
		'Digit Divulger', 'Mutton Mann', 'Buck Turner All-Stars', 'Bigg Mann on Campus', 'Cool Cat Cardigan',
		"Delinquent's Down Vest", 'Greased Lightning', 'Flapjack', "Frenchman's Formals", 'Weight Room Warmer',
		'Ticket Boy', 'Argyle Ace', 'Paisley Pro', 'Pomade Prince', 'Red Socks', 'Southie Shinobi',
		'Thirst Blood', 'Brooklyn Booties', 'Thermal Tracker', 'Flak Jack', 'Fortunate Son',
		'Thrilling Tracksuit', "Death Racer's Helmet", "Bonk Batter's Backup", 'Airborne Attire',
		'Aloha Apparel', 'Jungle Jersey', 'Transparent Trousers', "Trucker's Topper", 'Snowwing',
		"Punk's Pomp", 'Wipe Out Wraps', "Catcher's Companion", "Juvenile's Jumper", 'Poolside Polo',
		'California Cap', 'Brimmed Bootlegger', 'Prohibition Opposition', 'Commonwealth Commando',
		'Epilogue Locks', 'Sole Providers', "Willis' Warmer", "Batter's Jersey", 'Strikeout',
		'Voodoo-Cursed Scout Soul',
		# Possible keeps
		"Tanker's Top",
	],
	'soldier': [
		"Soldier's Stash", "Sergeant's Drill Hat", "Grenadier's Softcap", 'Exquisite Rack',
		"Honcho's Headgear", 'Armored Authority', 'Fancy Dress Uniform', "Jumper's Jeepcap",
		'Hat with No Name', 'Idiot Box', 'Shoestring Budget', 'Steel Pipes', "Soldier's Stogie", 'War Pig',
		'Voodoo-Cursed Soldier Soul', 'Mutton Mann', "Soldier's Slope Scopers", 'Cloud Crasher', 'Compatriot',
		'Founding Father', 'Hornblower', 'Rebel Rouser', 'Valley Forge', 'Freedom Feathers', 'Hidden Dragon',
		'Shaolin Sash', 'Antarctic Parka', 'Toy Soldier', "Killer's Kit", 'Classified Coif', 'Man in Slacks',
		'Spook Specs', 'Coldfront Curbstompers', 'Condor Cap', 'Mistaken Movember', "Screamin' Eagle",
		'Cold Snap Coat', "Patriot's Pouches", 'Nuke', 'Shellmet', 'Head Hedge', 'Jarhead', 'Trench Warfarer',
		# Possible keeps
		'Macho Mann', "Shogun's Shoulder Guard", "Killer's Kabuto",
	],
	'pyro': [
		'Brigade Helm', 'Vintage Merryweather', 'Attendant', "Napper's Respite", 'Old Guadalajara',
		"Pyromancer's Mask", "Connoisseur's Cap", 'Flamboyant Flamenco', 'Moonman Backpack', 'Pyrobotics Pack',
		'Exorcizor', 'Voodoo-Cursed Pyro Soul', 'Nose Candy', 'Winter Wonderland Wrap', 'Plutonidome',
		'Mair Mask', 'Burning Bandana', 'Soot Suit', 'Air Raider', 'Special Eyes', "Trickster's Turnout Gear",
		'Hollowhead', 'Bone Dome', 'Blizzard Breather', 'Sub Zero Suit', 'Employee of the Mmmph', 'Frymaster',
		'Gas Guzzler', "Lunatic's Leathers", 'Smoking Skid Lid', 'Mishap Mercenary', 'North Polar Fleece',
		'Wartime Warmth', "Pyromancer's Hood", "Pyromancer's Raiments", 'Face of Mercy', 'Phobos Filter',
		'Airtight Arsonist', "Fireman's Essentials", 'Burning Question', 'Hot Case', 'Impact Impaler',
		'Fire Marshal', 'Oxygen Provider', 'Abyss Diver', 'Tropical Torcher',
		# Possible keeps
		'HazMat Headcase', 'Hard-Headed Hardware', "Frogmann's Fittings",
	],
	'demoman': [
		"Demoman's Fro", 'Glengarry Bonnet', "Tippler's Tricorne", "Prince Tavish's Crown", 'Scotch Bonnet',
		'Sober Stuntman', 'Reggaelator', "Tam O' Shanter", "Buccaneer's Bicorne", 'Hat with No Name',
		'Snapped Pupil', 'Bird-Man of Aberdeen', 'King of Scotland Cape', 'Voodoo-Cursed Demoman Soul',
		'Cool Breeze', 'Mutton Mann', 'Black Watch', 'Gaelic Garb', 'Gaelic Golf Bag', 'Pirate Bandana',
		'Glasgow Great Helm', 'Whiskey Bib', 'Mann-Bird of Aberdeen', 'Sub Zero Suit', 'Tartan Tyrolean',
		'Bushi-Dou', 'Sangu Sleeves', 'Allbrero', "Bomber's Bucket Hat", 'Double Dog Dare Demo Pants',
		'Snow Sleeves', 'Scot Bonnet', 'Double Dynamite', 'Storm Stompers', 'Outta Sight', 'Shin Shredders',
		'Hawaiian Hangover', 'Glasgow Bankroll',
		# Possible keeps
		'Tavish DeGroot Experience', 'Weight Room Warmer', 'Polly Putrid', 'Highland High Heels',
		'Barefoot Brawler',
	],
	'heavy': [
		"Officer's Ushanka", "Tough Guy's Toque", 'Hound Dog', 'Heavy Duty Rag', "Pugilist's Protector",
		'Big Chief', "Coupe D'isaster", 'Magnificent Mongolian', "Capo's Capper", 'Security Shades', 'Pilotka',
		'Gym Rat', 'Toss-Proof Towel', "Apparatchik's Apparel", 'Triad Trinket', 'Soviet Gentleman',
		'Voodoo-Cursed Heavy Soul', 'Siberian Sophisticate', 'Bear Necessities', 'Borscht Belt',
		'Red Army Robin', 'Chicken Kiev', 'Heavy-Weight Champ', 'Macho Mann', 'Cuban Bristle Crisis',
		'Weight Room Warmer', 'Bullet Buzz', 'Minnesota Slick', 'Gone Commando', 'Heavy Lifter', 'War Goggles',
		"Yuri's Revenge", 'Unshaved Bear', 'Hunter Heavy', 'Fur-Lined Fighter', 'Snow Sleeves',
		"Commissar's Coat", 'Heavy Tourism', 'Airborne Attire', "Fat Man's Field Cap", 'Nuke', "Crook's Cap",
		"Brute's Braces", 'Barbeque Bacon Britches',
		# Possible keeps
		"Copper's Hard Top", 'Dread Knot', 'One-Man Army', 'Katyusha', "Eliminator's Safeguard",
		'Warmth Preserver', 'Siberian Sweater', 'Heavy Harness', 'Paka Parka', 'Combat Casual',
		"Squatter's Right",
	],
	'engineer': [
		'Mining Light', "Engineer's Cap", "Texas Slim's Dome Shine", 'Texas Ten Gallon', 'Hotrod',
		"Safe'n'Sound", "Buckaroo's Hat", 'Big Country', 'Hat with No Name', 'Pencil Pusher',
		'Virtual Reality Headset', 'Texas Half-Pants', 'Voodoo-Cursed Engineer Soul', 'Mutton Mann',
		'Flared Frontiersman', 'Gold Digger', 'Ein', 'Scotch Saver', "Trencher's Tunic", 'Endothermic Exowear',
		'Tools of the Trade', "Peacenik's Ponytail", 'Insulated Inventor', 'Snow Stompers',
		'Wild West Waistcoat', 'Dad Duds', 'Aloha Apparel', 'Eingineer', 'Cargo Constructor', 'Hazard Handler',
		'Westcoat', 'Alpine Apparel', 'Desk Engineer',
		# Possible keeps
		'Teufort Tooth Kicker', "Pardner's Pompadour", 'Special Eyes', 'Holstered Heaters', 'Rocket Operator',
		'Standing Offer',
	],
	'medic': [
		'Prussian Pickelhaube', "Otolaryngologist's Mirror", 'Vintage Tyrolean', "Physician's Procedure Mask",
		"Gentleman's Gatsby", 'Blighted Beak', 'German Gonzila', 'Grimm Hatte', "Medic's Mountain Cap",
		'Private Eye', "Surgeon's Stahlhelm", "Surgeon's Stethoscope", 'Dr. Whoa', 'Nine-Pipe Problem',
		"Gentleman's Ushanka", 'Archimedes', 'Medi-Mask', 'Voodoo-Cursed Medic Soul', 'Der Wintermantel',
		"Doc's Holiday", 'Mutton Mann', 'Baron von Havenaplane', 'Das Fantzipantzen', 'Ward', 'Medimedes',
		"Colonel's Coat", 'Heat of Winter', 'Smock Surgeon', 'Medicine Manpurse', 'Ze Übermensch',
		"Physician's Protector", 'Vascular Vestment', 'Gauzed Gaze', 'Surgical Survivalist', 'Field Practice',
		'Lavish Labwear', 'Surgeon General', 'Shadow of Doubt', 'Viscera Visor',
		# Possible keeps
		"Surgeon's Side Satchel", 'Das Gutenkutteharen', 'Das Metalmeatencasen', 'Slick Cut',
		'Fashionable Megalomaniac', 'Über-Wear', 'Puffed Practitioner', "Cardiologist's Cardigan",
	],
	'sniper': [
		'Trophy Belt', "Master's Yellow Belt", "Professional's Panama", "Ritzy Rick's Hair Fixative",
		"Shooter's Sola Topi", "Bloke's Bucket Hat", "Ol' Snaggletooth", "Villain's Veil", 'Crocodile Smile',
		'Hat with No Name', "Swagman's Swatter", 'Outback Intellectual', "Liquidator's Lid", 'Sir Hootsalot',
		'Voodoo-Cursed Sniper Soul', 'Mutton Mann', 'Cold Killer', 'Sydney Straw Boat',
		'Birdman of Australiacatraz', 'Wet Works', 'Sir Shootsalot', 'Five-Month Shadow', 'Extra Layer',
		'Snow Scoper', "Archer's Groundings", "Huntsman's Essentials", "Scoper's Smoke",
		"Triggerman's Tacticals", 'Snow Sleeves', "Poacher's Safari Jacket", "Marksman's Mohair",
		'Airborne Attire', 'Conspicuous Camouflage', 'Classy Capper', 'Cammy Jammies', 'Most Dangerous Mane',
		'Down Tundra Coat', 'Puffy Polar Cap', 'Hawaiian Hunter', 'Night Riders',
		# Possible keeps
		'Desert Marauder', 'Chronomancer', 'Deep Cover Operator', 'Handsome Hitman', 'Crosshair Cardigan',
		'Tropical Camo', 'Handsome Ranger',
	],
	'spy': [
		'Fancy Fedora', "Frenchman's Beret", 'Familiar Fez', 'Détective Noir', 'Cosa Nostra Cap', 'Made Man',
		"Rogue's Col Roule", 'Triad Trinket', 'Business Casual', 'Dr. Whoa', 'Hat of Cards',
		'Cut Throat Concierge', 'Voodoo-Cursed Spy Soul', 'Pom-Pommed Provocateur', "Frenchman's Formals",
		"L'homme Burglerre", 'Au Courant Assassin', 'A Hat to Kill For', "Lurker's Leathers", 'Stealthy Scarf',
		'Puffy Provocateur', 'Aloha Apparel', 'Aristotle', "Assassin's Attire", 'Sneaky Blinder', 'Spy Ties',
		# Possible keeps
		"Charmer's Chapeau", 'Blood Banker', 'Deep Cover Operator', 'Chicago Overcoat', 'Turncoat',
	],
	'all': [
		'Eye-Catcher', 'B.M.O.C.', 'Neckwear Headwear', 'Dead of Night', 'Graybanns', 'Well-Rounded Rifleman',
		'Tux', "Merc's Muffler", 'Party Hat', 'Summer Shades', 'Proof of Purchase', 'Summer Hat', 'Scout Mask',
		'Soldier Mask', 'Pyro Mask', 'Demoman Mask', 'Heavy Mask', 'Engineer Mask', 'Medic Mask',
		'Sniper Mask', 'Spy Mask', 'Saxton Hale Mask',
		# Possible keeps
		"Bruiser's Bandanna", 'Brotherhood of Arms', 'Breakneck Baggies',
	],
}
KEPT_COSMETIC_NAME_PREFIXES = ( 'Voodoo-Cursed ', )

# All-class cosmetics, by name, that replace the single-class versions using the given prefab.
# Each class wears its version's model and keeps the equip regions it had beyond the
# all-class cosmetic's own. Any "armory_remap" to the all-class cosmetic goes, as nothing
# is left to remap.
MERGED_CLASS_COSMETICS = {
	'Voodoo-Cursed Soul (Armory)': 'zombie',	# The Voodoo-Cursed Souls
}

# The taunts kept, by their English names without "Taunt:", under the classes they were picked for.
# Every other taunt is removed, unless code names it.
KEPT_TAUNTS = {
	'scout': [
		"Homerunner's Hobby", 'Healthcare Hog',
		# Possible keeps
		'Boston Breakdance', 'Peace Out',
	],
	'soldier': [ 'Fresh Brewed Victory', "Soldier's Requiem", 'Fubar Fanfare', 'Can It!', "Buffoon's Bivouac" ],
	'pyro': [ 'Cremators Condolences', 'Friendly Fire', 'Sear You Later', 'Roasty Toasty' ],
	'demoman': [ 'Pooped Deck', "Dead Mann's Drink", 'Oblooterated' ],
	'heavy': [ 'Ring King', 'Crushing Defeat', 'Bare Knuckle Beatdown', 'Proletariat Posedown' ],
	'engineer': [ 'Rancho Relaxo' ],
	'medic': [ 'Meet the Medic', 'Results Are In', 'Time Out Therapy', 'Hippocratic Hypocrite' ],
	'sniper': [ 'I See You', 'Killer Solo', 'Most Wanted', 'Straight Shooter Tutor', "Shooter's Stakeout" ],
	'spy': [
		'Buy a Life', 'Luxury Lounge', 'Curtain Call',
		# Possible keeps
		'Box Trot',
	],
	'all': [
		"Director's Vision", 'Schadenfreude', 'High Five!', 'Shred Alert', 'Conga', 'Rock, Paper, Scissors',
		'Skullcracker', 'Kazotsky Kick', 'Fist Bump', 'Scaredy-Cat!', 'Mourning Mercs', 'Unleashed Rage',
		'Critical Fail',
		# Possible keeps
		'Cheers!', 'Killer Joke',
	],
}

# Strings in the code that match an item's name without naming the item, like a bot name
NOT_ITEM_NAMES = { 'Chucklenuts' }

# Attributes that only change how a weapon looks or sounds, ignored when looking for reskins
COSMETIC_ATTRIBUTES = {
	'kill eater score type', 'kill eater score type 2', 'kill eater score type 3', 'kill eater kill type',
	'disable fancy class select anim', 'special taunt', 'allowed in medieval mode', 'cannot trade',
	'always tradable', 'is marketable', 'turn to gold', 'ragdolls become ash', 'ragdolls plasma effect',
	'vision opt in flags', 'pyrovision only DISPLAY ONLY', 'pyrovision opt in DISPLAY ONLY', 'sapper voice pak',
	'sapper voice pak idle wait', 'crit kill will gib', 'custom projectile model', 'decapitate type',
	'fish damage override', 'centerfire projectile', 'minigun no spin sounds', 'paintkit_proto_def_index',
	'set_item_texture_wear', 'has team color paintkit', 'min_viewmodel_offset', 'inspect_viewmodel_offset',
	'weapon_allow_inspect', 'limited quantity item', 'item style override', 'is australium item', 'is_festivized',
	'is giger counter', 'weapon_stattrak_module_scale', 'weapon_uses_stattrak_module', 'taunt attack name',
	'taunt attack time', 'taunt success sound', 'taunt success sound offset', 'taunt force weapon slot',
	'show paint description', 'meter_label', 'lunchbox adds minicrits', 'override projectile type',
	'breadgloves properties',
}

# Item classes the game turns into a per-class weapon, see pszWpnEntTranslationList
# in tf_shareddefs.cpp. Each needs a weapon script for every class that can use it.
PLAYER_CLASSES = ( 'scout', 'sniper', 'soldier', 'demoman', 'medic', 'heavy', 'pyro', 'spy', 'engineer' )

TRANSLATED_ITEM_CLASSES = {
	'tf_weapon_shotgun': {
		'soldier': 'tf_weapon_shotgun_soldier', 'heavy': 'tf_weapon_shotgun_hwg', 'pyro': 'tf_weapon_shotgun_pyro',
		'engineer': 'tf_weapon_shotgun_primary',
	},
	'tf_weapon_pistol': { 'scout': 'tf_weapon_pistol_scout', 'engineer': 'tf_weapon_pistol' },
	'tf_weapon_shovel': { 'soldier': 'tf_weapon_shovel', 'demoman': 'tf_weapon_bottle' },
	'tf_weapon_bottle': { 'soldier': 'tf_weapon_shovel', 'demoman': 'tf_weapon_bottle' },
	'saxxy': {
		'scout': 'tf_weapon_bat', 'sniper': 'tf_weapon_club', 'soldier': 'tf_weapon_shovel', 'demoman': 'tf_weapon_bottle',
		'medic': 'tf_weapon_bonesaw', 'heavy': 'tf_weapon_fireaxe', 'pyro': 'tf_weapon_fireaxe', 'spy': 'tf_weapon_knife',
		'engineer': 'tf_weapon_wrench',
	},
	'tf_weapon_throwable': {
		'scout': 'tf_weapon_throwable_secondary', 'sniper': 'tf_weapon_throwable_secondary',
		'soldier': 'tf_weapon_throwable_secondary', 'demoman': 'tf_weapon_throwable_secondary',
		'medic': 'tf_weapon_throwable_primary', 'heavy': 'tf_weapon_throwable_secondary',
		'pyro': 'tf_weapon_throwable_secondary', 'spy': 'tf_weapon_throwable_secondary',
		'engineer': 'tf_weapon_throwable_secondary',
	},
	'tf_weapon_parachute': { 'soldier': 'tf_weapon_parachute_secondary', 'demoman': 'tf_weapon_parachute_primary' },
	'tf_weapon_revolver': { 'spy': 'tf_weapon_revolver', 'engineer': 'tf_weapon_revolver_secondary' },
}

# Top-level sections nothing reads, or that only served crafting, crates, the store,
# the market, strange tracking, quests, matchmaking, the War, and item qualities and
# grades (the attribute colors they used are built into the game). The class and
# loadout slot ranges in game_info are fixed in the game's code, collections
# were only listed in item tooltips, maps are described by the per-map files
# in game/mod_tf/maps, and achievements no longer grant items.
REMOVED_SECTIONS = (
	'game_info', 'item_collections', 'master_maps_list', 'achievement_rewards',
	'quest_objective_conditions', 'mvm_tours', 'matchmaking_categories', 'maps', 'war_definitions',
	'recipes', 'steam_packages', 'community_market_item_remaps', 'item_series_types', 'item_levels',
	'kill_eater_score_types', 'string_lookups', 'operations', 'client_loot_lists', 'revolving_loot_lists',
	'lootlist_job_template_definitions', 'random_attribute_templates', 'item_criteria_templates',
	'qualities', 'colors', 'rarities',
)

# Sections that name items, from which entries naming removed items are cut
SECTIONS_NAMING_ITEMS = ( 'item_sets', 'armory_data', 'mvm_maps' )

# Keys cut from every entry of a section
REMOVED_SECTION_KEYS = {
}

# Item classes that are never equipped
REMOVED_ITEM_CLASSES = {
	'tool', 'supply_crate', 'bundle', 'map_token', 'craft_item', 'class_token', 'slot_token', 'upgrade',
	'tf_wearable_campaign_item',
}

# Weapon classes of game modes the mod removed. Their items and weapon scripts are cut,
# base items included.
REMOVED_WEAPON_CLASSES = { 'tf_weapon_passtime_gun' }

# Weapons the mod's rebalance removes: the Sharpened Volcano Fragment and the Hot Hand
REMOVED_WEAPONS = { 348, 1181 }

# Tools that are still used: paint cans and war paints are applied in the loadout, and
# MvM canteens are given by the game mode
KEPT_TOOL_TYPES = { 'paint_can', 'paintkit', 'powerup_bottle' }

# Tournament and community medals, thousands of them, none selectable
REMOVED_ITEM_TYPE_NAMES = { '#TF_Wearable_TournamentMedal', '#TF_Wearable_CommunityMedal' }

# Duplicates of other items. The loadout code already hides these, see TF_IsSchemaItemSelectable.
REMOVED_ITEM_NAME_PREFIXES = ( 'Promo ', 'Autogrant ' )
REMOVED_ITEM_NAME_PARTS = ( 'Botkiller', 'CheatDetected' )
REMOVED_WEAPON_NAME_PREFIXES = ( 'Festive ', )

# Item and prefab keys nothing reads anymore
REMOVED_ITEM_KEYS = {
	'drop_sound', 'first_sale_date', 'craft_class', 'craft_material_type', 'ad_text', 'ad_res_file', 'item_series',
	'lootlist_job_templates', 'valid_for_shuffle', 'valid_for_self_made', 'popularity_seed', 'default_drop_quantity',
	'forced_item_quality', 'store_remap', 'import_from', 'database_audit_table', 'chance_restricted',
	'disable_backpack_inspect', 'xifier_class_remap', 'base_item_name', 'class_token_id', 'slot_token_id', 'bundle',
	'is_pack_bundle', 'map_name', 'event_desc_footer', 'loot_list_rare_item_footer', 'expiration_date',
	'min_ilevel', 'max_ilevel', 'item_quality', 'item_rarity', 'propername',
	# Only read by the workshop importer, which isn't built
	'qc_template', 'public_prefab', 'import_name', 'triangle_budget_lod*',
}

# Keys anywhere in an item's "visuals" blocks, their styles included, that nothing reads
REMOVED_VISUALS_KEYS = { 'show_player_bodygroup_name', 'use_coin_particle_effect', 'additional_forced_bodygroups' }

# The capabilities and tags that are still read, the others are cut
KEPT_CAPABILITIES = { 'paintable', 'paintable_team_colors' }
KEPT_TAGS = { 'can_be_festivized', 'ghost_wearable' }

# Values cut where they're the default the game uses anyway, like the backpack icon size
DEFAULT_KEY_VALUES = {
	'image_inventory_size_w': '128', 'image_inventory_size_h': '82', 'hidden': '0', 'show_in_armory': '0',
	'attach_to_hands': '0',
}

# Attributes of strange tracking, crafting, crates, quests and tools, deleted along with
# every use. Patterns as in fnmatch.
REMOVED_ATTRIBUTES = (
	'recipe component defined item *', 'random drop line item unusual *', 'shuffle crate *', 'can shuffle crate contents',
	'loot rarity', 'elevate quality', 'elevate to unusual if applicable', 'force level display',
	'merasmus hat level display ONLY', 'quest earned *', 'duel loser account id', 'items traded in for',
	'collection bits DEPRECATED', 'Halloween Spellbook Page: *', 'spellbook page attr id', 'decoded by itemdefindex',
	'cosmetic_allow_inspect', 'quality text override', 'cannot_transmute', 'display duck leaderboard', 'thermal_thruster',
	'strange part new counter ID', 'kill eater', 'kill eater score type*', 'kill eater kill type', 'kill eater 2',
	'kill eater 3', 'kill eater user*', 'strange restriction *', 'weapon_uses_stattrak_module', 'weapon_stattrak_module_scale',
	'style changes on strange level', 'cannot restore', 'is_operation_pass',
)

# Attributes of removed systems that code still names. Their definitions are kept so
# lookups by name keep working, but items no longer carry them.
STRIPPED_ATTRIBUTES = (
	'cannot trade', 'always tradable', 'is marketable', 'limited quantity item', 'never craftable', 'cannot giftwrap',
	'tool target item', 'custom name attr', 'custom desc attr', 'set supply crate series', 'hide crate series number',
	'series number', 'override item level desc string', 'purchased', 'deactive date', 'always_transmit_so',
)


#-----------------------------------------------------------------------------
# KeyValues parsing that remembers where everything is, so blocks can be cut out
#-----------------------------------------------------------------------------
class Node:
	def __init__( self, key, start ):
		self.key = key
		self.start = start		# Offset of the key
		self.end = start		# Offset just past the value or closing brace
		self.value = None		# String value, or None for a block
		self.children = []

	def is_block( self ):
		return self.value is None

	def find( self, key ):
		for child in self.children:
			if child.key.lower() == key.lower():
				return child
		return None

	def to_dict( self ):
		# Later duplicate keys are merged into earlier ones, like the game does
		out = {}
		for child in self.children:
			if child.is_block():
				sub = child.to_dict()
				if isinstance( out.get( child.key ), dict ):
					merge( out[ child.key ], sub )
				else:
					out[ child.key ] = sub
			else:
				out[ child.key ] = child.value
		return out


TOKEN_RE = re.compile( r'"((?:[^"\\]|\\.)*)"|([{}])|(//[^\n]*)|(\[[^\]\n]*\])|([^\s"{}\[]+)' )


def parse_keyvalues( text ):
	root = Node( '', 0 )
	stack = [ root ]
	pending = None
	for match in TOKEN_RE.finditer( text ):
		quoted, brace, comment, conditional, bare = match.groups()
		if comment is not None or conditional is not None:
			continue

		if brace == '{':
			if pending is None:
				raise ValueError( 'Block without a key at offset %d' % match.start() )
			pending.value = None
			stack[ -1 ].children.append( pending )
			stack.append( pending )
			pending = None
		elif brace == '}':
			if pending is not None:
				raise ValueError( 'Key without a value at offset %d' % pending.start )
			node = stack.pop()
			node.end = match.end()
		else:
			token = quoted if quoted is not None else bare
			if pending is None:
				pending = Node( token, match.start() )
			else:
				pending.value = token
				pending.end = match.end()
				stack[ -1 ].children.append( pending )
				pending = None

	if len( stack ) != 1:
		raise ValueError( 'Unbalanced braces' )
	return root


def merge( dest, src ):
	for key, value in src.items():
		if isinstance( value, dict ) and isinstance( dest.get( key ), dict ):
			merge( dest[ key ], value )
		else:
			dest[ key ] = copy.deepcopy( value )


#-----------------------------------------------------------------------------
# Item definitions with their prefabs applied
#-----------------------------------------------------------------------------
class Schema:
	def __init__( self, root ):
		self.root = root.find( 'items_game' )
		if self.root is None:
			raise ValueError( 'No "items_game" block' )

		self.items_node = self.root.find( 'items' )
		self.prefabs = self.root.find( 'prefabs' ).to_dict()
		self.prefab_cache = {}
		self.items = {}
		self.item_nodes = {}
		for node in self.items_node.children:
			if node.key == 'default' or not node.is_block():
				continue
			defindex = int( node.key )
			self.item_nodes[ defindex ] = node
			self.items[ defindex ] = self.resolve( node.to_dict() )

	def resolve_prefab( self, name ):
		if name not in self.prefab_cache:
			prefab = self.prefabs.get( name, {} )
			out = {}
			# Like MergeDefinitionPrefab, the first prefab listed is applied last and wins
			for parent in reversed( prefab.get( 'prefab', '' ).split() ):
				merge( out, self.resolve_prefab( parent ) )
			merge( out, { k: v for k, v in prefab.items() if k != 'prefab' } )
			self.prefab_cache[ name ] = out
		return self.prefab_cache[ name ]

	def resolve( self, item ):
		out = {}
		for name in reversed( item.get( 'prefab', '' ).split() ):
			merge( out, self.resolve_prefab( name ) )
		merge( out, { k: v for k, v in item.items() if k != 'prefab' } )
		return out

	def name( self, defindex ):
		return self.items[ defindex ].get( 'name', str( defindex ) )

	def classes( self, defindex ):
		return self.items[ defindex ].get( 'used_by_classes' ) or {}

	def slot_for_class( self, defindex, player_class ):
		# used_by_classes can give a class its own slot, like the shotgun's
		value = self.classes( defindex ).get( player_class )
		if value is None:
			return None
		return self.items[ defindex ].get( 'item_slot' ) if value == '1' else value

	def attributes( self, defindex ):
		item = self.items[ defindex ]
		out = {}
		for name, attr in ( item.get( 'attributes' ) or {} ).items():
			out[ name ] = attr.get( 'value' ) if isinstance( attr, dict ) else attr
		out.update( item.get( 'static_attrs' ) or {} )
		return out

	def is_weapon( self, defindex ):
		return self.items[ defindex ].get( 'item_slot' ) in WEAPON_SLOTS

	def is_base_item( self, defindex ):
		return self.items[ defindex ].get( 'baseitem' ) == '1'

	def stock_weapon( self, player_class, slot ):
		# The game gives the lowest numbered base item for the slot, see
		# CTFInventoryManager::GetBaseItemForClass
		bases = [ d for d in self.items if self.is_base_item( d ) and self.slot_for_class( d, player_class ) == slot ]
		if not bases:
			raise ValueError( 'No stock %s weapon for %s' % ( slot, player_class ) )
		return min( bases )


#-----------------------------------------------------------------------------
# Weapon scripts, read from TF2's VPK and decrypted
#-----------------------------------------------------------------------------
WEAPON_SCRIPT_ICE_KEY = b'E2NcUkG2'	# GetTFEncryptionKey in tf_shareddefs.cpp


class IceKey:
	"""ICE at level 0 ("Thin-ICE", 8 rounds), as in src/mathlib/IceKey.cpp"""
	SMOD = ( ( 333, 313, 505, 369 ), ( 379, 375, 319, 391 ), ( 361, 445, 451, 397 ), ( 397, 425, 395, 505 ) )
	SXOR = ( ( 0x83, 0x85, 0x9b, 0xcd ), ( 0xcc, 0xa7, 0xad, 0x41 ), ( 0x4b, 0x2e, 0xd4, 0x33 ), ( 0xea, 0xcb, 0x2e, 0x04 ) )
	PBOX = (
		0x00000001, 0x00000080, 0x00000400, 0x00002000, 0x00080000, 0x00200000, 0x01000000, 0x40000000,
		0x00000008, 0x00000020, 0x00000100, 0x00004000, 0x00010000, 0x00800000, 0x04000000, 0x20000000,
		0x00000004, 0x00000010, 0x00000200, 0x00008000, 0x00020000, 0x00400000, 0x08000000, 0x10000000,
		0x00000002, 0x00000040, 0x00000800, 0x00001000, 0x00040000, 0x00100000, 0x02000000, 0x80000000,
	)
	KEYROT = ( 0, 1, 2, 3, 2, 1, 3, 0 )
	sbox = None

	@staticmethod
	def gf_mult( a, b, m ):
		res = 0
		while b:
			if b & 1:
				res ^= a
			a <<= 1
			b >>= 1
			if a >= 256:
				a ^= m
		return res

	@classmethod
	def gf_exp7( cls, b, m ):
		if b == 0:
			return 0
		x = cls.gf_mult( b, b, m )
		x = cls.gf_mult( b, x, m )
		x = cls.gf_mult( x, x, m )
		return cls.gf_mult( b, x, m )

	@classmethod
	def perm32( cls, x ):
		res = 0
		i = 0
		while x:
			if x & 1:
				res |= cls.PBOX[ i ]
			i += 1
			x >>= 1
		return res

	@classmethod
	def init_sboxes( cls ):
		cls.sbox = [ [ 0 ] * 1024 for _ in range( 4 ) ]
		for i in range( 1024 ):
			col = ( i >> 1 ) & 0xff
			row = ( i & 0x1 ) | ( ( i & 0x200 ) >> 8 )
			for box, shift in enumerate( ( 24, 16, 8, 0 ) ):
				cls.sbox[ box ][ i ] = cls.perm32( cls.gf_exp7( col ^ cls.SXOR[ box ][ row ], cls.SMOD[ box ][ row ] ) << shift )

	def __init__( self, key ):
		if IceKey.sbox is None:
			IceKey.init_sboxes()
		kb = [ 0 ] * 4
		for i in range( 4 ):
			kb[ 3 - i ] = ( key[ i * 2 ] << 8 ) | key[ i * 2 + 1 ]
		self.schedule = []
		for kr in self.KEYROT:
			sk = [ 0, 0, 0 ]
			for j in range( 15 ):
				for k in range( 4 ):
					index = ( kr + k ) & 3
					bit = kb[ index ] & 1
					sk[ j % 3 ] = ( sk[ j % 3 ] << 1 ) | bit
					kb[ index ] = ( kb[ index ] >> 1 ) | ( ( bit ^ 1 ) << 15 )
			self.schedule.append( sk )

	def f( self, p, sk ):
		tl = ( ( p >> 16 ) & 0x3ff ) | ( ( ( p >> 14 ) | ( p << 18 ) ) & 0xffc00 )
		tr = ( p & 0x3ff ) | ( ( p << 2 ) & 0xffc00 )
		al = sk[ 2 ] & ( tl ^ tr )
		ar = al ^ tr
		al ^= tl
		al ^= sk[ 0 ]
		ar ^= sk[ 1 ]
		s = self.sbox
		return s[ 0 ][ al >> 10 ] | s[ 1 ][ al & 0x3ff ] | s[ 2 ][ ar >> 10 ] | s[ 3 ][ ar & 0x3ff ]

	def decrypt_block( self, block ):
		l = int.from_bytes( block[ 0:4 ], 'big' )
		r = int.from_bytes( block[ 4:8 ], 'big' )
		for i in range( len( self.schedule ) - 1, 0, -2 ):
			l ^= self.f( r, self.schedule[ i ] )
			r ^= self.f( l, self.schedule[ i - 1 ] )
		return r.to_bytes( 4, 'big' ) + l.to_bytes( 4, 'big' )

	def decrypt( self, data ):
		"""Like UTIL_DecodeICE: whole blocks are decrypted, a partial last block is kept as is"""
		whole = len( data ) - len( data ) % 8
		out = bytearray()
		for i in range( 0, whole, 8 ):
			out += self.decrypt_block( data[ i:i + 8 ] )
		return bytes( out ) + data[ whole: ]


class Vpk:
	"""Reads files from a version 1 or 2 VPK, given its _dir.vpk"""
	def __init__( self, dir_path ):
		self.dir_path = dir_path
		self.entries = {}
		with open( dir_path, 'rb' ) as f:
			data = f.read()
		signature, version, tree_size = struct.unpack_from( '<III', data, 0 )
		if signature != 0x55aa1234 or version not in ( 1, 2 ):
			raise ValueError( '%s isn\'t a VPK directory' % dir_path )
		offset = 12 if version == 1 else 28
		self.data_start = offset + tree_size
		self.dir_data = data

		def read_string():
			nonlocal offset
			end = data.index( b'\0', offset )
			value = data[ offset:end ].decode( 'utf-8' )
			offset = end + 1
			return value

		while True:
			extension = read_string()
			if not extension:
				break
			while True:
				path = read_string()
				if not path:
					break
				while True:
					name = read_string()
					if not name:
						break
					crc, preload_size, archive, entry_offset, length, terminator = struct.unpack_from( '<IHHIIH', data, offset )
					offset += 18
					preload = data[ offset:offset + preload_size ]
					offset += preload_size
					full = ( name + '.' + extension ) if path == ' ' else ( path + '/' + name + '.' + extension )
					self.entries[ full.lower() ] = ( preload, archive, entry_offset, length )

	def read( self, path ):
		entry = self.entries.get( path.lower() )
		if entry is None:
			return None
		preload, archive, offset, length = entry
		if not length:
			return preload
		if archive == 0x7fff:
			return preload + self.dir_data[ self.data_start + offset:self.data_start + offset + length ]
		archive_path = self.dir_path[ :-len( '_dir.vpk' ) ] + '_%03d.vpk' % archive
		with open( archive_path, 'rb' ) as f:
			f.seek( offset )
			return preload + f.read( length )


# Weapon script keys nothing reads: the weapon selection sprites, as TF's weapon selection
# shows item icons, and a team skin flag only the viewmodel version of is read
REMOVED_WEAPON_SCRIPT_KEYS = ( 'TextureData/weapon', 'TextureData/weapon_s', 'HasTeamSkins' )


def remove_weapon_script_keys( node ):
	for path in REMOVED_WEAPON_SCRIPT_KEYS:
		*parents, key = path.lower().split( '/' )
		blocks = [ node ]
		for parent in parents:
			blocks = [ child for block in blocks for child in block.children if child.key.lower() == parent and child.is_block() ]
		for block in blocks:
			kept = [ child for child in block.children if child.key.lower() != key ]
			if block is not node and not kept and block.children:
				kept = None	# Emptied, so it goes too
			block.children = kept
	node.children = [ child for child in node.children if child.children is not None ]


def read_weapon_scripts( tf_dir ):
	"""The WeaponData block of each weapon script, by classname. Loose scripts are
	read before the VPK's, like ReadEncryptedKVFile does."""
	vpk = Vpk( os.path.join( tf_dir, 'tf2_misc_dir.vpk' ) )
	ice = IceKey( WEAPON_SCRIPT_ICE_KEY )
	names = sorted( { m.group( 1 ) for m in ( re.fullmatch( r'scripts/(tf_weapon_[^/]*)\.ctx', path ) for path in vpk.entries ) if m } - REMOVED_WEAPON_CLASSES )
	scripts = {}
	for name in names:
		loose = os.path.join( tf_dir, 'scripts', name + '.txt' )
		if os.path.exists( loose ):
			with open( loose, 'r', encoding = 'utf-8' ) as f:
				text = f.read()
		else:
			text = ice.decrypt( vpk.read( 'scripts/%s.ctx' % name ) ).decode( 'utf-8' )
		root = parse_keyvalues( text )
		if len( root.children ) != 1 or not root.children[ 0 ].is_block():
			raise ValueError( 'Weapon script %s doesn\'t hold a single block' % name )
		remove_weapon_script_keys( root.children[ 0 ] )
		scripts[ name ] = root.children[ 0 ]
	if not scripts:
		raise ValueError( 'No weapon scripts found in ' + vpk.dir_path )
	return scripts


def write_keyvalues( values, depth, lines ):
	tabs = '\t' * depth
	for key, value in values.items():
		if '"' in key or ( not isinstance( value, dict ) and '"' in value ):
			raise ValueError( 'Can\'t write a quote in "%s"' % key )
		if isinstance( value, dict ):
			lines.append( '%s"%s"' % ( tabs, key ) )
			lines.append( tabs + '{' )
			write_keyvalues( value, depth + 1, lines )
			lines.append( tabs + '}' )
		else:
			lines.append( '%s"%s"\t"%s"' % ( tabs, key, value ) )


def weapon_entities( item_class, player_classes ):
	"""The weapon entity an item class spawns for each of the player classes. None when
	it's the same entity for every class."""
	entities = TRANSLATED_ITEM_CLASSES.get( item_class )
	if entities is None:
		return None
	return { c: entities[ c ] for c in player_classes if c in entities }


def shared_values( datas ):
	"""The keys every one of the blocks has with the same value, recursing into sub-blocks"""
	out = {}
	for key, value in datas[ 0 ].items():
		values = [ data.get( key ) for data in datas ]
		if all( isinstance( v, dict ) for v in values ):
			common = shared_values( values )
			if common:
				out[ key ] = common
		elif all( v == value for v in values ):
			out[ key ] = value
	return out


def values_not_in( data, shared ):
	"""What data has beyond shared"""
	out = {}
	for key, value in data.items():
		if key not in shared:
			out[ key ] = value
		elif isinstance( value, dict ):
			rest = values_not_in( value, shared[ key ] )
			if rest:
				out[ key ] = rest
	return out


def build_weapon_data( item_class, player_classes, scripts ):
	"""The weapon_data block of an item class's prefab, for the player classes its items are for"""
	entities = weapon_entities( item_class, player_classes )
	if entities is None:
		return scripts[ item_class ].to_dict()

	by_class = { player_class: scripts[ entity ].to_dict() for player_class, entity in entities.items() }
	data = shared_values( list( by_class.values() ) )
	for player_class, entity_data in by_class.items():
		rest = values_not_in( entity_data, data )
		if rest:
			data[ player_class ] = rest
	return data


def resolve_weapon_data( weapon_data, player_class ):
	"""weapon_data as the game builds it for a player class: the shared keys with the class's block on top"""
	out = { k: copy.deepcopy( v ) for k, v in weapon_data.items() if k.lower() not in PLAYER_CLASSES }
	block = next( ( v for k, v in weapon_data.items() if k.lower() == player_class ), None )
	if isinstance( block, dict ):
		merge( out, block )
	return out


def build_weapon_script_prefabs( weapon_data, newline ):
	lines = [
		'\t\t// Generated by src/devtools/item_schema/build_items_game.py from the weapon scripts.',
		'\t\t// Every weapon item lists the prefab for its item class. An item class that becomes',
		'\t\t// a different entity per player class has a block for each class, applied over',
		'\t\t// the keys its entities share.',
	]
	for item_class in sorted( weapon_data ):
		lines.append( '\t\t"%s"' % weapon_script_prefab( item_class ) )
		lines.append( '\t\t{' )
		lines.append( '\t\t\t"weapon_data"' )
		lines.append( '\t\t\t{' )
		write_keyvalues( weapon_data[ item_class ], 4, lines )
		lines.append( '\t\t\t}' )
		lines.append( '\t\t}' )
	return newline.join( lines ) + newline


def weapon_script_prefab( item_class ):
	return 'weapon_script_' + item_class


def is_weapon_class( item_class ):
	return item_class.startswith( 'tf_weapon_' ) or item_class == 'saxxy'


#-----------------------------------------------------------------------------
# What to change
#-----------------------------------------------------------------------------
def find_reissued( schema, english_path ):
	with open( english_path, 'rb' ) as f:
		data = f.read()
	text = data.decode( 'utf-16' ) if data[ :2 ] in ( b'\xff\xfe', b'\xfe\xff' ) else data.decode( 'utf-8', 'replace' )
	tokens = { m.group( 1 ).lower() for m in re.finditer( r'"([^"]+)"\s+"Reissued [^"]*"', text ) }
	return sorted( d for d, item in schema.items.items() if item.get( 'item_name', '' ).lstrip( '#' ).lower() in tokens )


def english_names( schema, english_path ):
	"""Each item's name as English players see it"""
	with open( english_path, 'rb' ) as f:
		text = decode_script( f.read() )
	tokens = {}
	for m in re.finditer( r'^\s*"([^"]+)"\s+"((?:[^"\\\n]|\\.)*)"', text, re.MULTILINE ):
		tokens.setdefault( m.group( 1 ).lower(), m.group( 2 ) )
	return { d: tokens.get( item.get( 'item_name', '' ).lstrip( '#' ).lower(), schema.name( d ) ) for d, item in schema.items.items() }


def comparable_name( name ):
	"""English names compared without case, curly apostrophes, a leading "Taunt:" and a leading "The" """
	return re.sub( r'^(taunt: *)?(the )?', '', name.replace( '’', '\'' ).strip().lower() )


def is_cosmetic( schema, defindex ):
	item = schema.items[ defindex ]
	return item.get( 'item_slot' ) in COSMETIC_SLOTS and item.get( 'item_class', '' ).startswith( 'tf_wearable' )


def is_taunt( schema, defindex ):
	return schema.items[ defindex ].get( 'item_slot' ) == 'taunt'


def equip_regions( item ):
	"""An item's equip regions. Like the game, "equip_regions" wins over "equip_region"."""
	regions = item.get( 'equip_regions' )
	if isinstance( regions, dict ):
		return list( regions )
	region = item.get( 'equip_region' )
	return [ region ] if isinstance( region, str ) else []


def find_class_cosmetic_merges( schema ):
	"""Each all-class cosmetic in MERGED_CLASS_COSMETICS by defindex, with the single-class
	versions it replaces by class"""
	merges = {}
	for name, prefab in MERGED_CLASS_COSMETICS.items():
		targets = [ d for d in schema.items if schema.name( d ) == name ]
		if len( targets ) != 1:
			sys.exit( 'MERGED_CLASS_COSMETICS names "%s", which isn\'t exactly one item' % name )
		target = targets[ 0 ]
		versions = {}
		for defindex in sorted( schema.items ):
			prefabs = schema.item_nodes[ defindex ].find( 'prefab' )
			if defindex == target or prefabs is None or prefab not in prefabs.value.split():
				continue
			classes = list( schema.classes( defindex ) )
			if len( classes ) != 1 or classes[ 0 ] not in PLAYER_CLASSES or classes[ 0 ] in versions:
				sys.exit( 'Item %d %s isn\'t the only version of "%s" for one class' % ( defindex, schema.name( defindex ), name ) )
			if not schema.items[ defindex ].get( 'model_player' ):
				sys.exit( 'Item %d %s has no model to merge into "%s"' % ( defindex, schema.name( defindex ), name ) )
			versions[ classes[ 0 ] ] = defindex
		if not versions:
			sys.exit( 'No single-class versions of "%s" use the prefab %s' % ( name, prefab ) )
		merges[ target ] = { c: versions[ c ] for c in PLAYER_CLASSES if c in versions }
	return merges


def merged_class_blocks( schema, target, versions ):
	"""The blocks an all-class cosmetic gains from its single-class versions"""
	own = { r.lower() for r in equip_regions( schema.items[ target ] ) }
	models = { c: schema.items[ d ][ 'model_player' ] for c, d in versions.items() }
	regions = {}
	for player_class, defindex in versions.items():
		extra = [ r for r in equip_regions( schema.items[ defindex ] ) if r.lower() not in own ]
		if extra:
			regions[ player_class ] = { r: '1' for r in extra }
	out = { 'model_player_per_class': models }
	if regions:
		out[ 'equip_regions_per_class' ] = regions
	return out


def write_merged_class_blocks( blocks, newline ):
	lines = []
	def write( values, depth ):
		for key, value in values.items():
			if isinstance( value, dict ):
				lines.extend( [ '\t' * depth + '"%s"' % key, '\t' * depth + '{' ] )
				write( value, depth + 1 )
				lines.append( '\t' * depth + '}' )
			else:
				lines.append( '\t' * depth + '"%s"\t"%s"' % ( key, value ) )
	write( blocks, 3 )
	return ''.join( line + newline for line in lines )


def find_removed_unlisted( schema, english, kept_names, kind, is_kind, kept_table, table_name, kept_prefixes = () ):
	"""The items of a kind not in its kept table or otherwise kept. Stops if a name there matches no
	item of that kind, or one the class it's listed under can't use."""
	items = {}
	for defindex in schema.items:
		if is_kind( schema, defindex ):
			items.setdefault( comparable_name( english[ defindex ] ), [] ).append( defindex )

	listed = set()
	errors = []
	for player_class, names in kept_table.items():
		for name in names:
			matches = items.get( comparable_name( name ) )
			if not matches:
				errors.append( 'No %s is named "%s"' % ( kind, name ) )
				continue
			listed.update( matches )
			if player_class != 'all' and not any( player_class in schema.classes( d ) for d in matches ):
				errors.append( '"%s" is listed for %s, who can\'t use it' % ( name, player_class ) )
	if errors:
		sys.exit( '%s is wrong:\n  ' % table_name + '\n  '.join( errors ) )

	return [ d for ds in items.values() for d in ds if d not in listed
		and not english[ d ].startswith( kept_prefixes ) and schema.name( d ) not in kept_names ]


#-----------------------------------------------------------------------------
# War paints, read from TF2's compiled proto definitions
#-----------------------------------------------------------------------------
PROTO_DEF_TYPE_PAINTKIT_ITEM_DEFINITION = 8
PROTO_DEF_TYPE_PAINTKIT_DEFINITION = 9
PAINTKIT_ITEM_FIELDS = range( 5, 51 )	# CMsgPaintKit_Definition's "item" list and its per-weapon items


def protobuf_fields( data ):
	"""The ( field number, value ) pairs of a protobuf message. Length delimited values are bytes."""
	def varint( i ):
		value = shift = 0
		while True:
			byte = data[ i ]
			i += 1
			value |= ( byte & 0x7f ) << shift
			shift += 7
			if byte < 0x80:
				return value, i

	fields = []
	i = 0
	while i < len( data ):
		key, i = varint( i )
		wire_type = key & 7
		if wire_type == 0:
			value, i = varint( i )
		elif wire_type == 1:
			value, i = data[ i:i + 8 ], i + 8
		elif wire_type == 2:
			length, i = varint( i )
			value, i = data[ i:i + length ], i + length
		elif wire_type == 5:
			value, i = data[ i:i + 4 ], i + 4
		else:
			sys.exit( 'Unsupported protobuf wire type %d' % wire_type )
		fields.append( ( key >> 3, value ) )
	return fields


def protobuf_values( fields, number ):
	return [ value for field, value in fields if field == number ]


def read_paintkits( tf_dir ):
	"""Each war paint's definition index -> ( English name, the item definitions it can be applied
	to ). Reads scripts/protodefs/proto_defs.vpd the way CProtoBufScriptObjectDefinitionManager does."""
	with open( os.path.join( tf_dir, 'scripts', 'protodefs', 'proto_defs.vpd' ), 'rb' ) as f:
		data = f.read()
	defs = {}
	i = 0
	while i < len( data ):
		def_type, count = struct.unpack_from( '<ii', data, i )
		i += 8
		for _ in range( count ):
			size, = struct.unpack_from( '<i', data, i )
			fields = protobuf_fields( data[ i + 4:i + 4 + size ] )
			i += 4 + size
			header = protobuf_fields( protobuf_values( fields, 1 )[ 0 ] )
			defs[ ( def_type, protobuf_values( header, 1 )[ 0 ] ) ] = ( fields, header )

	def template_item( template ):
		# A CMsgProtoDefID, either naming a paintkit item definition or holding one
		ref = protobuf_fields( template )
		instance = protobuf_values( ref, 11 )
		if instance:
			item = protobuf_fields( instance[ 0 ] )
		else:
			item = defs[ ( PROTO_DEF_TYPE_PAINTKIT_ITEM_DEFINITION, protobuf_values( ref, 1 )[ 0 ] ) ][ 0 ]
		return protobuf_values( item, 2 )[ 0 ]

	def items( defindex ):
		fields, header = defs[ ( PROTO_DEF_TYPE_PAINTKIT_DEFINITION, defindex ) ]
		out = set()
		for number in PAINTKIT_ITEM_FIELDS:
			for item in protobuf_values( fields, number ):
				item_fields = protobuf_fields( item )
				item_data = protobuf_values( item_fields, 5 )
				can_apply = protobuf_values( protobuf_fields( item_data[ 0 ] ), 2 ) if item_data else []
				if not can_apply or can_apply[ 0 ]:
					out.add( template_item( protobuf_values( item_fields, 1 )[ 0 ] ) )
		for prefab in protobuf_values( header, 3 ):
			out |= items( protobuf_values( protobuf_fields( prefab ), 1 )[ 0 ] )
		return out

	with open( os.path.join( tf_dir, 'resource', 'tf_proto_obj_defs_english.txt' ), 'rb' ) as f:
		text = decode_script( f.read() )
	names = { m.group( 1 ): m.group( 2 ) for m in re.finditer( r'^\s*"([^"]+)"\s+"((?:[^"\\\n]|\\.)*)"', text, re.MULTILINE ) }

	paintkits = {}
	for ( def_type, defindex ), ( fields, header ) in defs.items():
		prefab_only = protobuf_values( header, 5 )
		if def_type != PROTO_DEF_TYPE_PAINTKIT_DEFINITION or ( prefab_only and prefab_only[ 0 ] ):
			continue
		name = names.get( '%d_%d_field { field_number: 2 }' % ( def_type, defindex ), '' )
		paintkits[ defindex ] = ( name, items( defindex ) )
	return paintkits


def war_paint_target( schema, stock ):
	"""The definition a stock weapon is war painted as: its "Upgradeable" version, or the one for its
	item class its classes can use. Matches CSchemaLoadoutCache::Update."""
	upgradeable = [ d for d in schema.items if schema.name( d ).startswith( 'Upgradeable ' ) ]
	for d in upgradeable:
		if schema.name( d ) == 'Upgradeable ' + schema.name( stock ):
			return d
	item_class = schema.items[ stock ].get( 'item_class' )
	for d in sorted( upgradeable ):
		if schema.items[ d ].get( 'item_class' ) == item_class and set( schema.classes( stock ) ) <= set( schema.classes( d ) ):
			return d
	return stock


def find_replaced_war_paint_weapons( schema, paintkits ):
	"""Weapons with a war paint built in that was re-released as a "Mk.II" war paint, which every
	class using the weapon can apply to its stock weapon instead"""
	by_name = { name: items for name, items in paintkits.values() if name }
	replaced = []
	for defindex in sorted( schema.items ):
		paintkit = schema.attributes( defindex ).get( 'paintkit_proto_def_index' )
		if not schema.is_weapon( defindex ) or paintkit is None or int( float( paintkit ) ) not in paintkits:
			continue
		mk2_items = by_name.get( paintkits[ int( float( paintkit ) ) ][ 0 ] + ' Mk.II' )
		if mk2_items is None:
			continue
		stocks = [ schema.stock_weapon( c, schema.slot_for_class( defindex, c ) ) for c in schema.classes( defindex ) ]
		if all( war_paint_target( schema, stock ) in mk2_items for stock in stocks ):
			replaced.append( defindex )
	return replaced


def find_tf2_population_strings( tf_dir ):
	"""Every quoted string in TF2's MvM missions, which name the items robots are given"""
	strings = set()
	vpk = Vpk( os.path.join( tf_dir, 'tf2_misc_dir.vpk' ) )
	for path in vpk.entries:
		if path.startswith( 'scripts/population/' ) and path.endswith( '.pop' ):
			strings.update( re.findall( r'"([^"\n]+)"', decode_script( vpk.read( path ) ) ) )
	return strings


def matches_any( name, patterns ):
	return any( fnmatch.fnmatchcase( name.lower(), pattern.lower() ) for pattern in patterns )


CPP_TOKEN_RE = re.compile( r"'(?:[^'\\\n]|\\.)*'|\"((?:[^\"\\\n]|\\.)*)\"|//[^\n]*|/\*.*?\*/", re.DOTALL )


def find_code_strings( src_dir ):
	"""Every string literal in the game code outside comments, so names it looks up are kept"""
	strings = set()
	for dirpath, dirnames, filenames in os.walk( src_dir ):
		for filename in filenames:
			if not filename.endswith( ( '.cpp', '.h' ) ):
				continue
			with open( os.path.join( dirpath, filename ), 'r', encoding = 'utf-8', errors = 'replace' ) as f:
				text = f.read()
			strings.update( m.group( 1 ) for m in CPP_TOKEN_RE.finditer( text ) if m.group( 1 ) )
	return strings


def find_code_words( src_dir ):
	"""Every identifier in the game code, as attribute hooks name attribute classes unquoted"""
	words = set()
	for dirpath, dirnames, filenames in os.walk( src_dir ):
		for filename in filenames:
			if filename.endswith( ( '.cpp', '.h' ) ):
				with open( os.path.join( dirpath, filename ), 'r', encoding = 'utf-8', errors = 'replace' ) as f:
					words.update( re.findall( r'[A-Za-z_]\w*', f.read() ) )
	return words


def decode_script( data ):
	return data.decode( 'utf-16' ) if data[ :2 ] in ( b'\xff\xfe', b'\xfe\xff' ) else data.decode( 'utf-8', 'replace' )


def find_tf2_script_strings( tf_dir ):
	"""Every quoted string in TF2's own scripts and populations, which the mod also loads, like
	the MvM upgrades naming attributes"""
	strings = set()
	vpk = Vpk( os.path.join( tf_dir, 'tf2_misc_dir.vpk' ) )
	for path in vpk.entries:
		if path.startswith( 'scripts/' ) and path.endswith( ( '.txt', '.pop' ) ) and path != 'scripts/items/items_game.txt':
			strings.update( re.findall( r'"([^"\n]+)"', decode_script( vpk.read( path ) ) ) )
	for dirpath, dirnames, filenames in os.walk( os.path.join( tf_dir, 'scripts' ) ):
		for filename in filenames:
			if filename.endswith( ( '.txt', '.pop' ) ) and filename != 'items_game.txt':
				with open( os.path.join( dirpath, filename ), 'rb' ) as f:
					strings.update( re.findall( r'"([^"\n]+)"', decode_script( f.read() ) ) )
	return strings


def find_game_strings( game_dir, skip_dirs ):
	"""Every quoted string in the mod's own scripts and population files, which can name items"""
	strings = set()
	for dirpath, dirnames, filenames in os.walk( game_dir ):
		dirnames[ : ] = [ d for d in dirnames if os.path.join( dirpath, d ) not in skip_dirs ]
		in_scripts = os.path.relpath( dirpath, game_dir ).split( os.sep )[ 0 ] == 'scripts'
		for filename in filenames:
			if not ( filename.endswith( '.pop' ) or ( in_scripts and filename.endswith( '.txt' ) ) ):
				continue
			with open( os.path.join( dirpath, filename ), 'rb' ) as f:
				data = f.read()
			strings.update( re.findall( r'"([^"\n]+)"', decode_script( data ) ) )
	return strings


def is_unused_item( schema, defindex ):
	"""Can this item never be equipped or otherwise used by the mod?"""
	if schema.is_base_item( defindex ):
		return False

	item = schema.items[ defindex ]
	tool = item.get( 'tool' )
	if isinstance( tool, dict ) or item.get( 'item_class' ) in REMOVED_ITEM_CLASSES:
		return not isinstance( tool, dict ) or tool.get( 'type' ) not in KEPT_TOOL_TYPES

	if item.get( 'item_type_name' ) in REMOVED_ITEM_TYPE_NAMES:
		return True

	name = schema.name( defindex )
	if name.startswith( REMOVED_ITEM_NAME_PREFIXES ) or any( part in name for part in REMOVED_ITEM_NAME_PARTS ):
		return True
	return schema.is_weapon( defindex ) and name.startswith( REMOVED_WEAPON_NAME_PREFIXES )


def check_stock_items( schema ):
	"""The Catalog used to hide items of Normal quality and now hides base items instead.
	Stops if that would show an item the Catalog hid before."""
	newly_shown = [ d for d, item in schema.items.items()
		if item.get( 'item_quality', 'normal' ) == 'normal' and not schema.is_base_item( d )
		and item.get( 'show_in_armory' ) == '1' and item.get( 'hidden' ) != '1' ]
	if newly_shown:
		sys.exit( 'Items of Normal quality would now show in the Catalog: ' + ', '.join( schema.name( d ) for d in sorted( newly_shown ) ) )


def find_unused_items( schema, kept_names ):
	# Items the tables above name are kept, whatever they are
	kept = set( RESKINS ) | { d for ds in RESKINS.values() for d in ds } | set( ALL_CLASS_MELEES ) | set( MVM_HIDDEN ) | KEEP_SEPARATE
	# Weapons of removed game modes go even when code names them, as the weapon ID name table does
	return [ d for d in sorted( schema.items ) if schema.items[ d ].get( 'item_class' ) in REMOVED_WEAPON_CLASSES
		or d in REMOVED_WEAPONS
		or ( d not in kept and schema.name( d ) not in kept_names and is_unused_item( schema, d ) ) ]


def check_variant( schema, base, variant ):
	for defindex in ( base, variant ):
		if defindex not in schema.items:
			raise ValueError( 'Item %d does not exist' % defindex )

	shared = [ c for c in schema.classes( base ) if schema.slot_for_class( variant, c ) == schema.slot_for_class( base, c ) ]
	if not shared:
		raise ValueError( '%s is not used in the same slot by any class as %s' % ( schema.name( variant ), schema.name( base ) ) )


def build_style_variants( schema, removed ):
	variants = {}

	def add( base, variant ):
		if variant in removed or base in removed:
			return
		check_variant( schema, base, variant )
		variants.setdefault( base, [] )
		if variant not in variants[ base ]:
			variants[ base ].append( variant )

	for base, reskins in RESKINS.items():
		for variant in reskins:
			add( base, variant )

	for variant in ALL_CLASS_MELEES:
		for player_class in schema.classes( variant ):
			add( schema.stock_weapon( player_class, 'melee' ), variant )

	# Weapons with a war paint built in become styles of the stock weapon they're painted on. The
	# loadout offers them in its War Paint menu instead of its Style menu.
	for defindex in sorted( schema.items ):
		if not schema.is_weapon( defindex ) or 'paintkit_proto_def_index' not in schema.attributes( defindex ):
			continue
		for player_class in schema.classes( defindex ):
			add( schema.stock_weapon( player_class, schema.slot_for_class( defindex, player_class ) ), defindex )

	return variants


def find_mvm_items( schema ):
	"""The MvM specific items players can't pick"""
	out = [ d for d in MVM_HIDDEN if d in schema.items ]
	for defindex in sorted( schema.items ):
		if schema.name( defindex ).startswith( MVM_HIDDEN_NAME_PREFIXES ) and defindex not in out:
			out.append( defindex )
	return out


def report_candidates( schema, variants, removed, hidden ):
	"""Lists weapons with the same stats as another weapon that aren't handled yet"""
	handled = set( KEEP_SEPARATE ) | set( removed ) | set( hidden )
	for base, items in variants.items():
		handled.add( base )
		handled.update( items )

	groups = {}
	for defindex in schema.items:
		if not schema.is_weapon( defindex ) or schema.is_base_item( defindex ):
			continue
		item = schema.items[ defindex ]
		name = schema.name( defindex )
		# Duplicates the loadout code already hides
		if name.startswith( ( 'Upgradeable ', 'Promo ', 'Festive ' ) ) or 'Botkiller' in name:
			continue
		stats = tuple( sorted( ( k, str( v ) ) for k, v in schema.attributes( defindex ).items() if k not in COSMETIC_ATTRIBUTES ) )
		key = ( item.get( 'item_class' ), tuple( sorted( schema.classes( defindex ) ) ), item.get( 'item_slot' ), stats )
		groups.setdefault( key, [] ).append( defindex )

	candidates = []
	for members in groups.values():
		unhandled = [ d for d in members if d not in handled ]
		if unhandled and len( members ) > len( unhandled ) or len( unhandled ) > 1:
			candidates.append( members )

	if candidates:
		print( 'Weapons with matching stats that are not in the reskin tables, review them:' )
		for members in candidates:
			print( '  ' + ', '.join( '%d %s' % ( d, schema.name( d ) ) for d in members ) )


#-----------------------------------------------------------------------------
# Writing
#-----------------------------------------------------------------------------
def line_span( text, node ):
	"""The whole lines a node occupies"""
	start = text.rfind( '\n', 0, node.start ) + 1
	end = text.find( '\n', node.end )
	return ( start, len( text ) if end < 0 else end + 1 )


def used_particle_effects( schema, kept_items ):
	"""The attached particle effects that kept items and item sets name through attributes"""
	particle_attributes = set()
	for node in schema.root.find( 'attributes' ).children:
		name, attribute_class = node.find( 'name' ), node.find( 'attribute_class' )
		if name is not None and attribute_class is not None and attribute_class.value.startswith( 'set_attached_particle' ):
			particle_attributes.add( name.value )

	values = []
	for defindex in kept_items:
		values += [ value for name, value in schema.attributes( defindex ).items() if name in particle_attributes ]
	item_sets = schema.root.find( 'item_sets' )
	for item_set in ( item_sets.children if item_sets is not None else [] ):
		attributes = ( item_set.to_dict().get( 'attributes' ) or {} )
		for name, attr in attributes.items():
			if name in particle_attributes:
				values.append( attr.get( 'value' ) if isinstance( attr, dict ) else attr )
	return { int( float( value ) ) for value in values if value and float( value ) > 0 }


class Cutter:
	"""Collects the nodes to cut. A block left with nothing in it is cut too."""
	def __init__( self ):
		self.cut = set()

	def mark( self, node ):
		self.cut.add( id( node ) )

	def is_cut( self, node ):
		return id( node ) in self.cut

	def collapse( self, node ):
		if self.is_cut( node ):
			return True
		if not node.is_block() or not node.children:
			return False
		# Every child is visited so nested blocks collapse too
		remaining = [ child for child in node.children if not self.collapse( child ) ]
		if not remaining:
			self.mark( node )
			return True
		return False

	def spans( self, text, node ):
		"""The lines of the outermost cut nodes under node. Blank lines between cut
		siblings go with them."""
		if self.is_cut( node ):
			return [ line_span( text, node ) ]
		out = []
		previous_cut = False
		for child in node.children:
			child_spans = self.spans( text, child )
			cut = self.is_cut( child )
			if cut and previous_cut and not text[ out[ -1 ][ 1 ]:child_spans[ 0 ][ 0 ] ].strip():
				out[ -1 ] = ( out[ -1 ][ 0 ], child_spans[ 0 ][ 1 ] )
			else:
				out += child_spans
			previous_cut = cut
		return out


def strip_item_keys( cutter, schema, node, inherited, removed_names ):
	"""Cuts the keys nothing reads from an item or prefab. inherited is what its prefabs give it."""
	for child in node.children:
		# Keys naming removed items, like an "armory_remap" to a removed tool
		if matches_any( child.key, REMOVED_ITEM_KEYS ) or ( not child.is_block() and child.value in removed_names ):
			cutter.mark( child )
		elif child.key in DEFAULT_KEY_VALUES and child.value == DEFAULT_KEY_VALUES[ child.key ] \
				and inherited.get( child.key, child.value ) == child.value:
			cutter.mark( child )
		elif child.key in ( 'capabilities', 'tags' ) and child.is_block():
			kept = KEPT_CAPABILITIES if child.key == 'capabilities' else KEPT_TAGS
			for entry in child.children:
				if entry.key not in kept:
					cutter.mark( entry )
		elif child.key in ( 'attributes', 'static_attrs' ) and child.is_block():
			strip_attributes( cutter, child )
		elif child.key.startswith( 'visuals' ) and child.is_block():
			strip_visuals( cutter, child )


def strip_visuals( cutter, node ):
	for child in node.children:
		if child.key.lower() in REMOVED_VISUALS_KEYS:
			cutter.mark( child )
		elif child.is_block():
			strip_visuals( cutter, child )


def without_visuals_keys( values ):
	return { k: without_visuals_keys( v ) if isinstance( v, dict ) else v for k, v in values.items() if k.lower() not in REMOVED_VISUALS_KEYS }


def strip_attributes( cutter, node ):
	for attr in node.children:
		if matches_any( attr.key, REMOVED_ATTRIBUTES + STRIPPED_ATTRIBUTES ):
			cutter.mark( attr )


def strip_item_names( cutter, node, names ):
	"""Cuts every entry under node that names one of the items"""
	for child in node.children:
		if child.key in names or ( not child.is_block() and child.value in names ):
			cutter.mark( child )
		elif child.is_block():
			strip_item_names( cutter, child, names )


def prefabs_used( schema, kept_nodes ):
	"""The prefabs the kept items use, directly or through other prefabs"""
	def referenced( node ):
		out = []
		if not node.is_block():
			return node.value.split() if node.key == 'prefab' else []
		for child in node.children:
			out += referenced( child )
		return out

	prefab_nodes = { node.key: node for node in schema.root.find( 'prefabs' ).children }
	used = set()
	pending = [ name for node in kept_nodes for name in referenced( node ) ]
	while pending:
		name = pending.pop()
		if name in used or name not in prefab_nodes:
			continue
		used.add( name )
		pending += referenced( prefab_nodes[ name ] )
	return used


def normalized( item, removed_names ):
	"""An item as the game sees it, less what the trimming is meant to remove"""
	out = {}
	for key, value in item.items():
		if matches_any( key, REMOVED_ITEM_KEYS ) or ( isinstance( value, str ) and value in removed_names ):
			continue
		if key == 'weapon_data':	# Added from the weapon scripts, checked on its own
			continue
		if isinstance( value, dict ):
			if key in ( 'capabilities', 'tags' ):
				kept = KEPT_CAPABILITIES if key == 'capabilities' else KEPT_TAGS
				value = { k: v for k, v in value.items() if k in kept }
			elif key.startswith( 'visuals' ):
				value = without_visuals_keys( value )
			elif key in ( 'attributes', 'static_attrs' ):
				continue	# Compared together below, as "attributes" blocks become "static_attrs" lines
			if not value:
				continue
		out[ key ] = value
	attributes = {}
	for name, attr in ( item.get( 'attributes' ) or {} ).items():
		attributes[ name ] = attr.get( 'value' ) if isinstance( attr, dict ) else attr
	attributes.update( item.get( 'static_attrs' ) or {} )
	attributes = { k: v for k, v in attributes.items() if not matches_any( k, REMOVED_ATTRIBUTES + STRIPPED_ATTRIBUTES ) }
	if attributes:
		out[ 'all attributes' ] = attributes
	for key, value in DEFAULT_KEY_VALUES.items():
		out.setdefault( key, value )
	return out


#-----------------------------------------------------------------------------
# Prefabs only one weapon uses, moved into that weapon's definition
#-----------------------------------------------------------------------------
class Entry:
	"""A key of an item or prefab as text to write back: a whole line, or a block's key and entries"""
	def __init__( self, key, text, children = None ):
		self.key = key
		self.text = text
		self.children = children

	@staticmethod
	def from_node( text, node ):
		if not node.is_block():
			return Entry( node.key, text[ node.start:node.end ] )
		key_text = re.match( r'"[^"]*"|\S+', text[ node.start: ] ).group( 0 )
		return Entry( node.key, key_text, merge_entries( [], [ Entry.from_node( text, child ) for child in node.children ] ) )


def merge_entries( base, over, after_key = None ):
	"""The entries of base with those of over applied, as RecursiveInheritKeyValues does: a later
	value wins and blocks of the same name are merged. Keys only base has go after the after_key
	entry of over, or first."""
	def combine( first, later ):
		if first.children is None and later.children is None:
			return later
		if first.children is None or later.children is None:
			sys.exit( '"%s" is a value in one place and a block in another' % first.key )
		return Entry( later.key, later.text, merge_entries( first.children, later.children ) )

	out = []
	for entry in over:
		match = next( ( i for i, e in enumerate( out ) if e.key.lower() == entry.key.lower() ), None )
		if match is None:
			out.append( entry )
		else:
			out[ match ] = combine( out[ match ], entry )
	if not base:
		return out
	over_keys = { e.key.lower() for e in out }
	inherited = []
	for entry in merge_entries( [], base ):
		match = next( ( i for i, e in enumerate( out ) if e.key.lower() == entry.key.lower() ), None )
		if match is None:
			inherited.append( entry )
		else:
			out[ match ] = combine( entry, out[ match ] )
	at = next( ( i + 1 for i, e in enumerate( out ) if after_key and e.key.lower() == after_key ), 0 )
	assert all( e.key.lower() not in over_keys for e in inherited )
	return out[ :at ] + inherited + out[ at: ]


def write_entries( entries, depth, newline ):
	out = ''
	for entry in entries:
		out += '\t' * depth + entry.text + newline
		if entry.children is not None:
			out += '\t' * depth + '{' + newline + write_entries( entry.children, depth + 1, newline ) + '\t' * depth + '}' + newline
	return out


def check_no_comments( text, node ):
	"""Entries are written back from their keys and values, so comments and conditionals would be lost"""
	for line in text[ node.start:node.end ].split( '\n' ):
		if re.search( r'//|\[', re.sub( r'"(?:[^"\\]|\\.)*"', '', line ) ):
			sys.exit( 'Can\'t move prefabs into "%s" with a comment or conditional: %s' % ( node.key, line.strip() ) )


def whole_lines( text, start, end ):
	"""The span of the lines from start to end, with their indentation and line ending"""
	return text.rfind( '\n', 0, start ) + 1, text.index( '\n', end ) + 1


def prefab_lines( node ):
	return [ child for child in node.children if child.key.lower() == 'prefab' and not child.is_block() ]


def inline_unique_prefabs( output, weapon_items, newline ):
	"""Moves each prefab only one weapon item uses into that item, apart from the weapon script
	prefabs. The item's own keys win over the prefab's and blocks they both have are merged, like
	MergeDefinitionPrefab, and the prefab's own prefabs take its place on the "prefab" line. A
	prefab is only moved when it comes first on the line, or after other moved prefabs with no
	prefabs of their own, so nothing changes priority. Repeats until there are none, as a prefab
	only a moved prefab used becomes one only the item uses."""
	before = Schema( parse_keyvalues( output ) ).items
	moved = []
	while True:
		root = parse_keyvalues( output ).find( 'items_game' )
		prefab_nodes = { node.key: node for node in root.find( 'prefabs' ).children }
		users = {}
		for section in ( 'prefabs', 'items' ):
			for node in root.find( section ).children:
				for line in prefab_lines( node ):
					for name in line.value.split():
						users.setdefault( name, [] ).append( node )
		def is_unique( name, item ):
			return name in prefab_nodes and not name.startswith( weapon_script_prefab( '' ) ) and users[ name ] == [ item ]

		edits = []
		for item in root.find( 'items' ).children:
			if not item.key.isdigit() or int( item.key ) not in weapon_items:
				continue
			lines = prefab_lines( item )
			if len( lines ) != 1:
				continue
			names = lines[ 0 ].value.split()
			to_move = []
			for name in names:
				if not is_unique( name, item ):
					break
				to_move.append( name )
				if prefab_lines( prefab_nodes[ name ] ):
					break
			if not to_move:
				continue

			for node in [ item ] + [ prefab_nodes[ name ] for name in to_move ]:
				check_no_comments( output, node )
			parents = [ n for name in to_move for line in prefab_lines( prefab_nodes[ name ] ) for n in line.value.split() ]
			new_names = []
			for name in parents + names[ len( to_move ): ]:
				if name not in new_names:
					new_names.append( name )

			# The first listed wins, so merge from the last
			inherited = []
			for name in reversed( to_move ):
				prefab = prefab_nodes[ name ]
				inherited = merge_entries( inherited, [ Entry.from_node( output, child ) for child in prefab.children if child.key.lower() != 'prefab' ] )
				edits.append( whole_lines( output, prefab.start, prefab.end ) + ( '', ) )
			own = []
			for child in item.children:
				entry = Entry.from_node( output, child )
				if child is lines[ 0 ]:
					if not new_names:
						continue
					entry.text = re.sub( r'"[^"]*"$', lambda m: '"%s"' % ' '.join( new_names ), entry.text )
				own.append( entry )
			entries = merge_entries( inherited, own, 'prefab' if new_names else 'name' )
			start, end = whole_lines( output, item.start, item.end )
			edits.append( ( start, end, write_entries( [ Entry( item.key, output[ item.start:text_end( output, item.start ) ], entries ) ], 2, newline ) ) )
			moved += to_move
		if not edits:
			break
		for start, end, replacement in sorted( edits, reverse = True ):
			output = output[ :start ] + replacement + output[ end: ]

	# Every item resolves just as it did
	def lowered( values ):
		return { k.lower(): lowered( v ) if isinstance( v, dict ) else v for k, v in values.items() if k.lower() != 'prefab' }
	after = Schema( parse_keyvalues( output ) ).items
	changed = [ str( d ) for d in before if lowered( before[ d ] ) != lowered( after.get( d, {} ) ) ]
	if changed:
		sys.exit( 'Moving prefabs into items changed items: ' + ', '.join( changed ) )
	return output, moved


ITEM_GROUPS = ( 'weapons', 'cosmetics and other wearables', 'taunts', 'other items' )


def item_group( schema, defindex ):
	"""Where an item goes in the items section, as an index into ITEM_GROUPS"""
	item = schema.items[ defindex ]
	slot = item.get( 'item_slot' )
	item_class = item.get( 'item_class', '' )
	if slot in WEAPON_SLOTS or ( slot and is_weapon_class( item_class ) ):
		return 0
	if item_class.startswith( 'tf_wearable' ):
		return 1
	if slot == 'taunt':
		return 2
	return 3


def reorder_items( output, groups ):
	"""Moves the item definitions into their groups, keeping their order within each. groups maps
	each item's index to its group. Entries other than items, like "default", stay first."""
	items = parse_keyvalues( output ).find( 'items_game' ).find( 'items' ).children
	starts = [ output.rfind( '\n', 0, node.start ) + 1 for node in items ]
	ends = starts[ 1: ] + [ whole_lines( output, items[ -1 ].start, items[ -1 ].end )[ 1 ] ]
	chunks = []
	for node, start, end in zip( items, starts, ends ):
		# Only blank lines may follow an item before the next
		if output[ whole_lines( output, node.start, node.end )[ 1 ]:end ].strip():
			sys.exit( 'Can\'t reorder the items, there\'s more than whitespace after "%s"' % node.key )
		group = groups[ int( node.key ) ] if node.key.isdigit() else -1
		chunks.append( ( group, len( chunks ), output[ start:end ] ) )
	chunks.sort()
	return output[ :starts[ 0 ] ] + ''.join( text for group, index, text in chunks ) + output[ ends[ -1 ]: ]


def text_end( text, start ):
	"""The end of the token at start"""
	return start + len( re.match( r'"[^"]*"|\S+', text[ start: ] ).group( 0 ) )


def check_output( schema, output, kept_items, removed_names, removed_attributes, scripts, weapon_data, weapon_classes, hidden_items, changed_items ):
	"""Parses the output and makes sure only what was meant to go is gone, that only the
	hidden items gained "hidden", and that changed_items, by defindex, are as given"""
	trimmed = Schema( parse_keyvalues( output ) )
	errors = []

	if sorted( trimmed.items ) != kept_items:
		errors.append( 'Items differ from the ones meant to be kept' )
	else:
		for defindex in kept_items:
			expected = changed_items.get( defindex, schema.items[ defindex ] )
			if defindex in hidden_items:
				expected = dict( expected, hidden = '1' )
			if normalized( expected, removed_names ) != normalized( trimmed.items[ defindex ], removed_names ):
				errors.append( 'Item %d %s changed' % ( defindex, schema.name( defindex ) ) )

	# The game requires sets to have items
	item_sets = trimmed.root.find( 'item_sets' )
	for entry in ( item_sets.children if item_sets is not None else [] ):
		items = entry.find( 'items' )
		if items is None or not items.children:
			errors.append( 'item_sets "%s" has no items left' % entry.key )

	# Anything still naming a removed item or attribute would fail to load
	quoted = { m.group( 1 ) for m in re.finditer( r'"([^"\n]*)"', output ) }
	errors += [ 'Removed item "%s" is still named' % name for name in sorted( removed_names & quoted ) ]
	errors += [ 'Removed attribute "%s" is still named' % name for name in sorted( removed_attributes & quoted ) ]

	# Each weapon script prefab gives every player class exactly its entity's script
	def lowered( values ):
		return { k.lower(): lowered( v ) if isinstance( v, dict ) else v for k, v in values.items() }
	for item_class in sorted( weapon_data ):
		prefab = trimmed.prefabs.get( weapon_script_prefab( item_class ) )
		data = prefab.get( 'weapon_data' ) if isinstance( prefab, dict ) else None
		if not isinstance( data, dict ):
			errors.append( 'Item class %s has no weapon script prefab' % item_class )
			continue
		entities = weapon_entities( item_class, weapon_classes[ item_class ] ) or { c: item_class for c in weapon_classes[ item_class ] }
		for player_class, entity in sorted( entities.items() ):
			if lowered( resolve_weapon_data( data, player_class ) ) != lowered( scripts[ entity ].to_dict() ):
				errors.append( 'The %s prefab doesn\'t give %s the %s script' % ( weapon_script_prefab( item_class ), player_class, entity ) )

	# Item definitions and prefabs only have "static_attrs"
	for node in list( trimmed.item_nodes.values() ) + trimmed.root.find( 'prefabs' ).children:
		if node.find( 'attributes' ) is not None:
			errors.append( '%s still has an "attributes" block' % node.key )

	# Every prefab named exists
	for node in list( trimmed.item_nodes.values() ) + trimmed.root.find( 'prefabs' ).children:
		for line in ( child for child in node.children if child.key.lower() == 'prefab' and not child.is_block() ):
			for name in line.value.split():
				if name not in trimmed.prefabs:
					errors.append( '%s names the missing prefab %s' % ( node.key, name ) )

	# Every weapon item lists its item class's prefab
	for defindex in kept_items:
		item_class = trimmed.items[ defindex ].get( 'item_class', '' )
		prefab = trimmed.item_nodes[ defindex ].find( 'prefab' )	# The game reads the first, if there are two
		if is_weapon_class( item_class ) and ( prefab is None or weapon_script_prefab( item_class ) not in prefab.value.split() ):
			errors.append( 'Item %d %s doesn\'t list %s' % ( defindex, schema.name( defindex ), weapon_script_prefab( item_class ) ) )

	if errors:
		sys.exit( 'The trimmed schema is wrong:\n  ' + '\n  '.join( errors[ :50 ] ) )


def build_mod_block( schema, variants, newline ):
	lines = [
		'\t"mod_loadout"',
		'\t{',
		'\t\t// Generated by src/devtools/item_schema/build_items_game.py',
		'\t\t//',
		'\t\t// Weapons that only reskin another weapon, offered as styles of it in this order,',
		'\t\t// and weapons with a war paint built in, offered in its War Paint menu.',
		'\t\t// Picking one equips that weapon\'s own definition.',
		'\t\t"style_variants"',
		'\t\t{',
	]
	for base in sorted( variants ):
		lines.append( '\t\t\t"%d"\t// %s' % ( base, schema.name( base ) ) )
		lines.append( '\t\t\t{' )
		for variant in variants[ base ]:
			lines.append( '\t\t\t\t"%d"\t"1"\t// %s' % ( variant, schema.name( variant ) ) )
		lines.append( '\t\t\t}' )
	lines += [ '\t\t}', '\t}' ]
	return newline.join( lines ) + newline


def main():
	parser = argparse.ArgumentParser( description = __doc__.split( '\n\n' )[ 0 ] )
	parser.add_argument( '--tf', default = DEFAULT_TF_DIR, help = 'Team Fortress 2\'s tf directory' )
	parser.add_argument( '--output', default = DEFAULT_OUTPUT, help = 'Where to write the mod\'s items_game.txt' )
	args = parser.parse_args()

	source_path = os.path.join( args.tf, 'scripts', 'items', 'items_game.txt' )
	with open( source_path, 'r', encoding = 'utf-8', newline = '' ) as f:
		text = f.read()

	if '"mod_loadout"' in text:
		sys.exit( '%s already has a "mod_loadout" block. Pass TF2\'s own schema.' % source_path )

	newline = '\r\n' if '\r\n' in text else '\n'
	schema = Schema( parse_keyvalues( text ) )

	check_stock_items( schema )

	removed = find_reissued( schema, os.path.join( args.tf, 'resource', 'tf_english.txt' ) )
	replaced_war_paints = [ d for d in find_replaced_war_paint_weapons( schema, read_paintkits( args.tf ) ) if d not in removed ]
	variants = build_style_variants( schema, set( removed ) | set( replaced_war_paints ) )

	# Names the game code or the mod's scripts look up are kept
	output_dir = os.path.dirname( os.path.abspath( args.output ) )
	game_dir = os.path.join( REPO_ROOT, 'game', 'mod_tf' )
	code_strings = find_code_strings( os.path.join( REPO_ROOT, 'src', 'game' ) )
	# Voice line criteria naming an item just never match once it's gone, so they don't keep it
	game_strings = find_game_strings( game_dir, { output_dir, os.path.dirname( DEFAULT_OUTPUT ), os.path.join( game_dir, 'cache' ),
		os.path.join( game_dir, 'scripts', 'talker' ) } )
	unused = find_unused_items( schema, code_strings | game_strings )
	english = english_names( schema, os.path.join( args.tf, 'resource', 'tf_english.txt' ) )
	population_strings = find_tf2_population_strings( args.tf ) - NOT_ITEM_NAMES
	removed_cosmetics = find_removed_unlisted( schema, english, ( code_strings | game_strings ) - NOT_ITEM_NAMES | population_strings,
		'cosmetic', is_cosmetic, KEPT_COSMETICS, 'KEPT_COSMETICS', KEPT_COSMETIC_NAME_PREFIXES )
	removed_taunts = find_removed_unlisted( schema, english, ( code_strings | game_strings ) - NOT_ITEM_NAMES, 'taunt', is_taunt, KEPT_TAUNTS, 'KEPT_TAUNTS' )
	merges = find_class_cosmetic_merges( schema )
	merged_versions = { d for versions in merges.values() for d in versions.values() }
	removed_items = set( removed ) | set( unused ) | set( removed_cosmetics ) | set( removed_taunts ) | set( replaced_war_paints ) | merged_versions
	merge_targets = { d for d in merges if d not in removed_items }
	if len( merge_targets ) != len( merges ):
		sys.exit( 'An all-class cosmetic in MERGED_CLASS_COSMETICS is removed' )
	removed_names = { schema.name( d ) for d in removed_items }

	# MvM specific items, and cosmetics kept only for MvM robots to wear, are hidden so players
	# can't pick them
	unlisted_cosmetics = find_removed_unlisted( schema, english, set(), 'cosmetic', is_cosmetic, KEPT_COSMETICS, 'KEPT_COSMETICS', KEPT_COSMETIC_NAME_PREFIXES )
	robot_cosmetics = [ d for d in unlisted_cosmetics if schema.name( d ) in population_strings ]
	hidden_items = sorted( d for d in set( find_mvm_items( schema ) ) | set( robot_cosmetics )
		if d not in removed_items and schema.items[ d ].get( 'hidden' ) != '1' )

	# Item sets left with no items go, along with the keys naming them
	item_sets = schema.root.find( 'item_sets' )
	for item_set in ( item_sets.children if item_sets is not None else [] ):
		set_items = item_set.find( 'items' )
		if set_items is not None and all( child.key in removed_names for child in set_items.children ):
			removed_names.add( item_set.key )

	cutter = Cutter()

	for name in REMOVED_SECTIONS:
		node = schema.root.find( name )
		if node is not None:
			cutter.mark( node )

	# Removed items
	for defindex in removed_items:
		cutter.mark( schema.item_nodes[ defindex ] )

	# Prefabs nothing uses anymore
	kept_items = [ d for d in sorted( schema.items ) if d not in removed_items ]
	used_prefabs = prefabs_used( schema, [ schema.item_nodes[ d ] for d in kept_items ] )
	kept_prefabs = []
	for node in schema.root.find( 'prefabs' ).children:
		if node.key in used_prefabs:
			kept_prefabs.append( node )
		else:
			cutter.mark( node )

	# Attached particle effects no kept item names, which includes every Unusual,
	# killstreak and taunt effect
	used_effects = used_particle_effects( schema, kept_items )
	particles = schema.root.find( 'attribute_controlled_attached_particles' )
	kept_effects = {}
	for category in particles.children:
		for effect in category.children:
			if int( effect.key ) in used_effects:
				system = effect.find( 'system' )
				kept_effects[ int( effect.key ) ] = system.value if system is not None else ''
			else:
				cutter.mark( effect )
	missing_effects = used_effects - set( kept_effects )
	if missing_effects:
		sys.exit( 'Items name particle effects the schema lacks: ' + ', '.join( map( str, sorted( missing_effects ) ) ) )
	team_colored = [ e for e, system in kept_effects.items() if '_teamcolor_' in system ]
	if team_colored:
		sys.exit( 'Team colored effects also need their other team\'s effect kept: ' + ', '.join( map( str, sorted( team_colored ) ) ) )

	# Entries naming removed items
	for name in SECTIONS_NAMING_ITEMS:
		node = schema.root.find( name )
		if node is not None:
			strip_item_names( cutter, node, removed_names )

	# Keys and attributes of the kept items and prefabs
	for node in kept_prefabs:
		parents = node.find( 'prefab' )
		strip_item_keys( cutter, schema, node, schema.resolve( { 'prefab': parents.value } ) if parents is not None else {}, removed_names )
	for defindex in kept_items:
		node = schema.item_nodes[ defindex ]
		prefabs = node.find( 'prefab' )
		strip_item_keys( cutter, schema, node, schema.resolve( { 'prefab': prefabs.value } ) if prefabs is not None else {}, removed_names )
	default_item = schema.items_node.find( 'default' )
	if default_item is not None:
		strip_item_keys( cutter, schema, default_item, {}, removed_names )

	# "armory_remap" lines naming an all-class cosmetic that its versions were merged into
	merged_names = { schema.name( d ) for d in merges }
	for node in kept_prefabs + [ schema.item_nodes[ d ] for d in kept_items ]:
		remap = node.find( 'armory_remap' )
		if remap is not None and not remap.is_block() and remap.value in merged_names:
			cutter.mark( remap )

	item_sets = schema.root.find( 'item_sets' )
	for item_set in ( item_sets.children if item_sets is not None else [] ):
		attributes = item_set.find( 'attributes' )
		if attributes is not None:
			strip_attributes( cutter, attributes )
	for name, keys in REMOVED_SECTION_KEYS.items():
		node = schema.root.find( name )
		for entry in ( node.children if node is not None else [] ):
			for child in entry.children:
				if child.key in keys:
					cutter.mark( child )

	# Attribute definitions. Ones code or scripts name stay, so lookups by name keep working.
	removed_attributes = set()
	named_attributes = []
	for node in schema.root.find( 'attributes' ).children:
		name = node.find( 'name' )
		if name is None or not matches_any( name.value, REMOVED_ATTRIBUTES ):
			continue
		if name.value in code_strings or name.value in game_strings:
			named_attributes.append( name.value )
		removed_attributes.add( name.value )
		cutter.mark( node )
	if named_attributes:
		sys.exit( 'Attributes named in code or scripts, move them to STRIPPED_ATTRIBUTES: ' + ', '.join( named_attributes ) )

	# Attribute definitions nothing uses: no kept item, prefab or other section lists them, and
	# neither the code (by name, or by class in an attribute hook) nor the mod's or TF2's scripts,
	# like the MvM upgrades and populations, name them
	schema_names = set()
	def add_names( node ):
		for child in node.children:
			if not cutter.is_cut( child ):
				schema_names.add( child.key )
				if child.is_block():
					add_names( child )
				else:
					schema_names.add( child.value )
	for section in schema.root.children:
		if section.key != 'attributes' and not cutter.is_cut( section ):
			add_names( section )
	named = code_strings | game_strings | find_tf2_script_strings( args.tf )
	code_words = find_code_words( os.path.join( REPO_ROOT, 'src', 'game' ) )
	unused_attributes = []
	for node in schema.root.find( 'attributes' ).children:
		name = node.find( 'name' )
		attribute_class = node.find( 'attribute_class' )
		if name is None or cutter.is_cut( node ) or name.value in schema_names or name.value in named \
				or ( attribute_class is not None and attribute_class.value in code_words ):
			continue
		unused_attributes.append( name.value )
		removed_attributes.add( name.value )
		cutter.mark( node )

	# Blocks emptied by the above, below the items, prefabs and sections themselves
	for section in schema.root.children:
		for entry in section.children:
			if section.key in ( 'items', 'prefabs' ):
				for child in entry.children:
					cutter.collapse( child )
			else:
				cutter.collapse( entry )

	# Weapon data from the weapon scripts, as a prefab per item class that every weapon item lists
	scripts = read_weapon_scripts( args.tf )
	weapon_items = { d: schema.items[ d ][ 'item_class' ] for d in kept_items if is_weapon_class( schema.items[ d ].get( 'item_class', '' ) ) }
	weapon_classes = {}
	for defindex, item_class in weapon_items.items():
		weapon_classes.setdefault( item_class, set() ).update( c for c in schema.classes( defindex ) if c in PLAYER_CLASSES )
	weapon_classes = { item_class: sorted( classes, key = PLAYER_CLASSES.index ) for item_class, classes in weapon_classes.items() }
	missing_scripts = sorted( { '%s (%s)' % ( entity, item_class ) for item_class, classes in weapon_classes.items()
		for entity in ( weapon_entities( item_class, classes ) or { None: item_class } ).values() if entity not in scripts } )
	if missing_scripts:
		sys.exit( 'Weapon entities without a weapon script: ' + ', '.join( missing_scripts ) )
	weapon_data = { item_class: build_weapon_data( item_class, classes, scripts ) for item_class, classes in weapon_classes.items() }

	# Prefabs with nothing of their own once trimmed, like "valve" or "marketable", and ones that
	# only list other prefabs. The "prefab" lines naming them name their parents instead.
	prefab_nodes = { node.key: node for node in kept_prefabs }
	expansions = {}
	def expand( name ):
		if name not in expansions:
			node = prefab_nodes.get( name )
			if node is None or any( child.key.lower() != 'prefab' and not cutter.is_cut( child ) for child in node.children ):
				expansions[ name ] = [ name ]
			else:
				parents = node.find( 'prefab' )
				expansions[ name ] = [ n for parent in ( parents.value.split() if parents is not None else [] ) for n in expand( parent ) ]
		return expansions[ name ]
	empty_prefabs = { name for name in prefab_nodes if expand( name ) != [ name ] }
	for name in empty_prefabs:
		cutter.mark( prefab_nodes[ name ] )
	kept_prefabs = [ node for node in kept_prefabs if node.key not in empty_prefabs ]

	# The new "prefab" lines: the empty prefabs replaced, and each weapon item's weapon script
	# prefab added last, so anything else the item has wins
	prefab_edits = []
	for node in kept_prefabs + [ schema.item_nodes[ d ] for d in kept_items ]:
		weapon_prefab = weapon_script_prefab( weapon_items[ int( node.key ) ] ) if node.key.isdigit() and int( node.key ) in weapon_items else None
		prefab_lines = [ child for child in node.children if child.key.lower() == 'prefab' and not child.is_block() ]
		for i, line in enumerate( prefab_lines ):
			names = []
			for name in ( n for listed in line.value.split() for n in expand( listed ) ):
				if name not in names:
					names.append( name )
			if weapon_prefab and i == 0:	# The game only reads the first "prefab"
				names.append( weapon_prefab )
			if names == line.value.split():
				continue
			if not names:
				cutter.mark( line )
				continue
			if text[ line.end - 1 ] != '"':
				sys.exit( '%s has an unquoted prefab' % node.key )
			value_start = text.rindex( '"', line.start, line.end - 1 ) + 1
			prefab_edits.append( ( value_start, line.end - 1, ' '.join( names ) ) )
		if weapon_prefab and not prefab_lines:
			line_end = text.index( '\n', text.index( '{', node.start ) ) + 1
			prefab_edits.append( ( line_end, line_end, '\t\t\t"prefab"\t"%s"%s' % ( weapon_prefab, newline ) ) )

	# Each "attributes" block becomes lines in "static_attrs", the block renamed if there's none.
	# "attributes" reads every value as a float, so integer-stored attributes moved out of it are
	# made float-stored to keep their values. Attribute hooks read every value as a float anyway.
	attribute_edits = []
	moved_integer_attributes = set()
	integer_attributes = { node.find( 'name' ).value for node in schema.root.find( 'attributes' ).children
		if node.find( 'name' ) is not None and ( node.find( 'stored_as_integer' ) or Node( '', 0 ) ).value == '1' }
	for node in kept_prefabs + [ schema.item_nodes[ d ] for d in kept_items ]:
		# An item can have more than one block, which the game merges
		blocks = [ child for child in node.children if child.key.lower() == 'attributes' and child.is_block() and not cutter.is_cut( child ) ]
		if not blocks:
			continue
		values = {}	# By name, the later value winning like the game's merge
		for attributes in blocks:
			for entry in attributes.children:
				if cutter.is_cut( entry ):
					continue
				value = entry.find( 'value' )
				if not entry.is_block() or value is None:
					sys.exit( '%s has an attribute "%s" without a value' % ( node.key, entry.key ) )
				values[ entry.key ] = value.value
				if entry.key in integer_attributes:
					moved_integer_attributes.add( entry.key )
				cutter.mark( entry )
		static_attrs = next( ( child for child in node.children if child.key.lower() == 'static_attrs' and child.is_block() and not cutter.is_cut( child ) ), None )
		if static_attrs is not None:
			target = static_attrs
		else:
			target = blocks.pop( 0 )
			if text[ target.start:target.start + len( '"attributes"' ) ] != '"attributes"':
				sys.exit( '%s has an unquoted "attributes" key' % node.key )
			attribute_edits.append( ( target.start, target.start + len( '"attributes"' ), '"static_attrs"' ) )
		for attributes in blocks:
			cutter.mark( attributes )
		closing_line = text.rfind( '\n', 0, target.end - 1 ) + 1
		attribute_edits.append( ( closing_line, closing_line, ''.join( '\t\t\t\t"%s"\t"%s"%s' % ( k, v, newline ) for k, v in values.items() ) ) )
	for node in schema.root.find( 'attributes' ).children:
		name = node.find( 'name' )
		if name is not None and name.value in moved_integer_attributes:
			stored = node.find( 'stored_as_integer' )
			if text[ stored.end - 3:stored.end ] != '"1"':
				sys.exit( 'Can\'t make attribute "%s" float-stored' % name.value )
			attribute_edits.append( ( stored.end - 2, stored.end - 1, '0' ) )

	# The blocks each all-class cosmetic gains from its merged single-class versions, before its
	# closing brace. What the game is meant to see of it, and of any item that remapped to it, is
	# checked below.
	merge_edits = []
	changed_items = {}
	for target, versions in merges.items():
		node = schema.item_nodes[ target ]
		blocks = merged_class_blocks( schema, target, versions )
		if any( node.find( key ) is not None for key in blocks ):
			sys.exit( 'Item %d %s already has a block to merge into' % ( target, schema.name( target ) ) )
		closing_line = text.rfind( '\n', 0, node.end - 1 ) + 1
		merge_edits.append( ( closing_line, closing_line, write_merged_class_blocks( blocks, newline ) ) )
		changed_items[ target ] = dict( schema.items[ target ], **blocks )
	for defindex in kept_items:
		item = changed_items.get( defindex, schema.items[ defindex ] )
		if item.get( 'armory_remap' ) in merged_names:
			changed_items[ defindex ] = { k: v for k, v in item.items() if k != 'armory_remap' }

	# A "hidden" line after the "name" line of each hidden item
	hidden_edits = []
	for defindex in hidden_items:
		name = schema.item_nodes[ defindex ].find( 'name' )
		if name is None:
			sys.exit( 'Item %d has no "name" to put "hidden" after' % defindex )
		line_end = text.index( '\n', name.end ) + 1
		hidden_edits.append( ( line_end, line_end, '\t\t\t"hidden"\t"1"%s' % newline ) )

	# Edits to the source text: the cuts, the "prefab" lines, the attribute moves, the "hidden" lines and
	# the merged cosmetics' blocks
	edits = [ ( start, end, '' ) for start, end in cutter.spans( text, schema.root ) ] + prefab_edits + attribute_edits + hidden_edits + merge_edits
	edits.sort( key = lambda edit: ( edit[ 0 ], edit[ 1 ] ) )
	for ( _, end ), ( start, _ ) in zip( [ e[ :2 ] for e in edits ], [ e[ :2 ] for e in edits[ 1: ] ] ):
		if start < end:
			sys.exit( 'Overlapping edits at offset %d' % start )

	output = text
	for start, end, replacement in reversed( edits ):
		output = output[ :start ] + replacement + output[ end: ]

	# The weapon script prefabs, at the top of the prefabs
	prefabs_start = re.search( r'\n\t"prefabs"[ \t]*\r?\n\t\{[ \t]*\r?\n', output )
	if prefabs_start is None:
		sys.exit( 'Can\'t find the start of the prefabs' )
	output = output[ :prefabs_start.end() ] + build_weapon_script_prefabs( weapon_data, newline ) + output[ prefabs_start.end(): ]

	end_of_schema = output.rfind( '}' )	# The closing brace of "items_game"
	insert_at = output.rfind( '\n', 0, end_of_schema ) + 1
	output = output[ :insert_at ] + build_mod_block( schema, variants, newline ) + output[ insert_at: ]

	if not output.endswith( newline ):
		output += newline

	# Prefabs only one weapon uses, moved into it
	output, moved_prefabs = inline_unique_prefabs( output, { d for d in kept_items if schema.is_weapon( d ) }, newline )

	# Weapons first, then cosmetics, taunts and everything else
	groups = { d: item_group( schema, d ) for d in kept_items }
	output = reorder_items( output, groups )
	order = [ int( node.key ) for node in parse_keyvalues( output ).find( 'items_game' ).find( 'items' ).children if node.key.isdigit() ]
	if order != sorted( order, key = lambda d: groups[ d ] ):
		sys.exit( 'The items aren\'t in their groups' )

	check_output( schema, output, kept_items, removed_names, removed_attributes, scripts, weapon_data, weapon_classes, hidden_items, changed_items )

	os.makedirs( os.path.dirname( args.output ), exist_ok = True )
	with open( args.output, 'w', encoding = 'utf-8', newline = '' ) as f:
		f.write( output )

	print( 'Removed reissued items: ' + ', '.join( '%d %s' % ( d, schema.name( d ) ) for d in removed ) )
	print( 'Removed unused items: %d, cosmetics not kept: %d, taunts not kept: %d' % ( len( unused ), len( set( removed_cosmetics ) - set( unused ) - set( removed ) ),
		len( set( removed_taunts ) - set( unused ) - set( removed ) ) ) )
	print( 'Removed weapons whose war paint has a Mk.II: %d' % len( replaced_war_paints ) )
	for target, versions in merges.items():
		print( 'Merged into %d %s: %s' % ( target, schema.name( target ), ', '.join( '%d %s' % ( d, schema.name( d ) ) for d in versions.values() ) ) )
	print( 'Items: ' + ', '.join( '%d %s' % ( list( groups.values() ).count( i ), name ) for i, name in enumerate( ITEM_GROUPS ) ) )
	print( 'Removed prefabs: %d (%d with nothing of their own), attributes: %d (%d unused)' % ( len( schema.root.find( 'prefabs' ).children ) - len( kept_prefabs ), len( empty_prefabs ), len( removed_attributes ), len( unused_attributes ) ) )
	print( 'Reskins offered as styles: %d weapons on %d bases' % ( len( { v for vs in variants.values() for v in vs } ), len( variants ) ) )
	print( 'Hidden MvM items: %d, of them robot cosmetics: %d' % ( len( hidden_items ), len( set( hidden_items ) & set( robot_cosmetics ) ) ) )
	print( 'Weapon script prefabs: %d, for %d weapon items' % ( len( weapon_data ), len( weapon_items ) ) )
	print( 'Prefabs moved into the one weapon using them: %d' % len( moved_prefabs ) )
	report_candidates( schema, variants, sorted( removed_items ), hidden_items )
	print( 'Lines: %d -> %d' % ( text.count( '\n' ), output.count( '\n' ) ) )
	print( 'Wrote ' + args.output )


if __name__ == '__main__':
	main()
