# Verificação do coordenador e disponibilidade das fontes

Observação UTC: 2026-11-12T08:47:26.559913+00:00.

## Disponibilidade mutável e limite de evidência
- A primeira inspeção de /root/gaem/RisingHUB_1.2.2.0.zip pelo pesquisador teve sucesso e gerou original-inventory.json/original-samples.json. Na releitura independente posterior, /root/gaem inteiro NÃO EXISTIA (FileNotFoundError). Causa/autor da mudança não investigados; este worker não removeu arquivos. Não assumir que o ZIP possa ser reaberto nas fases de implementação.
- /root/pool/reports/bfh-browser/native-reference e /root/pool/reports/bfh-browser/shader-recovery/decoded-corpus-v1 também não existem nesta verificação. Documentação dessas evidências continua no checkout, mas os artefatos históricos não foram reexecutados/conferidos aqui.
- Shaders: SHADER_SOURCE_RECOVERY.md e tools/export_shader_sources.py documentam 114 entradas recuperadas, com mapeamento e inverso. A conclusão limitada do pesquisador de que os headers são opacos NÃO invalida esse trabalho anterior; falta confirmar/restaurar os artefatos, não repetir a hipótese de shader necessariamente compilado.

## Conferência independente dos trechos coletados
- `Objects/Weapons_server.zip!Abilities/HealArea/HealArea.tweak:21`: `ObjectTemplate.ability.addHealAreaItem 8 1 15 5`. Confere com amostra coletada; ZIP externo indisponível para nova validação física.
- `Objects/Weapons_server.zip!Abilities/Increase_Run_Speed/Increase_Run_Speed.tweak:20`: `ObjectTemplate.ability.addUserSpeedModItem 1.1 1.2 1.4 -1 10 4`. Confere com amostra coletada; ZIP externo indisponível para nova validação física.
- `Objects/Vehicles_server.zip!bri_tank_sherman/bri_tank_sherman.tweak:19`: `ObjectTemplate.armor.maxHitPoints 180`. Confere com amostra coletada; ZIP externo indisponível para nova validação física.
- `Menu_server.zip!HUD/HudSetup/HudElementsIngameStore.con:76`: `hudBuilder.createWebViewNode		IngameStore IngameStoreContent 518 122 267 414 344 532`. Confere com amostra coletada; ZIP externo indisponível para nova validação física.
- Leitura física atual `/root/bfh_assets/RisingHUB/game/mods/bfheroes/Levels/village/server.zip!GameModes/gpm_tdm/16/GamePlayObjects.con` igual à amostra integral coletada: SHA256 ac4c917acffb54ffe382c227fae0e7794bc39a851989338d3f24f60e93ef3367, 28171 bytes. Caminho e dados de spawners de Village confirmados independentemente.

## Identidade e ambiente
- Git /root/bfh-recovery HEAD 4142ff51dbf38ef3926f21e1e7d41e6ecf36e07d. Worktree limpo: True.
- Servidor vivo: snapshot somente leitura de 50 arquivos / 220733 bytes em out/authority-image/server; 13 ausentes/diferentes no checkout canônico. Hashes e imagem em runtime-probe.json. Não usar o checkout canônico como se fosse a imagem implantada.
- Leituras HTTP GET de STATUS.json, app.js e index.html coincidiram byte a byte com /root/bfh-recovery. Não houve nova partida nem rerun de QA nesta tarefa de planejamento.
- Disco variou de ~9.8 GiB livres (95% ocupado) no início para 15,608,299,520 bytes (~14.54 GiB, 93%) na amostra runtime-probe.json. A mudança é externa a este worker; não é orçamento garantido.
- docker stats --no-stream bfh-authority: 0.22% CPU, 91.46 MiB / 384 MiB em uma amostra sem carga controlada. Não demonstra capacidade de 12 jogadores. Host: 4 CPUs, load average 4.18/2.73/1.94 na amostra.

## Membros reais para fases (inventário coletado antes da indisponibilidade do ZIP)

