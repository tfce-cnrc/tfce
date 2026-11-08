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

Valve's formatting is kept: the script deletes the removed blocks and appends
the "mod_loadout" block, nothing else.

Run it again whenever TF2's schema changes. It reports weapons that look like
reskins but aren't in the tables below, so new ones can be reviewed.
"""

import argparse
import copy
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


def references_removed( node, removed ):
	"""Does an achievement reward give a removed item? Returns (gives any, gives only removed)"""
	refs = []
	if not node.is_block():
		refs.append( node.value )
	else:
		defindex = node.find( 'DefIndex' )
		if defindex is not None:
			refs.append( defindex.value )
		items = node.find( 'Items' )
		if items is not None:
			refs.extend( child.key for child in items.children )

	refs = [ int( r ) for r in refs if r.isdigit() ]
	hits = [ r for r in refs if r in removed ]
	return bool( hits ), bool( hits ) and len( hits ) == len( refs )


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

	removed = find_reissued( schema, os.path.join( args.tf, 'resource', 'tf_english.txt' ) )
	variants = build_style_variants( schema, set( removed ) )
	unselectable = build_unselectable( schema, set( removed ) )

	# Cut out the removed items and the achievement rewards that give them
	spans = [ line_span( text, schema.item_nodes[ d ] ) for d in removed ]
	rewards = schema.root.find( 'achievement_rewards' )
	for reward in ( rewards.children if rewards is not None else [] ):
		gives_removed, gives_only_removed = references_removed( reward, set( removed ) )
		if gives_only_removed:
			spans.append( line_span( text, reward ) )
		elif gives_removed:
			sys.exit( 'Achievement reward "%s" gives removed and kept items, handle it by hand.' % reward.key )

	end_of_schema = schema.root.end - 1	# The closing brace of "items_game"
	mod_block = build_mod_block( schema, variants, unselectable, newline )
	insert_at = text.rfind( '\n', 0, end_of_schema ) + 1
	output = text[ :insert_at ] + mod_block + text[ insert_at: ]
	for start, end in sorted( spans, reverse = True ):
		output = output[ :start ] + output[ end: ]

	os.makedirs( os.path.dirname( args.output ), exist_ok = True )
	with open( args.output, 'w', encoding = 'utf-8', newline = '' ) as f:
		f.write( output )

	print( 'Removed reissued items: ' + ', '.join( '%d %s' % ( d, schema.name( d ) ) for d in removed ) )
	print( 'Reskins offered as styles: %d weapons on %d bases' % ( len( { v for vs in variants.values() for v in vs } ), len( variants ) ) )
	print( 'Unselectable MvM items: %d' % len( unselectable ) )
	report_candidates( schema, variants, removed, unselectable )
	print( 'Wrote ' + args.output )


if __name__ == '__main__':
	main()
