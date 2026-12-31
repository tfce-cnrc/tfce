# server.so / server.dll: the game server DLL.

# Embed the VScript sources as C arrays.
python = find_program('python3')
nut_headers = []
foreach nut : ['vscript_server', 'spawn_helper']
	nut_headers += custom_target(nut + '_nut.h',
		input: nut + '.nut',
		output: nut + '_nut.h',
		command: [python, src_root / 'devtools' / 'bin' / 'texttoarray.py', '@INPUT@', 'g_Script_' + nut],
		capture: true,
	)
endforeach

server_sources = files(
	# game/server
	'gamedll_replay.cpp',

	# game/shared
	'../shared/replay_gamestats_shared.cpp',
	'../shared/activitylist.cpp',

	# game/server
	'ai_activity.cpp',
	'ai_baseactor.cpp',
	'ai_basehumanoid.cpp',
	'ai_basenpc.cpp',
	'ai_basenpc_flyer.cpp',
	'ai_basenpc_flyer_new.cpp',
	'ai_basenpc_movement.cpp',
	'ai_basenpc_physicsflyer.cpp',
	'ai_basenpc_schedule.cpp',
	'ai_basenpc_squad.cpp',
	'ai_behavior.cpp',
	'ai_behavior_assault.cpp',
	'ai_behavior_fear.cpp',
	'ai_behavior_follow.cpp',
	'ai_behavior_lead.cpp',
	'ai_behavior_rappel.cpp',
	'ai_behavior_standoff.cpp',
	'ai_blended_movement.cpp',
	'ai_condition.cpp',
	'AI_Criteria.cpp',
	'ai_default.cpp',
	'ai_dynamiclink.cpp',
	'ai_event.cpp',
	'ai_goalentity.cpp',
	'ai_hint.cpp',
	'ai_hull.cpp',
	'ai_initutils.cpp',
	'AI_Interest_Target.cpp',
	'ai_link.cpp',
	'ai_localnavigator.cpp',
	'ai_looktarget.cpp',
	'ai_memory.cpp',
	'ai_motor.cpp',
	'ai_moveprobe.cpp',
	'ai_moveshoot.cpp',
	'ai_movesolver.cpp',
	'ai_namespaces.cpp',
	'ai_navigator.cpp',
	'ai_network.cpp',
	'ai_networkmanager.cpp',
	'ai_node.cpp',
	'ai_pathfinder.cpp',
	'ai_planesolver.cpp',
	'ai_playerally.cpp',
	'AI_ResponseSystem.cpp',
	'ai_route.cpp',
	'ai_saverestore.cpp',
	'ai_schedule.cpp',
	'ai_scriptconditions.cpp',
	'ai_senses.cpp',
	'ai_sentence.cpp',
	'ai_speech.cpp',
	'ai_speechfilter.cpp',
	'ai_squad.cpp',
	'ai_squadslot.cpp',
	'ai_tacticalservices.cpp',
	'ai_task.cpp',
	'ai_trackpather.cpp',
	'ai_utils.cpp',
	'ai_waypoint.cpp',

	# game/shared
	'../shared/ammodef.cpp',
	'../shared/animation.cpp',
	'../shared/base_playeranimstate.cpp',

	# game/server
	'base_transmit_proxy.cpp',
	'baseanimating.cpp',
	'BaseAnimatingOverlay.cpp',
	'basecombatcharacter.cpp',

	# game/shared
	'../shared/basecombatcharacter_shared.cpp',

	# game/server
	'basecombatweapon.cpp',

	# game/shared
	'../shared/basecombatweapon_shared.cpp',

	# game/server
	'baseentity.cpp',

	# game/shared
	'../shared/baseentity_shared.cpp',

	# game/server
	'baseflex.cpp',

	# game/shared
	'../shared/basegrenade_shared.cpp',

	# game/server
	'basemultiplayerplayer.cpp',

	# game/shared
	'../shared/baseparticleentity.cpp',
	'../shared/baseplayer_shared.cpp',
	'../shared/baseprojectile.cpp',

	# game/server
	'baseviewmodel.cpp',

	# game/shared
	'../shared/baseviewmodel_shared.cpp',
	'../shared/beam_shared.cpp',

	# game/server
	'bitstring.cpp',
	'bmodels.cpp',
	'buttons.cpp',
	'cbase.cpp',
	'client.cpp',

	# game/shared
	'../shared/collisionproperty.cpp',

	# game/server
	'colorcorrection.cpp',
	'colorcorrectionvolume.cpp',
	'CommentarySystem.cpp',
	'controlentities.cpp',
	'cplane.cpp',
	'CRagdollMagnet.cpp',
	'damagemodifier.cpp',

	# game/shared
	'../shared/death_pose.cpp',
	'../shared/debugoverlay_shared.cpp',
	'../shared/decals.cpp',

	# game/server
	'doors.cpp',
	'dynamiclight.cpp',

	# game/shared
	'../shared/effect_dispatch_data.cpp',

	# game/server
	'effects.cpp',
	'EffectsServer.cpp',

	# game/shared
	'../shared/ehandle.cpp',

	# game/server
	'entityblocker.cpp',
	'EntityDissolve.cpp',
	'EntityFlame.cpp',
	'entitylist.cpp',

	# game/shared
	'../shared/entitylist_base.cpp',

	# game/server
	'EntityParticleTrail.cpp',

	# game/shared
	'../shared/EntityParticleTrail_Shared.cpp',

	# game/server
	'env_debughistory.cpp',

	# game/shared
	'../shared/env_detail_controller.cpp',

	# game/server
	'env_effectsscript.cpp',
	'env_entity_maker.cpp',
	'env_particlescript.cpp',
	'env_player_surface_trigger.cpp',
	'env_projectedtexture.cpp',
	'env_screenoverlay.cpp',
	'env_texturetoggle.cpp',
	'env_tonemap_controller.cpp',

	# game/shared
	'../shared/env_wind_shared.cpp',

	# game/server
	'env_zoom.cpp',
	'EnvBeam.cpp',
	'EnvFade.cpp',
	'EnvHudHint.cpp',
	'EnvLaser.cpp',
	'EnvMessage.cpp',
	'envmicrophone.cpp',
	'EnvShake.cpp',
	'EnvSpark.cpp',

	# game/shared
	'../shared/eventlist.cpp',

	# game/server
	'EventLog.cpp',
	'explode.cpp',
	'filters.cpp',
	'fire.cpp',
	'fire_smoke.cpp',
	'fish.cpp',
	'fogcontroller.cpp',
	'fourwheelvehiclephysics.cpp',
	'func_areaportal.cpp',
	'func_areaportalbase.cpp',
	'func_areaportalwindow.cpp',
	'func_break.cpp',
	'func_breakablesurf.cpp',
	'func_dust.cpp',

	# game/shared
	'../shared/func_ladder.cpp',

	# game/server
	'func_ladder_endpoint.cpp',
	'func_lod.cpp',
	'func_movelinear.cpp',
	'func_occluder.cpp',
	'func_reflective_glass.cpp',
	'func_smokevolume.cpp',
	'game.cpp',
	'game_ui.cpp',
	'gameinterface.cpp',

	# game/shared
	'../shared/gamemovement.cpp',
	'../shared/gamerules.cpp',
	'../shared/gamerules_register.cpp',
	'../shared/GameStats.cpp',
	'../shared/gamestringpool.cpp',

	# game/server
	'gametrace_dll.cpp',

	# game/shared
	'../shared/gamevars_shared.cpp',

	# game/server
	'gameweaponmanager.cpp',
	'genericactor.cpp',
	'genericmonster.cpp',
	'gib.cpp',
	'globals.cpp',
	'globalstate.cpp',
	'guntarget.cpp',
	'h_ai.cpp',
	'hierarchy.cpp',
	'hltvdirector.cpp',

	# game/shared
	'../shared/hintmessage.cpp',
	'../shared/hintsystem.cpp',
	'../shared/igamesystem.cpp',

	# game/server
	'info_camera_link.cpp',
	'info_overlay_accessor.cpp',
	'intermission.cpp',
	'item_world.cpp',
	'lightglow.cpp',
	'lights.cpp',
	'logic_measure_movement.cpp',
	'logic_navigation.cpp',
	'logicauto.cpp',
	'logicentities.cpp',
	'logicrelay.cpp',
	'mapentities.cpp',

	# game/shared
	'../shared/mapentities_shared.cpp',

	# game/server
	'maprules.cpp',
	'MaterialModifyControl.cpp',
	'message_entity.cpp',
	'modelentities.cpp',

	# game/shared
	'../shared/ModelSoundsCache.cpp',

	# game/server
	'movehelper_server.cpp',
	'movement.cpp',

	# game/shared
	'../shared/movevars_shared.cpp',
	'../shared/multiplay_gamerules.cpp',

	# game/server
	'ndebugoverlay.cpp',
	'npc_vehicledriver.cpp',

	# game/shared
	'../shared/obstacle_pushaway.cpp',

	# game/server
	'particle_light.cpp',

	# game/shared
	'../shared/particle_parse.cpp',

	# game/server
	'particle_system.cpp',

	# game/shared
	'../shared/particlesystemquery.cpp',

	# game/server
	'pathcorner.cpp',
	'pathtrack.cpp',
	'phys_controller.cpp',
	'physconstraint.cpp',
	'physics.cpp',
	'physics_bone_follower.cpp',
	'physics_cannister.cpp',
	'physics_fx.cpp',
	'physics_impact_damage.cpp',
	'physics_main.cpp',

	# game/shared
	'../shared/physics_main_shared.cpp',

	# game/server
	'physics_npc_solver.cpp',
	'physics_prop_ragdoll.cpp',

	# game/shared
	'../shared/physics_saverestore.cpp',
	'../shared/physics_shared.cpp',

	# game/server
	'physobj.cpp',
	'player.cpp',
	'player_command.cpp',
	'player_lagcompensation.cpp',
	'player_pickup.cpp',
	'player_resource.cpp',
	'playerinfomanager.cpp',
	'playerlocaldata.cpp',
	'plugin_check.cpp',

	# game/shared
	'../shared/point_bonusmaps_accessor.cpp',

	# game/server
	'point_camera.cpp',
	'point_devshot_camera.cpp',
	'point_playermoveconstraint.cpp',

	# game/shared
	'../shared/point_posecontroller.cpp',

	# game/server
	'point_spotlight.cpp',
	'point_template.cpp',
	'pointanglesensor.cpp',
	'PointAngularVelocitySensor.cpp',
	'pointhurt.cpp',
	'pointteleport.cpp',

	# game/shared
	'../shared/precache_register.cpp',
	'../shared/predictableid.cpp',

	# game/server
	'props.cpp',

	# game/shared
	'../shared/props_shared.cpp',
	'../shared/querycache.cpp',

	# game/server
	'ragdoll_manager.cpp',

	# game/shared
	'../shared/ragdoll_shared.cpp',

	# game/server
	'RagdollBoogie.cpp',
	'recipientfilter.cpp',
	'rope.cpp',

	# game/shared
	'../shared/rope_helpers.cpp',
	'../shared/saverestore.cpp',

	# game/server
	'saverestore_gamedll.cpp',

	# game/shared
	'../shared/SceneCache.cpp',

	# game/server
	'sceneentity.cpp',

	# game/shared
	'../shared/sceneentity_shared.cpp',

	# game/server
	'scripted.cpp',
	'sendproxy.cpp',

	# game/shared
	'../shared/sequence_Transitioner.cpp',

	# game/server
	'serverbenchmark_base.cpp',
	'ServerNetworkProperty.cpp',
	'shadowcontrol.cpp',

	# game/shared
	'../shared/simtimer.cpp',

	# game/server
	'SkyCamera.cpp',
	'skyboxswapper.cpp',
	'slideshow_display.cpp',
	'sound.cpp',

	# game/shared
	'../shared/SoundEmitterSystem.cpp',

	# game/server
	'soundent.cpp',

	# game/shared
	'../shared/soundenvelope.cpp',

	# public
	'../../public/SoundParametersInternal.cpp',

	# game/server
	'soundscape.cpp',
	'soundscape_system.cpp',
	'spotlightend.cpp',

	# game/shared
	'../shared/Sprite.cpp',

	# game/server
	'sprite_perfmonitor.cpp',

	# game/shared
	'../shared/studio_shared.cpp',

	# game/server
	'subs.cpp',
	'sun.cpp',
	'tactical_mission.cpp',

	# game/shared
	'../shared/takedamageinfo.cpp',

	# game/server
	'tanktrain.cpp',
	'team.cpp',

	# game/shared
	'../shared/teamplay_gamerules.cpp',

	# game/server
	'TemplateEntities.cpp',
	'tempmonster.cpp',
	'tesla.cpp',

	# game/shared
	'../shared/test_ehandle.cpp',

	# game/server
	'test_proxytoggle.cpp',
	'test_stressentities.cpp',
	'testfunctions.cpp',
	'testtraceline.cpp',
	'textstatsmgr.cpp',
	'timedeventmgr.cpp',
	'trains.cpp',
	'triggers.cpp',

	# game/shared
	'../shared/usercmd.cpp',

	# game/server
	'util.cpp',

	# game/shared
	'../shared/util_shared.cpp',

	# game/server
	'variant_t.cpp',
	'vehicle_base.cpp',
	'vehicle_baseserver.cpp',

	# game/shared
	'../shared/vehicle_viewblend_shared.cpp',

	# game/server
	'vguiscreen.cpp',
	'vscript_server.cpp',

	# game/shared
	'../shared/vscript_shared.cpp',

	# game/server
	'point_worldtext.cpp',
	'player_voice_listener.cpp',
	'logic_eventlistener.cpp',

	# game/shared
	'../shared/voice_gamemgr.cpp',

	# game/server
	'waterbullet.cpp',
	'WaterLODControl.cpp',
	'wcedit.cpp',

	# game/shared
	'../shared/weapon_parse.cpp',

	# game/server
	'weight_button.cpp',
	'world.cpp',

	# game/shared
	'../shared/mp_shareddefs.cpp',

	# game/server
	'vote_controller.cpp',

	# public/haptics
	'../../public/haptics/haptic_msgs.cpp',

	# game/server
	'netpropmanager.cpp',
	'stdafx.cpp',
	'basetempentity.cpp',
	'event_tempentity_tester.cpp',
	'movie_explosion.cpp',
	'particle_fire.cpp',
	'particle_smokegrenade.cpp',
	'plasma.cpp',
	'smokestack.cpp',
	'smoke_trail.cpp',

	# game/shared
	'../shared/SpriteTrail.cpp',

	# game/server
	'steamjet.cpp',
	'te.cpp',
	'te_armorricochet.cpp',
	'te_basebeam.cpp',
	'te_beamentpoint.cpp',
	'te_beaments.cpp',
	'te_beamfollow.cpp',
	'te_beamlaser.cpp',
	'te_beampoints.cpp',
	'te_beamring.cpp',
	'te_beamringpoint.cpp',
	'te_beamspline.cpp',
	'te_bloodsprite.cpp',
	'te_bloodstream.cpp',
	'te_breakmodel.cpp',
	'te_bspdecal.cpp',
	'te_bubbles.cpp',
	'te_bubbletrail.cpp',
	'te_clientprojectile.cpp',
	'te_decal.cpp',
	'te_dynamiclight.cpp',
	'te_effect_dispatch.cpp',
	'te_energysplash.cpp',
	'te_explosion.cpp',
	'te_fizz.cpp',
	'te_footprintdecal.cpp',
	'te_glassshatter.cpp',
	'te_glowsprite.cpp',
	'te_impact.cpp',
	'te_killplayerattachments.cpp',
	'te_largefunnel.cpp',
	'te_muzzleflash.cpp',
	'te_particlesystem.cpp',
	'te_physicsprop.cpp',
	'te_playerdecal.cpp',
	'te_projecteddecal.cpp',
	'te_showline.cpp',
	'te_smoke.cpp',
	'te_sparks.cpp',
	'te_sprite.cpp',
	'te_spritespray.cpp',
	'te_worlddecal.cpp',

	# game/shared
	'../shared/usermessages.cpp',

	# game/server
	'entity_tools_server.cpp',
	'toolframework_server.cpp',

	# game/shared/econ
	'../shared/econ/econ_item_view.cpp',
	'../shared/econ/econ_item_interface.cpp',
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

	# game/server
	'nav_area.cpp',
	'nav_colors.cpp',
	'nav_edit.cpp',
	'nav_entities.cpp',
	'nav_file.cpp',
	'nav_generate.cpp',
	'nav_ladder.cpp',
	'nav_merge.cpp',
	'nav_mesh.cpp',
	'nav_mesh_factory.cpp',
	'nav_node.cpp',
	'nav_simplify.cpp',
	'ai_relationship.cpp',
	'basegrenade_concussion.cpp',
	'basegrenade_contact.cpp',
	'basegrenade_timed.cpp',
	'grenadethrown.cpp',
	'monstermaker.cpp',

	# game/shared
	'../shared/playerclass_info_parse.cpp',

	# game/server
	'team_control_point.cpp',
	'team_control_point_master.cpp',
	'team_control_point_round.cpp',
	'team_objectiveresource.cpp',
	'team_train_watcher.cpp',

	# game/shared
	'../shared/teamplay_round_timer.cpp',
	'../shared/teamplayroundbased_gamerules.cpp',

	# game/server
	'trigger_area_capture.cpp',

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

	# game/shared
	'../shared/ugc_utils.cpp',

	# game/server/tf
	'tf/maps_workshop.cpp',

	# game/shared/tf
	'../shared/tf/trigger_catapult_shared.cpp',

	# game/server/tf
	'tf/tf_glow.cpp',
	'tf/trigger_catapult.cpp',
	'tf/tf_logic_on_holiday.cpp',

	# game/shared/tf
	'../shared/tf/baseobject_shared.cpp',

	# game/server/tf
	'tf/entity_ammopack.cpp',
	'tf/entity_rune.cpp',
	'tf/entity_armor.cpp',
	'tf/entity_bird.cpp',
	'tf/entity_soldier_statue.cpp',

	# game/shared/tf
	'../shared/tf/entity_bonuspack.cpp',
	'../shared/tf/entity_halloween_pickup.cpp',

	# game/server/tf
	'tf/entity_currencypack.cpp',

	# game/shared/tf
	'../shared/tf/entity_capture_flag.cpp',

	# game/server/tf
	'tf/entity_forcerespawn.cpp',
	'tf/entity_game_text_tf.cpp',
	'tf/entity_healthkit.cpp',
	'tf/entity_intermission.cpp',
	'tf/entity_roundwin.cpp',
	'tf/entity_training_annotations.cpp',
	'tf/entity_tfstart.cpp',
	'tf/func_capture_zone.cpp',
	'tf/func_changeclass.cpp',
	'tf/func_forcefield.cpp',
	'tf/func_croc.cpp',
	'tf/func_no_build.cpp',
	'tf/func_suggested_build.cpp',
	'tf/func_nogrenades.cpp',
	'tf/func_achievement.cpp',
	'tf/func_powerupvolume.cpp',
	'tf/func_regenerate.cpp',
	'tf/func_respawnroom.cpp',
	'tf/func_respawnflag.cpp',
	'tf/func_flag_alert.cpp',

	# game/shared
	'../shared/multiplayer_animstate.cpp',

	# game/server/tf
	'tf/te_tfblood.cpp',
	'tf/tf_ammo_pack.cpp',
	'tf/tf_autobalance.cpp',
	'tf/tf_bot_temp.cpp',
	'tf/tf_client.cpp',
	'tf/tf_extra_map_entity.cpp',
	'tf/tf_eventlog.cpp',
	'tf/tf_filters.cpp',

	# game/shared/tf
	'../shared/tf/tf_flame.cpp',

	# game/server/tf
	'tf/tf_fx.cpp',

	# game/shared/tf
	'../shared/tf/tf_fx_shared.cpp',
	'../shared/tf/tf_spread_pattern.cpp',

	# game/server/tf
	'tf/tf_gameinterface.cpp',

	# game/shared/tf
	'../shared/tf/tf_gamemovement.cpp',
	'../shared/tf/tf_gamerules.cpp',
	'../shared/tf/tf_classdata.cpp',

	# game/server/tf
	'tf/tf_gamestats.cpp',
	'tf/tf_hltvdirector.cpp',
	'tf/tf_loadout_commands.cpp',

	# game/shared/tf
	'../shared/tf/tf_mapinfo.cpp',
	'../shared/tf/tf_map_metadata.cpp',
	'../shared/tf/tf_item.cpp',

	# game/server/tf
	'tf/tf_obj.cpp',

	# game/shared/tf
	'../shared/tf/tf_obj_baseupgrade_shared.cpp',
	'../shared/tf/tf_item_powerup_bottle.cpp',

	# game/server/tf
	'tf/tf_obj_catapult.cpp',
	'tf/tf_obj_dispenser.cpp',
	'tf/tf_obj_sapper.cpp',
	'tf/tf_obj_sentrygun.cpp',
	'tf/tf_obj_spy_trap.cpp',
	'tf/tf_obj_teleporter.cpp',
	'tf/tf_objective_resource.cpp',
	'tf/tf_player.cpp',
	'tf/tf_player_resource.cpp',

	# game/shared/tf
	'../shared/tf/tf_condition.cpp',
	'../shared/tf/tf_player_shared.cpp',
	'../shared/tf/tf_playeranimstate.cpp',

	# game/server/tf
	'tf/tf_playerclass.cpp',

	# game/shared/tf
	'../shared/tf/tf_playerclass_info_parse.cpp',
	'../shared/tf/tf_playerclass_shared.cpp',

	# game/server/tf
	'tf/tf_playermove.cpp',
	'tf/tf_powerup.cpp',

	# game/shared/tf
	'../shared/tf/tf_halloween_souls_pickup.cpp',
	'../shared/tf/tf_point_manager.cpp',
	'../shared/tf/tf_projectile_base.cpp',
	'../shared/tf/tf_projectile_nail.cpp',
	'../shared/tf/tf_projectile_dragons_fury.cpp',

	# game/server/tf
	'tf/tf_projectile_rocket.cpp',
	'tf/serverbenchmark_tf.cpp',

	# game/shared/tf
	'../shared/tf/tf_shareddefs.cpp',

	# game/server/tf
	'tf/tf_tactical_mission.cpp',
	'tf/tf_team.cpp',
	'tf/tf_triggers.cpp',
	'tf/tf_entity_spawner.cpp',
	'tf/tf_taunt_prop.cpp',
	'tf/tf_props.cpp',

	# game/shared/tf
	'../shared/tf/tf_generic_bomb.cpp',
	'../shared/tf/tf_pumpkin_bomb.cpp',
	'../shared/tf/tf_target_dummy.cpp',

	# game/server/tf
	'tf/tf_pushentity.cpp',

	# game/shared/tf
	'../shared/tf/tf_usermessages.cpp',
	'../shared/tf/tf_viewmodel.cpp',

	# game/shared
	'../shared/steamworks_gamestats_sdk.cpp',

	# game/shared/tf
	'../shared/tf/tf_gamestats_shared.cpp',
	'../shared/tf/tf_revive.cpp',
	'../shared/tf/tf_wheel_of_doom.cpp',
	'../shared/tf/tf_item_constants.cpp',
	'../shared/tf/tf_logic_halloween_2014.cpp',
	'../shared/tf/tf_logic_robot_destruction.cpp',
	'../shared/tf/tf_robot_destruction_robot.cpp',
	'../shared/tf/tf_logic_player_destruction.cpp',
	'../shared/tf/tf_dropped_weapon.cpp',
	'../shared/tf/tf_weapon_bat.cpp',
	'../shared/tf/tf_weapon_bonesaw.cpp',
	'../shared/tf/tf_weapon_bottle.cpp',
	'../shared/tf/tf_weapon_buff_item.cpp',

	# game/server/tf
	'tf/tf_weapon_builder.cpp',

	# game/shared/tf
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
	'../shared/tf/tf_weapon_parachute.cpp',
	'../shared/tf/tf_weapon_parse.cpp',
	'../shared/tf/tf_weapon_schema_data.cpp',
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

	# game/server/tf
	'tf/tf_projectile_flare.cpp',
	'tf/tf_projectile_arrow.cpp',
	'tf/tf_projectile_energy_ball.cpp',

	# game/shared/tf
	'../shared/tf/tf_projectile_energy_ring.cpp',
	'../shared/tf/tf_wearable_weapons.cpp',
	'../shared/tf/tf_wearable_levelable_item.cpp',
	'../shared/tf/tf_weapon_mechanical_arm.cpp',
	'../shared/tf/tf_weapon_rocketpack.cpp',

	# game/server/tf/bot/behavior
	'tf/bot/behavior/tf_bot_behavior.cpp',
	'tf/bot/behavior/tf_bot_tactical_monitor.cpp',
	'tf/bot/behavior/tf_bot_scenario_monitor.cpp',
	'tf/bot/behavior/tf_bot_attack.cpp',
	'tf/bot/behavior/tf_bot_seek_and_destroy.cpp',
	'tf/bot/behavior/tf_bot_retreat_to_cover.cpp',
	'tf/bot/behavior/tf_bot_melee_attack.cpp',
	'tf/bot/behavior/tf_bot_approach_object.cpp',
	'tf/bot/behavior/tf_bot_get_health.cpp',
	'tf/bot/behavior/tf_bot_get_ammo.cpp',
	'tf/bot/behavior/tf_bot_dead.cpp',
	'tf/bot/behavior/tf_bot_move_to_vantage_point.cpp',
	'tf/bot/behavior/tf_bot_taunt.cpp',
	'tf/bot/behavior/tf_bot_use_teleporter.cpp',
	'tf/bot/behavior/tf_bot_destroy_enemy_sentry.cpp',
	'tf/bot/behavior/tf_bot_escort.cpp',
	'tf/bot/behavior/tf_bot_use_item.cpp',
	'tf/bot/behavior/tf_bot_mvm_deploy_bomb.cpp',

	# game/server/tf/bot/behavior/scenario/capture_point
	'tf/bot/behavior/scenario/capture_point/tf_bot_capture_point.cpp',
	'tf/bot/behavior/scenario/capture_point/tf_bot_defend_point.cpp',
	'tf/bot/behavior/scenario/capture_point/tf_bot_defend_point_block_capture.cpp',

	# game/server/tf/bot/behavior/scenario/payload
	'tf/bot/behavior/scenario/payload/tf_bot_payload_push.cpp',
	'tf/bot/behavior/scenario/payload/tf_bot_payload_block.cpp',
	'tf/bot/behavior/scenario/payload/tf_bot_payload_guard.cpp',

	# game/server/tf/bot/behavior/scenario/capture_the_flag
	'tf/bot/behavior/scenario/capture_the_flag/tf_bot_fetch_flag.cpp',
	'tf/bot/behavior/scenario/capture_the_flag/tf_bot_deliver_flag.cpp',
	'tf/bot/behavior/scenario/capture_the_flag/tf_bot_escort_flag_carrier.cpp',
	'tf/bot/behavior/scenario/capture_the_flag/tf_bot_attack_flag_defenders.cpp',

	# game/server/tf/bot/behavior/engineer/mvm_engineer
	'tf/bot/behavior/engineer/mvm_engineer/tf_bot_mvm_engineer_idle.cpp',
	'tf/bot/behavior/engineer/mvm_engineer/tf_bot_mvm_engineer_build_sentry.cpp',
	'tf/bot/behavior/engineer/mvm_engineer/tf_bot_mvm_engineer_build_teleporter.cpp',
	'tf/bot/behavior/engineer/mvm_engineer/tf_bot_mvm_engineer_teleport_spawn.cpp',

	# game/server/tf/bot/behavior/engineer
	'tf/bot/behavior/engineer/tf_bot_engineer_build.cpp',
	'tf/bot/behavior/engineer/tf_bot_engineer_move_to_build.cpp',
	'tf/bot/behavior/engineer/tf_bot_engineer_build_teleport_entrance.cpp',
	'tf/bot/behavior/engineer/tf_bot_engineer_build_teleport_exit.cpp',
	'tf/bot/behavior/engineer/tf_bot_engineer_build_sentrygun.cpp',
	'tf/bot/behavior/engineer/tf_bot_engineer_build_dispenser.cpp',
	'tf/bot/behavior/engineer/tf_bot_engineer_building.cpp',

	# game/server/tf/bot/behavior/medic
	'tf/bot/behavior/medic/tf_bot_medic_heal.cpp',
	'tf/bot/behavior/medic/tf_bot_medic_retreat.cpp',

	# game/server/tf/bot/behavior/sniper
	'tf/bot/behavior/sniper/tf_bot_sniper_attack.cpp',
	'tf/bot/behavior/sniper/tf_bot_sniper_lurk.cpp',

	# game/server/tf/bot/behavior/spy
	'tf/bot/behavior/spy/tf_bot_spy_infiltrate.cpp',
	'tf/bot/behavior/spy/tf_bot_spy_backstab.cpp',
	'tf/bot/behavior/spy/tf_bot_spy_sap.cpp',
	'tf/bot/behavior/spy/tf_bot_spy_escape.cpp',
	'tf/bot/behavior/spy/tf_bot_spy_attack.cpp',
	'tf/bot/behavior/spy/tf_bot_spy_leave_spawn_room.cpp',
	'tf/bot/behavior/spy/tf_bot_spy_lurk.cpp',
	'tf/bot/behavior/spy/tf_bot_spy_hide.cpp',

	# game/server/tf/bot/behavior/demoman
	'tf/bot/behavior/demoman/tf_bot_prepare_stickybomb_trap.cpp',
	'tf/bot/behavior/demoman/tf_bot_stickybomb_sentrygun.cpp',

	# game/server/tf/bot/behavior/nav_entities
	'tf/bot/behavior/nav_entities/tf_bot_nav_ent_move_to.cpp',
	'tf/bot/behavior/nav_entities/tf_bot_nav_ent_wait.cpp',
	'tf/bot/behavior/nav_entities/tf_bot_nav_ent_destroy_entity.cpp',

	# game/server/tf/bot/behavior/training
	'tf/bot/behavior/training/tf_bot_training.cpp',

	# game/server/tf/bot/behavior/missions
	'tf/bot/behavior/missions/tf_bot_mission_destroy_sentries.cpp',
	'tf/bot/behavior/missions/tf_bot_mission_reprogrammed.cpp',
	'tf/bot/behavior/missions/tf_bot_mission_suicide_bomber.cpp',

	# game/server/tf/bot/behavior/squad
	'tf/bot/behavior/squad/tf_bot_escort_squad_leader.cpp',

	# game/server/tf/bot/map_entities
	'tf/bot/map_entities/tf_bot_generator.cpp',
	'tf/bot/map_entities/tf_bot_proxy.cpp',
	'tf/bot/map_entities/tf_bot_hint_engineer_nest.cpp',
	'tf/bot/map_entities/tf_bot_hint_sentrygun.cpp',
	'tf/bot/map_entities/tf_bot_hint_teleporter_exit.cpp',
	'tf/bot/map_entities/tf_bot_hint_entity.cpp',
	'tf/bot/map_entities/tf_bot_roster.cpp',
	'tf/bot/map_entities/tf_bot_hint.cpp',
	'tf/bot/map_entities/tf_spawner.cpp',

	# game/server/tf/bot
	'tf/bot/tf_bot.cpp',
	'tf/bot/tf_bot_manager.cpp',
	'tf/bot/tf_bot_vision.cpp',
	'tf/bot/tf_bot_body.cpp',
	'tf/bot/tf_bot_squad.cpp',
	'tf/bot/tf_bot_locomotion.cpp',

	# game/server/tf/nav_mesh
	'tf/nav_mesh/tf_nav_mesh.cpp',
	'tf/nav_mesh/tf_nav_mesh_edit.cpp',
	'tf/nav_mesh/tf_nav_area.cpp',
	'tf/nav_mesh/tf_path_follower.cpp',
	'tf/nav_mesh/tf_nav_interface.cpp',

	# game/server/tf/halloween
	'tf/halloween/halloween_base_boss.cpp',
	'tf/halloween/headless_hatman.cpp',
	'tf/halloween/headless_hatman_body.cpp',
	'tf/halloween/halloween_gift_spawn_locations.cpp',

	# game/server/tf/halloween/halloween_behavior
	'tf/halloween/halloween_behavior/headless_hatman_attack.cpp',
	'tf/halloween/halloween_behavior/headless_hatman_dying.cpp',
	'tf/halloween/halloween_behavior/headless_hatman_emerge.cpp',
	'tf/halloween/halloween_behavior/headless_hatman_terrify.cpp',

	# game/server/tf/halloween/ghost
	'tf/halloween/ghost/ghost.cpp',

	# game/server/tf/halloween/eyeball_boss
	'tf/halloween/eyeball_boss/eyeball_boss.cpp',

	# game/shared/tf/halloween/eyeball_boss
	'../shared/tf/halloween/eyeball_boss/teleport_vortex.cpp',

	# game/server/tf/halloween/eyeball_boss/eyeball_behavior
	'tf/halloween/eyeball_boss/eyeball_behavior/eyeball_boss_behavior.cpp',
	'tf/halloween/eyeball_boss/eyeball_behavior/eyeball_boss_approach_target.cpp',
	'tf/halloween/eyeball_boss/eyeball_behavior/eyeball_boss_emerge.cpp',
	'tf/halloween/eyeball_boss/eyeball_behavior/eyeball_boss_idle.cpp',
	'tf/halloween/eyeball_boss/eyeball_behavior/eyeball_boss_launch_rockets.cpp',
	'tf/halloween/eyeball_boss/eyeball_behavior/eyeball_boss_notice.cpp',
	'tf/halloween/eyeball_boss/eyeball_behavior/eyeball_boss_stunned.cpp',
	'tf/halloween/eyeball_boss/eyeball_behavior/eyeball_boss_teleport.cpp',
	'tf/halloween/eyeball_boss/eyeball_behavior/eyeball_boss_emote.cpp',

	# game/server/tf/halloween/merasmus
	'tf/halloween/merasmus/merasmus.cpp',
	'tf/halloween/merasmus/merasmus_body.cpp',
	'tf/halloween/merasmus/merasmus_trick_or_treat_prop.cpp',
	'tf/halloween/merasmus/merasmus_dancer.cpp',

	# game/server/tf/halloween/merasmus/merasmus_behavior
	'tf/halloween/merasmus/merasmus_behavior/merasmus_aoe_attack.cpp',
	'tf/halloween/merasmus/merasmus_behavior/merasmus_attack.cpp',
	'tf/halloween/merasmus/merasmus_behavior/merasmus_disguise.cpp',
	'tf/halloween/merasmus/merasmus_behavior/merasmus_dying.cpp',
	'tf/halloween/merasmus/merasmus_behavior/merasmus_reveal.cpp',
	'tf/halloween/merasmus/merasmus_behavior/merasmus_staff_attack.cpp',
	'tf/halloween/merasmus/merasmus_behavior/merasmus_stunned.cpp',
	'tf/halloween/merasmus/merasmus_behavior/merasmus_teleport.cpp',
	'tf/halloween/merasmus/merasmus_behavior/merasmus_throwing_grenade.cpp',
	'tf/halloween/merasmus/merasmus_behavior/merasmus_zap.cpp',

	# game/server/tf/halloween/zombie
	'tf/halloween/zombie/zombie.cpp',
	'tf/halloween/zombie/zombie_spawner.cpp',

	# game/server/tf/halloween/zombie/zombie_behavior
	'tf/halloween/zombie/zombie_behavior/zombie_attack.cpp',
	'tf/halloween/zombie/zombie_behavior/zombie_special_attack.cpp',
	'tf/halloween/zombie/zombie_behavior/zombie_spawn.cpp',

	# game/server/tf/halloween/spell
	'tf/halloween/spell/tf_spell_pickup.cpp',

	# game/shared/tf/halloween
	'../shared/tf/halloween/tf_weapon_spellbook.cpp',

	# game/server/tf/bot_npc
	'tf/bot_npc/bot_npc_body.cpp',

	# game/server/tf/player_vs_environment
	'tf/player_vs_environment/archer_proxy.cpp',
	'tf/player_vs_environment/monster_resource.cpp',

	# game/shared/tf
	'../shared/tf/tf_mann_vs_machine_stats.cpp',
	'../shared/tf/tf_upgrades_shared.cpp',

	# game/server/tf/player_vs_environment
	'tf/player_vs_environment/tf_populators.cpp',
	'tf/player_vs_environment/tf_populator_spawners.cpp',
	'tf/player_vs_environment/tf_population_manager.cpp',
	'tf/player_vs_environment/tf_populator_interface.cpp',
	'tf/player_vs_environment/tf_upgrades.cpp',
	'tf/player_vs_environment/tf_mann_vs_machine_logic.cpp',
	'tf/player_vs_environment/tf_base_boss.cpp',
	'tf/player_vs_environment/tf_tank_boss.cpp',
	'tf/player_vs_environment/tf_tank_boss_body.cpp',
	'tf/player_vs_environment/tf_point_weapon_mimic.cpp',

	# game/server/NextBot
	'NextBot/NextBot.cpp',
	'NextBot/NextBotManager.cpp',
	'NextBot/NextBotGroundLocomotion.cpp',
	'NextBot/simple_bot.cpp',
	'NextBot/NextBotBodyInterface.cpp',
	'NextBot/NextBotComponentInterface.cpp',
	'NextBot/NextBotIntentionInterface.cpp',
	'NextBot/NextBotInterface.cpp',
	'NextBot/NextBotLocomotionInterface.cpp',
	'NextBot/NextBotVisionInterface.cpp',

	# game/server/NextBot/Path
	'NextBot/Path/NextBotChasePath.cpp',
	'NextBot/Path/NextBotPath.cpp',
	'NextBot/Path/NextBotPathFollow.cpp',

	# game/server/NextBot/Player
	'NextBot/Player/NextBotPlayerBody.cpp',
	'NextBot/Player/NextBotPlayerLocomotion.cpp',
	'NextBot/Player/NextBotPlayer.cpp',

	# game/server/NextBot/NavMeshEntities
	'NextBot/NavMeshEntities/func_nav_prerequisite.cpp',
)