### Objects/Weapons_server.zip — abilities/
- `Abilities/AintGotTimeToBleed_BRI_MG_Lewis/AintGotTimeToBleed_BRI_MG_Lewis.tweak`
- `Abilities/AintGotTimeToBleed_GER_MG_MG40/AintGotTimeToBleed.tweak`
- `Abilities/Bandage/Bandage.tweak`
- `Abilities/Bleeding_Bri_Knife/Bleed_BRI_Knife.tweak`
- `Abilities/Bleeding_GER_Knife/Bleed_GER_Knife.tweak`
- `Abilities/BRI_HeroSpeed/BRI_HeroSpeed.tweak`
- `Abilities/Bri_PocketVehicle_Helicopter/Bri_PocketVehicle_Helicopter.tweak`
- `Abilities/Bri_PocketVehicle_Jeep/Bri_PocketVehicle_Jeep.tweak`
- `Abilities/Bri_PocketVehicle_Tank/Bri_PocketVehicle_Tank.tweak`
- `Abilities/BRI_RocketJump/BRI_RocketJump.tweak`
- `Abilities/BRI_Stomp/BRI_Stomp.tweak`
- `Abilities/Buff_Health/Buff_Health.tweak`
- `Abilities/EatsGrenades_BRI/EatsGrenades_BRI.tweak`
- `Abilities/EatsGrenades_GER/EatsGrenades_GER.tweak`
- `Abilities/EggTrap_BRI/EggTrap_BRI.tweak`
- `Abilities/EggTrap_GER/EggTrap_GER.tweak`
- `Abilities/Escape/Escape.tweak`
- `Abilities/ExplosiveKeg_BRI/ExplosiveKeg_BRI.tweak`
- `Abilities/ExplosiveKeg_GER/ExplosiveKeg_GER.tweak`
- `Abilities/explosivetrap_bri/explosivetrap_bri.tweak`
- `Abilities/explosivetrap_ger/explosivetrap_ger.tweak`
- `Abilities/FireSuppression/FireSuppression.tweak`
- `Abilities/Frenzy_BRI_MG_Lewis/Frenzy_BRI_MG_Lewis.tweak`
- `Abilities/Frenzy_GER_MG_MG40/Frenzy_GER_MG_MG40.tweak`
- `Abilities/GER_HeroSpeed/GER_HeroSpeed.tweak`
- `Abilities/Ger_PocketVehicle_Helicopter/Ger_PocketVehicle_Helicopter.tweak`
- `Abilities/Ger_PocketVehicle_Jeep/Ger_PocketVehicle_Jeep.tweak`
- `Abilities/Ger_PocketVehicle_tank/Ger_PocketVehicle_Tank.tweak`
- `Abilities/GER_RocketJump/GER_RocketJump.tweak`
- `Abilities/GER_Stomp/GER_Stomp.tweak`
- `Abilities/GravityGrenade/GravityGrenade.tweak`
- `Abilities/GrenadeSpam_BRI_HGrenade_Millsbomb/GrenadeSpam_BRI_HGrenade_Millsbomb.tweak`
- `Abilities/GrenadeSpam_GER_HGrenade_Stielhandgranate/GrenadeSpam_GER_HGrenade_Stielhandgranate.tweak`
- `Abilities/HealArea/HealArea.tweak`
- `Abilities/Incendairy_BRI_SMG_Thompson/Incendairy_BRI_SMG_Thompson.tweak`
Total matching names: 100

### Objects/Weapons_server.zip — parachute
- `handheld/ParachuteLauncher/ParachuteLauncher.con`
- `handheld/ParachuteLauncher/ParachuteLauncher.tweak`
Total matching names: 2

### Objects/Vehicles_server.zip — tank
- `ger_tank_panzeriv_TUT/GER_Tank_PanzerIV_TUT.con`
- `ger_tank_panzeriv_TUT/GER_Tank_PanzerIV_TUT.tweak`
- `bri_tank_sherman/bri_tank_sherman.con`
- `bri_tank_sherman/bri_tank_sherman.tweak`
- `bri_tank_sherman/meshes/bri_tank_sherman.collisionmesh`
- `bri_tank_sherman_TUT/bri_tank_sherman_TUT.con`
- `bri_tank_sherman_TUT/bri_tank_sherman_TUT.tweak`
- `ger_tank_panzeriv/GER_Tank_PanzerIV.con`
- `ger_tank_panzeriv/GER_Tank_PanzerIV.tweak`
- `ger_tank_panzeriv/meshes/GER_Tank_PanzerIV.collisionmesh`
Total matching names: 10

