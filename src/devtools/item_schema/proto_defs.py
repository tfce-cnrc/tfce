#!/usr/bin/env python3
"""Decompiles proto_defs.vpd to text files and compiles them back.

TF2 keeps its war paint definitions in scripts/protodefs/proto_defs.vpd, which
CProtoBufScriptObjectDefinitionManager loads:

	proto_defs.py decompile <proto_defs.vpd> <directory>
	proto_defs.py compile <directory> <proto_defs.vpd>

The directory has a subdirectory per definition type, holding a protobuf text
file per definition named "<index>_<name>.txt". This is the layout the game's
GetDefinitionPath() gives Valve's own source files. Compiling goes by the
"defindex" in a file's header, not by the file's name, so to add a definition,
add a file with an unused index.

The messages come from src/game/shared/tf/tf_proto_def_messages.proto. Types it
has no message for, like the quests, are kept as they are in a "<type>.bin" file
each. Deleting one leaves that type's definitions out of the compiled file.

Decompiling fails if compiling the result wouldn't give back the same file, so
the text is never missing anything.

The game only loads a proto_defs.vpd that matches the Valve signature beside it
(proto_defs.vpd.sig), which this can't make. It refuses changed files for as
long as BInitDefinitions() checks the signature.
"""

import argparse
import bisect
import os
import re
import struct
import subprocess
import sys
import tempfile

SRC_DIR = os.path.dirname( os.path.dirname( os.path.dirname( os.path.abspath( __file__ ) ) ) )
PROTO_NAME = 'tf_proto_def_messages.proto'
PROTO_DIR = os.path.join( SRC_DIR, 'game', 'shared', 'tf' )
PROTOBUF_DIR = os.path.join( SRC_DIR, 'thirdparty', 'protobuf-2.6.1' )
# The same ones the build uses. The linux64 protoc needs libraries that aren't in the repository.
if sys.platform == 'win32':
	PROTOC = os.path.join( PROTOBUF_DIR, 'bin', 'win64', '2015', 'staticcrt', 'release', 'protoc.exe' )
else:
	PROTOC = os.path.join( PROTOBUF_DIR, 'bin', 'linux32', 'protoc' )


class CProtoDefsError( Exception ):
	pass


def read_types():
	"""The ProtoDefTypes values as number -> name, and the message of each type that has one as
	number -> message name"""
	with open( os.path.join( PROTO_DIR, PROTO_NAME ), 'r', encoding = 'utf-8' ) as f:
		text = re.sub( r'//.*', '', f.read() )
	enum = re.search( r'\benum\s+ProtoDefTypes\s*{(.*?)}', text, re.DOTALL ).group( 1 )
	names = { int( number ): name for name, number in re.findall( r'(\w+)\s*=\s*(\d+)', enum ) }
	# CMsgProtoDefID can hold an instance of each type, in a field named after the type
	messages = { name.upper(): message for message, name in re.findall( r'(\w+)\s+instance_(def_type_\w+)\s*=', text ) }
	return names, { number: messages[ name ] for number, name in names.items() if name in messages }


def run_protoc( mode, message, data ):
	"""Converts a message holding a list of the given message, as "def", between binary and text"""
	with tempfile.TemporaryDirectory() as temp_dir:
		with open( os.path.join( temp_dir, 'proto_def_list.proto' ), 'w', encoding = 'utf-8' ) as f:
			f.write( 'import "%s";\nmessage CMsgProtoDefList { repeated %s def = 1; }\n' % ( PROTO_NAME, message ) )
		result = subprocess.run( [
			PROTOC,
			'--proto_path=' + temp_dir,
			'--proto_path=' + PROTO_DIR,
			'--proto_path=' + os.path.join( PROTOBUF_DIR, 'src' ),
			'--%s=CMsgProtoDefList' % mode,
			os.path.join( temp_dir, 'proto_def_list.proto' ),
		], input = data, stdout = subprocess.PIPE, stderr = subprocess.PIPE )
	# Missing required fields are only a warning to protoc, but the game can't load such a definition
	errors = '\n'.join( line for line in result.stderr.decode( 'utf-8', 'replace' ).splitlines()
		if 'No syntax specified' not in line )
	if result.returncode != 0 or errors:
		raise CProtoDefsError( errors or 'protoc failed with exit code %d' % result.returncode )
	return result.stdout


def write_varint( value ):
	out = bytearray()
	while value > 0x7f:
		out.append( value & 0x7f | 0x80 )
		value >>= 7
	out.append( value )
	return bytes( out )


