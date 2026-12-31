# client.so / client.dll: the game client DLL.

client_sources = files(
	# game/client/replay
	'replay/replaycamera.cpp',
	'replay/cdll_replay.cpp',
	'replay/gamedefs.cpp',
	'replay/replay_ragdoll.cpp',
	'replay/replay_screenshot.cpp',
	'replay/replayperformanceplaybackhandler.cpp',
	'replay/replayrenderer.cpp',
	'replay/replayvideo.cpp',
	'replay/genericclassbased_replay.cpp',

	# game/shared
	'../shared/replay_gamestats_shared.cpp',

	# game/client/replay/vgui
	'replay/vgui/replaybrowserbasepage.cpp',
	'replay/vgui/replaybrowserbasepanel.cpp',
	'replay/vgui/replayconfirmquitdlg.cpp',
	'replay/vgui/replaybrowserdetailspanel.cpp',
	'replay/vgui/replaybrowseritemmanager.cpp',
	'replay/vgui/replaybrowserlistitempanel.cpp',
	'replay/vgui/replaybrowserlistpanel.cpp',
	'replay/vgui/replaybrowsermainpanel.cpp',
	'replay/vgui/replaybrowsermovieplayerpanel.cpp',
	'replay/vgui/replaybrowserpreviewpanel.cpp',
	'replay/vgui/replaybrowserrenderdialog.cpp',
	'replay/vgui/replayinputpanel.cpp',
	'replay/vgui/replaymessagepanel.cpp',
	'replay/vgui/replayperformanceeditor.cpp',
	'replay/vgui/replayperformancesavedlg.cpp',
	'replay/vgui/replayrenderoverlay.cpp',
	'replay/vgui/replayreminderpanel.cpp',

	# game/client/game_controls
	'game_controls/slideshowpanel.cpp',

	# game/shared
	'../shared/g_util_misc.cpp',

	# game/client
	'geiger.cpp',
	'history_resource.cpp',
	'hud_weapon.cpp',
	'train.cpp',
	'c_waterbullet.cpp',

	# game/shared
	'../shared/activitylist.cpp',

	# game/client
	'alphamaterialproxy.cpp',

	# game/shared
	'../shared/ammodef.cpp',

	# game/client
	'animatedentitytextureproxy.cpp',
	'animatedoffsettextureproxy.cpp',
	'animatedtextureproxy.cpp',
	'AnimateSpecificTextureProxy.cpp',

	# game/shared
	'../shared/animation.cpp',
	'../shared/base_playeranimstate.cpp',

	# game/client
	'baseanimatedtextureproxy.cpp',
	'baseclientrendertargets.cpp',

	# game/shared
	'../shared/basecombatcharacter_shared.cpp',
	'../shared/basecombatweapon_shared.cpp',
	'../shared/baseentity_shared.cpp',
	'../shared/basegrenade_shared.cpp',
	'../shared/baseparticleentity.cpp',
	'../shared/baseplayer_shared.cpp',
	'../shared/baseprojectile.cpp',
	'../shared/baseviewmodel_shared.cpp',

	# game/client
	'beamdraw.cpp',

	# game/shared
	'../shared/beam_shared.cpp',

	# public
	'../../public/bone_accessor.cpp',

	# game/client
	'bone_merge_cache.cpp',
	'c_ai_basehumanoid.cpp',
	'c_ai_basenpc.cpp',
	'c_baseanimating.cpp',
	'c_baseanimatingoverlay.cpp',
	'c_basecombatcharacter.cpp',
	'c_basecombatweapon.cpp',
	'c_basedoor.cpp',
	'c_baseentity.cpp',
	'c_baseflex.cpp',
	'c_baseplayer.cpp',
	'c_baseviewmodel.cpp',
	'c_breakableprop.cpp',
	'c_colorcorrection.cpp',
	'c_colorcorrectionvolume.cpp',
	'c_dynamiclight.cpp',
	'c_entitydissolve.cpp',
	'c_entityparticletrail.cpp',
	'c_env_fog_controller.cpp',
	'c_env_particlescript.cpp',
	'c_env_projectedtexture.cpp',
	'c_env_screenoverlay.cpp',
	'c_env_tonemap_controller.cpp',
	'c_fire_smoke.cpp',
	'c_fish.cpp',
	'c_func_areaportalwindow.cpp',
	'c_func_breakablesurf.cpp',
	'c_func_conveyor.cpp',
	'c_func_dust.cpp',
	'c_func_lod.cpp',
	'c_func_occluder.cpp',
	'c_func_reflective_glass.cpp',
	'c_func_rotating.cpp',
	'c_func_smokevolume.cpp',
	'c_func_tracktrain.cpp',
	'c_gib.cpp',
	'c_hairball.cpp',
	'c_info_overlay_accessor.cpp',
	'c_lightglow.cpp',
	'C_MaterialModifyControl.cpp',
	'c_particle_system.cpp',
	'c_physbox.cpp',
	'c_physicsprop.cpp',
	'c_physmagnet.cpp',
	'c_pixel_visibility.cpp',
	'c_plasma.cpp',
	'c_playerresource.cpp',
	'c_point_camera.cpp',
	'c_point_commentary_node.cpp',
	'c_point_worldtext.cpp',
	'c_props.cpp',
	'c_ragdoll_manager.cpp',
	'c_rope.cpp',
	'c_rumble.cpp',
	'c_sceneentity.cpp',
	'c_shadowcontrol.cpp',
	'c_slideshow_display.cpp',
	'c_soundscape.cpp',
	'c_spotlight_end.cpp',
	'c_sprite.cpp',
	'c_sprite_perfmonitor.cpp',
	'c_sun.cpp',
	'c_team.cpp',
	'c_tesla.cpp',
	'c_test_proxytoggle.cpp',
	'c_user_message_register.cpp',
	'c_vehicle_choreo_generic.cpp',
	'c_vguiscreen.cpp',
	'C_WaterLODControl.cpp',
	'c_world.cpp',

	# game/shared
	'../shared/cam_thirdperson.cpp',

	# game/client
	'camomaterialproxy.cpp',
	'cdll_client_int.cpp',
	'cdll_bounded_cvars.cpp',
	'cdll_util.cpp',
	'cl_mat_stub.cpp',
	'classmap.cpp',
	'client_factorylist.cpp',
	'client_thinklist.cpp',
	'client_virtualreality.cpp',
	'clienteffectprecachesystem.cpp',
	'cliententitylist.cpp',
	'clientleafsystem.cpp',
	'clientmode_shared.cpp',
	'clientshadowmgr.cpp',
	'clientsideeffects.cpp',
	'clientsideeffects_test.cpp',
	'clientsteamcontext.cpp',
	'colorcorrectionmgr.cpp',
	'commentary_modelviewer.cpp',

	# game/shared
	'../shared/collisionproperty.cpp',
	'../shared/death_pose.cpp',
	'../shared/debugoverlay_shared.cpp',
	'../shared/decals.cpp',

	# game/client
	'detailobjectsystem.cpp',
	'dummyproxy.cpp',

	# game/shared
	'../shared/effect_dispatch_data.cpp',

	# game/client
	'EffectsClient.cpp',

	# game/shared
	'../shared/ehandle.cpp',
	'../shared/entitylist_base.cpp',

	# game/client
	'entityoriginmaterialproxy.cpp',

	# game/shared
	'../shared/EntityParticleTrail_Shared.cpp',
	'../shared/env_detail_controller.cpp',
	'../shared/env_wind_shared.cpp',
	'../shared/eventlist.cpp',

	# game/client
	'flashlighteffect.cpp',

	# game/shared
	'../shared/func_ladder.cpp',

	# game/client
	'functionproxy.cpp',
	'fx_blood.cpp',
	'fx_cube.cpp',
	'fx_explosion.cpp',
	'fx_fleck.cpp',
	'fx_impact.cpp',
	'fx_interpvalue.cpp',
	'fx_quad.cpp',
	'fx_shelleject.cpp',
	'fx_staticline.cpp',
	'fx_tracer.cpp',
	'fx_trail.cpp',
	'fx_water.cpp',

	# game/shared
	'../shared/gamemovement.cpp',
	'../shared/gamerules.cpp',
	'../shared/gamerules_register.cpp',
	'../shared/GameStats.cpp',
	'../shared/gamestringpool.cpp',

	# game/client
	'gametrace_client.cpp',

	# game/shared
	'../shared/gamevars_shared.cpp',

	# game/client
	'glow_outline_effect.cpp',
	'glow_overlay.cpp',

	# game/shared
	'../shared/hintmessage.cpp',
	'../shared/hintsystem.cpp',

	# game/client
	'hltvcamera.cpp',
	'hud.cpp',
	'hud_animationinfo.cpp',
	'hud_basechat.cpp',
	'hud_closecaption.cpp',
	'hud_crosshair.cpp',
	'hud_element_helper.cpp',
	'hud_hintdisplay.cpp',
	'hud_msg.cpp',
	'hud_numericdisplay.cpp',
	'hud_pdump.cpp',
	'hud_redraw.cpp',

	# game/shared
	'../shared/igamesystem.cpp',

	# game/client
	'in_camera.cpp',
	'in_joystick.cpp',
	'in_main.cpp',
	'in_steamcontroller.cpp',
	'initializer.cpp',
	'interpolatedvar.cpp',
	'IsNPCProxy.cpp',
	'lampbeamproxy.cpp',
	'lamphaloproxy.cpp',

	# game/shared
	'../shared/mapentities_shared.cpp',

	# game/client
	'mathproxy.cpp',
	'matrixproxy.cpp',
	'menu.cpp',
	'message.cpp',
	'movehelper_client.cpp',

	# game/shared
	'../shared/movevars_shared.cpp',
	'../shared/multiplay_gamerules.cpp',
	'../shared/obstacle_pushaway.cpp',

	# game/client
	'panelmetaclassmgr.cpp',
	'particle_collision.cpp',
	'particle_litsmokeemitter.cpp',

	# game/shared
	'../shared/particle_parse.cpp',
	'../shared/particle_property.cpp',

	# game/client
	'particle_proxies.cpp',
	'particle_simple3d.cpp',
	'particlemgr.cpp',
	'particles_attractor.cpp',
	'particles_ez.cpp',
	'particles_localspace.cpp',
	'particles_new.cpp',
	'particles_simple.cpp',

	# game/shared
	'../shared/particlesystemquery.cpp',

	# game/client
	'perfvisualbenchmark.cpp',
	'physics.cpp',
	'physics_main_client.cpp',

	# game/shared
	'../shared/physics_main_shared.cpp',
	'../shared/physics_saverestore.cpp',
	'../shared/physics_shared.cpp',

	# game/client
	'physpropclientside.cpp',
	'playerandobjectenumerator.cpp',
	'playerspawncache.cpp',

	# game/shared
	'../shared/point_bonusmaps_accessor.cpp',
	'../shared/point_posecontroller.cpp',
	'../shared/precache_register.cpp',
	'../shared/predictableid.cpp',

	# game/client
	'prediction.cpp',

	# game/shared
	'../shared/predictioncopy.cpp',
	'../shared/props_shared.cpp',

	# game/client
	'proxyentity.cpp',
	'ProxyHealth.cpp',
	'proxyplayer.cpp',
	'proxypupil.cpp',
	'ragdoll.cpp',

	# game/shared
	'../shared/ragdoll_shared.cpp',

	# game/client
	'recvproxy.cpp',
	'basepresence.cpp',

	# game/shared
	'../shared/rope_helpers.cpp',
	'../shared/saverestore.cpp',
	'../shared/sceneentity_shared.cpp',

	# game/client
	'ScreenSpaceEffects.cpp',

	# game/shared
	'../shared/sequence_Transitioner.cpp',

	# game/client
	'simple_keys.cpp',

	# game/shared
	'../shared/simtimer.cpp',
	'../shared/SoundEmitterSystem.cpp',
	'../shared/soundenvelope.cpp',

	# public
	'../../public/SoundParametersInternal.cpp',

	# game/client
	'splinepatch.cpp',

	# game/shared
	'../shared/Sprite.cpp',

	# game/client
	'spritemodel.cpp',

	# game/shared
	'../shared/SpriteTrail.cpp',
	'../shared/studio_shared.cpp',

	# game/client
	'steamshare.cpp',
	'studio_stats.cpp',

	# game/shared
	'../shared/takedamageinfo.cpp',
	'../shared/teamplay_gamerules.cpp',
	'../shared/teamplayroundbased_gamerules.cpp',
	'../shared/test_ehandle.cpp',

	# game/client
	'text_message.cpp',
	'texturescrollmaterialproxy.cpp',
	'timematerialproxy.cpp',
	'toggletextureproxy.cpp',

	# game/shared
	'../shared/usercmd.cpp',
	'../shared/usermessages.cpp',
	'../shared/util_shared.cpp',
	'../shared/vehicle_viewblend_shared.cpp',

	# game/client
	'vgui_avatarimage.cpp',
	'vgui_basepanel.cpp',
	'vgui_bitmapbutton.cpp',
	'vgui_bitmapimage.cpp',
	'vgui_bitmappanel.cpp',
	'vgui_schemevisualizer.cpp',
	'vgui_centerstringpanel.cpp',
	'vgui_consolepanel.cpp',
	'vgui_debugoverlaypanel.cpp',
	'vgui_fpspanel.cpp',
	'vgui_game_viewport.cpp',
	'vgui_grid.cpp',
	'vgui_int.cpp',
	'vgui_loadingdiscpanel.cpp',
	'vgui_messagechars.cpp',
	'vgui_netgraphpanel.cpp',
	'vgui_slideshow_display_screen.cpp',
	'view.cpp',
	'view_beams.cpp',
	'view_effects.cpp',
	'view_scene.cpp',
	'viewangleanim.cpp',
	'ViewConeImage.cpp',
	'viewdebug.cpp',
	'viewpostprocess.cpp',
	'viewrender.cpp',

	# game/shared
	'../shared/voice_banmgr.cpp',
	'../shared/voice_status.cpp',

	# game/client
	'warp_overlay.cpp',
	'WaterLODMaterialProxy.cpp',

	# game/shared
	'../shared/weapon_parse.cpp',

	# game/client
	'weapon_selection.cpp',
	'weapons_resource.cpp',
	'WorldDimsProxy.cpp',
	'vgui_video.cpp',
	'vgui_video_player.cpp',

	# game/shared
	'../shared/mp_shareddefs.cpp',

	# game/client
	'c_vote_controller.cpp',

	# public/haptics
	'../../public/haptics/haptic_msgs.cpp',

	# game/shared
	'../shared/secure_command_line.cpp',

	# game/client
	'stdafx.cpp',
	'c_basetempentity.cpp',
	'c_effects.cpp',
	'c_impact_effects.cpp',
	'c_movie_explosion.cpp',
	'c_particle_fire.cpp',
	'c_particle_smokegrenade.cpp',
	'c_prop_vehicle.cpp',
	'c_recipientfilter.cpp',
	'c_smoke_trail.cpp',
	'c_smokestack.cpp',
	'c_steamjet.cpp',
	'c_stickybolt.cpp',
	'c_te.cpp',
	'c_te_armorricochet.cpp',
	'c_te_basebeam.cpp',
	'c_te_beamentpoint.cpp',
	'c_te_beaments.cpp',
	'c_te_beamfollow.cpp',
	'c_te_beamlaser.cpp',
	'c_te_beampoints.cpp',
	'c_te_beamring.cpp',
	'c_te_beamringpoint.cpp',
	'c_te_beamspline.cpp',
	'c_te_bloodsprite.cpp',
	'c_te_bloodstream.cpp',
	'c_te_breakmodel.cpp',
	'c_te_bspdecal.cpp',
	'c_te_bubbles.cpp',
	'c_te_bubbletrail.cpp',
	'c_te_clientprojectile.cpp',
	'c_te_decal.cpp',
	'c_te_dynamiclight.cpp',
	'c_te_effect_dispatch.cpp',
	'c_te_energysplash.cpp',
	'c_te_explosion.cpp',
	'c_te_fizz.cpp',
	'c_te_footprint.cpp',
	'c_te_glassshatter.cpp',
	'c_te_glowsprite.cpp',
	'c_te_impact.cpp',
	'c_te_killplayerattachments.cpp',
	'c_te_largefunnel.cpp',
	'c_te_legacytempents.cpp',
	'c_te_muzzleflash.cpp',
	'c_te_particlesystem.cpp',
	'c_te_physicsprop.cpp',
	'c_te_playerdecal.cpp',
	'c_te_projecteddecal.cpp',
	'c_te_showline.cpp',
	'c_te_smoke.cpp',
	'c_te_sparks.cpp',
	'c_te_sprite.cpp',
	'c_te_spritespray.cpp',
	'c_te_worlddecal.cpp',
	'c_testtraceline.cpp',
	'c_tracer.cpp',
	'fx.cpp',
	'fx_discreetline.cpp',
	'fx_envelope.cpp',
	'fx_line.cpp',
	'fx_sparks.cpp',
	'particlesphererenderer.cpp',
	'smoke_fog_overlay.cpp',

	# game/client/game_controls
	'game_controls/baseviewport.cpp',
	'game_controls/basemodelpanel.cpp',
	'game_controls/basemodel_panel.cpp',
	'game_controls/ClientScoreBoardDialog.cpp',
	'game_controls/commandmenu.cpp',
	'game_controls/intromenu.cpp',
	'game_controls/MapOverview.cpp',
	'game_controls/NavProgress.cpp',
	'game_controls/SpectatorGUI.cpp',
	'game_controls/teammenu.cpp',
	'game_controls/vguitextwindow.cpp',
	'game_controls/IconPanel.cpp',

	# public/tools
	'../../public/tools/bonelist.cpp',

	# game/client
	'entity_client_tools.cpp',
	'toolframework_client.cpp',

	# game/shared/econ
	'../shared/econ/econ_item_view.cpp',
	'../shared/econ/econ_item_interface.cpp',
	'../shared/econ/econ_item_description.cpp',
	'../shared/econ/econ_item_system.cpp',
	'../shared/econ/attribute_manager.cpp',
	'../shared/econ/econ_entity.cpp',
	'../shared/econ/econ_entity_creation.cpp',
	'../shared/econ/econ_item_inventory.cpp',
	'../shared/econ/econ_wearable.cpp',
	'../shared/econ/econ_holidays.cpp',
	'../shared/econ/econ_item.cpp',

	# game/shared
	'../shared/rtime.cpp',
	'../shared/murmurhash3.cpp',

	# game/shared/econ
	'../shared/econ/econ_item_constants.cpp',
	'../shared/econ/econ_item_schema.cpp',
	'../shared/econ/econ_item_schema_sdk.cpp',
	'../shared/econ/econ_item_tools.cpp',
	'../shared/econ/item_selection_criteria.cpp',
	'../shared/econ/econ_dynamic_recipe.cpp',
	'../shared/econ/econ_paintkit.cpp',
	'../shared/econ/localization_provider.cpp',

	# game/client/econ
	'econ/base_loadout_panel.cpp',
	'econ/item_model_panel.cpp',
	'econ/confirm_dialog.cpp',
	'econ/confirm_delete_dialog.cpp',
	'econ/item_style_select_dialog.cpp',
	'econ/econ_controls.cpp',
	'econ/econ_notifications.cpp',

	# game/client/game_controls
	'game_controls/navigationpanel.cpp',

	# game/client/econ/tool_items
	'econ/tool_items/custom_texture_cache.cpp',

	# game/client
	'c_team_objectiveresource.cpp',
	'c_team_train_watcher.cpp',

	# game/client/tf
	'tf/hud_basedeathnotice.cpp',

	# game/client
	'hud_controlpointicons.cpp',
	'hud_voicestatus.cpp',
	'hud_vguiscreencursor.cpp',
	'hud_vote.cpp',

	# game/shared
	'../shared/playerclass_info_parse.cpp',
	'../shared/teamplay_round_timer.cpp',

	# game/client
	'TeamBitmapImage.cpp',
	'voice_menu.cpp',

	# game/shared/tf
	'../shared/tf/tf_item_inventory.cpp',
	'../shared/tf/tf_schema_loadout.cpp',
	'../shared/tf/tf_item_schema_network.cpp',
	'../shared/tf/tf_update_check.cpp',
	'../shared/tf/tf_item_wearable.cpp',
	'../shared/tf/tf_networked_cosmetic.cpp',
	'../shared/tf/tf_item_system.cpp',
	'../shared/tf/tf_attribute_definitions.cpp',
	'../shared/tf/tf_item_schema.cpp',
	'../shared/tf/tf_proto_script_obj_def.cpp',

	# game/client/econ
	'econ/item_selection_panel.cpp',

	# game/client/tf
	'tf/c_tf_glow.cpp',

	# game/shared/tf
	'../shared/tf/baseobject_shared.cpp',

	# game/client/tf
	'tf/tf_autorp.cpp',
	'tf/c_baseobject.cpp',
	'tf/c_entity_bird.cpp',
	'tf/c_entity_currencypack.cpp',
	'tf/c_func_forcefield.cpp',
	'tf/c_func_respawnroom.cpp',
	'tf/c_func_capture_zone.cpp',
	'tf/c_obj_dispenser.cpp',
	'tf/c_obj_sapper.cpp',
	'tf/c_obj_sentrygun.cpp',
	'tf/c_obj_teleporter.cpp',
	'tf/c_tf_stickybolt.cpp',
	'tf/c_tf_death_callingcard.cpp',
	'tf/c_playerattachedmodel.cpp',
	'tf/c_playerrelativemodel.cpp',
	'tf/c_tf_ammo_pack.cpp',
	'tf/c_tf_buff_banner.cpp',
	'tf/c_tf_fx.cpp',
	'tf/c_tf_haptics.cpp',
	'tf/c_tf_objective_resource.cpp',
	'tf/c_tf_player.cpp',
	'tf/c_tf_playerresource.cpp',
	'tf/c_tf_team.cpp',
	'tf/clientmode_tf.cpp',

	# game/shared/tf
	'../shared/tf/entity_capture_flag.cpp',

	# game/shared
	'../shared/multiplayer_animstate.cpp',

	# game/client/tf
	'tf/teammaterialproxy.cpp',
	'tf/tf_demo_support.cpp',

	# game/shared/tf
	'../shared/tf/tf_flame.cpp',

	# game/client/tf
	'tf/tf_fx_blood.cpp',
	'tf/tf_fx_christmaslights.cpp',
	'tf/tf_fx_ejectbrass.cpp',
	'tf/tf_fx_impacts.cpp',
	'tf/tf_fx_explosions.cpp',
	'tf/tf_fx_muzzleflash.cpp',
	'tf/tf_fx_particleeffect.cpp',
	'tf/tf_fx_taunteffects.cpp',

	# game/shared/tf
	'../shared/tf/tf_fx_shared.cpp',
	'../shared/tf/tf_spread_pattern.cpp',

	# game/client/tf
	'tf/tf_fx_tracers.cpp',

	# game/shared/tf
	'../shared/tf/tf_gamemovement.cpp',
	'../shared/tf/tf_gamerules.cpp',
	'../shared/tf/tf_classdata.cpp',

	# game/client/tf
	'tf/tf_hud_account.cpp',
	'tf/tf_hud_alert.cpp',
	'tf/tf_hud_ammostatus.cpp',
	'tf/tf_hud_annotationspanel.cpp',
	'tf/tf_hud_arena_capturepoint.cpp',
	'tf/tf_hud_arena_class_layout.cpp',
	'tf/tf_hud_arena_notification.cpp',
	'tf/tf_hud_arena_player_count.cpp',
	'tf/tf_hud_arena_vs_panel.cpp',
	'tf/tf_hud_arena_winpanel.cpp',
	'tf/tf_hud_bowcharge.cpp',

	# game/shared/tf
	'../shared/tf/entity_bonuspack.cpp',
	'../shared/tf/entity_halloween_pickup.cpp',

	# game/client/tf
	'tf/tf_hud_boss_health.cpp',
	'tf/tf_hud_building_status.cpp',
	'tf/tf_hud_chat.cpp',
	'tf/tf_crosshair_set.cpp',
	'tf/tf_hud_crosshair.cpp',
	'tf/tf_svg_texture.cpp',
	'tf/tf_hud_damageindicator.cpp',
	'tf/tf_hud_demomancharge.cpp',
	'tf/tf_hud_demomanpipes.cpp',
	'tf/tf_hud_deathnotice.cpp',
	'tf/tf_hud_disguise_status.cpp',
	'tf/tf_hud_escort.cpp',
	'tf/tf_hud_flagstatus.cpp',
	'tf/tf_hud_robot_destruction_status.cpp',
	'tf/tf_hud_freezepanel.cpp',
	'tf/tf_hud_inspectpanel.cpp',
	'tf/tf_hud_itemeffectmeter.cpp',
	'tf/tf_hud_mediccallers.cpp',
	'tf/tf_hud_mediccharge.cpp',
	'tf/tf_hud_menu_engy_build.cpp',
	'tf/tf_hud_menu_eureka_teleport.cpp',
	'tf/tf_hud_menu_engy_destroy.cpp',
	'tf/tf_hud_menu_spy_build.cpp',
	'tf/tf_hud_menu_spy_disguise.cpp',
	'tf/tf_hud_menu_taunt_selection.cpp',
	'tf/tf_hud_notification_panel.cpp',
	'tf/tf_hud_objectivestatus.cpp',
	'tf/tf_hud_playerstatus.cpp',
	'tf/tf_hud_pve_winpanel.cpp',
	'tf/tf_hud_sapper_charge.cpp',
	'tf/tf_hud_scope.cpp',
	'tf/tf_hud_stalemate.cpp',
	'tf/tf_hud_tournament.cpp',
	'tf/tf_hud_statpanel.cpp',
	'tf/tf_hud_mann_vs_machine_loss.cpp',
	'tf/tf_hud_mann_vs_machine_stats.cpp',
	'tf/tf_hud_mann_vs_machine_status.cpp',
	'tf/tf_hud_mann_vs_machine_scoreboard.cpp',
	'tf/tf_hud_mann_vs_machine_victory.cpp',
	'tf/tf_hud_disconnect_prompt.cpp',
	'tf/tf_hud_training.cpp',
	'tf/c_tf_gamestats.cpp',
	'tf/tf_hud_mainmenuoverride.cpp',
	'tf/tf_hud_minigame.cpp',
	'tf/tf_hud_saxxycontest.cpp',
	'tf/tf_hud_spectator_extras.cpp',
	'tf/tf_action_slot.cpp',
	'tf/tf_hud_target_id.cpp',
	'tf/tf_hud_teamgoal.cpp',
	'tf/tf_hud_teamgoal_tournament.cpp',
	'tf/tf_hud_teamswitch.cpp',
	'tf/tf_hud_trainingmessage.cpp',
	'tf/tf_hud_training_complete.cpp',
	'tf/tf_hud_waitingforplayers_panel.cpp',
	'tf/tf_hud_weaponselection.cpp',
	'tf/tf_hud_winpanel.cpp',

	# game/client/tf/vgui
	'tf/vgui/tf_imagepanel.cpp',
	'tf/vgui/tf_item_card_panel.cpp',
	'tf/vgui/tf_item_inspection_panel.cpp',
	'tf/vgui/tf_particlepanel.cpp',

	# game/client/tf
	'tf/tf_input_main.cpp',
	'tf/tf_proxyentity.cpp',
	'tf/tf_proxyplayer.cpp',
	'tf/tf_rendertargets.cpp',

	# game/shared/tf
	'../shared/tf/tf_revive.cpp',

	# game/client/tf
	'tf/tf_teamstatus.cpp',
	'tf/tf_time_panel.cpp',
	'tf/tf_tips.cpp',
	'tf/tf_viewrender.cpp',

	# game/shared/tf
	'../shared/tf/tf_mapinfo.cpp',
	'../shared/tf/tf_map_metadata.cpp',

	# game/client/tf
	'tf/c_monster_resource.cpp',
	'tf/c_tf_mvm_boss_progress_user.cpp',
	'tf/c_tf_taunt_prop.cpp',

	# game/shared/tf
	'../shared/tf/tf_halloween_souls_pickup.cpp',
	'../shared/tf/tf_item.cpp',
	'../shared/tf/tf_obj_baseupgrade_shared.cpp',
	'../shared/tf/tf_item_powerup_bottle.cpp',
	'../shared/tf/tf_condition.cpp',
	'../shared/tf/tf_player_shared.cpp',
	'../shared/tf/tf_playeranimstate.cpp',
	'../shared/tf/tf_playerclass_info_parse.cpp',
	'../shared/tf/tf_playerclass_shared.cpp',
	'../shared/tf/tf_point_manager.cpp',

	# game/client/tf
	'tf/tf_prediction.cpp',

	# game/shared/tf
	'../shared/tf/tf_projectile_base.cpp',
	'../shared/tf/tf_projectile_nail.cpp',
	'../shared/tf/tf_projectile_dragons_fury.cpp',
	'../shared/tf/tf_shareddefs.cpp',
	'../shared/tf/tf_usermessages.cpp',
	'../shared/tf/tf_viewmodel.cpp',
	'../shared/tf/tf_generic_bomb.cpp',
	'../shared/tf/tf_pumpkin_bomb.cpp',
	'../shared/tf/tf_item_constants.cpp',

	# game/shared
	'../shared/steamworks_gamestats_sdk.cpp',

	# game/shared/tf
	'../shared/tf/tf_logic_halloween_2014.cpp',
	'../shared/tf/tf_logic_robot_destruction.cpp',
	'../shared/tf/tf_robot_destruction_robot.cpp',
	'../shared/tf/tf_logic_player_destruction.cpp',

	# game/client/tf
	'tf/c_tf_projectile_arrow.cpp',
	'tf/c_tf_projectile_energy_ball.cpp',

	# game/shared/tf
	'../shared/tf/tf_projectile_energy_ring.cpp',

	# game/client/tf
	'tf/c_tf_projectile_flare.cpp',
	'tf/c_tf_projectile_rocket.cpp',
	'tf/c_tf_weapon_builder.cpp',

	# game/shared/tf
	'../shared/tf/tf_dropped_weapon.cpp',
	'../shared/tf/tf_weapon_bat.cpp',
	'../shared/tf/tf_weapon_bonesaw.cpp',
	'../shared/tf/tf_weapon_bottle.cpp',
	'../shared/tf/tf_weapon_buff_item.cpp',
	'../shared/tf/tf_weapon_club.cpp',
	'../shared/tf/tf_weapon_compound_bow.cpp',
	'../shared/tf/tf_weapon_dragons_fury.cpp',
	'../shared/tf/tf_weapon_fireaxe.cpp',
	'../shared/tf/tf_weapon_fists.cpp',
	'../shared/tf/tf_weapon_flamethrower.cpp',
	'../shared/tf/tf_weapon_grapplinghook.cpp',
	'../shared/tf/tf_weapon_grenade_pipebomb.cpp',
	'../shared/tf/tf_weapon_grenadelauncher.cpp',
	'../shared/tf/tf_weapon_invis.cpp',
	'../shared/tf/tf_weapon_jar.cpp',
	'../shared/tf/tf_weapon_jar_gas.cpp',
	'../shared/tf/tf_weapon_knife.cpp',
	'../shared/tf/tf_weapon_laser_pointer.cpp',
	'../shared/tf/tf_weapon_lunchbox.cpp',
	'../shared/tf/tf_weapon_medigun.cpp',
	'../shared/tf/tf_weapon_minigun.cpp',
	'../shared/tf/tf_weapon_parse.cpp',
	'../shared/tf/tf_weapon_schema_data.cpp',
	'../shared/tf/tf_weapon_parachute.cpp',
	'../shared/tf/tf_weapon_particle_cannon.cpp',
	'../shared/tf/tf_weapon_pda.cpp',
	'../shared/tf/tf_weapon_pipebomblauncher.cpp',
	'../shared/tf/tf_weapon_pistol.cpp',
	'../shared/tf/tf_weapon_raygun.cpp',
	'../shared/tf/tf_weapon_revolver.cpp',
	'../shared/tf/tf_weapon_rocketlauncher.cpp',
	'../shared/tf/tf_weapon_shotgun.cpp',
	'../shared/tf/tf_weapon_shovel.cpp',
	'../shared/tf/tf_weapon_slap.cpp',
	'../shared/tf/tf_weapon_smg.cpp',
	'../shared/tf/tf_weapon_sniperrifle.cpp',
	'../shared/tf/tf_weapon_sword.cpp',
	'../shared/tf/tf_weapon_syringegun.cpp',
	'../shared/tf/tf_weapon_throwable.cpp',
	'../shared/tf/tf_weapon_wrench.cpp',
	'../shared/tf/tf_weaponbase.cpp',
	'../shared/tf/tf_weaponbase_grenadeproj.cpp',
	'../shared/tf/tf_weaponbase_merasmus_grenade.cpp',
	'../shared/tf/tf_weaponbase_gun.cpp',
	'../shared/tf/tf_weaponbase_melee.cpp',
	'../shared/tf/tf_weaponbase_rocket.cpp',
	'../shared/tf/tf_weapon_flaregun.cpp',
	'../shared/tf/tf_wearable_weapons.cpp',
	'../shared/tf/tf_wearable_levelable_item.cpp',
	'../shared/tf/tf_weapon_mechanical_arm.cpp',
	'../shared/tf/tf_weapon_rocketpack.cpp',

	# game/shared
	'../shared/ugc_utils.cpp',

	# game/client
	'publish_file_dialog.cpp',

	# game/client/tf
	'tf/published_files.cpp',

	# game/client
	'bsp_utils.cpp',

	# game/client/tf/vgui
	'tf/vgui/backgroundpanel.cpp',
	'tf/vgui/blueprint_panel.cpp',
	'tf/vgui/character_info_panel.cpp',
	'tf/vgui/charinfo_armory_subpanel.cpp',
	'tf/vgui/charinfo_loadout_subpanel.cpp',
	'tf/vgui/class_loadout_panel.cpp',
	'tf/vgui/item_quickswitch.cpp',
	'tf/vgui/loadout_preset_panel.cpp',
	'tf/vgui/tf_matchmaking_dashboard.cpp',
	'tf/vgui/tf_matchmaking_dashboard_explanations.cpp',
	'tf/vgui/tf_matchmaking_dashboard_parent_manager.cpp',
	'tf/vgui/modelimagepanel.cpp',
	'tf/vgui/ObjectControlPanel.cpp',
	'tf/vgui/softline.cpp',
	'tf/vgui/testitem_root.cpp',
	'tf/vgui/testitem_dialog.cpp',
	'tf/vgui/tf_classmenu.cpp',
	'tf/vgui/tf_clientscoreboard.cpp',
	'tf/vgui/tf_controls.cpp',
	'tf/vgui/menus/tf_menu_page.cpp',
	'tf/vgui/menus/tf_native_file_dialog.cpp',
	'tf/vgui/menus/tf_crosshair_preview.cpp',
	'tf/vgui/menus/tf_cvar_controls.cpp',
	'tf/vgui/menus/tf_options_page.cpp',
	'tf/vgui/menus/tf_options_advanced.cpp',
	'tf/vgui/menus/tf_script_options.cpp',
	'tf/vgui/menus/tf_options_tabs.cpp',
	'tf/vgui/menus/tf_options_keyboard.cpp',
	'tf/vgui/menus/tf_options_video.cpp',
	'tf/vgui/menus/tf_spray_import.cpp',
	'tf/vgui/menus/tf_server_browser.cpp',
	'tf/vgui/menus/tf_server_dialogs.cpp',
	'tf/vgui/menus/tf_create_server.cpp',
	'tf/vgui/tf_friends_panel.cpp',
	'tf/vgui/tf_mapinfomenu.cpp',
	'tf/vgui/tf_playermodelpanel.cpp',
	'tf/vgui/tf_intromenu.cpp',
	'tf/vgui/tf_roundinfo.cpp',
	'tf/vgui/tf_spectatorgui.cpp',
	'tf/vgui/tf_playerpanel.cpp',
	'tf/vgui/tf_teammenu.cpp',
	'tf/vgui/tf_arenateammenu.cpp',
	'tf/vgui/tf_statsummary.cpp',
	'tf/vgui/tf_textwindow.cpp',
	'tf/vgui/tf_viewport.cpp',
	'tf/vgui/tf_vgui_video.cpp',
	'tf/vgui/select_player_dialog.cpp',
	'tf/vgui/vgui_critpanel.cpp',
	'tf/vgui/vgui_pda_panel.cpp',
	'tf/vgui/vgui_rootpanel_tf.cpp',
	'tf/vgui/vgui_rotation_slider.cpp',
	'tf/vgui/tf_training_ui.cpp',
	'tf/vgui/tf_mouseforwardingpanel.cpp',
	'tf/vgui/tf_layeredmappanel.cpp',
	'tf/vgui/tf_asyncpanel.cpp',
	'tf/vgui/tf_leaderboardpanel.cpp',
	'tf/vgui/sc_hinticon.cpp',
	'tf/vgui/mute_player_dialog.cpp',

	# game/client/tf/halloween
	'tf/halloween/c_headless_hatman.cpp',
	'tf/halloween/c_eyeball_boss.cpp',
	'tf/halloween/c_merasmus.cpp',
	'tf/halloween/c_merasmus_dancer.cpp',
	'tf/halloween/c_zombie.cpp',

	# game/shared/tf/halloween/eyeball_boss
	'../shared/tf/halloween/eyeball_boss/teleport_vortex.cpp',

	# game/shared/tf/halloween
	'../shared/tf/halloween/tf_weapon_spellbook.cpp',

	# game/client/tf/bot_npc/map_entities
	'tf/bot_npc/map_entities/c_tf_bot_hint_engineer_nest.cpp',

	# game/client/NextBot
	'NextBot/C_NextBot.cpp',

	# game/client/tf/player_vs_environment
	'tf/player_vs_environment/c_tf_base_boss.cpp',
	'tf/player_vs_environment/c_tf_tank_boss.cpp',
	'tf/player_vs_environment/c_tf_upgrades.cpp',

	# game/shared/tf
	'../shared/tf/tf_mann_vs_machine_stats.cpp',
	'../shared/tf/tf_upgrades_shared.cpp',

	# game/client/game_controls
	'game_controls/buymenu.cpp',
	'game_controls/buysubmenu.cpp',
	'game_controls/classmenu.cpp',

	# game/client/tf
	'tf/tf_replay.cpp',
)