### Objects/Vehicles_server.zip — plane
- `bri_plane_pzlp11/bri_plane_pzlp11.con`
- `bri_plane_pzlp11/bri_plane_pzlp11.tweak`
- `bri_plane_pzlp11/Meshes/bri_plane_pzlp11.collisionmesh`
- `bri_plane_spitfire/bri_plane_spitfire.con`
- `bri_plane_spitfire/bri_plane_spitfire.tweak`
- `bri_plane_spitfire/bri_plane_spitfire_propeller/bri_plane_spitfire_propeller.con`
- `bri_plane_spitfire/bri_plane_spitfire_propeller/bri_plane_spitfire_propeller.tweak`
- `bri_plane_spitfire/bri_plane_spitfire_propeller/meshes/bri_plane_spitfire_propeller.collisionmesh`
- `bri_plane_spitfire/meshes/bri_plane_spitfire.collisionmesh`
- `ger_plane_messerschmitt/ger_plane_messerschmitt.con`
- `ger_plane_messerschmitt/ger_plane_messerschmitt.tweak`
- `ger_plane_messerschmitt/ger_plane_messerschmitt_propeller/ger_plane_messerschmitt_propeller.con`
- `ger_plane_messerschmitt/ger_plane_messerschmitt_propeller/ger_plane_messerschmitt_propeller.tweak`
- `ger_plane_messerschmitt/ger_plane_messerschmitt_propeller/meshes/ger_plane_messerschmitt_propeller.collisionmesh`
- `ger_plane_messerschmitt/meshes/ger_plane_messerschmitt.collisionmesh`
Total matching names: 15

### Objects/Vehicles_server.zip — parachute
- `COM_Parachute/animatedparachute.con`
- `COM_Parachute/animatedParachute.tweak`
- `COM_Parachute/animations/Com_Parachute_colaps.baf`
- `COM_Parachute/animations/Com_Parachute_deploy.baf`
- `COM_Parachute/animations/Com_Parachute_idle.baf`
- `COM_Parachute/AnimationSystem.inc`
- `COM_Parachute/Com_parachute.ske`
- `COM_Parachute/meshes/parachute.collisionmesh`
- `COM_Parachute/parachute.con`
- `COM_Parachute/parachute.tweak`
- `COM_Parachute/parachute_ends.con`
- `supply_crate/meshes/supply_parachute.collisionmesh`
- `supply_crate/supply_parachute.con`
- `supply_crate/supply_Parachute.tweak`
Total matching names: 14

### Objects/Soldiers_server.zip — animsys
- `british_male_soldier/Animations/Vehicles/3p_aircraftCoPilot_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_aircraftCoPilot_B_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_aircraftPilot_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_coDriver_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_driver_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_gunturret_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_heliCoPilot_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_heliCoPilot_B_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_heliPilot_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_parachute_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_passenger_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_tanktop_b_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_aircraftCoPilot_A_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_aircraftCoPilot_B_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_aircraftPilot_A_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_coDriver_A_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_driver_A_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_gunturret_A_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_heliCoPilot_A_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_heliCoPilot_B_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_heliPilot_A_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_parachute_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_passenger_A_animSys.inc`
- `german_male_soldier/Animations/Vehicles/3p_tanktop_b_animSys.inc`
Total matching names: 24