# Built without the precompiled header.
server_nopch_sources = files(
	# public/tier0
	'../../public/tier0/memoverride.cpp',

	# public
	'../../public/bone_setup.cpp',
	'../../public/collisionutils.cpp',
	'../../public/dt_send.cpp',
	'../../public/dt_utlvector_common.cpp',
	'../../public/dt_utlvector_send.cpp',
	'../../public/editor_sendcommand.cpp',
	'../../public/filesystem_helpers.cpp',

	# game/server
	'gamehandle.cpp',
	'h_export.cpp',
	'init_factory.cpp',

	# public
	'../../public/interpolatortypes.cpp',

	# game/shared
	'../shared/interval.cpp',

	# public/keyframe
	'../../public/keyframe/keyframe.cpp',

	# common
	'../../common/language.cpp',
	'../../common/steamid.cpp',

	# public
	'../../public/map_utils.cpp',
	'../../public/networkvar.cpp',

	# common
	'../../common/randoverride.cpp',

	# public
	'../../public/registry.cpp',
	'../../public/rope_physics.cpp',
	'../../public/scratchpad3d.cpp',
	'../../public/ScratchPadUtils.cpp',
	'../../public/server_class.cpp',

	# game/shared
	'../shared/sheetsimulator.cpp',

	# public
	'../../public/simple_physics.cpp',
	'../../public/stringregistry.cpp',
	'../../public/studio.cpp',

	# game/server
	'GameStats_BasicStatsFunctions.cpp',

	# game/server/tf
	'tf/tf_voteissues.cpp',
)

