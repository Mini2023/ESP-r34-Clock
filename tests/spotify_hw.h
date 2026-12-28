#pragma once
#include "spotify.h"
#include "test_art.h"

// The same artwork travels through the ROM JPEG decoder and the production face.
// Run under the capture lock. No Spotify account or changes to NVS required.
template <class Capture> void spotifyScreenTest(Capture capture) {
    auto before = std::move(spotify::player);
    auto& p = spotify::player;
    p = {};
    auto& state = modes::state;
    state.opts.mode = modes::Spotify;
    state.style = modes::Coast;
    state.daypart = 2;
    state.pack = modes::Auto;
    state.timer = {};
    panel.setRotation(1);
    touch::preview(panel, touch::Grid);
    capture("spotify-grid");
    p.status = spotify::playback(R"({"is_playing":true,"progress_ms":63000,"item":{
        "name":"Abendrot","duration_ms":180000,"artists":[{"name":"Küstenlicht"}]}})",
                                 p.track);
    p.track.stamp = millis();
    p.art = spotify::decode(reinterpret_cast<const char*>(TestArt), sizeof TestArt);
    modes::render(panel, true);
    capture("spotify-cover");
    p.cover = 0;
    state.style = modes::Aurora;
    p.track.playing = false;
    modes::render(panel, true);
    capture("spotify-figures");
    p.cover = 1;
    panel.setRotation(2);
    state.style = modes::Clouds;
    modes::render(panel, true);
    capture("spotify-vertical");
    touch::preview(panel);
    capture("spotify-menu");
    p = std::move(before);
}