### Objects/Soldiers_server.zip — vehicles/
- `british_male_soldier/Animations/Vehicles/3p_aircraftCoPilot_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_aircraftCoPilot_B_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_aircraftPilot_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_coDriver_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_driver_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_gunturret_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_heliCoPilot_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_heliCoPilot_B_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_heliPilot_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_parachute_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_passenger_A_animSys.inc`
- `british_male_soldier/Animations/Vehicles/3p_tanktop_b_animSys.inc`
- `british_male_soldier/Animations/Vehicles/BMS_AA_gun_die.baf`
- `british_male_soldier/Animations/Vehicles/BMS_AA_gun_sit.baf`
- `british_male_soldier/Animations/Vehicles/BMS_aircraftcopilot_a_die.baf`
- `british_male_soldier/Animations/Vehicles/BMS_aircraftcopilot_a_static.baf`
- `british_male_soldier/Animations/Vehicles/BMS_aircraftPilot_A_die.baf`
- `british_male_soldier/Animations/Vehicles/BMS_aircraftPilot_A_Static.baf`
- `british_male_soldier/Animations/Vehicles/BMS_aircraftPilot_Steer.baf`
- `british_male_soldier/Animations/Vehicles/BMS_Boat_Steer.baf`
- `british_male_soldier/Animations/Vehicles/BMS_codriver_a_static.baf`
- `british_male_soldier/Animations/Vehicles/BMS_driver_a_boat_die.baf`
- `british_male_soldier/Animations/Vehicles/BMS_driver_a_boat_static.baf`
- `british_male_soldier/Animations/Vehicles/BMS_driver_a_die.baf`
- `british_male_soldier/Animations/Vehicles/BMS_driver_a_static.baf`
- `british_male_soldier/Animations/Vehicles/BMS_helicopilot_a_die.baf`
- `british_male_soldier/Animations/Vehicles/BMS_helicopilot_a_static.baf`
- `british_male_soldier/Animations/Vehicles/BMS_heliPilot_A_die.baf`
- `british_male_soldier/Animations/Vehicles/BMS_heliPilot_A_Static.baf`
- `british_male_soldier/Animations/Vehicles/BMS_heliPilot_Steer.baf`
- `british_male_soldier/Animations/Vehicles/BMS_Jeep_codriver_a.baf`
- `british_male_soldier/Animations/Vehicles/BMS_Jeep_codriver_a_die.baf`
- `british_male_soldier/Animations/Vehicles/BMS_Jeep_passenger_A.baf`
- `british_male_soldier/Animations/Vehicles/BMS_Jeep_passenger_A_die.baf`
- `british_male_soldier/Animations/Vehicles/BMS_Jeep_Steer.baf`
Total matching names: 79

### Objects/Effects_server.zip — explosion
- `Ability/e_teleport_DeviceExplosion_bri.con`
- `Ability/e_teleport_DeviceExplosion_bri.tweak`
- `Ability/e_Teleport_DeviceExplosion_ger.con`
- `Ability/e_Teleport_DeviceExplosion_ger.tweak`
- `ambient/DynamicFX/e_dAmb_water_explosion.con`
- `ambient/DynamicFX/e_dAmb_water_explosion.tweak`
- `impacts/explosions/e_exp_AADeto/e_exp_AADeto.con`
- `impacts/explosions/e_exp_AADeto/e_exp_AADeto.tweak`
- `impacts/explosions/e_exp_BRIFearBomb/e_exp_BRIFearBomb.con`
- `impacts/explosions/e_exp_BRIFearBomb/e_exp_BRIFearBomb.tweak`
- `impacts/explosions/e_Exp_Cake/e_Exp_Cake.con`
- `impacts/explosions/e_Exp_Cake/e_Exp_Cake.tweak`
- `impacts/explosions/e_exp_chocolatecake/e_exp_chocolatecake.con`
- `impacts/explosions/e_exp_chocolatecake/e_Exp_ChocolateCake.tweak`
- `impacts/explosions/e_exp_dmgbufffield_blue/e_exp_dmgbufffield_blue.con`
- `impacts/explosions/e_exp_dmgbufffield_blue/e_exp_dmgBuffField_blue.tweak`
- `impacts/explosions/e_exp_dmgBuffField_red/e_exp_dmgBuffField_red.con`
- `impacts/explosions/e_exp_dmgBuffField_red/e_exp_dmgBuffField_red.tweak`
- `impacts/explosions/e_exp_energy_nat/e_exp_energy_nat.con`
- `impacts/explosions/e_exp_energy_nat/e_exp_energy_nat.tweak`
- `impacts/explosions/e_exp_energy_roy/e_exp_energy_roy.con`
- `impacts/explosions/e_exp_energy_roy/e_exp_energy_roy.tweak`
- `impacts/explosions/e_exp_gas_large/E_Exp_Gas_Fire_Victim.con`
- `impacts/explosions/e_exp_gas_large/E_Exp_Gas_Fire_Victim.tweak`
- `impacts/explosions/e_exp_gas_large/e_exp_gas_large.con`
- `impacts/explosions/e_exp_gas_large/e_exp_gas_large.tweak`
- `impacts/explosions/e_exp_GER_FearBomb/e_exp_GER_FearBomb.con`
- `impacts/explosions/e_exp_GER_FearBomb/e_exp_GER_FearBomb.tweak`
- `impacts/explosions/e_exp_GravityBomb/e_exp_GravityBomb.con`
- `impacts/explosions/e_exp_GravityBomb/e_exp_GravityBomb.tweak`
- `impacts/explosions/e_exp_GravityBomb_Ger/e_exp_GravityBomb_Ger.con`
- `impacts/explosions/e_exp_GravityBomb_Ger/e_exp_GravityBomb_Ger.tweak`
- `impacts/explosions/e_exp_large/e_exp_large.con`
- `impacts/explosions/e_exp_large/e_exp_large.tweak`
- `impacts/explosions/e_exp_medium/e_exp_medium.con`
Total matching names: 194

