#!/usr/bin/env python3
"""Builds the mod's item schema from Team Fortress 2's.

The mod ships its own copy of scripts/items/items_game.txt, which the game
finds before TF2's. This script makes that copy from TF2's schema:

- Weapons that only reskin another weapon are listed as styles of it, in a
  "mod_loadout" block the loadout code reads. Picking such a style equips the
  reskin's own definition, so its sounds and effects are kept.
- Items reissued under a "Reissued" name are removed.
- MvM specific items are marked so players can't pick them. MvM robots are
  still given them by name.
- Data for systems the mod removed is trimmed: sections nothing reads, items
  that can never be equipped (medals, tools, crates, bundles, map stamps and
  duplicates of other weapons), item keys nothing reads, and attributes of
  strange tracking, crafting, crates and quests. Prefabs no item uses go too.

Valve's formatting is kept: the script deletes whole lines and appends the
"mod_loadout" block, nothing else. Afterwards it parses its own output and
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

# MvM items players can't pick. Robots are still given them.
MVM_UNSELECTABLE = [
	850,	# Deflector
	1184,	# Gloves of Running Urgently MvM
	489,	# Power Up Canteen (MvM)
	30015,	# Battery Canteens
	30535,	# Kritz Or Treat Canteen
]
MVM_UNSELECTABLE_NAME_PREFIXES = ( 'MvM GateBot ', 'Tour of Duty Badge' )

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
	'min_ilevel', 'max_ilevel', 'item_quality', 'item_rarity',
	# Only read by the workshop importer, which isn't built
	'qc_template', 'public_prefab', 'import_name', 'triangle_budget_lod*',
}

# The capabilities and tags that are still read, the others are cut
KEPT_CAPABILITIES = { 'paintable', 'paintable_team_colors' }
KEPT_TAGS = { 'can_be_festivized', 'ghost_wearable' }

# Backpack icon size, cut where it's the default the game uses anyway
DEFAULT_KEY_VALUES = { 'image_inventory_size_w': '128', 'image_inventory_size_h': '82' }

# Attributes of strange tracking, crafting, crates, quests and tools, deleted along with
# every use. Patterns as in fnmatch.
REMOVED_ATTRIBUTES = (
	'recipe component defined item *', 'random drop line item unusual *', 'shuffle crate *', 'can shuffle crate contents',
	'loot rarity', 'elevate quality', 'elevate to unusual if applicable', 'force level display',
	'merasmus hat level display ONLY', 'quest earned *', 'duel loser account id', 'items traded in for',
	'collection bits DEPRECATED', 'Halloween Spellbook Page: *', 'spellbook page attr id', 'decoded by itemdefindex',
	'cosmetic_allow_inspect', 'quality text override',
)

# Attributes of removed systems that code still names. Their definitions are kept so
# lookups by name keep working, but items no longer carry them.
STRIPPED_ATTRIBUTES = (
	'cannot trade', 'always tradable', 'is marketable', 'limited quantity item', 'never craftable', 'cannot restore',
	'cannot giftwrap', 'tool target item', 'custom name attr', 'custom desc attr', 'set supply crate series',
	'hide crate series number', 'series number', 'strange part new counter ID', 'kill eater', 'kill eater score type*',
	'kill eater kill type', 'kill eater 2', 'kill eater 3', 'kill eater user*', 'strange restriction *',
	'override item level desc string', 'purchased', 'is_operation_pass', 'deactive date', 'always_transmit_so',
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
			for parent in prefab.get( 'prefab', '' ).split():
				merge( out, self.resolve_prefab( parent ) )
			merge( out, { k: v for k, v in prefab.items() if k != 'prefab' } )
			self.prefab_cache[ name ] = out
		return self.prefab_cache[ name ]

	def resolve( self, item ):
		out = {}
		for name in item.get( 'prefab', '' ).split():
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
# What to change
#-----------------------------------------------------------------------------
def find_reissued( schema, english_path ):
	with open( english_path, 'rb' ) as f:
		data = f.read()
	text = data.decode( 'utf-16' ) if data[ :2 ] in ( b'\xff\xfe', b'\xfe\xff' ) else data.decode( 'utf-8', 'replace' )
	tokens = { m.group( 1 ).lower() for m in re.finditer( r'"([^"]+)"\s+"Reissued [^"]*"', text ) }
	return sorted( d for d, item in schema.items.items() if item.get( 'item_name', '' ).lstrip( '#' ).lower() in tokens )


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
			text = data.decode( 'utf-16' ) if data[ :2 ] in ( b'\xff\xfe', b'\xfe\xff' ) else data.decode( 'utf-8', 'replace' )
			strings.update( re.findall( r'"([^"\n]+)"', text ) )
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
	kept = set( RESKINS ) | { d for ds in RESKINS.values() for d in ds } | set( ALL_CLASS_MELEES ) | set( MVM_UNSELECTABLE ) | KEEP_SEPARATE
	return [ d for d in sorted( schema.items ) if d not in kept and schema.name( d ) not in kept_names and is_unused_item( schema, d ) ]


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

	# Weapons with a war paint built in become styles of the stock weapon they're painted on
	for defindex in sorted( schema.items ):
		if not schema.is_weapon( defindex ) or 'paintkit_proto_def_index' not in schema.attributes( defindex ):
			continue
		for player_class in schema.classes( defindex ):
			add( schema.stock_weapon( player_class, schema.slot_for_class( defindex, player_class ) ), defindex )

	return variants


def build_unselectable( schema, removed ):
	out = [ d for d in MVM_UNSELECTABLE if d in schema.items ]
	for defindex in sorted( schema.items ):
		if schema.name( defindex ).startswith( MVM_UNSELECTABLE_NAME_PREFIXES ) and defindex not in out:
			out.append( defindex )
	return [ d for d in out if d not in removed ]


def report_candidates( schema, variants, removed, unselectable ):
	"""Lists weapons with the same stats as another weapon that aren't handled yet"""
	handled = set( KEEP_SEPARATE ) | set( removed ) | set( unselectable )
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
		if isinstance( value, dict ):
			if key in ( 'capabilities', 'tags' ):
				kept = KEPT_CAPABILITIES if key == 'capabilities' else KEPT_TAGS
				value = { k: v for k, v in value.items() if k in kept }
			elif key in ( 'attributes', 'static_attrs' ):
				value = { k: v for k, v in value.items() if not matches_any( k, REMOVED_ATTRIBUTES + STRIPPED_ATTRIBUTES ) }
			if not value:
				continue
		out[ key ] = value
	for key, value in DEFAULT_KEY_VALUES.items():
		out.setdefault( key, value )
	return out