def read_varint( data, pos ):
	value = shift = 0
	while True:
		byte = data[ pos ]
		pos += 1
		value |= ( byte & 0x7f ) << shift
		shift += 7
		if byte < 0x80:
			return value, pos


def read_defindex( data ):
	"""The index in a serialized definition's header. Both are the first field of their message."""
	if data[ :1 ] == b'\x0a':
		pos = read_varint( data, 1 )[ 1 ]
		if data[ pos:pos + 1 ] == b'\x08':
			return read_varint( data, pos + 1 )[ 0 ]
	raise CProtoDefsError( 'A definition does not start with its header and index' )


def decode( message, definitions ):
	"""Serialized definitions -> the text of each"""
	data = b''.join( b'\x0a' + write_varint( len( d ) ) + d for d in definitions )
	texts = []
	for line in run_protoc( 'decode', message, data ).split( b'\n' ):
		if line == b'def {':
			texts.append( [] )
		elif line.startswith( b'  ' ):
			texts[ -1 ].append( line[ 2: ] + b'\n' )
		elif line not in ( b'', b'}' ):
			raise CProtoDefsError( 'Unexpected protoc output: %r' % line )
	if len( texts ) != len( definitions ):
		raise CProtoDefsError( 'protoc read %d of %d %s definitions' % ( len( texts ), len( definitions ), message ) )
	return [ b''.join( lines ) for lines in texts ]


def encode( message, texts, paths ):
	"""The text of definitions -> each serialized. The paths are for error messages."""
	chunks = []
	first_lines = []
	line = 1
	for text in texts:
		chunk = b'def {\n' + text + b'\n}\n'
		chunks.append( chunk )
		first_lines.append( line )
		line += chunk.count( b'\n' )

	def locate( match ):
		index = bisect.bisect_right( first_lines, int( match.group( 1 ) ) ) - 1
		return '%s:%d:' % ( paths[ index ], int( match.group( 1 ) ) - first_lines[ index ] )

	def name_file( match ):
		return paths[ int( match.group( 1 ) ) ] + ': '

	try:
		data = run_protoc( 'encode', message, b''.join( chunks ) )
	except CProtoDefsError as e:
		error = re.sub( r'^input:(\d+):', locate, str( e ), flags = re.MULTILINE )
		raise CProtoDefsError( re.sub( r'\bdef\[(\d+)\]\.', name_file, error ) ) from None

	definitions = []
	pos = 0
	while pos < len( data ):
		size, pos = read_varint( data, pos + 1 )
		definitions.append( data[ pos:pos + size ] )
		pos += size
	if len( definitions ) != len( texts ):
		raise CProtoDefsError( 'The %s files have mismatched braces' % message )
	return definitions


def read_vpd( data ):
	"""The ( type, serialized definitions ) pairs of a proto_defs.vpd"""
	pos = 0

	def read_int():
		nonlocal pos
		if pos + 4 > len( data ):
			raise CProtoDefsError( 'The file ends early' )
		value, = struct.unpack_from( '<i', data, pos )
		pos += 4
		if value < 0:
			raise CProtoDefsError( 'Negative number at offset %d' % ( pos - 4 ) )
		return value

	blocks = []
	while pos < len( data ):
		def_type = read_int()
		definitions = []
		for _ in range( read_int() ):
			size = read_int()
			if pos + size > len( data ):
				raise CProtoDefsError( 'The file ends early' )
			definitions.append( data[ pos:pos + size ] )
			pos += size
		blocks.append( ( def_type, definitions ) )
	return blocks


def write_definitions( definitions ):
	return b''.join( struct.pack( '<i', len( d ) ) + d for d in definitions )


def write_vpd( blocks ):
	return b''.join( struct.pack( '<ii', def_type, len( definitions ) ) + write_definitions( definitions )
		for def_type, definitions in blocks )


def file_name( defindex, text ):
	name = re.search( rb'^  name: "(.*)"$', text, re.MULTILINE )
	name = name.group( 1 ).decode( 'ascii' ).replace( "\\'", "'" ) if name else ''
	return '%d_%s.txt' % ( defindex, re.sub( r'[<>:"/\\|?*]', '_', name ) )