### Objects/Effects_server.zip — muzzle
- `weapons/muzzleflashes/emitters/e_muzz_aa/e_muzz_aa.con`
- `weapons/muzzleflashes/emitters/e_muzz_aa/e_muzz_AA.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_alien/e_muzz_aliensoundwaveorb.con`
- `weapons/muzzleflashes/emitters/e_muzz_alien/e_muzz_AlienSoundwaveOrb.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_alien/e_muzz_aliensoundwaveroyal.con`
- `weapons/muzzleflashes/emitters/e_muzz_alien/e_muzz_AlienSoundwaveRoyal.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_alien/e_muzz_alienswarmerorb.con`
- `weapons/muzzleflashes/emitters/e_muzz_alien/e_muzz_AlienSwarmerOrb.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_alien/e_muzz_alienswarmerroyalcon.con`
- `weapons/muzzleflashes/emitters/e_muzz_alien/e_muzz_AlienSwarmerRoyalcon.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_assault1.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_assault1.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_assault2.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_assault2.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_scifi.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_Scifi.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_Scifi_altfire.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_Scifi_altfire.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_scifi_altfire_bri.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_Scifi_altfire_Bri.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_scifi_altfire_ger.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_Scifi_altfire_Ger.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_scifi_bri.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_Scifi_Bri.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_scifi_charge_bri.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_Scifi_Charge_Bri.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_scifi_charge_ger.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_Scifi_Charge_Ger.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_scifi_ger.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_muzz_Scifi_Ger.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_Scifi_Charge_Bri.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_Scifi_Charge_Bri.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_Scifi_Charge_Ger.con`
- `weapons/muzzleflashes/emitters/e_muzz_assault/e_Scifi_Charge_Ger.tweak`
- `weapons/muzzleflashes/emitters/e_muzz_av/e_muzz_av.con`
Total matching names: 219