# Built without the precompiled header.
client_nopch_sources = files(
	# public/tier0
	'../../public/tier0/memoverride.cpp',

	# common/movieobjects
	'../../common/movieobjects/timeutils.cpp',

	# public
	'../../public/bone_setup.cpp',
	'../../public/posedebugger.cpp',
	'../../public/client_class.cpp',

	# common
	'../../common/compiledcaptionswap.cpp',

	# public
	'../../public/collisionutils.cpp',
	'../../public/crtmemdebug.cpp',
	'../../public/dt_recv.cpp',
	'../../public/dt_utlvector_common.cpp',
	'../../public/dt_utlvector_recv.cpp',
	'../../public/filesystem_helpers.cpp',
	'../../public/interpolatortypes.cpp',

	# game/shared
	'../shared/interval.cpp',

	# common
	'../../common/language.cpp',

	# public
	'../../public/networkvar.cpp',

	# common
	'../../common/randoverride.cpp',
	'../../common/steamid.cpp',

	# public
	'../../public/rope_physics.cpp',
	'../../public/scratchpad3d.cpp',
	'../../public/ScratchPadUtils.cpp',
	'../../public/sentence.cpp',

	# game/shared
	'../shared/sheetsimulator.cpp',

	# public
	'../../public/simple_physics.cpp',
	'../../public/stringregistry.cpp',
	'../../public/studio.cpp',
	'../../public/vallocator.cpp',

	# public/vgui_controls
	'../../public/vgui_controls/vgui_controls.cpp',

	# game/client
	'hud_lcd.cpp',
	'in_mouse.cpp',
	'mumble.cpp',

	# public
	'../../public/renamed_recvtable_compat.cpp',

	# game/client
	'rendertexture.cpp',

	# common
	'../../common/imageutils.cpp',

	# common/ServerBrowser
	'../../common/ServerBrowser/blacklisted_server_manager.cpp',

	# common/GameUI
	'../../common/GameUI/scriptobject.cpp',
	'../../common/GameUI/cvarslider.cpp',

	# game/shared/tf
	'../shared/tf/tf_gamestats_shared.cpp',
)