def decompile( data ):
	"""A proto_defs.vpd -> its source files, as path -> contents"""
	type_names, messages = read_types()
	files = {}
	for def_type, definitions in read_vpd( data ):
		if def_type not in type_names:
			raise CProtoDefsError( 'Unknown definition type %d' % def_type )
		if not definitions:
			continue
		if def_type not in messages:
			files[ type_names[ def_type ] + '.bin' ] = write_vpd( [ ( def_type, definitions ) ] )
			continue
		for definition, text in zip( definitions, decode( messages[ def_type ], definitions ) ):
			files[ os.path.join( type_names[ def_type ], file_name( read_defindex( definition ), text ) ) ] = text

	if compile_files( files ) != data:
		raise CProtoDefsError( '%s can\'t represent everything in the file. TF2 may have added fields to it.' % PROTO_NAME )
	return files


def compile_files( files ):
	"""Source files, as path -> contents -> a proto_defs.vpd"""
	type_names, messages = read_types()
	files = dict( files )
	blocks = []
	for def_type, type_name in sorted( type_names.items() ):
		if def_type not in messages:
			raw = files.pop( type_name + '.bin', None )
			raw_blocks = read_vpd( raw ) if raw else [ ( def_type, [] ) ]
			if [ t for t, _ in raw_blocks ] != [ def_type ]:
				raise CProtoDefsError( '%s.bin holds other types of definitions' % type_name )
			blocks += raw_blocks
			continue

		paths = sorted( path for path in files if os.path.dirname( path ) == type_name and path.endswith( '.txt' ) )
		definitions = encode( messages[ def_type ], [ files.pop( path ) for path in paths ], paths ) if paths else []
		by_index = {}
		for path, definition in zip( paths, definitions ):
			defindex = read_defindex( definition )
			if defindex in by_index:
				raise CProtoDefsError( '%s and %s both have index %d' % ( by_index[ defindex ][ 0 ], path, defindex ) )
			by_index[ defindex ] = ( path, definition )
		# Valve's order, that of its file names
		blocks.append( ( def_type, [ by_index[ i ][ 1 ] for i in sorted( by_index, key = lambda i: '%d_' % i ) ] ) )

	if files:
		raise CProtoDefsError( 'Not a definition file: ' + ', '.join( sorted( files ) ) )
	return write_vpd( blocks )


def report( data ):
	type_names, messages = read_types()
	for def_type, definitions in read_vpd( data ):
		print( '%6d %s%s' % ( len( definitions ), type_names[ def_type ], '' if def_type in messages else ' (raw)' ) )


def run_decompile( args ):
	if os.path.isdir( args.directory ) and os.listdir( args.directory ):
		raise CProtoDefsError( args.directory + ' is not empty' )
	with open( args.vpd, 'rb' ) as f:
		data = f.read()
	for path, contents in decompile( data ).items():
		path = os.path.join( args.directory, path )
		os.makedirs( os.path.dirname( path ), exist_ok = True )
		with open( path, 'wb' ) as f:
			f.write( contents )
	report( data )


def run_compile( args ):
	if not os.path.isdir( args.directory ):
		raise CProtoDefsError( args.directory + ' is not a directory' )
	files = {}
	for parent, _, names in os.walk( args.directory ):
		for name in names:
			path = os.path.join( parent, name )
			with open( path, 'rb' ) as f:
				files[ os.path.relpath( path, args.directory ) ] = f.read()
	if not files:
		raise CProtoDefsError( args.directory + ' has no definition files' )
	data = compile_files( files )
	with open( args.vpd, 'wb' ) as f:
		f.write( data )
	report( data )


def main():
	parser = argparse.ArgumentParser( description = __doc__, formatter_class = argparse.RawDescriptionHelpFormatter )
	commands = parser.add_subparsers( dest = 'command', required = True )
	command = commands.add_parser( 'decompile', help = 'Turn a proto_defs.vpd into text files' )
	command.add_argument( 'vpd', help = 'The proto_defs.vpd to read' )
	command.add_argument( 'directory', help = 'Where to write the text files. Must be empty or not exist.' )
	command.set_defaults( run = run_decompile )
	command = commands.add_parser( 'compile', help = 'Turn text files back into a proto_defs.vpd' )
	command.add_argument( 'directory', help = 'The directory a decompile wrote' )
	command.add_argument( 'vpd', help = 'The proto_defs.vpd to write' )
	command.set_defaults( run = run_compile )
	args = parser.parse_args()
	try:
		args.run( args )
	except ( CProtoDefsError, OSError ) as e:
		sys.exit( 'Error: %s' % e )


if __name__ == '__main__':
	main()
