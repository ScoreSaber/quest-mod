#pragma once

#include <cstddef>
#include <string_view>
#include <beatsaber-hook/shared/arrayw.hpp>
#include <beatsaber-hook/shared/types.hpp>

struct IncludedAsset {

    IncludedAsset(uint8_t* start, uint8_t* end) : array(reinterpret_cast<Array<uint8_t>*>(start)) {
        array->klass = nullptr;
        array->monitor = nullptr;
        array->bounds = nullptr;
        array->max_length = end - start - 33;
        *(end - 1)= '\0';
    }

    operator ArrayW<uint8_t>() const {
        init();
        return array;
    }

    operator std::string_view() const {
        return { reinterpret_cast<char*>(array->_values), array->max_length };
    }

    operator std::span<uint8_t>() const {
        return { array->_values, array->max_length };
    }

    void init() const {
        if(!array->klass)
            array->klass = i2c::class_of<Array<uint8_t>*>();
    }

    private:
        Array<uint8_t>* array;

};

#define DECLARE_FILE(name)                         \
    extern "C" uint8_t _binary_##name##_start[];  \
    extern "C" uint8_t _binary_##name##_end[];    \
    const IncludedAsset name { _binary_##name##_start, _binary_##name##_end};

namespace IncludedAssets {
    struct ResourceEntry {
        std::string_view key;
        const IncludedAsset* asset;
    };

	DECLARE_FILE(AboutViewController_bsml)
	DECLARE_FILE(CompeteCodeEntryViewController_bsml)
	DECLARE_FILE(CompeteLoadingViewController_bsml)
	DECLARE_FILE(CompeteModeSelectionViewController_bsml)
	DECLARE_FILE(CompetePlayerListViewController_bsml)
	DECLARE_FILE(CompeteRoomListViewController_bsml)
	DECLARE_FILE(CompeteRoomViewController_bsml)
	DECLARE_FILE(GlobalViewController_bsml)
	DECLARE_FILE(LeaderboardMenu_bsml)
	DECLARE_FILE(LiveChatFloatingViewController_bsml)
	DECLARE_FILE(PanelView_bsml)
	DECLARE_FILE(PauseReplayConfirmModal_bsml)
	DECLARE_FILE(PlayerPlaysFilterModal_bsml)
	DECLARE_FILE(PlayerScoresViewController_bsml)
	DECLARE_FILE(ProfileDetailModal_bsml)
	DECLARE_FILE(QuestPairingModal_bsml)
	DECLARE_FILE(RealmSwitcher_bsml)
	DECLARE_FILE(ReplayHandPanel_bsml)
	DECLARE_FILE(ScoreDetailModal_bsml)
	DECLARE_FILE(ScoreSaberLeaderboardPanel_bsml)
	DECLARE_FILE(SettingsModal_bsml)
	DECLARE_FILE(TournamentBrowserViewController_bsml)
	DECLARE_FILE(bsmg_jpg)
	DECLARE_FILE(cacert_pem)
	DECLARE_FILE(cmb_blush_png)
	DECLARE_FILE(cmb_png)
	DECLARE_FILE(country_png)
	DECLARE_FILE(crown_bronze_png)
	DECLARE_FILE(crown_rain_png)
	DECLARE_FILE(crown_silver_png)
	DECLARE_FILE(crown_umby_png)
	DECLARE_FILE(devices_controller_contactglove_2_left_png)
	DECLARE_FILE(devices_controller_contactglove_2_right_png)
	DECLARE_FILE(devices_controller_dpvr_e4_left_png)
	DECLARE_FILE(devices_controller_dpvr_e4_right_png)
	DECLARE_FILE(devices_controller_etee_left_png)
	DECLARE_FILE(devices_controller_etee_right_png)
	DECLARE_FILE(devices_controller_htc_vive_wand_png)
	DECLARE_FILE(devices_controller_nolo_png)
	DECLARE_FILE(devices_controller_oculus_rift_s_left_png)
	DECLARE_FILE(devices_controller_oculus_rift_s_right_png)
	DECLARE_FILE(devices_controller_oculus_touch_2_left_png)
	DECLARE_FILE(devices_controller_oculus_touch_2_right_png)
	DECLARE_FILE(devices_controller_oculus_touch_3_left_png)
	DECLARE_FILE(devices_controller_oculus_touch_3_right_png)
	DECLARE_FILE(devices_controller_oculus_touch_cv1_left_png)
	DECLARE_FILE(devices_controller_oculus_touch_cv1_right_png)
	DECLARE_FILE(devices_controller_pico_neo_3_left_png)
	DECLARE_FILE(devices_controller_pico_neo_3_right_png)
	DECLARE_FILE(devices_controller_pimax_png)
	DECLARE_FILE(devices_controller_psvr2_sense_left_png)
	DECLARE_FILE(devices_controller_psvr2_sense_right_png)
	DECLARE_FILE(devices_controller_steam_frame_left_png)
	DECLARE_FILE(devices_controller_steam_frame_right_png)
	DECLARE_FILE(devices_controller_valve_index_knuckles_left_png)
	DECLARE_FILE(devices_controller_valve_index_knuckles_right_png)
	DECLARE_FILE(devices_controller_varjo_left_png)
	DECLARE_FILE(devices_controller_varjo_right_png)
	DECLARE_FILE(devices_controller_vive_cosmos_left_png)
	DECLARE_FILE(devices_controller_vive_cosmos_right_png)
	DECLARE_FILE(devices_controller_windows_mr_left_png)
	DECLARE_FILE(devices_controller_windows_mr_right_png)
	DECLARE_FILE(devices_headset_bigscreen_beyond_png)
	DECLARE_FILE(devices_headset_dpvr_e4_png)
	DECLARE_FILE(devices_headset_generic_png)
	DECLARE_FILE(devices_headset_htc_vive_png)
	DECLARE_FILE(devices_headset_htc_vive_pro_png)
	DECLARE_FILE(devices_headset_oculus_dk1_png)
	DECLARE_FILE(devices_headset_oculus_dk2_png)
	DECLARE_FILE(devices_headset_oculus_rift_cv1_png)
	DECLARE_FILE(devices_headset_oculus_rift_quest_png)
	DECLARE_FILE(devices_headset_oculus_rift_rifts_png)
	DECLARE_FILE(devices_headset_pico_4_png)
	DECLARE_FILE(devices_headset_pico_neo_3_png)
	DECLARE_FILE(devices_headset_pimax_png)
	DECLARE_FILE(devices_headset_psvr2_png)
	DECLARE_FILE(devices_headset_steam_frame_png)
	DECLARE_FILE(devices_headset_valve_index_png)
	DECLARE_FILE(devices_headset_varjo_aero_png)
	DECLARE_FILE(devices_headset_varjo_vr3_png)
	DECLARE_FILE(devices_headset_varjo_xr3_png)
	DECLARE_FILE(devices_headset_varjo_xr4_png)
	DECLARE_FILE(devices_headset_vive_cosmos_png)
	DECLARE_FILE(devices_headset_vive_focus_vision_png)
	DECLARE_FILE(devices_headset_windows_mr_png)
	DECLARE_FILE(devices_tracker_tundra_tracker_png)
	DECLARE_FILE(devices_tracker_vive_tracker_png)
	DECLARE_FILE(discord_png)
	DECLARE_FILE(github_png)
	DECLARE_FILE(icons_back_png)
	DECLARE_FILE(icons_caret_down_png)
	DECLARE_FILE(icons_caret_up_png)
	DECLARE_FILE(icons_check_png)
	DECLARE_FILE(icons_chevrons_up_down_png)
	DECLARE_FILE(icons_close_png)
	DECLARE_FILE(icons_external_link_png)
	DECLARE_FILE(icons_forward_png)
	DECLARE_FILE(icons_list_png)
	DECLARE_FILE(icons_marker_bad_cut_png)
	DECLARE_FILE(icons_marker_miss_png)
	DECLARE_FILE(icons_marker_pause_png)
	DECLARE_FILE(icons_menu_png)
	DECLARE_FILE(icons_pause_png)
	DECLARE_FILE(icons_play_png)
	DECLARE_FILE(icons_plus_png)
	DECLARE_FILE(icons_restart_png)
	DECLARE_FILE(icons_ring_png)
	DECLARE_FILE(icons_search_png)
	DECLARE_FILE(icons_star_png)
	DECLARE_FILE(info_png)
	DECLARE_FILE(light_sabers_png)
	DECLARE_FILE(logo_flushed_png)
	DECLARE_FILE(logo_large_png)
	DECLARE_FILE(logo_png)
	DECLARE_FILE(pixel_png)
	DECLARE_FILE(replay_png)
	DECLARE_FILE(twitch_png)
	DECLARE_FILE(twitter_png)
	DECLARE_FILE(user_png)
	DECLARE_FILE(youtube_png)

	inline std::span<const ResourceEntry> ImageResources() {
		static const ResourceEntry entries[] = {
		{"ScoreSaber.Resources.bsmg.jpg", &bsmg_jpg},
		{"ScoreSaber.Resources.cmb-blush.png", &cmb_blush_png},
		{"ScoreSaber.Resources.cmb.png", &cmb_png},
		{"ScoreSaber.Resources.country.png", &country_png},
		{"ScoreSaber.Resources.crown-bronze.png", &crown_bronze_png},
		{"ScoreSaber.Resources.crown-rain.png", &crown_rain_png},
		{"ScoreSaber.Resources.crown-silver.png", &crown_silver_png},
		{"ScoreSaber.Resources.crown-umby.png", &crown_umby_png},
		{"ScoreSaber.Resources.devices.controller_contactglove_2_left.png", &devices_controller_contactglove_2_left_png},
		{"ScoreSaber.Resources.devices.controller_contactglove_2_right.png", &devices_controller_contactglove_2_right_png},
		{"ScoreSaber.Resources.devices.controller_dpvr_e4_left.png", &devices_controller_dpvr_e4_left_png},
		{"ScoreSaber.Resources.devices.controller_dpvr_e4_right.png", &devices_controller_dpvr_e4_right_png},
		{"ScoreSaber.Resources.devices.controller_etee_left.png", &devices_controller_etee_left_png},
		{"ScoreSaber.Resources.devices.controller_etee_right.png", &devices_controller_etee_right_png},
		{"ScoreSaber.Resources.devices.controller_htc_vive_wand.png", &devices_controller_htc_vive_wand_png},
		{"ScoreSaber.Resources.devices.controller_nolo.png", &devices_controller_nolo_png},
		{"ScoreSaber.Resources.devices.controller_oculus_rift_s_left.png", &devices_controller_oculus_rift_s_left_png},
		{"ScoreSaber.Resources.devices.controller_oculus_rift_s_right.png", &devices_controller_oculus_rift_s_right_png},
		{"ScoreSaber.Resources.devices.controller_oculus_touch_2_left.png", &devices_controller_oculus_touch_2_left_png},
		{"ScoreSaber.Resources.devices.controller_oculus_touch_2_right.png", &devices_controller_oculus_touch_2_right_png},
		{"ScoreSaber.Resources.devices.controller_oculus_touch_3_left.png", &devices_controller_oculus_touch_3_left_png},
		{"ScoreSaber.Resources.devices.controller_oculus_touch_3_right.png", &devices_controller_oculus_touch_3_right_png},
		{"ScoreSaber.Resources.devices.controller_oculus_touch_cv1_left.png", &devices_controller_oculus_touch_cv1_left_png},
		{"ScoreSaber.Resources.devices.controller_oculus_touch_cv1_right.png", &devices_controller_oculus_touch_cv1_right_png},
		{"ScoreSaber.Resources.devices.controller_pico_neo_3_left.png", &devices_controller_pico_neo_3_left_png},
		{"ScoreSaber.Resources.devices.controller_pico_neo_3_right.png", &devices_controller_pico_neo_3_right_png},
		{"ScoreSaber.Resources.devices.controller_pimax.png", &devices_controller_pimax_png},
		{"ScoreSaber.Resources.devices.controller_psvr2_sense_left.png", &devices_controller_psvr2_sense_left_png},
		{"ScoreSaber.Resources.devices.controller_psvr2_sense_right.png", &devices_controller_psvr2_sense_right_png},
		{"ScoreSaber.Resources.devices.controller_steam_frame_left.png", &devices_controller_steam_frame_left_png},
		{"ScoreSaber.Resources.devices.controller_steam_frame_right.png", &devices_controller_steam_frame_right_png},
		{"ScoreSaber.Resources.devices.controller_valve_index_knuckles_left.png", &devices_controller_valve_index_knuckles_left_png},
		{"ScoreSaber.Resources.devices.controller_valve_index_knuckles_right.png", &devices_controller_valve_index_knuckles_right_png},
		{"ScoreSaber.Resources.devices.controller_varjo_left.png", &devices_controller_varjo_left_png},
		{"ScoreSaber.Resources.devices.controller_varjo_right.png", &devices_controller_varjo_right_png},
		{"ScoreSaber.Resources.devices.controller_vive_cosmos_left.png", &devices_controller_vive_cosmos_left_png},
		{"ScoreSaber.Resources.devices.controller_vive_cosmos_right.png", &devices_controller_vive_cosmos_right_png},
		{"ScoreSaber.Resources.devices.controller_windows_mr_left.png", &devices_controller_windows_mr_left_png},
		{"ScoreSaber.Resources.devices.controller_windows_mr_right.png", &devices_controller_windows_mr_right_png},
		{"ScoreSaber.Resources.devices.headset_bigscreen_beyond.png", &devices_headset_bigscreen_beyond_png},
		{"ScoreSaber.Resources.devices.headset_dpvr_e4.png", &devices_headset_dpvr_e4_png},
		{"ScoreSaber.Resources.devices.headset_generic.png", &devices_headset_generic_png},
		{"ScoreSaber.Resources.devices.headset_htc_vive.png", &devices_headset_htc_vive_png},
		{"ScoreSaber.Resources.devices.headset_htc_vive_pro.png", &devices_headset_htc_vive_pro_png},
		{"ScoreSaber.Resources.devices.headset_oculus_dk1.png", &devices_headset_oculus_dk1_png},
		{"ScoreSaber.Resources.devices.headset_oculus_dk2.png", &devices_headset_oculus_dk2_png},
		{"ScoreSaber.Resources.devices.headset_oculus_rift_cv1.png", &devices_headset_oculus_rift_cv1_png},
		{"ScoreSaber.Resources.devices.headset_oculus_rift_quest.png", &devices_headset_oculus_rift_quest_png},
		{"ScoreSaber.Resources.devices.headset_oculus_rift_rifts.png", &devices_headset_oculus_rift_rifts_png},
		{"ScoreSaber.Resources.devices.headset_pico_4.png", &devices_headset_pico_4_png},
		{"ScoreSaber.Resources.devices.headset_pico_neo_3.png", &devices_headset_pico_neo_3_png},
		{"ScoreSaber.Resources.devices.headset_pimax.png", &devices_headset_pimax_png},
		{"ScoreSaber.Resources.devices.headset_psvr2.png", &devices_headset_psvr2_png},
		{"ScoreSaber.Resources.devices.headset_steam_frame.png", &devices_headset_steam_frame_png},
		{"ScoreSaber.Resources.devices.headset_valve_index.png", &devices_headset_valve_index_png},
		{"ScoreSaber.Resources.devices.headset_varjo_aero.png", &devices_headset_varjo_aero_png},
		{"ScoreSaber.Resources.devices.headset_varjo_vr3.png", &devices_headset_varjo_vr3_png},
		{"ScoreSaber.Resources.devices.headset_varjo_xr3.png", &devices_headset_varjo_xr3_png},
		{"ScoreSaber.Resources.devices.headset_varjo_xr4.png", &devices_headset_varjo_xr4_png},
		{"ScoreSaber.Resources.devices.headset_vive_cosmos.png", &devices_headset_vive_cosmos_png},
		{"ScoreSaber.Resources.devices.headset_vive_focus_vision.png", &devices_headset_vive_focus_vision_png},
		{"ScoreSaber.Resources.devices.headset_windows_mr.png", &devices_headset_windows_mr_png},
		{"ScoreSaber.Resources.devices.tracker_tundra_tracker.png", &devices_tracker_tundra_tracker_png},
		{"ScoreSaber.Resources.devices.tracker_vive_tracker.png", &devices_tracker_vive_tracker_png},
		{"ScoreSaber.Resources.discord.png", &discord_png},
		{"ScoreSaber.Resources.github.png", &github_png},
		{"ScoreSaber.Resources.icons.back.png", &icons_back_png},
		{"ScoreSaber.Resources.icons.caret-down.png", &icons_caret_down_png},
		{"ScoreSaber.Resources.icons.caret-up.png", &icons_caret_up_png},
		{"ScoreSaber.Resources.icons.check.png", &icons_check_png},
		{"ScoreSaber.Resources.icons.chevrons-up-down.png", &icons_chevrons_up_down_png},
		{"ScoreSaber.Resources.icons.close.png", &icons_close_png},
		{"ScoreSaber.Resources.icons.external-link.png", &icons_external_link_png},
		{"ScoreSaber.Resources.icons.forward.png", &icons_forward_png},
		{"ScoreSaber.Resources.icons.list.png", &icons_list_png},
		{"ScoreSaber.Resources.icons.marker-bad-cut.png", &icons_marker_bad_cut_png},
		{"ScoreSaber.Resources.icons.marker-miss.png", &icons_marker_miss_png},
		{"ScoreSaber.Resources.icons.marker-pause.png", &icons_marker_pause_png},
		{"ScoreSaber.Resources.icons.menu.png", &icons_menu_png},
		{"ScoreSaber.Resources.icons.pause.png", &icons_pause_png},
		{"ScoreSaber.Resources.icons.play.png", &icons_play_png},
		{"ScoreSaber.Resources.icons.plus.png", &icons_plus_png},
		{"ScoreSaber.Resources.icons.restart.png", &icons_restart_png},
		{"ScoreSaber.Resources.icons.ring.png", &icons_ring_png},
		{"ScoreSaber.Resources.icons.search.png", &icons_search_png},
		{"ScoreSaber.Resources.icons.star.png", &icons_star_png},
		{"ScoreSaber.Resources.info.png", &info_png},
		{"ScoreSaber.Resources.light-sabers.png", &light_sabers_png},
		{"ScoreSaber.Resources.logo-flushed.png", &logo_flushed_png},
		{"ScoreSaber.Resources.logo-large.png", &logo_large_png},
		{"ScoreSaber.Resources.logo.png", &logo_png},
		{"ScoreSaber.Resources.pixel.png", &pixel_png},
		{"ScoreSaber.Resources.replay.png", &replay_png},
		{"ScoreSaber.Resources.twitch.png", &twitch_png},
		{"ScoreSaber.Resources.twitter.png", &twitter_png},
		{"ScoreSaber.Resources.user.png", &user_png},
		{"ScoreSaber.Resources.youtube.png", &youtube_png},
		};
		return entries;
	}

	inline const IncludedAsset* FindImageResource(std::string_view key) {
		for (const auto& entry : ImageResources()) {
			if (entry.key == key) return entry.asset;
		}
		return nullptr;
	}
}