### Objects/Effects_server.zip — impact
- `ambient/staticfx/e_sAmb_Damn_WaterImpact.con`
- `ambient/staticfx/e_sAmb_Damn_WaterImpact.tweak`
- `impacts/bhits/Large/e_bhit_arrow.con`
- `impacts/bhits/Large/e_bhit_arrow.tweak`
- `impacts/bhits/Large/e_bhit_l_concrete.con`
- `impacts/bhits/Large/e_bhit_l_concrete.tweak`
- `impacts/bhits/Large/e_bhit_l_dirt.con`
- `impacts/bhits/Large/e_bhit_l_dirt.tweak`
- `impacts/bhits/Large/e_bhit_l_dirt_moon.con`
- `impacts/bhits/Large/e_bhit_l_dirt_moon.tweak`
- `impacts/bhits/Large/e_bhit_l_generic.con`
- `impacts/bhits/Large/e_bhit_l_generic.tweak`
- `impacts/bhits/Large/e_bhit_l_glass.con`
- `impacts/bhits/Large/e_bhit_l_glass.tweak`
- `impacts/bhits/Large/e_bhit_l_metalsolid.con`
- `impacts/bhits/Large/e_bhit_l_metalsolid.tweak`
- `impacts/bhits/Large/e_bhit_l_metalthin.con`
- `impacts/bhits/Large/e_bhit_l_metalthin.tweak`
- `impacts/bhits/Large/e_bhit_l_mud.con`
- `impacts/bhits/Large/e_bhit_l_mud.tweak`
- `impacts/bhits/Large/e_bhit_l_rock.con`
- `impacts/bhits/Large/e_bhit_l_rock.tweak`
- `impacts/bhits/Large/e_bhit_l_sand.con`
- `impacts/bhits/Large/e_bhit_l_sand.tweak`
- `impacts/bhits/Large/e_bhit_l_snow.con`
- `impacts/bhits/Large/e_bhit_l_snow.tweak`
- `impacts/bhits/Large/e_bhit_l_soundwave.con`
- `impacts/bhits/Large/e_bhit_l_soundwave.tweak`
- `impacts/bhits/Large/e_bhit_l_water.con`
- `impacts/bhits/Large/e_bhit_l_water.tweak`
- `impacts/bhits/Large/e_bhit_l_waterPuddle.con`
- `impacts/bhits/Large/e_bhit_l_waterPuddle.tweak`
- `impacts/bhits/Large/e_bhit_l_wood.con`
- `impacts/bhits/Large/e_bhit_l_wood.tweak`
- `impacts/bhits/small/e_bhit_arrow.con`
Total matching names: 284

### Sound_client.zip — music
- `Music/menuquiet.ogg`
- `Music/West_FE_Music.ogg`
- `Music/West_Music_British_Loose_01.ogg`
- `Music/West_Music_British_Win_01.ogg`
- `Music/West_Music_EOR_WindWhistleTheme_01.ogg`
- `Music/West_Music_Flag_NA.ogg`
- `Music/West_Music_Flag_NA_reversed.ogg`
- `Music/West_Music_Flag_RA.ogg`
- `Music/West_Music_Flag_RA_reversed.ogg`
- `Music/West_Music_National_Loose_01.ogg`
- `Music/West_Music_National_Win_01.ogg`
- `VO/English/West/Emotes/WEST_SFX_Music_BRI_Emotes_BoomBox.wav`
- `VO/English/West/Emotes/WEST_SFX_Music_Emotes_Football_AcousticBass_03.wav`
- `VO/English/West/Emotes/WEST_SFX_Music_Emotes_Football_CongaDrum_01.wav`
- `VO/English/West/Emotes/WEST_SFX_Music_Emotes_Football_Trumpet_04.wav`
- `VO/English/West/Emotes/WEST_SFX_Music_GER_Emotes_BoomBox.wav`
- `VO/Russian/West/Emotes/WEST_SFX_Music_Emotes_Football_AcousticGeetar_01.wav`
- `VO/Russian/West/Emotes/WEST_SFX_Music_Emotes_Football_Trumpet_04.wav`
- `VO/Russian/West/Emotes/WEST_SFX_Music_Emotes_Football_Tuba_01.wav`
- `VO/Russian/West/Emotes/WEST_SFX_Music_GER_Emotes_BoomBox.wav`
Total matching names: 20

### Sound_client.zip — ambient
- `West/Ambience/cicada_ambient.wav`
Total matching names: 1

### Sound_client.zip — voice
Total matching names: 0

### Menu_server.zip — minimap
Total matching names: 0

### Menu_server.zip — scoreboard
- `HUD/HudSetup/HudElementsScoreboard.con`
Total matching names: 1

### Menu_server.zip — spawn
- `HUD/HudSetup/SpawnInterface/HudElementsConquest.con`
- `HUD/HudSetup/SpawnInterface/HudElementsMap.con`
- `HUD/HudSetup/SpawnInterface/HudSetupSpawnInterface.con`
Total matching names: 3

### Menu_server.zip — mainmenu
- `External/FlashMenu/mainMenu_west.dfm`
Total matching names: 1