def check_output( schema, output, kept_items, removed_names, removed_attributes ):
	"""Parses the output and makes sure only what was meant to go is gone"""
	trimmed = Schema( parse_keyvalues( output ) )
	errors = []

	if sorted( trimmed.items ) != kept_items:
		errors.append( 'Items differ from the ones meant to be kept' )
	else:
		for defindex in kept_items:
			if normalized( schema.items[ defindex ], removed_names ) != normalized( trimmed.items[ defindex ], removed_names ):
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

	if errors:
		sys.exit( 'The trimmed schema is wrong:\n  ' + '\n  '.join( errors[ :50 ] ) )


def build_mod_block( schema, variants, unselectable, newline ):
	lines = [
		'\t"mod_loadout"',
		'\t{',
		'\t\t// Generated by src/devtools/item_schema/build_items_game.py',
		'\t\t//',
		'\t\t// Weapons that only reskin another weapon, offered as styles of it in this order.',
		'\t\t// Picking one equips the reskin\'s own definition.',
		'\t\t"style_variants"',
		'\t\t{',
	]
	for base in sorted( variants ):
		lines.append( '\t\t\t"%d"\t// %s' % ( base, schema.name( base ) ) )
		lines.append( '\t\t\t{' )
		for variant in variants[ base ]:
			lines.append( '\t\t\t\t"%d"\t"1"\t// %s' % ( variant, schema.name( variant ) ) )
		lines.append( '\t\t\t}' )
	lines += [
		'\t\t}',
		'',
		'\t\t// MvM specific items players can\'t pick. MvM robots are still given them.',
		'\t\t"unselectable"',
		'\t\t{',
	]
	for defindex in unselectable:
		lines.append( '\t\t\t"%d"\t"1"\t// %s' % ( defindex, schema.name( defindex ) ) )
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
	variants = build_style_variants( schema, set( removed ) )
	unselectable = build_unselectable( schema, set( removed ) )

	# Names the game code or the mod's scripts look up are kept
	output_dir = os.path.dirname( os.path.abspath( args.output ) )
	game_dir = os.path.join( REPO_ROOT, 'game', 'mod_tf' )
	code_strings = find_code_strings( os.path.join( REPO_ROOT, 'src', 'game' ) )
	game_strings = find_game_strings( game_dir, { output_dir, os.path.dirname( DEFAULT_OUTPUT ), os.path.join( game_dir, 'cache' ) } )
	unused = find_unused_items( schema, code_strings | game_strings )
	removed_items = set( removed ) | set( unused )
	removed_names = { schema.name( d ) for d in removed_items }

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

	# Blocks emptied by the above, below the items, prefabs and sections themselves
	for section in schema.root.children:
		for entry in section.children:
			if section.key in ( 'items', 'prefabs' ):
				for child in entry.children:
					cutter.collapse( child )
			else:
				cutter.collapse( entry )

	output = text
	for start, end in sorted( cutter.spans( text, schema.root ), reverse = True ):
		output = output[ :start ] + output[ end: ]

	end_of_schema = output.rfind( '}' )	# The closing brace of "items_game"
	insert_at = output.rfind( '\n', 0, end_of_schema ) + 1
	output = output[ :insert_at ] + build_mod_block( schema, variants, unselectable, newline ) + output[ insert_at: ]

	check_output( schema, output, kept_items, removed_names, removed_attributes )

	os.makedirs( os.path.dirname( args.output ), exist_ok = True )
	with open( args.output, 'w', encoding = 'utf-8', newline = '' ) as f:
		f.write( output )

	print( 'Removed reissued items: ' + ', '.join( '%d %s' % ( d, schema.name( d ) ) for d in removed ) )
	print( 'Removed unused items: %d' % len( unused ) )
	print( 'Removed prefabs: %d, attributes: %d' % ( len( schema.root.find( 'prefabs' ).children ) - len( kept_prefabs ), len( removed_attributes ) ) )
	print( 'Reskins offered as styles: %d weapons on %d bases' % ( len( { v for vs in variants.values() for v in vs } ), len( variants ) ) )
	print( 'Unselectable MvM items: %d' % len( unselectable ) )
	report_candidates( schema, variants, sorted( removed_items ), unselectable )
	print( 'Lines: %d -> %d' % ( text.count( '\n' ), output.count( '\n' ) ) )
	print( 'Wrote ' + args.output )


if __name__ == '__main__':
	main()