# Haptics support is Windows only.
if is_windows
	client_sources += files('../../public/haptics/haptic_utils.cpp')
endif

client_inc = [
	freetype_inc,
	include_directories('tf', 'tf/vgui', 'tf/vgui/menus', '../shared/tf', '.', '../../common', '../../public', '../../public/tier0', '../../public/tier1'),
	sdl2_inc,
	proto_inc,
	protobuf_inc,
	include_directories('../shared', 'game_controls', '../shared/econ', 'econ'),
	include_directories('../../thirdparty'),
]

client_args = [
	'-DDLLNAME=client',
	'-DREPLAY_ENABLED',
	'-DNO_STRING_T',
	'-DCLIENT_DLL',
	'-DVECTOR',
	'-DVERSION_SAFE_STEAM_API_INTERFACES',
	'-DPROTECTED_THINGS_ENABLE',
	'-Dstrncpy=use_Q_strncpy_instead',
	'-D_snprintf=use_Q_snprintf_instead',
	'-DINCLUDED_STEAM2_USERID_STRUCTS',
	'-DUSES_ECON_ITEMS',
	'-DGLOWS_ENABLE',
	'-DUSE_DYNAMIC_ASSET_LOADING',
	'-DVOTING_ENABLED',
	'-DNEXT_BOT',
	'-DTF_CLIENT_DLL',
	'-DDISABLE_GC_CONNECTION',
	'-DDISABLE_IN_SOURCESDK',
	'-DINVENTORY_VIA_WEBAPI',
] + post_define_args

