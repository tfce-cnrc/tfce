# vgui_controls: converted from the VPC project 'vgui_controls'.
# VPC also listed these nonexistent include directories: vgui2/vgui_controls/generated_proto, thirdparty/cef

vgui_controls_sources = files(
	# vgui2/vgui_controls
	'AnalogBar.cpp',
	'AnimatingImagePanel.cpp',
	'AnimationController.cpp',
	'BitmapImagePanel.cpp',
	'BuildFactoryHelper.cpp',
	'BuildGroup.cpp',
	'BuildModeDialog.cpp',
	'Button.cpp',
	'CheckButton.cpp',
	'CheckButtonList.cpp',
	'CircularProgressBar.cpp',
	'ComboBox.cpp',
	'consoledialog.cpp',
	'ControllerMap.cpp',
	'controls.cpp',
	'cvartogglecheckbutton.cpp',
	'DirectorySelectDialog.cpp',
	'Divider.cpp',
	'EditablePanel.cpp',
	'ExpandButton.cpp',
	'FileOpenDialog.cpp',
	'FileOpenStateMachine.cpp',

	# public
	'../../public/filesystem_helpers.cpp',

	# vgui2/vgui_controls
	'FocusNavGroup.cpp',
	'Frame.cpp',
	'GraphPanel.cpp',
	'HTML.cpp',
	'Image.cpp',
	'ImageList.cpp',
	'ImagePanel.cpp',
	'InputDialog.cpp',
	'KeyBindingHelpDialog.cpp',
	'KeyBoardEditorDialog.cpp',
	'KeyRepeat.cpp',
	'Label.cpp',
	'ListPanel.cpp',
	'ListViewPanel.cpp',
	'Menu.cpp',
	'MenuBar.cpp',
	'MenuButton.cpp',
	'MenuItem.cpp',
	'MessageBox.cpp',
	'MessageDialog.cpp',
	'Panel.cpp',
	'PanelListPanel.cpp',
	'PerforceFileExplorer.cpp',
	'PerforceFileList.cpp',
	'perforcefilelistframe.cpp',
	'ProgressBar.cpp',
	'ProgressBox.cpp',
	'PropertyDialog.cpp',
	'PropertyPage.cpp',
	'PropertySheet.cpp',
	'QueryBox.cpp',
	'RadioButton.cpp',
	'RichText.cpp',
	'RotatingProgressBar.cpp',
	'savedocumentquery.cpp',
	'ScalableImagePanel.cpp',
	'ScrollableEditablePanel.cpp',
	'ScrollBar.cpp',
	'ScrollBarSlider.cpp',
	'SectionedListPanel.cpp',
	'Slider.cpp',
	'Splitter.cpp',
	'subrectimage.cpp',
	'TextEntry.cpp',
	'TextImage.cpp',
	'ToggleButton.cpp',
	'Tooltip.cpp',
	'ToolWindow.cpp',
	'TreeView.cpp',
	'TreeViewListControl.cpp',
	'URLLabel.cpp',
	'WizardPanel.cpp',
	'WizardSubPanel.cpp',

	# vgui2/src
	'../src/vgui_key_translation.cpp',
)

vgui_controls_inc = [
	freetype_inc,
	include_directories('../../common', '../../public', '../../public/tier0', '../../public/tier1'),
	sdl2_inc,
	include_directories('../../thirdparty/protobuf-2.6.1/src', '../../thirdparty'),
]

vgui_controls_args = [
] + post_define_args

vgui_controls_lib = static_library('vgui_controls', vgui_controls_sources,
	include_directories: vgui_controls_inc,
	cpp_args: vgui_controls_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
)
# Linked by path so it keeps its place among the other libraries; with
# link_with Meson would put it first. Users list vgui_controls_lib in link_depends.
vgui_controls_dep = declare_dependency(link_args: vgui_controls_lib.full_path())