# Haptics support is Windows only.
if is_windows
	server_sources += files('../../public/haptics/haptic_utils.cpp')
endif

server_inc = [
	freetype_inc,
	include_directories('../../common', '../../public', '../../public/tier0', '../../public/tier1'),
	sdl2_inc,
	proto_inc,
	protobuf_inc,
	include_directories('.', '../shared', '../../utils/common', '../shared/econ', 'NextBot', 'tf', '../shared/tf'),
]

server_args = [
	'-DDLLNAME=server',
	'-DREPLAY_ENABLED',
	'-DSERVER_DLL',
	'-DVECTOR',
	'-DVERSION_SAFE_STEAM_API_INTERFACES',
	'-DPROTECTED_THINGS_ENABLE',
	'-Dsprintf=use_Q_snprintf_instead_of_sprintf',
	'-Dstrncpy=use_Q_strncpy_instead',
	'-D_snprintf=use_Q_snprintf_instead',
	'-DGAME_DLL',
	'-DINCLUDED_STEAM2_USERID_STRUCTS',
	'-DUSES_ECON_ITEMS',
	'-DUSE_NAV_MESH',
	'-DGLOWS_ENABLE',
	'-DUSE_DYNAMIC_ASSET_LOADING',
	'-DNEXT_BOT',
	'-DTF_DLL',
	'-DDISABLE_GC_CONNECTION',
	'-DDISABLE_IN_SOURCESDK',
	'-DINVENTORY_VIA_WEBAPI',
] + post_define_args

