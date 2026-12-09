# Generates C++ for the game's protobuf messages. The client and server both
# compile the generated sources, without their precompiled header.

if is_windows
	protoc = find_program(src_root / 'thirdparty' / 'protobuf-2.6.1' / 'bin' / 'win64' / '2015' / 'staticcrt' / 'release' / 'protoc.exe')
else
	protoc = find_program(src_root / 'thirdparty' / 'protobuf-2.6.1' / 'bin' / 'linux32' / 'protoc')
endif

# Only the generated headers live in this include directory's build half. They
# are protoc's output, so like protobuf's own headers they are system headers.
proto_inc = include_directories('.', is_system: true)

proto_sources = []
proto_headers = []
foreach proto : [['econ', 'econ_item_data'], ['tf', 'tf_proto_def_messages']]
	proto_dir = src_root / 'game' / 'shared' / proto[0]
	generated = custom_target(proto[1] + '.pb',
		input: proto_dir / proto[1] + '.proto',
		output: [proto[1] + '.pb.cc', proto[1] + '.pb.h'],
		command: [
			protoc,
			'--proto_path=' + (src_root / 'thirdparty' / 'protobuf-2.6.1' / 'src'),
			'--proto_path=' + proto_dir,
			'--proto_path=' + (src_root / 'game' / 'shared'),
			'--cpp_out=@OUTDIR@',
			# protoc matches inputs to --proto_path textually, so pass the same absolute form.
			proto_dir / proto[1] + '.proto',
		],
	)
	proto_sources += generated[0]
	proto_headers += generated[1]
endforeach