# Linux replays render to WebM. VPC left Windows on the engine's QuickTime recorder.
if not is_windows
	client_args += '-DUSE_WEBM_FOR_REPLAY'
endif

# These sources are built without the precompiled header. Meson can only
# set that per target, so they go into a static library linked in whole.
client_nopch_lib = static_library('client_nopch', client_nopch_sources, proto_headers,
	include_directories: client_inc,
	cpp_args: client_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
)

# protoc's generated sources include their own header from beside them, where it
# isn't a system header, so their warnings are silenced here instead
client_proto_lib = static_library('client_proto', proto_sources, proto_headers,
	include_directories: client_inc,
	cpp_args: client_args + no_suggest_override_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
)

# C, so it's built without the client's precompiled header and string function guards
nanosvg_lib = static_library('nanosvg', '../../thirdparty/nanosvg/nanosvg.c',
	gnu_symbol_visibility: 'hidden',
)

client_module = shared_module('client', client_sources, proto_headers,
	cpp_pch: 'pch/client_pch.h',
	include_directories: client_inc,
	cpp_args: client_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
	link_whole: [client_nopch_lib, client_proto_lib],
	link_with: nanosvg_lib,
	# Order matters: tier0 must precede tier1, whose pathmatch.cpp
	# also defines the filesystem wrappers that tier0 exports.
	dependencies: [
		rt_dep,
		z_dep,
		tier0_dep,
		tier1_dep,
		vstdlib_dep,
		prebuilt['replay_common'],
		protobuf_dep,
		prebuilt['bitmap'],
		prebuilt['choreoobjects'],
		prebuilt['dmxloader'],
		mathlib_dep,
		matsys_controls_dep,
		prebuilt['particles'],
		prebuilt['tier2'],
		prebuilt['tier3'],
		vgui_controls_dep,
		prebuilt['vtf'],
		steam_api_dep,
		prebuilt['jpeglib'],
		prebuilt['libspng'],
		dbus_dep,
	],
	link_args: shlib_link_args,
	link_depends: [version_script, tier1_lib, mathlib_lib, vgui_controls_lib, matsys_controls_lib],
	name_prefix: '',
	install: true,
	install_dir: mod_bin_dir,
)