# VPC only defined SWDS for the POSIX server.
if not is_windows
	server_args += '-DSWDS'
endif

# These sources are built without the precompiled header. Meson can only
# set that per target, so they go into a static library linked in whole.
server_nopch_lib = static_library('server_nopch', server_nopch_sources, proto_headers, nut_headers,
	include_directories: server_inc,
	cpp_args: server_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
)

# protoc's generated sources include their own header from beside them, where it
# isn't a system header, so their warnings are silenced here instead
server_proto_lib = static_library('server_proto', proto_sources, proto_headers,
	include_directories: server_inc,
	cpp_args: server_args + no_suggest_override_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
)

server_module = shared_module('server', server_sources, proto_headers, nut_headers,
	cpp_pch: 'pch/server_pch.h',
	include_directories: server_inc,
	cpp_args: server_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
	link_whole: [server_nopch_lib, server_proto_lib],
	# Order matters: tier0 must precede tier1, whose pathmatch.cpp
	# also defines the filesystem wrappers that tier0 exports.
	dependencies: [
		tier0_dep,
		tier1_dep,
		vstdlib_dep,
		prebuilt['replay_common'],
		protobuf_dep,
		prebuilt['choreoobjects'],
		prebuilt['dmxloader'],
		mathlib_dep,
		prebuilt['particles'],
		prebuilt['tier2'],
		prebuilt['tier3'],
		steam_api_dep,
		prebuilt['lzma'],
	],
	link_args: shlib_link_args,
	link_depends: [version_script, tier1_lib, mathlib_lib],
	name_prefix: '',
	install: true,
	install_dir: mod_bin_dir,
)
