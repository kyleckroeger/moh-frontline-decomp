// DEFAULT_FOV (.sdata2 0x80350538), the one named constant that no unit in src/ defines.
// It opens player.cpp's constant block, which can't be reproduced yet (research/notes/unowned-data.md).
// mainloop.cpp and player_weapon_object.cpp read it, so a build from source alone needs it.
// Checked by research/tools/check_data.py.
extern const float DEFAULT_FOV;
const float DEFAULT_FOV = 35.0f;
